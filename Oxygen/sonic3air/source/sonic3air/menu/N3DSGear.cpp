/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Sonic Gear (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSQRCode.h"
#include "oxygen/platform/3ds/N3DSScreenshot.h"
#include "sonic3air/data/N3DSPhotoShare.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearBank.h"
#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/N3DSFlickbookArt.h"
#include "sonic3air/menu/N3DSGearFaces.h"
#include "sonic3air/menu/N3DSGearFlickbook.h"
#include "sonic3air/menu/N3DSGearDefense.h"
#include "sonic3air/menu/N3DSGearPet.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "sonic3air/menu/N3DSEmotes.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/N3DSNorbert.h"
#include "sonic3air/data/N3DSCoop.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSFaceCam.h"
#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/N3DSLiveRace.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPranks.h"
#include "sonic3air/data/N3DSVisitJobs.h"
#include "sonic3air/data/N3DSRadio.h"
#include "sonic3air/data/SharedDatabase.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSBugReport.h"
#include "oxygen/platform/3ds/N3DSGameBanana.h"
#include "oxygen/platform/3ds/N3DSUpdater.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSHeists.h"
#include "oxygen/platform/3ds/N3DSRaidCrew.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSOnline.h"
#include "oxygen/platform/3ds/N3DSPassersby.h"
#include "oxygen/platform/3ds/N3DSPixelFont.h"
#include "oxygen/platform/3ds/N3DSPlayCoins.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/platform/3ds/N3DSShop.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"
#include "oxygen/platform/3ds/N3DSTeam.h"
#include "oxygen/platform/3ds/N3DSUnlocks.h"

#include <3ds.h>


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using friends::Activity;
			using friends::Friend;
			using friends::Mailbox;
			using friends::Message;
			using friends::Visibility;
			using gearsounds::Sound;

			const int WIDTH = 320;
			const int HEIGHT = 240;
			const int MAX_ROWS = 4;
			const int FACE_SIZE = 24;

			const Recti TITLE_RECT(0, 0, 320, 26);
			const Recti BACK_RECT(248, 204, 66, 30);
			// Main screen
			const Recti FIELD_RECT(0, 46, 320, 128);
			const Recti FLICKBOOK_BUTTON_RECT(5, 175, 106, 25);
			const Recti BANK_RECT(114, 175, 104, 25);
			const Recti EXTRAS_BUTTON_RECT(221, 175, 94, 25);
			const Recti CONNECTION_BUTTON_RECT(6, 204, 236, 30);
			// Extras
			const Recti RADAR_BUTTON_RECT(6, 48, 152, 46);
			const Recti RADIO_BUTTON_RECT(162, 48, 152, 46);
			const Recti PHOTOS_BUTTON_RECT(6, 98, 152, 46);
			const Recti THEME_RECT(162, 98, 152, 46);
			const Recti EXTRAS_REPORT_RECT(6, 148, 308, 46);
			// Friends
			const Recti RADAR_RECT(6, 30, 118, 118);
			const Recti LIST_RECT(128, 30, 186, 118);
			const Recti SURPRISE_SWAP_RECT(134, 121, 72, 24);
			const Recti GOLDEN_SWAP_RECT(210, 121, 98, 24);
			const Recti CLOSE_SWAP_RECT(292, 34, 16, 14);
			const Recti CANCEL_RECT(RADAR_RECT.x + 6, RADAR_RECT.y + 93, RADAR_RECT.width - 12, 20);		// Below the pranks on their way
			const Recti REFRESH_RECT(RADAR_RECT.x + RADAR_RECT.width - 25, RADAR_RECT.y + RADAR_RECT.height - 25, 24, 24);		// In the corner of the radar
			const Recti PAGE_RECT(276, 33, 34, 13);
			const Recti RACE_THEM_RECT(238, 170, 76, 28);
			// Friend codes
			const Recti MY_CODE_RECT(6, 29, 308, 40);
			const Recti CONTACTS_RECT(6, 72, 308, 104);
			const Recti KEYS_RECT(8, 62, 304, 112);
			// Race
			const Recti ACT_RECT(6, 30, 308, 46);
			const Recti PREVIOUS_ACT_RECT(6, 30, 44, 46);
			const Recti NEXT_ACT_RECT(270, 30, 44, 46);
			const Recti RACE_STATUS_RECT(6, 178, 308, 15);
			const Recti INVITE_RECT(6, 204, 236, 30);
			const Recti COOP_MODE_RECT(6, 204, 104, 30);
			const Recti INVITE_SMALL_RECT(114, 204, 128, 30);
			const Recti ACCEPT_RECT(6, 204, 116, 30);
			const Recti DECLINE_RECT(126, 204, 116, 30);
			// Log
			const Recti PEOPLE_RECT(6, 30, 150, 170);
			const Recti CARD_RECT(162, 30, 152, 170);
			const Recti PREVIOUS_PEOPLE_RECT(6, 204, 46, 30);
			const Recti NEXT_PEOPLE_RECT(110, 204, 46, 30);

			// Ring Bank
			const Recti TANK_RECT(8, 30, 90, 146);
			const Recti ROBOTNIK_RECT(98, 30, 92, 146);
			const Recti PRIZE_RECT(192, 30, 122, 146);
			const Recti CASE_RECT(199, 48, 108, 44);
			const Recti VISIT_RECT(0, 30, 190, 146);		// Where someone can walk by
			const Recti KICK_RECT(6, 204, 100, 30);
			const Recti DEFEND_RECT(110, 204, 62, 30);
			const Recti UPGRADES_RECT(176, 204, 68, 30);
			const Recti VAULT_PAGE_RECT(6, 28, 168, 21);
			const Recti VAULTS_BAR_RECT(6, 141, 152, 33);
			const Recti GADGETS_BAR_RECT(162, 141, 152, 33);
			const int VAULTS_PER_PAGE = 4;
			const int VAULT_CARD_WIDTH = 148;				// The picture on it
			const int VAULT_CARD_HEIGHT = 56;
			// Badnik Radar
			const Recti SCOPE_RECT(6, 30, 146, 146);
			const Recti SIGNAL_RECT(158, 30, 156, 146);
			const Recti SCAN_RECT(6, 204, 74, 30);
			const Recti PET_RECT(84, 204, 56, 30);
			const Recti COLLECTION_RECT(144, 204, 98, 30);
			const Recti ADOPT_RECT(160, 204, 82, 30);
			// The pet
			const Recti ROOM_RECT(6, 28, 308, 120);			// In half the resolution
			const Recti PET_INFO_RECT(6, 151, 308, 27);
			// Photos
			const Recti CODE_RECT(6, 30, 146, 146);
			const Recti PHOTO_RECT(158, 30, 156, 146);
			const Recti ADDRESS_RECT(6, 192, 308, 11);
			const Recti REPORT_RECT(6, 204, 236, 30);		// Both pages have their big button there

			const Recti REPORT_PHOTO_RECT(6, 30, 116, 146);
			const Recti PREVIOUS_PHOTO_RECT(6, 153, 34, 23);
			const Recti NEXT_PHOTO_RECT(88, 153, 34, 23);
			const Recti REPORT_TEXT_RECT(126, 30, 188, 94);
			const Recti WITH_CLIP_RECT(126, 127, 92, 24);
			const Recti WITH_LOG_RECT(222, 127, 92, 24);
			const Recti REPORT_NOTE_RECT(126, 153, 188, 23);
			const Recti SEND_REPORT_RECT(6, 204, 150, 30);	// If there's one that didn't get through
			const Recti SEND_AGAIN_RECT(160, 204, 82, 30);
			// Egg Radio
			const Recti DIAL_RECT(6, 30, 308, 72);
			const Recti PREVIOUS_STATION_RECT(6, 30, 44, 72);
			const Recti NEXT_STATION_RECT(270, 30, 44, 72);
			const Recti SPEAKER_RECT(6, 108, 308, 66);

			const uint32 WARNING_COLOR = rgb(0xffb0a0);
			const uint32 GOLD_COLOR = rgb(0xffc828);
			const uint32 RADAR_COLOR = rgb(0x38e078);
			const uint32 RADIO_COLOR = rgb(0xff6838);
			const uint32 PHOTOS_COLOR = rgb(0x30d0c8);
			const uint32 REPORT_COLOR = rgb(0xff5068);
			const uint32 FLICKBOOK_COLOR = rgb(0x50b8ff);
			const uint32 RAID_COLOR = rgb(0xff5030);
			const uint32 PET_COLOR = rgb(0xff68a8);
			// Raids
			const Recti CREWS_RECT(6, 28, 308, 17);			// Three to choose from, and what this one costs
			const Recti SQUAD_RECT(6, 48, 308, 82);
			const Recti PLAN_RECT(6, 133, 308, 25);			// The twist, the boss and what they say
			const Recti TARGET_RECT(6, 161, 308, 21);
			const Recti PREVIOUS_TARGET_RECT(6, 161, 34, 21);
			const Recti NEXT_TARGET_RECT(280, 161, 34, 21);
			const Recti TRY_RAID_RECT(6, 204, 82, 30);
			const Recti SEND_RAID_RECT(92, 204, 150, 30);
			const Recti LEADER_RECT(6, 30, 146, 146);			// Who leads the wave
			const Recti PREVIOUS_LEADER_RECT(6, 96, 32, 44);
			const Recti NEXT_LEADER_RECT(120, 96, 32, 44);
			const Recti OPTIONS_RECT(6, 30, 308, 148);
			const int PART_TWIST = raids::NUM_WAVES;			// What the page is about, after the waves
			const int PART_BOSS = PART_TWIST + 1;
			const int PART_TAUNT = PART_TWIST + 2;

			using ringbank::Upgrade;

			const uint32 PET_MEAL = 10;		// Rings

			struct UpgradeText
			{
				const char* mName;
				const char* mDescription;
			};
			const UpgradeText UPGRADES[ringbank::NUM_UPGRADES] =
			{
				{ "Badnik Radar",	"Finds a wild badnik each day. Catch all 40!" },
				{ "Egg Radio",		"Any zone's music in every act. Your host: ME!" },
				{ "Savings Plan",	"I pay you rings each day you play. More with more vaults!" },
				{ "Second Dish",	"One more badnik signal, every single day." },
				{ "Badnik Lure",	"Rare badniks come a lot more often." },
				{ "Gold Detector",	"Now and then, a badnik made of pure gold!" }
			};

			// For the Vault Defense
			const UpgradeText GADGETS[ringbank::NUM_GADGETS] =
			{
				{ "Egg Zapper",		"Hovers there and zaps a robber now and then." },
				{ "Sticky Oil",		"Robbers get slow at the capsule. Ew, my floor!" },
				{ "Flicky Patrol",	"A bird that steals the rings back. From MY badniks!" },
				{ "Bubble Shield",	"Takes a hit for you, then it needs a while." }
			};

			// The first one that isn't there yet, and could be bought right now; -1 for none
			int findAffordableUpgrade()
			{
				const uint64 balance = ringbank::getBalance();
				for (int k = 0; k < ringbank::NUM_UPGRADES; ++k)
				{
					const Upgrade upgrade = (Upgrade)k;
					if (!ringbank::has(upgrade) && balance >= ringbank::getUpgradePrice(upgrade) && (!ringbank::needsBadnikRadar(upgrade) || ringbank::has(Upgrade::BADNIK_RADAR)))
						return k;
				}
				return -1;
			}

			// Now and then, right after an act: robbers! There's no hurry with the act, but they don't wait forever
			const int ALARM_CHANCE = 100;				// One in so many
			const float ALARM_DELAY = 4.0f;				// After the act
			const float ALARM_TIME = 600.0f;
			const float ALARM_BANNER_TIME = 4.5f;
			int gAlarmVault = -1;
			float gAlarmTime = 0.0f;					// Since then

			inline bool isAlarm()  { return gAlarmVault >= 0 && gAlarmTime >= ALARM_DELAY; }

			// A friend's badniks. They wait a while for someone to defend the vault
			const float RAID_DELAY = 1.0f;
			const float RAID_TIME = 300.0f;
			struct Raid
			{
				uint64 mFrom = 0;						// 0 for none
				std::string mName;
				uint8 mSquad = 0;
				bool mHasCrew = false;
				raids::Crew mCrew;
				float mTime = 0.0f;
				bool mIsFighting = false;
			};
			Raid gRaid;
			struct RaidAnswer
			{
				uint64 mTo = 0;
				uint8 mResult = 0;
				float mTime = 0.0f;
			};
			std::vector<RaidAnswer> gRaidAnswers;		// They go out as soon as there's room
			std::vector<uint64> gRaidsSent;				// Whose results are welcome

			// The player's own pranks, until they went off
			struct SentPrank
			{
				enum class State { FLYING, ARRIVED, WAITING, HIT, DODGED, LOST, DONE };		// From HIT on, it's over
				uint8 mPrank = 0;
				uint8 mJob = 0;
				uint64 mTo = 0;
				std::string mName;
				State mState = State::FLYING;
				uint64 mSince = 0;			// This state

				inline bool isOver() const  { return mState >= State::HIT; }
			};
			std::vector<SentPrank> gSentPranks;

			uint8 setSentPrank(uint8 prank, uint64 to, SentPrank::State state)		// Gives back its job
			{
				for (SentPrank& sent : gSentPranks)
				{
					if (sent.mPrank != prank || sent.mTo != to || sent.isOver())
						continue;
					sent.mState = state;
					sent.mSince = friends::getTime();
					return sent.mJob;
				}
				return 0;
			}

			// A golden Switcheroo costs Play Coins. Those can only be spent, not given back: so if one didn't get there, the next one is free
			const int GOLDEN_PRICE = 20;
			const char* const GOLDEN_NAMES[4] = { "SONIC", "TAILS", "KNUCKLES", "NORBERT" };
			int gPlayCoins = -1;			// As far as known. -1: not read yet, -2: can't be read
			bool gReadingCoins = false;

			void readPlayCoins()
			{
				if (gReadingCoins)
					return;
				gReadingCoins = true;
				const std::shared_ptr<int> result = std::make_shared<int>(-2);
				filewriter::runInBackground("reading Play Coins", [result]() { int coins = 0;  if (playcoins::read(coins, false)) *result = coins; }, [result]() { gPlayCoins = *result;  gReadingCoins = false; });
			}

			int getRaidBudget()  { return raids::getBudget(raids::get().mStolen, ringbank::get().getVaultSteps()); }

			void changePaidSwaps(int change)
			{
				shop::get().mPaidSwaps = clamp(shop::get().mPaidSwaps + change, 0, 99);
				shop::save();
			}

			void updateSentPranks()
			{
				const uint64 now = friends::getTime();
				gSentPranks.erase(std::remove_if(gSentPranks.begin(), gSentPranks.end(), [now](const SentPrank& sent) { return now > sent.mSince + (sent.isOver() ? 12 : 45 * 60) * 1000; }), gSentPranks.end());
			}

			inline bool isRaid()  { return gRaid.mFrom != 0 && gRaid.mTime >= RAID_DELAY; }

			void answerRaid(uint64 to, int result)
			{
				RaidAnswer answer;
				answer.mTo = to;
				answer.mResult = (uint8)result;
				gRaidAnswers.push_back(answer);
			}

			// How each kind of badnik gets to the rings
			const char* getJobName(int badnik)
			{
				switch (raids::getKind(badnik))
				{
					case 'w':  return "SNEAKER";
					case 'h':  return "HOPPER";
					case 'f':  return "FLIER";
					case 's':  return "SPIKES";
					case 't':  return "SNIPER";
					default:   return "RUNNER";
				}
			}

			struct Popup
			{
				std::string mName;
				std::string mText;
				int mFace = -1;			// Index in "gFaces", or -1 without
				bool mIsUnlock = false;	// With a lock that opens, and a bit more time to read it
				int mProgress = -1;		// That many of "mGoal", and the lock stays shut until it's all of them
				int mGoal = 0;
			};

			const float POPUP_TIME = 4.0f;
			const float UNLOCK_TIME = 6.0f;
			const uint32 SPARK_GIFT = 50;	// Rings, once a day
			std::vector<Popup> gPopups;		// The first one is on the screen
			float gPopupTime = 0.0f;

			// The faces of all emotes, made when they're needed first
			struct FacePicture
			{
				std::vector<uint32> mPixels;
				DrawerTexture mTexture;
				bool mHasTexture = false;
			};
			const int MAX_LOOKS = 20;		// Of characters from mods. Should there ever be more, they get Sonic's face
			FacePicture gFaces[(3 + MAX_LOOKS) * friends::NUM_EMOTES];
			std::vector<Look> gLooks;

			FacePicture& getFacePicture(int index)
			{
				FacePicture& face = gFaces[index];
				if (face.mPixels.empty())
				{
					face.mPixels.resize(FACE_SIZE * FACE_SIZE);
					const int who = index / friends::NUM_EMOTES;
					extrachars::paintFace(face.mPixels.data(), FACE_SIZE, (who < 3) ? (uint8)(who + 1) : 1, (who < 3) ? Look() : gLooks[who - 3], (uint8)(index % friends::NUM_EMOTES));
				}
				return face;
			}

			int getFaceIndex(uint8 characters, const Look& look, uint8 emote)
			{
				int who = (int)emotes::getFace(characters);
				if (look.isSet())
				{
					size_t slot = 0;
					while (slot < gLooks.size() && (gLooks[slot].getColorsKey() != look.getColorsKey() || gLooks[slot].mName != look.mName))
						++slot;
					if (slot == gLooks.size() && slot < (size_t)MAX_LOOKS)
						gLooks.push_back(look);
					if (slot < gLooks.size())
						who = 3 + (int)slot;
				}
				return who * friends::NUM_EMOTES + std::min<int>(emote, friends::NUM_EMOTES - 1);
			}

			void addPopup(const std::string& name, const std::string& text, int face)
			{
				if (gPopups.size() >= 4)
					gPopups.erase(gPopups.begin() + 1);
				Popup popup;
				popup.mName = name;
				popup.mText = text;
				popup.mFace = face;
				gPopups.push_back(popup);
				if (gPopups.size() == 1)
					gPopupTime = 0.0f;
			}

			void paintLock(Bitmap& bitmap, bool isOpen)
			{
				static const char* const ROWS[2][19] =
				{
					{ "................", "................", "................", ".....kkkkkk.....", "....kwwssssk....", "...kwskkkkssk...", "...kwsk..kssk...", "...kwsk..kssk...",
					  ".kkkkkkkkkkkkkk.", ".kyyyyyyyyyyyyk.", ".kygggggggggdok.", ".kyggggkkggggdk.", ".kygggkkkkgggdk.", ".kyggggkkggggdk.", ".kyggggkkggggdk.", ".kyggggkkggggdk.", ".kygggggggggddk.", ".kodddddddddddk.", ".kkkkkkkkkkkkkk." },
					{ "......kkkkkk....", ".....kwwssssk...", "....kwskkkkssk..", "....kwsk..kssk..", "....kkkk..kssk..", "..........kssk..", "..........kssk..", "..........kssk..",
					  ".kkkkkkkkkkkkkk.", ".kyyyyyyyyyyyyk.", ".kygggggggggdok.", ".kyggggkkggggdk.", ".kygggkkkkgggdk.", ".kyggggkkggggdk.", ".kyggggkkggggdk.", ".kyggggkkggggdk.", ".kygggggggggddk.", ".kodddddddddddk.", ".kkkkkkkkkkkkkk." }
				};
				bitmap.create(16, 19, 0);
				for (int y = 0; y < 19; ++y)
				{
					for (int x = 0; x < 16; ++x)
					{
						uint32 color = 0;
						switch (ROWS[isOpen ? 1 : 0][y][x])
						{
							case 'k':  color = rgb(0x201008);  break;
							case 'w':  color = rgb(0xfcfcfc);  break;
							case 's':  color = rgb(0xa8b0c8);  break;
							case 'y':  color = rgb(0xfcf490);  break;
							case 'g':  color = rgb(0xfcc820);  break;
							case 'd':  color = rgb(0xd88c00);  break;
							case 'o':  color = rgb(0xd88c00);  break;
						}
						bitmap.setPixel(x, y, color);
					}
				}
			}

			float getPopupTime()		// For the first one
			{
				if (gPopups.front().mIsUnlock)
					return UNLOCK_TIME;
				return (gPopups.size() > 1) ? POPUP_TIME * 0.6f : POPUP_TIME;		// A bit shorter if there are more
			}

			// What has just been earned by playing. The menu tells about it, too, but that can be hours later
			bool takePlayNews(Popup& popup, bool hasChallenges)
			{
				if (hasChallenges)
				{
					const int beaten = challenges::takeBeatenNews();
					if (beaten >= 0)
					{
						const challenges::Data& data = challenges::get();
						popup.mName = std::string("Daily challenge beaten: ") + challenges::getSlotName(beaten) + "!";
						popup.mText = ((beaten < data.mCount) ? (challenges::describe(data.mChallenges[beaten]) + "  ") : std::string()) + "+" + std::to_string(challenges::getXpFor(beaten)) + " XP";
						return true;
					}
					if (challenges::takeLevelUpNews())
					{
						popup.mName = "Robotnik medal: level " + std::to_string(challenges::getLevel(challenges::get().mXp)) + "!";
						popup.mText = "A voucher for you: 3DS menu > SHOP";
						return true;
					}
				}
				switch (journal::takeArrival())
				{
					case journal::Arrival::POSTCARD:
						popup.mName = "A postcard arrived!";
						popup.mText = "3DS menu > JOURNAL";
						return true;
					case journal::Arrival::REWARD:
						popup.mName = "Stamp card full: gifts for you!";
						popup.mText = "3DS menu > JOURNAL";
						return true;
					case journal::Arrival::STAMP:
						popup.mName = "New stamp for today!";
						popup.mText = std::to_string(journal::get().mStamps) + " / " + std::to_string(journal::STAMPS_PER_CARD) + " on this card: 3DS menu > JOURNAL";
						popup.mProgress = journal::get().mStamps;
						popup.mGoal = journal::STAMPS_PER_CARD;
						return true;
					default:
						return false;
				}
			}

			// What's new to have or to buy, and where to find it
			void updateUnlocks(float timeElapsed)
			{
				static float timeLeft = 12.0f;	// Not in front of the first logo
				timeLeft -= timeElapsed;
				if (timeLeft > 0.0f || !gPopups.empty())
					return;
				timeLeft = 2.0f;

				Popup popup;
				popup.mIsUnlock = true;
				unlocks::News news;
				const bool hasChallenges = features::isOn(features::Feature::CHALLENGES);
				if (hasChallenges && ringbank::announceRush())
				{
					popup.mName = "Ring Rush is open!";
					popup.mText = "3DS menu > MODES > Ring Rush";
				}
				else if (norbert::takeUnlockNotice())
				{
					popup.mName = "New character: NORBERT!";
					popup.mText = "3DS menu > MODES > Norbert";
				}
				else if (takePlayNews(popup, hasChallenges))
				{
				}
				else if (unlocks::take(news))
				{
					using Kind = unlocks::News::Kind;
					switch (news.mKind)
					{
						case Kind::VAULT:
							popup.mName = std::string("You can afford a vault: ") + getVaultTheme(news.mValue).mName + "!";
							popup.mText = "Sonic Gear > RING BANK > VAULTS";
							break;
						case Kind::UPGRADE:
							popup.mName = std::string("You can afford the ") + UPGRADES[news.mValue].mName + "!";
							popup.mText = "Sonic Gear > RING BANK > UPGRADES";
							break;
						case Kind::CHALLENGE:
							popup.mName = std::string("New daily challenge: ") + challenges::getSlotName(news.mValue) + "!";
							popup.mText = "From tomorrow on: 3DS menu > CHALLENGE";
							break;
						case Kind::PET:
							popup.mName = "Your badnik can be a pet!";
							popup.mText = "Sonic Gear > BADNIK RADAR > PET";
							break;
						case Kind::EMERALDS:
							popup.mName = "All 7 Chaos Emeralds are yours!";
							popup.mText = "Put them into a save: 3DS menu > CHALLENGE";
							break;
						case Kind::THEME:
							popup.mName = std::string("New theme: ") + getTheme(news.mValue).mName + "!";
							popup.mText = "Sonic Gear > THEME";
							break;
						case Kind::PRANK:
							popup.mName = std::string("New prank: ") + pranks::getName((uint8)news.mValue) + ((pranks::getName((uint8)news.mValue)[0] != 0 && std::string(pranks::getName((uint8)news.mValue)).back() == '!') ? "" : "!");
							popup.mText = "Sonic Gear > FRIENDS > a friend > PRANK";
							break;
						case Kind::TITLE_PROGRESS:
						case Kind::TITLE_SAME_ZONE:
						case Kind::TITLE_MINI_BOSS:
							popup.mName = (news.mKind == Kind::TITLE_PROGRESS) ? ("Wawario beaten!  ???  " + std::to_string(news.mValue) + " / " + std::to_string(unlocks::TITLE_ZONES)) : std::string("Wawario beaten... again!");
							popup.mText = (news.mKind == Kind::TITLE_MINI_BOSS) ? "For ???, beat him at the end of a zone" : (news.mKind == Kind::TITLE_SAME_ZONE) ? "For ???, he must lose in another zone" :
										  (news.mValue == unlocks::TITLE_ZONES - 1) ? "One zone is left, one king to beat..." : "Where three zones end, he has to fall...";
							popup.mProgress = news.mValue;
							popup.mGoal = unlocks::TITLE_ZONES;
							break;
						case Kind::TITLE_OPEN:
							popup.mName = "Three falls! The door stands open wide...";
							popup.mText = "MODES > ???: dare to step inside?";
							popup.mProgress = popup.mGoal = unlocks::TITLE_ZONES;
							break;
					}
					if (!hasChallenges && (news.mKind == Kind::CHALLENGE || news.mKind == Kind::EMERALDS))
						return;
				}
				else
				{
					return;
				}
				RMX_LOG_INFO("Gear: unlocked - " << popup.mName << " " << popup.mText);
				gPopups.push_back(popup);
				gPopupTime = 0.0f;
				gearsounds::play(gearsounds::Sound::WIN);
			}

			std::string fitText(Font& font, std::string text, int width)
			{
				if (font.getWidth(text) <= width)
					return text;
				while (!text.empty() && font.getWidth(text + "...") > width)
				{
					// Whole UTF-8 characters only
					do
						text.pop_back();
					while (!text.empty() && ((uint8)text.back() & 0x80) != 0 && ((uint8)text.back() & 0xc0) != 0xc0);
					if (!text.empty() && ((uint8)text.back() & 0xc0) == 0xc0)
						text.pop_back();
				}
				return text + "...";
			}

			std::string describe(const friends::Note& note)
			{
				std::string text;
				switch (note.mActivity)
				{
					case Activity::PLAYING:
					case Activity::TIME_ATTACK:
						text = getZoneText(note.mZone, note.mAct);
						if (text.empty())
							text = "In a level";
						if (note.mActivity == Activity::TIME_ATTACK)
							text = "Time Attack: " + text;
						break;
					case Activity::SPECIAL_STAGE:	 text = "Special stage";  break;
					case Activity::BONUS_STAGE:		 text = "Bonus stage";  break;
					case Activity::FRIENDS_PAGE:	 text = "Friends page";  break;
					case Activity::SWAPPING_GHOSTS:	 text = "Wants to swap ghosts!";  break;
					case Activity::FINDING_TEAM:	 text = "Wants to team up!";  break;
					case Activity::RACING:			 text = "Racing or in co-op";  break;
					default:						 text = (note.mPlace == friends::Place::NONE) ? "In the menus" : friends::describePlace(note);  break;
				}
				if (!note.mLook.mName.empty() && (note.mActivity == Activity::PLAYING || note.mActivity == Activity::SPECIAL_STAGE || note.mActivity == Activity::BONUS_STAGE))
					return text + " as " + note.mLook.mName;
				return note.mHasMods ? (text + ", has mods") : text;
			}

			std::string describeAgo(uint64 time)
			{
				const int minutes = (int)(time / 60000);
				return (minutes < 1) ? std::string("Just now") : (minutes < 60) ? (std::to_string(minutes) + " min ago") : (std::to_string(minutes / 60) + " h ago");
			}

			std::string formatNumber(uint64 number)		// With commas
			{
				std::string text = std::to_string(number);
				for (int k = (int)text.length() - 3; k > 0; k -= 3)
					text.insert((size_t)k, ",");
				return text;
			}

			const char* const CHARACTER_NAMES[3] = { "SONIC", "TAILS", "KNUCKLES" };


			class GearPage : public bottomscreen::Page
			{
			public:
				bool mWantsToClose = false;

			public:
				void reset()
				{
					mWantsToClose = false;
					mPressed = Button();
					mStatusTime = 0.0f;
					mView = View::HOME;
					mPrankRow = 0;
					mEverything = true;
					mTheme = clamp(friends::getGearTheme(), 0, NUM_THEMES - 1);
					if (!ringbank::hasTheme(mTheme))
						mTheme = 0;
					mDraw.makeBackground(getTheme(mTheme));
				}

				void release()
				{
					photoshare::close();
					bugreport::closePage();
					mDraw.freeBackground();
					mDefense.stop();
					mRadar = std::vector<uint32>();
					mAngles = std::vector<uint8>();
					mCall = Call();
					mSwap = Swap();
					mCallHead.clear();
					mBank.release();
					mBadnikRadar.release();
					mAlbum.release();
					mPetRoom.release();
					mFlickbook.release();
				}

				void setStatus(const std::string& text, uint32 color, float seconds = 4.0f)
				{
					mStatus = text;
					mStatusColor = color;
					mStatusTime = seconds;
				}

				std::string getNameOf(uint64 id) const
				{
					const Friend* other = findFriend(id);
					return (nullptr != other) ? other->mNote.mName : std::string("Your friend");
				}

				// Whether it can go off right away
				std::string getPrankNews(uint64 id, uint8 prank, const std::string& name) const
				{
					const Friend* other = findFriend(id);
					if (nullptr == other)
						return "It got to " + name + ". Listen closely...";
					switch (other->mNote.mActivity)
					{
						case Activity::PLAYING:
							return "It got to " + name + ". Listen closely...";
						case Activity::MENU:
						case Activity::FRIENDS_PAGE:
							if (prank == friends::PRANK_WARP && other->mNote.mKnowsMorePranks)
								return "It got to " + name + ", right in the menu. Hehe...";
							break;
						default:
							break;
					}
					return name + " has it! It goes off once they're in a level.";
				}

				void updateFriends(float timeElapsed)
				{
					mTime += timeElapsed;
					mStatusTime = std::max(mStatusTime - timeElapsed, 0.0f);
					updateCall(timeElapsed);
					mFriendsTime -= timeElapsed;
					if (mFriendsTime > 0.0f)
						return;
					mFriendsTime = 0.25f;
					std::vector<Friend> friends = friends::getFriends();
					mFriends.swap(friends);
					if (mSelected != 0 && nullptr == findFriend(mSelected))
						mSelected = 0;
					mPage = clamp(mPage, 0, getNumPages() - 1);

					// For the log
					const uint64 now = friends::getTime();
					for (const Friend& other : mFriends)
					{
						if (now > other.mLastSeen + 10000 || other.mNote.mId == 0)
							continue;
						const passersby::Meeting meeting = passersby::onSeen(other.mNote);
						const uint32 newRings = other.mNote.mHasBank ? ringbank::onFriend(other.mNote.mId, other.mNote.mRings) : 0;
						if (meeting == passersby::Meeting::FIRST)
							addPopup(other.mNote.mName, "Nice to meet you!", getFaceIndex(other.mNote.mCharacters, other.mNote.mLook, 0));
						else if (meeting == passersby::Meeting::AGAIN)
							addPopup(other.mNote.mName, String(0, "is here again! You met %d times.", (int)passersby::get().find(other.mNote.mId)->mMeetings).toStdString(), getFaceIndex(other.mNote.mCharacters, other.mNote.mLook, 0));
						if (badniks::onFriendNearby())
						{
							addPopup(other.mNote.mName, "brought a badnik along! See the radar.", getFaceIndex(other.mNote.mCharacters, other.mNote.mLook, 1));
							gearsounds::play(Sound::PING);
						}
						if (newRings >= 50)
							addPopup(other.mNote.mName, "brought " + formatNumber(newRings) + " rings for the Ring Bank!", getFaceIndex(other.mNote.mCharacters, other.mNote.mLook, 1));
					}
				}

				bool isBankOpen() const  { return mView == View::BANK; }
				bool isAtHome() const	 { return mView == View::HOME; }
				bool isDefending() const { return mView == View::DEFENSE && mDefense.isRunning(); }
				bool takeRaidResult(int& outStolen)  { return mDefense.takeRaidResult(outStolen); }
				void setTarget(uint64 friendId)  { mTarget = friendId; }

				void openBank(const std::string& line)
				{
					mView = View::BANK;
					mBank.release();
					mBank.open();
					mBank.say(line);
				}

				int countNearby() const
				{
					int count = 0;
					for (const Friend& other : mFriends)
						count += friends::List::isNearby(other, friends::getTime()) ? 1 : 0;
					return count;
				}

				virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override
				{
					mDraw.setPixels((uint32*)canvas);
					mNow = friends::getTime();
					mRace = friends::getRace();
					makeButtons();
					mFinger = Vec2i(touch.mX, touch.mY);
					mFingerDown = touch.mHeld || touch.mDown;
					handleTouch(touch);
					if (mWantsToClose)
						return Area();
					if (mView == View::DEFENSE)
					{
						mDefense.update(clamp(mTime - mDefenseTime, 0.0f, 0.1f), hidKeysHeld());
						if (mDefense.getKind() == VaultDefense::Kind::ALARM && (int)mDefense.getPhase() >= (int)VaultDefense::Phase::OVER)
							gAlarmVault = -1;		// That's settled
						mDefenseTime = mTime;
						if (mDefense.wantsToLeave() || liverace::isActive())
							openView(mDefense.isPractice() ? View::RAID : View::BANK, true);
					}
					if (mView == View::FLICKBOOK)
						mFlickbook.handle(touch, mTime);
					else if (mTime >= mFlickbookCheck || mTime < mFlickbookCheck - 60.0f)
					{
						// Life goes on there
						mFlickbookCheck = mTime + 5.0f;
						FlickbookApp::refreshWorld();
						flickbook::get().update(flickbook::getTime());
					}
					makeButtons();			// Something may have changed

					mArea = Area();
					if (everything || mEverything)
					{
						mEverything = false;
						for (uint64& shown : mShown)
							shown = 0;
						mRadar.clear();
						mAnimationTime = -1.0f;
						mDraw.drawBackground(Recti(0, 0, WIDTH, HEIGHT));
						join(mArea, Recti(0, 0, WIDTH, HEIGHT));
					}
					drawTitle();
					const bool animate = (mTime >= mAnimationTime + 1.0f / 15.0f || mTime < mAnimationTime || mAnimationTime < 0.0f);
					switch (mView)
					{
						case View::HOME:	 drawHome(animate);  break;
						case View::FRIENDS:	 drawFriends(animate);  break;
						case View::RACE:	 drawRace();  break;
						case View::LOG:		 drawLog();  break;
						case View::BANK:	 drawBank(animate);  break;
						case View::UPGRADES: drawUpgrades();  break;
						case View::RADAR:	 drawBadnikRadar(animate);  break;
						case View::BADNIKS:	 drawAlbum(animate);  break;
						case View::RADIO:	 drawRadio(animate);  break;
						case View::DEFENSE:	 drawDefense();  break;
						case View::VAULTS:	 drawVaults();  break;
						case View::GADGETS:	 drawGadgets();  break;
						case View::HEISTS:	 drawHeists();  break;
						case View::RAID:	 drawRaid();  break;
						case View::CREW:	 drawCrew();  break;
						case View::PET:		 drawPet(animate);  break;
						case View::CODES:	 drawCodes();  break;
						case View::KEYPAD:	 drawKeypad();  break;
						case View::PHOTOS:	 drawPhotos(animate);  break;
						case View::FLICKBOOK: drawFlickbook();  break;
						case View::REPORT:	 drawReport();  break;
						case View::EXTRAS:	 drawExtras();  break;
						case View::CONNECTION: drawConnection();  break;
					}
					if (animate)
						mAnimationTime = mTime;
					return mArea;
				}

			private:
				enum class View { HOME, FRIENDS, RACE, LOG, BANK, UPGRADES, RADAR, BADNIKS, RADIO, DEFENSE, VAULTS, GADGETS, HEISTS, RAID, PET, CODES, KEYPAD, CREW, PHOTOS, FLICKBOOK, REPORT, EXTRAS, CONNECTION };

				enum class Action
				{
					NONE, BACK, VIEW, THEME, POWER, VAULT_PAGE,											// Home
					ROW, NEXT_PAGE, RADAR, REFRESH, EMOTE, GIFT, PRANKS, PRANK, PRANK_GROUP, CANCEL_PRANKS, RACE_THEM,			// Friends
					PREVIOUS_ACT, NEXT_ACT, CHARACTER, RIVAL, INVITE, ACCEPT, DECLINE, CANCEL, GIVE_UP,		// Race
					COOP_MODE, JUMP, NEXT_TOGETHER,											// Co-op
					PERSON, PREVIOUS_PEOPLE, NEXT_PEOPLE,									// Log
					KICK, WEAR, PRIZE_OK,													// Ring Bank
					AGAIN, DONE, PERK, HEIST,												// Vault Defense
					SQUAD, CREW_PART, CREW_SLOT, PREVIOUS_TARGET, NEXT_TARGET, TRY_RAID, SEND_RAID,			// Raids
					PREVIOUS_LEADER, NEXT_LEADER, CREW_OPTION, CREW_DONE,
					VAULT, BUY_VAULT, MOVE_IN, BETTER_VAULT,								// Vaults
					GADGET, BUY_GADGET,														// Gadgets
					UPGRADE, BUY,															// Upgrades
					SCAN, BADNIK, PREVIOUS_BADNIKS, NEXT_BADNIKS, ADOPT,					// Badnik Radar
					FEED, COLORS, HATS, FOLLOW, SWATCH, HAT, PET_INFO,								// The pet
					PREVIOUS_STATION, NEXT_STATION, RADIO_POWER, SURPRISE,					// Egg Radio
					OPEN_CODES, OPEN_KEYPAD, CONTACT, KEY, DELETE_KEY, ENTER,				// Friend codes
					HANG_UP, JOB,																// Robotnik's phone
					WHO, SURPRISE_SWAP, GOLDEN_SWAP, CLOSE_SWAP,							// The Switcheroo
					OPEN_REPORT, PREVIOUS_PHOTO, NEXT_PHOTO, REPORT_TEXT, WITH_CLIP, WITH_LOG, SEND_REPORT, SEND_AGAIN, DELETE_SENT_PHOTO, KEEP_SENT_PHOTO	// Bug reports
				};
				// Choosing what somebody turns into
				struct Swap
				{
					uint64 mTarget = 0;			// 0: closed
					int mChoice = -1;
				};
				// Telling Robotnik where someone is, and what to do there
				struct Call
				{
					enum class Step { NONE, DIALING, HELLO, TELLING, CURIOUS, CHOOSING, GOODBYE, OVER };
					Step mStep = Step::NONE;
					float mTime = 0.0f;			// Of this step
					uint64 mTarget = 0;
					uint8 mPrank = 0;
					bool mInLevel = false;
					std::string mName;
					std::string mPlace;
					std::string mLine;
					uint8 mJobs[(int)pranks::Job::_NUM] = { 0 };	// What he can think of, in the order he offers it
					int mNumJobs = 0;
					int mFirstJob = 0;
					bool mIsStandIn = false;	// Sometimes it's not him who picks up
				};
				static const int JOBS_PER_PAGE = 5;
				static constexpr float CALL_RINGS = 2.35f;
				static constexpr float CALL_ANSWERED = 3.2f;
				static constexpr float CALL_PATIENCE = 25.0f;

				struct Button
				{
					Action mAction = Action::NONE;
					int mIndex = 0;
					Recti mRect;
				};

				enum class RaceStep { SETUP, INVITED, WAITING, RUNNING };

				// What's drawn on its own when it changes
				enum Part { TITLE = 0, FIELD, STATUS, BOTTOM, BACK, LIST, EMOTES, GIFTS, SIDE, UPPER, MIDDLE, LOWER, BADGES, _NUM_PARTS };

				static const int FLOWER_STEP_X = 27;
				static const int FLOWER_STEP_Y = 31;
				static const int NUM_PEOPLE_ROWS = 6;
				static const int NUM_RIVALS = 3;
				static const int NUM_POWERS = 4;
				static const int ARMED_CONTACT = 200;		// And up: taps on friends in the list of codes

			private:
				const Friend* findFriend(uint64 id) const
				{
					for (const Friend& other : mFriends)
					{
						if (other.mNote.mId == id)
							return &other;
					}
					return nullptr;
				}

				inline bool isNearby(const Friend& other) const  { return friends::List::isNearby(other, mNow); }
				inline int getNumPages() const		 { return std::max(((int)mFriends.size() + MAX_ROWS - 1) / MAX_ROWS, 1); }
				inline int getNumPeoplePages() const { return std::max(((int)passersby::get().getPeople().size() + NUM_PEOPLE_ROWS - 1) / NUM_PEOPLE_ROWS, 1); }
				inline bool isPressed(Action action, int index = 0) const  { return mPressed.mAction == action && mPressed.mIndex == index; }
				inline const Theme& theme() const	 { return getTheme(mTheme); }
				inline uint32 getNeon(View view) const  { return (view == View::FRIENDS || view == View::CODES || view == View::KEYPAD) ? theme().mFriends : (view == View::RACE) ? theme().mRace : (view == View::LOG) ? theme().mLog : (view == View::BANK || view == View::UPGRADES || view == View::DEFENSE || view == View::VAULTS || view == View::GADGETS || view == View::HEISTS) ? GOLD_COLOR : (view == View::RAID || view == View::CREW) ? RAID_COLOR : (view == View::RADAR || view == View::BADNIKS) ? RADAR_COLOR : (view == View::PET) ? PET_COLOR : (view == View::RADIO) ? RADIO_COLOR : (view == View::PHOTOS) ? PHOTOS_COLOR : (view == View::FLICKBOOK) ? FLICKBOOK_COLOR : (view == View::REPORT) ? REPORT_COLOR : theme().mLine; }

				// The chosen friend, or the only one there is; 0 if it isn't clear who
				// Whose vault can get some visitors
				std::vector<const Friend*> getRaidTargets() const
				{
					std::vector<const Friend*> targets;
					for (const Friend& other : mFriends)
					{
						if (friends::List::isNearby(other, friends::getTime()) && other.mNote.mTakesMessages && other.mNote.mTakesRaids)
							targets.push_back(&other);
					}
					return targets;
				}
				int getTargetIndex(const std::vector<const Friend*>& targets) const
				{
					for (size_t k = 0; k < targets.size(); ++k)
					{
						if (targets[k]->mNote.mId == mTarget)
							return (int)k;
					}
					return 0;
				}

				static uint32 getToday()
				{
					const profile::LocalTime local = profile::getLocalTime();
					return (uint32)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
				}

				// The best friend in the heist of the day, or nobody
				const friends::Note* getBestOfTheDay() const
				{
					const uint16 date = heists::getShortDate(getToday());
					const friends::Note* best = nullptr;
					for (const Friend& other : mFriends)
					{
						if (other.mNote.mDailyDate == date && other.mNote.mDailyScore > ((nullptr != best) ? best->mDailyScore : 0))
							best = &other.mNote;
					}
					return best;
				}

				static Recti getHeistRect(int index)  { return Recti(6, 30 + index * 49, 308, 46); }
				static Recti getSquadRect(int index)  { return Recti(6 + index * 104, SQUAD_RECT.y, 100, SQUAD_RECT.height); }
				static Recti getPlanRect(int index)   { return Recti(6 + index * 104, PLAN_RECT.y, 100, PLAN_RECT.height); }
				static Recti getCrewRect(int index)   { return Recti(6 + index * 56, CREWS_RECT.y, 53, CREWS_RECT.height); }
				static Recti getOptionRect(int part, int index)
				{
					if (part < raids::NUM_WAVES)
						return Recti(158 + (index % 2) * 79, 30 + (index / 2) * 37, 77, 35);
					if (part == PART_TAUNT)
						return Recti(6 + (index % 2) * 155, 30 + (index / 2) * 18, 153, 17);
					return Recti(6 + (index % 2) * 155, 30 + (index / 2) * 37, 153, 35);
				}
				static int getNumOptions(int part)  { return (part < raids::NUM_WAVES) ? raids::NUM_EXTRAS : (part == PART_TWIST) ? heists::NUM_TWISTS : (part == PART_BOSS) ? raids::NUM_BOSSES : raids::NUM_TAUNTS; }

				// After something was bought for the vault
				void tellRaidPoints(int before)
				{
					if (getRaidBudget() > before)
						addPopup("Raid crew", "A better vault: " + std::to_string(getRaidBudget()) + " points for your next raid!", -1);
				}
				static raids::Crew& getCrew()  { return raids::get().mCrews[raids::get().mCurrent]; }
				static bool hasLeader(int badnik)  { return raids::canLead(badnik) && (raids::isAlwaysThere(badnik) || badniks::get().getCount(badnik) > 0); }

				// Too many points, or somebody nobody's caught. Then it says so
				bool isCrewReady()
				{
					const raids::Crew& crew = getCrew();
					const int over = raids::getCost(crew) - getRaidBudget();
					if (over > 0)
					{
						refuse("That crew is " + std::to_string(over) + ((over == 1) ? " point" : " points") + " too expensive!");
						return false;
					}
					for (const uint8 badnik : crew.mBadniks)
					{
						if (!hasLeader(badnik))
						{
							refuse(std::string(badniks::getInfo(badnik).mName) + " doesn't work for you. Yet!");
							return false;
						}
					}
					return true;
				}

				uint64 getGiftTarget() const
				{
					if (mSelected != 0)
					{
						const Friend* other = findFriend(mSelected);
						return (nullptr != other && isNearby(*other) && other->mNote.mTakesMessages) ? mSelected : 0;
					}
					uint64 only = 0;
					for (const Friend& other : mFriends)
					{
						if (!isNearby(other) || !other.mNote.mTakesMessages)
							continue;
						if (only != 0)
							return 0;
						only = other.mNote.mId;
					}
					return only;
				}

				// Co-op needs a build that knows it, and the Act Machine makes the same acts only with exactly the same build
				bool canPlayWith(const Friend& other) const
				{
					if (!mIsCoop)
						return other.mNote.mCanRace;
					const bool isSame = (other.mNote.mBuild == (uint16)updater::getOwnBuild());
					return other.mNote.mCanRace && (isSame || (other.mNote.mBuild >= coop::FIRST_BUILD && !coop::isMadeChoice(mCoopAct)));
				}

				std::vector<const Friend*> getRivals() const
				{
					std::vector<const Friend*> rivals;
					for (const Friend& other : mFriends)
					{
						if (isNearby(other) && canPlayWith(other) && rivals.size() < NUM_RIVALS)
							rivals.push_back(&other);
					}
					// The chosen one always has a place
					const Friend* chosen = findFriend(mSelected);
					if (nullptr != chosen && isNearby(*chosen) && canPlayWith(*chosen) && std::find(rivals.begin(), rivals.end(), chosen) == rivals.end())
						rivals.back() = chosen;
					return rivals;
				}

				const Friend* getRival() const
				{
					const std::vector<const Friend*> rivals = getRivals();
					for (const Friend* rival : rivals)
					{
						if (rival->mNote.mId == mSelected)
							return rival;
					}
					return (rivals.size() == 1) ? rivals[0] : nullptr;
				}

				enum class CoopButton { NONE = 0, STAR_POST, GOAL, NEXT };
				static CoopButton getCoopButton()
				{
					const liverace::View& view = liverace::getView();
					if (!view.mIsCoop)
						return CoopButton::NONE;
					if (view.mShowsResult)
						return view.mIsAlone ? CoopButton::NONE : CoopButton::NEXT;
					const liverace::Jump jump = liverace::getJump();
					return (jump == liverace::Jump::STAR_POST) ? CoopButton::STAR_POST : (jump == liverace::Jump::GOAL) ? CoopButton::GOAL : CoopButton::NONE;
				}

				RaceStep getRaceStep() const
				{
					if (liverace::isInAct())
						return RaceStep::RUNNING;
					if (liverace::isActive())
						return RaceStep::WAITING;
					return (mRace.mState == racetalk::State::IDLE) ? RaceStep::SETUP : (mRace.mState == racetalk::State::INVITED) ? RaceStep::INVITED : RaceStep::WAITING;
				}

				std::string getActText(uint8 index) const
				{
					if (index & coop::INVITE_FLAG)
						return coop::getChoiceText(index & ~coop::INVITE_FLAG);
					uint8 zone = 0;
					uint8 act = 0;
					chaos::getAct(index, zone, act);
					return getZoneText(zone, act);
				}

				static Vec2i getFlowerCenter(int flower)	{ return Vec2i(52 + flower * 108, 98); }
				static Vec2i getPetal(int flower, int petal)		// Clockwise, from the top
				{
					static const int STEPS[6][2] = { { 0, -2 }, { 1, -1 }, { 1, 1 }, { 0, 2 }, { -1, 1 }, { -1, -1 } };		// In columns and half rows
					return getFlowerCenter(flower) + Vec2i(STEPS[petal][0] * FLOWER_STEP_X, STEPS[petal][1] * FLOWER_STEP_Y / 2);
				}
				static Recti getLabelRect(int flower)		{ return Recti(4 + flower * 108, 150, 96, 20); }
				static Recti getPowerRect(int index)		{ return Recti(6, 48 + index * 38, 308, 35); }
				static Recti getContactRect(int index)		{ return Recti(CONTACTS_RECT.x + (index % 2) * 156, CONTACTS_RECT.y + (index / 2) * 26, 152, 24); }
				static Recti getKeyRect(int index)			{ return Recti(KEYS_RECT.x + (index % 8) * 38, KEYS_RECT.y + (index / 8) * 28, 36, 26); }
				static Recti getRowRect(int row)			{ return Recti(LIST_RECT.x + 3, LIST_RECT.y + 1 + row * 29, LIST_RECT.width - 6, 29); }
				static Recti getJobRect(int job)			{ return Recti(LIST_RECT.x + 6, LIST_RECT.y + 31 + job * 17, LIST_RECT.width - 12, 16); }
				static Recti getWhoRect(int who, int count)	{ return Recti(LIST_RECT.x + 93 - count * 22 + who * 44 + 1, LIST_RECT.y + 31, 42, 45); }
				static Recti getEmoteRect(int emote, bool isNarrow = false)	{ return isNarrow ? Recti(6 + emote * 32 + emote / 3, 170, 31, 28) : Recti(6 + emote * 38, 170, 36, 28); }
				static const int PRANKS_PER_ROW = 7;
				struct PrankGroup
				{
					const char* mName;
					const char* mHint;
					uint32 mColor;
					int8 mPranks[PRANKS_PER_ROW];
				};
				static const int NUM_PRANK_GROUPS = 6;			// The last one is a secret
				static const PrankGroup& getPrankGroup(int index)
				{
					using namespace friends;
					static const PrankGroup GROUPS[NUM_PRANK_GROUPS] =
					{
						{ "SILLY",	  "Silly ones! They're only a bit embarrassing.",	rgb(0xffa020), { PRANK_BOX, PRANK_SQUEAK, PRANK_HICCUPS, PRANK_DISGUISE, PRANK_GOLD, PRANK_ALARM, SHOWN_NO_AIR } },
						{ "SCREEN",	  "These mess with what they see.",					rgb(0x40a8ff), { PRANK_PIE, PRANK_FLIP, PRANK_WOBBLE, PRANK_DARK, PRANK_SCRIBBLES, PRANK_CRASH, -1 } },
						{ "TRAPS",	  "Traps! Best for people in a hurry.",				rgb(0xf04838), { PRANK_BANANA, PRANK_VINES, PRANK_SPRINGS, PRANK_WEIGHT, PRANK_HAND, PRANK_STRIKE, -1 } },
						{ "VISITS",	  "Somebody comes by. Or many somebodies.",			rgb(0x40d070), { PRANK_VISIT, PRANK_BOUNCE, PRANK_KNUCKLES, PRANK_TIMBER, PRANK_BADNIKS, PRANK_BEES, -1 } },
						{ "MAGIC",	  "Changes them, or where they are.",				rgb(0xb060f0), { PRANK_SHRINK, PRANK_SWAP, PRANK_BUTTONS, PRANK_RAIN, PRANK_WARP, PRANK_BANISH, -1 } },
						{ "WA?!",	  "You've met him. Now it's their turn.",			rgb(0xe0d020), { PRANK_WAWARIO, PRANK_KICK, SHOWN_WAWARIO_BOSS, SHOWN_WAWARIO_TAXES, SHOWN_WAWARIO_WINDOW, SHOWN_WAWARIO_PIN, SHOWN_WAWARIO_RING } }
					};
					static_assert(NUM_PRANKS == 32, "Each prank needs a group");
					return GROUPS[index];
				}
				static bool knowsWawario()					{ return unlocks::knowsWawario(); }		// Whoever hasn't met him has no idea what's missing
				static int getNumPrankGroups()				{ return knowsWawario() ? NUM_PRANK_GROUPS : (NUM_PRANK_GROUPS - 1); }
				inline bool isNarrowRow() const				{ return mPrankRow && getInRow(PRANKS_PER_ROW - 1) >= 0; }		// Seven of them
				inline int getNumInRow() const				{ return mPrankRow ? PRANKS_PER_ROW : (int)friends::NUM_EMOTES; }
				inline int getInRow(int index) const		{ return mPrankRow ? (int)getPrankGroup(mPrankRow - 1).mPranks[index] : index; }		// Negative for nothing
				static Recti getGroupRect(int group)		{ return Recti(6 + (group % 3) * 57, 202 + (group / 3) * 16, 55, 16); }
				static Recti getGiftRect(int gift)			{ return Recti(6 + gift * 57, 202, 55, 32); }
				static Recti getCharacterRect(int index, int y)		{ return Recti(6 + index * 104, y, 100, 36); }
				static Recti getRivalRect(int index)		{ return Recti(6 + index * 104, 124, 100, 44); }
				static Recti getUpgradeRect(int index)		{ return Recti(6 + (index % 3) * 104, 51 + (index / 3) * 45, 100, 42); }
				static Recti getVaultRect(int index)		{ return Recti(6 + (index % 2) * 156, 51 + (index / 2 % 2) * 63, 152, 60); }		// Four on each page
				static Recti getBadnikRect(int cell)		{ return Recti(6 + (cell % 5) * 62, 30 + (cell / 5) * 74, 60, 72); }
				static Recti getPetButtonRect(int index)	{ return Recti(6 + index * 60, 204, 56, 30); }
				static Recti getSwatchRect(int index)		{ return Recti(PET_INFO_RECT.x + 2 + index * 23, PET_INFO_RECT.y, 23, PET_INFO_RECT.height); }
				static Recti getHatRect(int index)			{ return Recti(PET_INFO_RECT.x + 2 + index * 38, PET_INFO_RECT.y, 38, PET_INFO_RECT.height); }
				static Recti getPersonRect(int row)			{ return Recti(PEOPLE_RECT.x + 3, PEOPLE_RECT.y + 1 + row * 28, PEOPLE_RECT.width - 6, 28); }

				// ----- Touch -----

				void addButton(Action action, int index, const Recti& rect)
				{
					Button button;
					button.mAction = action;
					button.mIndex = index;
					button.mRect = rect;
					mButtons.push_back(button);
				}

				void makeButtons()
				{
					mButtons.clear();
					addButton(Action::BACK, 0, BACK_RECT);
					switch (mView)
					{
						case View::HOME:
						{
							for (int k = 0; k < 3; ++k)
								addButton(Action::VIEW, k, Recti(k * 108 - 2, 46, 108, 128));
							addButton(Action::VIEW, (int)View::FLICKBOOK - 1, Recti(0, FLICKBOOK_BUTTON_RECT.y - 1, BANK_RECT.x - 1, FLICKBOOK_BUTTON_RECT.height + 3));
							addButton(Action::VIEW, (int)View::BANK - 1, Recti(BANK_RECT.x - 1, BANK_RECT.y - 1, EXTRAS_BUTTON_RECT.x - BANK_RECT.x, BANK_RECT.height + 3));
							addButton(Action::VIEW, (int)View::EXTRAS - 1, Recti(EXTRAS_BUTTON_RECT.x - 1, EXTRAS_BUTTON_RECT.y - 1, WIDTH - EXTRAS_BUTTON_RECT.x + 1, EXTRAS_BUTTON_RECT.height + 3));
							addButton(Action::VIEW, (int)View::CONNECTION - 1, Recti(0, CONNECTION_BUTTON_RECT.y - 1, BACK_RECT.x - 3, HEIGHT - CONNECTION_BUTTON_RECT.y + 1));
							break;
						}

						case View::EXTRAS:
							addButton(Action::VIEW, (int)View::RADAR - 1, RADAR_BUTTON_RECT);
							addButton(Action::VIEW, (int)View::RADIO - 1, RADIO_BUTTON_RECT);
							addButton(Action::VIEW, (int)View::PHOTOS - 1, PHOTOS_BUTTON_RECT);
							addButton(Action::THEME, 0, THEME_RECT);
							addButton(Action::OPEN_REPORT, 0, EXTRAS_REPORT_RECT);
							break;

						case View::CONNECTION:
						{
							for (int k = 0; k < NUM_POWERS; ++k)
								addButton(Action::POWER, k, getPowerRect(k));
							break;
						}

						case View::FRIENDS:
						{
							if (!isShowingQueue())
							{
								addButton(Action::REFRESH, 0, Recti(REFRESH_RECT.x - 5, REFRESH_RECT.y - 5, REFRESH_RECT.width + 7, REFRESH_RECT.height + 7));
								addButton(Action::RADAR, 0, RADAR_RECT);
							}
							else
							{
								addButton(Action::CANCEL_PRANKS, 0, Recti(CANCEL_RECT.x - 3, CANCEL_RECT.y - 3, CANCEL_RECT.width + 6, CANCEL_RECT.height + 6));
							}
							if (getNumPages() > 1)
								addButton(Action::NEXT_PAGE, 0, Recti(PAGE_RECT.x - 8, PAGE_RECT.y - 4, PAGE_RECT.width + 12, PAGE_RECT.height + 8));
							if (mCall.mStep == Call::Step::CHOOSING)
							{
								for (int k = 0; k < JOBS_PER_PAGE; ++k)
									addButton(Action::JOB, k, getJobRect(k));
							}
							if (mSwap.mTarget != 0)
							{
								for (int k = 0; k < getNumSwaps(); ++k)
									addButton(Action::WHO, k, getWhoRect(k, getNumSwaps()));
								addButton(Action::SURPRISE_SWAP, 0, SURPRISE_SWAP_RECT);
								addButton(Action::GOLDEN_SWAP, 0, GOLDEN_SWAP_RECT);
								addButton(Action::CLOSE_SWAP, 0, Recti(CLOSE_SWAP_RECT.x - 6, CLOSE_SWAP_RECT.y - 4, CLOSE_SWAP_RECT.width + 10, CLOSE_SWAP_RECT.height + 6));
							}
							else if (mCall.mStep != Call::Step::NONE)
								addButton(Action::HANG_UP, 0, (mCall.mStep == Call::Step::CHOOSING) ? Recti(LIST_RECT.x, LIST_RECT.y, LIST_RECT.width, 30) : LIST_RECT);
							else
							for (int k = 0; k < MAX_ROWS && mPage * MAX_ROWS + k < (int)mFriends.size(); ++k)
								addButton(Action::ROW, k, getRowRect(k));
							for (int k = 0; k < getNumInRow(); ++k)
							{
								if (getInRow(k) >= 0)
									addButton(mPrankRow ? Action::PRANK : Action::EMOTE, getInRow(k), getEmoteRect(k, isNarrowRow()));
							}
							for (int k = 0; k < getNumPrankGroups() && mPrankRow; ++k)
								addButton(Action::PRANK_GROUP, k, getGroupRect(k));
							for (int k = 0; k < friends::NUM_GIFTS && !mPrankRow; ++k)
								addButton(Action::GIFT, k, getGiftRect(k));
							addButton(Action::PRANKS, 0, getGiftRect(friends::NUM_GIFTS));
							addButton(friends::isOnline() ? Action::OPEN_CODES : Action::RACE_THEM, 0, RACE_THEM_RECT);
							break;
						}

						case View::RACE:
						{
							const RaceStep step = getRaceStep();
							if (step == RaceStep::SETUP)
							{
								addButton(Action::PREVIOUS_ACT, 0, PREVIOUS_ACT_RECT);
								addButton(Action::NEXT_ACT, 0, NEXT_ACT_RECT);
								for (int k = 0; k < (int)getRivals().size(); ++k)
									addButton(Action::RIVAL, k, getRivalRect(k));
								addButton(Action::COOP_MODE, 0, COOP_MODE_RECT);
								addButton(Action::INVITE, 0, INVITE_SMALL_RECT);
							}
							if (step == RaceStep::SETUP || step == RaceStep::INVITED)
							{
								for (int k = 0; k < 3; ++k)
									addButton(Action::CHARACTER, k, getCharacterRect(k, (step == RaceStep::SETUP) ? 82 : 128));
							}
							if (step == RaceStep::INVITED)
							{
								addButton(Action::ACCEPT, 0, ACCEPT_RECT);
								addButton(Action::DECLINE, 0, DECLINE_RECT);
							}
							if (step == RaceStep::WAITING)
								addButton(Action::CANCEL, 0, INVITE_RECT);
							if (step == RaceStep::RUNNING)
							{
								const CoopButton extra = getCoopButton();
								if (extra != CoopButton::NONE)
									addButton((extra == CoopButton::NEXT) ? Action::NEXT_TOGETHER : Action::JUMP, 0, ACCEPT_RECT);
								addButton(Action::GIVE_UP, 0, (extra != CoopButton::NONE) ? DECLINE_RECT : INVITE_RECT);
							}
							break;
						}

						case View::LOG:
						{
							for (int k = 0; k < NUM_PEOPLE_ROWS && mPeoplePage * NUM_PEOPLE_ROWS + k < (int)passersby::get().getPeople().size(); ++k)
								addButton(Action::PERSON, k, getPersonRect(k));
							if (getNumPeoplePages() > 1)
							{
								addButton(Action::PREVIOUS_PEOPLE, 0, PREVIOUS_PEOPLE_RECT);
								addButton(Action::NEXT_PEOPLE, 0, NEXT_PEOPLE_RECT);
							}
							break;
						}

						case View::BANK:
						{
							const bool theme = (mBank.hasPrize() && mBank.getLastPrize().mKind == ringbank::Prize::Kind::THEME);
							if (theme)
								addButton(Action::WEAR, 0, ACCEPT_RECT);
							if (mBank.hasPrize())
							{
								addButton(Action::PRIZE_OK, 0, theme ? DECLINE_RECT : INVITE_RECT);
							}
							else
							{
								// The machine itself works as well, of course
								addButton(Action::KICK, 0, KICK_RECT);
								addButton(Action::KICK, 1, TANK_RECT);
								addButton(Action::VIEW, (int)View::VAULTS - 1, ROBOTNIK_RECT);
								addButton(Action::VIEW, (int)((isAlarm() || isRaid()) ? View::DEFENSE : View::HEISTS) - 1, DEFEND_RECT);
								addButton(Action::VIEW, (int)View::UPGRADES - 1, UPGRADES_RECT);
							}
							break;
						}

						case View::DEFENSE:
						{
							if (mDefense.getPhase() == VaultDefense::Phase::RESULT)
							{
								addButton(Action::AGAIN, 0, ACCEPT_RECT);
								addButton(Action::DONE, 0, DECLINE_RECT);
							}
							for (int k = 0; k < 3 && mDefense.getPhase() == VaultDefense::Phase::CHOICE; ++k)
								addButton(Action::PERK, k, VaultDefense::getPerkRect(k));
							break;
						}

						case View::UPGRADES:
						{
							for (int k = 0; k < ringbank::NUM_UPGRADES; ++k)
								addButton(Action::UPGRADE, k, getUpgradeRect(k));
							addButton(Action::VIEW, (int)View::VAULTS - 1, VAULTS_BAR_RECT);
							addButton(Action::VIEW, (int)View::GADGETS - 1, GADGETS_BAR_RECT);
							addButton(Action::BUY, 0, INVITE_RECT);
							break;
						}

						case View::HEISTS:
							for (int k = 0; k < 3; ++k)
								addButton(Action::HEIST, k, getHeistRect(k));
							break;

						case View::RAID:
							for (int k = 0; k < heists::SQUAD_SIZE; ++k)
								addButton(Action::SQUAD, k, getSquadRect(k));
							for (int k = 0; k < 3; ++k)
							{
								addButton(Action::CREW_PART, k, getPlanRect(k));
								addButton(Action::CREW_SLOT, k, getCrewRect(k));
							}
							addButton(Action::TRY_RAID, 0, TRY_RAID_RECT);
							addButton(Action::PREVIOUS_TARGET, 0, PREVIOUS_TARGET_RECT);
							addButton(Action::NEXT_TARGET, 0, NEXT_TARGET_RECT);
							addButton(Action::SEND_RAID, 0, SEND_RAID_RECT);
							break;

						case View::CREW:
							for (int k = 0; k < getNumOptions(mCrewPart); ++k)
								addButton(Action::CREW_OPTION, k, getOptionRect(mCrewPart, k));
							if (mCrewPart < raids::NUM_WAVES)
							{
								addButton(Action::PREVIOUS_LEADER, 0, PREVIOUS_LEADER_RECT);
								addButton(Action::NEXT_LEADER, 0, NEXT_LEADER_RECT);
							}
							addButton(Action::CREW_DONE, 0, INVITE_RECT);
							break;

						case View::GADGETS:
							for (int k = 0; k < ringbank::NUM_GADGETS; ++k)
								addButton(Action::GADGET, k, getVaultRect(k));
							addButton(Action::BUY_GADGET, 0, INVITE_RECT);
							break;

						case View::VAULTS:
						{
							for (int k = mVaultPage * VAULTS_PER_PAGE; k < std::min((mVaultPage + 1) * VAULTS_PER_PAGE, (int)ringbank::NUM_VAULTS); ++k)
								addButton(Action::VAULT, k, getVaultRect(k));
							addButton(Action::VAULT_PAGE, 0, VAULT_PAGE_RECT);
							if (!ringbank::get().ownsVault(mVault))
							{
								addButton(Action::BUY_VAULT, 0, INVITE_RECT);
							}
							else if (mVault == ringbank::get().getCurrentVault())
							{
								addButton(Action::BETTER_VAULT, 0, INVITE_RECT);
							}
							else
							{
								addButton(Action::MOVE_IN, 0, ACCEPT_RECT);
								addButton(Action::BETTER_VAULT, 0, DECLINE_RECT);
							}
							break;
						}

						case View::RADAR:
						{
							addButton(Action::SCAN, 0, SCAN_RECT);
							addButton(Action::VIEW, (int)View::PET - 1, PET_RECT);
							addButton(Action::VIEW, (int)View::BADNIKS - 1, COLLECTION_RECT);
							break;
						}

						case View::BADNIKS:
						{
							for (int k = 0; k < BadnikAlbum::CELLS; ++k)
								addButton(Action::BADNIK, k, getBadnikRect(k));
							addButton(Action::PREVIOUS_BADNIKS, 0, PREVIOUS_PEOPLE_RECT);
							addButton(Action::NEXT_BADNIKS, 0, NEXT_PEOPLE_RECT);
							addButton(Action::ADOPT, 0, ADOPT_RECT);
							break;
						}

						case View::PET:
						{
							for (int k = 0; k < 4; ++k)
								addButton((Action)((int)Action::FEED + k), 0, getPetButtonRect(k));
							for (int k = 0; mPetPalette == Palette::COLORS && k < pet::NUM_COLORS; ++k)
								addButton(Action::SWATCH, k, getSwatchRect(k));
							for (int k = 0; mPetPalette == Palette::HATS && k < pet::NUM_HATS; ++k)
								addButton(Action::HAT, k, getHatRect(k));
							if (mPetPalette == Palette::NONE)
								addButton(Action::PET_INFO, 0, PET_INFO_RECT);
							break;
						}

						case View::RADIO:
						{
							addButton(Action::PREVIOUS_STATION, 0, PREVIOUS_STATION_RECT);
							addButton(Action::NEXT_STATION, 0, NEXT_STATION_RECT);
							addButton(Action::RADIO_POWER, 0, ACCEPT_RECT);
							addButton(Action::SURPRISE, 0, DECLINE_RECT);
							break;
						}

						case View::CODES:
							for (int k = 0; k < (int)mContacts.size(); ++k)
								addButton(Action::CONTACT, k, getContactRect(k));
							addButton(Action::OPEN_KEYPAD, 0, INVITE_RECT);
							break;

						case View::PHOTOS:
							addButton(Action::OPEN_REPORT, 0, REPORT_RECT);
							break;

						case View::REPORT:
						{
							const bool hasWaiting = (bugreport::getPage().mNumWaiting > 0);
							if (bugreport::isAskingAboutPhoto())
							{
								addButton(Action::DELETE_SENT_PHOTO, 0, SEND_REPORT_RECT);
								addButton(Action::KEEP_SENT_PHOTO, 0, SEND_AGAIN_RECT);
								break;
							}
							addButton(Action::SEND_REPORT, 0, hasWaiting ? SEND_REPORT_RECT : REPORT_RECT);
							if (hasWaiting)
								addButton(Action::SEND_AGAIN, 0, SEND_AGAIN_RECT);
							addButton(Action::PREVIOUS_PHOTO, 0, Recti(REPORT_PHOTO_RECT.x, REPORT_PHOTO_RECT.y, 54, REPORT_PHOTO_RECT.height));
							addButton(Action::NEXT_PHOTO, 0, Recti(REPORT_PHOTO_RECT.x + 62, REPORT_PHOTO_RECT.y, 54, REPORT_PHOTO_RECT.height));
							addButton(Action::REPORT_TEXT, 0, REPORT_TEXT_RECT);
							addButton(Action::WITH_CLIP, 0, WITH_CLIP_RECT);
							addButton(Action::WITH_LOG, 0, WITH_LOG_RECT);
							break;
						}

						case View::KEYPAD:
							for (int k = 0; k < 32; ++k)
								addButton(Action::KEY, k, getKeyRect(k));
							addButton(Action::DELETE_KEY, 0, ACCEPT_RECT);
							addButton(Action::ENTER, 0, DECLINE_RECT);
							break;
					}
				}

				Button findButton(const Vec2i& position) const
				{
					for (const Button& button : mButtons)
					{
						if (button.mRect.contains(position))
							return button;
					}
					return Button();
				}

				void handleTouch(const Touch& touch)
				{
					const Vec2i position(touch.mX, touch.mY);
					if (touch.mDown)
					{
						// The lucky ring is too quick for a button
						if (mView == View::BANK && mBank.hasLuckyRing() && mBank.getLuckyRect().contains(position))
						{
							mBank.takeLuckyRing();
							const uint32 rings = ringbank::payLuckyRing();
							RMX_LOG_INFO("Ring Bank: got the lucky ring, " << rings << " rings");
							gearsounds::play(Sound::GIFT);
							addPopup("Lucky ring!", "+" + std::to_string(rings) + " rings for the Ring Bank", -1);
							mPressed = mTouched = Button();
							return;
						}
						if (mView == View::BANK && mBank.hasSpark() && mBank.getSparkRect().contains(position))
						{
							mBank.catchSpark();
							const bool hasGift = unlocks::onSparkFound();
							if (hasGift)
								ringbank::payBonus(SPARK_GIFT);
							RMX_LOG_INFO("Ring Bank: found the spark, " << unlocks::getSparks() << " times now");
							gearsounds::play(hasGift ? Sound::GIFT : Sound::SQUEAK);
							addPopup("Claude", hasGift ? ("You found me! +" + std::to_string(SPARK_GIFT) + " rings for your vault") : getSparkLine(unlocks::getSparks()), -1);
							mPressed = mTouched = Button();
							return;
						}
						mPressed = mTouched = findButton(position);
					}
					else if (touch.mHeld)
					{
						// Sliding off cancels
						const Button button = findButton(position);
						mPressed = (button.mAction == mTouched.mAction && button.mIndex == mTouched.mIndex) ? mTouched : Button();
					}
					else
					{
						const Button released = mPressed;
						mPressed = mTouched = Button();
						if (touch.mReleased && released.mAction != Action::NONE)
							onTapped(released, position);
					}
				}

				void openView(View view, bool back = false)
				{
					if (mView == View::CREW)
						raids::save();
					mCall = Call();
					mSwap = Swap();
					mView = view;
					// The report needs the Wi-Fi as well
					if (view != View::PHOTOS && view != View::REPORT)
						photoshare::close();
					else if (!photoshare::isOpen())
						photoshare::open();
					if (view == View::REPORT)
						bugreport::openPage();
					else
						bugreport::closePage();
					mEverything = true;
					mStatusTime = 0.0f;
					mPrankRow = 0;
					mArmed = -1;
					mDefense.stop();
					mBank.release();
					mAlbum.release();
					mPetRoom.release();
					mFlickbook.release();
					for (std::vector<uint32>& card : mVaultCards)
						card = std::vector<uint32>();
					for (BadnikPicture& picture : mCrewPictures)
						picture.set(-1);
					if (view != View::RADAR)
						mBadnikRadar.release();
					if (view == View::BANK)
						mBank.open();
					else if (view == View::DEFENSE)
					{
						VaultDefense::Setup setup;
						const bool tries = mWantsToTry && !isAlarm() && !isRaid();
						mWantsToTry = false;
						setup.mKind = tries ? VaultDefense::Kind::RAID : isAlarm() ? VaultDefense::Kind::ALARM : isRaid() ? VaultDefense::Kind::RAID : mWantsDaily ? VaultDefense::Kind::DAILY : VaultDefense::Kind::HEIST;
						mWantsDaily = false;
						if (tries)
						{
							setup.mIsPractice = true;
							setup.mHasCrew = true;
							setup.mCrew = getCrew();
						}
						else if (setup.mKind == VaultDefense::Kind::RAID)
						{
							setup.mSquad = gRaid.mSquad;
							setup.mHasCrew = gRaid.mHasCrew;
							setup.mCrew = gRaid.mCrew;
							setup.mFrom = gRaid.mName;
							gRaid.mIsFighting = true;
						}
						else if (setup.mKind == VaultDefense::Kind::DAILY)
						{
							const friends::Note* best = getBestOfTheDay();
							if (nullptr != best)
							{
								setup.mRival = best->mName;
								setup.mRivalScore = best->mDailyScore;
							}
						}
						mBank.open((setup.mKind == VaultDefense::Kind::DAILY) ? heists::getDailyVault(getToday(), ringbank::NUM_VAULTS) : -1);
						mBank.startDefense();
						mDefense.start(mBank, mCharacters, setup);
						mDefenseTime = mTime;
					}
					else if (view == View::RADAR)
						mBadnikRadar.open();
					else if (view == View::BADNIKS)
						mAlbum.open();
					else if (view == View::PET)
					{
						mPetRoom.open();
						mPetPalette = Palette::NONE;
					}
					else if (view == View::FLICKBOOK)
						mFlickbook.open(mCharacters, mLook);
					else if (view == View::VAULTS)
					{
						mVault = ringbank::get().getCurrentVault();
						mVaultPage = mVault / VAULTS_PER_PAGE;
					}
					else if (view == View::CODES)
						mContacts = online::getContacts();
					else if (view == View::KEYPAD)
						mTyped.clear();
					else if (view == View::RADIO)
						mStation = (radio::getStation() >= 0) ? radio::getStation() : mStation;
					if (!back)
						gearsounds::play(Sound::PAGE);
					else
						gearsounds::play(Sound::CLOSE);
				}

				void refuse(const std::string& why)
				{
					gearsounds::play(Sound::REFUSED);
					setStatus(why, WARNING_COLOR);
				}

				// ----- Bug reports -----

				bool canReport()
				{
					const bugreport::State state = bugreport::getState();
					if (state == bugreport::State::PACKING || state == bugreport::State::SENDING)
					{
						refuse("One at a time! That one's still on its way.");
						return false;
					}
					if (photoshare::getState() == photoshare::State::IN_USE || liverace::isInAct() || coop::isRunning())
					{
						refuse("Not in the middle of a round with a friend!");
						return false;
					}
					return true;
				}

				void typeReport()
				{
					if (!canReport())
						return;
					gearsounds::play(Sound::TAP);
					// The system keyboard (it takes over both screens until it's closed)
					SwkbdState keyboard;
					swkbdInit(&keyboard, SWKBD_TYPE_WESTERN, 2, (int)bugreport::MAX_TEXT);
					swkbdSetHintText(&keyboard, "What went wrong? What did you do right before that?");
					swkbdSetInitialText(&keyboard, mReportText.c_str());
					swkbdSetValidation(&keyboard, SWKBD_ANYTHING, 0, 0);
					swkbdSetFeatures(&keyboard, SWKBD_MULTILINE | SWKBD_PREDICTIVE_INPUT);
					std::vector<char> buffer(bugreport::MAX_TEXT * 3 + 1, 0);
					if (swkbdInputText(&keyboard, buffer.data(), buffer.size()) == SWKBD_BUTTON_CONFIRM)
					{
						mReportText = buffer.data();
						bugreport::forgetResult();
					}
					mEverything = true;
				}

				void sendReport()
				{
					if (!canReport())
						return;
					if (mReportText.find_first_not_of(" \r\n\t") == std::string::npos)
					{
						refuse("Tap the text first, and write what went wrong!");
						return;
					}
					bugreport::Wishes wishes;
					wishes.mText = mReportText;
					wishes.mWithClip = mReportWithClip;
					wishes.mWithLog = mReportWithLog;
					wishes.mNames.push_back(profile::getNickname());
					for (const Friend& other : mFriends)
						wishes.mNames.push_back(other.mNote.mName);
					for (const online::Contact& contact : online::getContacts())
						wishes.mNames.push_back(contact.mName);
					for (const passersby::Person& person : passersby::get().getPeople())
						wishes.mNames.push_back(person.mName);
					// The characters' names say a lot about a bug, and nothing about who somebody is
					for (std::string& name : wishes.mNames)
					{
						std::string upper = name;
						for (char& c : upper)
							c = (char)toupper((unsigned char)c);
						if (upper == "SONIC" || upper == "TAILS" || upper == "KNUCKLES")
							name.clear();
					}
					bugreport::setServer(online::getServerAddress());
					if (bugreport::send(wishes))
						gearsounds::play(Sound::TAKE_OFF);
				}

				// As many rows as fit, the last one with "..." if there's more
				static std::vector<std::string> wrapText(const std::string& text, int width, size_t maxRows)
				{
					std::vector<std::string> rows;
					std::string row;
					std::string word;
					const auto endWord = [&]()
					{
						// What's wider than a row gets cut
						while (global::mOxyfontTiny.getWidth(word) > width)
						{
							size_t length = word.size();
							while (length > 1 && global::mOxyfontTiny.getWidth(word.substr(0, length)) > width)
								--length;
							if (!row.empty())
								rows.push_back(row);
							rows.push_back(word.substr(0, length));
							row.clear();
							word.erase(0, length);
						}
						const std::string longer = row.empty() ? word : (row + " " + word);
						if (global::mOxyfontTiny.getWidth(longer) > width)
						{
							rows.push_back(row);
							row = word;
						}
						else if (!word.empty())
						{
							row = longer;
						}
						word.clear();
					};
					for (const char c : text)
					{
						if (c == '\r')
							continue;
						if (c == ' ' || c == '\n')
						{
							endWord();
							if (c == '\n')
							{
								rows.push_back(row);
								row.clear();
							}
							continue;
						}
						word += c;
					}
					endWord();
					if (!row.empty())
						rows.push_back(row);
					if (rows.size() > maxRows)
					{
						rows.resize(maxRows);
						rows.back() += "...";
					}
					return rows;
				}

				static bool hasPrank(int prank)		{ return ringbank::hasPrank(prank) && unlocks::hasPrank(prank); }

				static std::string getLockedText(int prank)
				{
					if (prank == friends::SHOWN_WAWARIO_RING)
						return "Locked: find out who waits behind the ??? in the 3DS menu's MODES tab, and win.";
					if (!unlocks::hasPrank(prank))
						return std::string("Locked: win it from Wawario! Beat him as the boss of ") + unlocks::getPrankPlace(prank) + ".";
					return "Locked: a prize of the Ring Bank, at " + formatNumber(ringbank::getPrize((uint32)ringbank::findPrize(ringbank::Prize::Kind::PRANK, prank)).mRings) + " rings.";
				}

				// ----- The Switcheroo: a surprise for free, or a golden one with a choice -----

				static int getNumSwaps()		{ return norbert::get().mUnlocked ? 4 : 3; }		// Only those who know Norbert can send him

				static bool isAlready(const friends::Note& note, int who)
				{
					if (note.mActivity == Activity::PLAYING && note.mLook.mName == norbert::getLook().mName)
						return who == 0 || who == 3;			// He's a Sonic, too. Sort of
					return note.mActivity == Activity::PLAYING && !note.mLook.isSet() && (int)emotes::getFace(note.mCharacters) == who;
				}

				// Not for builds that only know the surprise: those don't get to see the page
				bool openSwap()
				{
					const uint64 target = getGiftTarget();
					const Friend* other = findFriend(target);
					if (target == 0 || nullptr == other || !other->mNote.mKnowsGolden || !other->mNote.mTakesPranks)
						return false;
					mSwap = Swap();
					mSwap.mTarget = target;
					if (ringbank::hasPrank(friends::PRANK_SWAP))
						mArmed = friends::PRANK_SWAP;			// The next tap on it sends the surprise, like with any other prank
					readPlayCoins();
					gearsounds::play(Sound::PAGE);
					setStatus("SWITCHEROO: a surprise, or a golden one: YOU choose!", rgb(0xffe060), 8.0f);
					return true;
				}

				void sendSwap(uint8 job)
				{
					const uint64 target = mSwap.mTarget;
					const std::string name = getNameOf(target);
					if (!canSend())
						return;
					const Friend* other = findFriend(target);
					if (nullptr == other || !isNearby(*other))
					{
						refuse(name + (friends::isOnline() ? " isn't online any more." : " isn't nearby any more."));
						return;
					}
					const uint64 wait = friends::getPrankWait(target, friends::PRANK_SWAP);
					if (wait > 0)
					{
						refuse(String(0, "Let them calm down first. Next prank in %d:%02d.", (int)(wait / 60000), (int)(wait / 1000 % 60)).toStdString());
						return;
					}
					const bool golden = friends::isGolden(friends::PRANK_SWAP, job);
					if (golden && shop::get().mPaidSwaps == 0)
					{
						int coinsLeft = -1;
						if (!playcoins::spend(GOLDEN_PRICE, coinsLeft))
						{
							refuse((coinsLeft >= 0 && coinsLeft < GOLDEN_PRICE) ? ("That's 20 Play Coins, and you have " + std::to_string(coinsLeft) + ". Take a walk!") : std::string("Your Play Coins can't be used right now."));
							if (coinsLeft >= 0)
								gPlayCoins = coinsLeft;
							return;
						}
						gPlayCoins = coinsLeft;
						changePaidSwaps(1);
						RMX_LOG_INFO("Gear: paid for a golden Switcheroo, " << coinsLeft << " Play Coins left");
					}
					if (!friends::sendPrank(friends::PRANK_SWAP, target, job))
					{
						refuse(golden ? "Too much is on its way already. Yours is paid: try again soon." : "Too much is on its way already.");
						return;
					}
					addSentPrank(friends::PRANK_SWAP, target, job);
					mSwap = Swap();
					if (golden)
					{
						changePaidSwaps(-1);
						gearsounds::play(Sound::BUY);
						setStatus("Ka-ching! " + name + " will be " + GOLDEN_NAMES[job - friends::GOLDEN_SONIC] + ". Hehe...", rgb(0xffd020));
					}
					else
					{
						gearsounds::play(Sound::SEND);
						setStatus("Hehe... that's on its way to " + name + ".", rgb(0xffe060));
					}
				}

				void drawSwap()
				{
					const Friend* other = findFriend(mSwap.mTarget);
					const bool hasSurprise = ringbank::hasPrank(friends::PRANK_SWAP);
					const int paid = shop::get().mPaidSwaps;
					const int count = getNumSwaps();
					uint64 hash = 0x601d + (uint64)(mSwap.mChoice + 1) * 11 + (uint64)(gPlayCoins + 3) * 101 + (uint64)paid * 100003 + (hasSurprise ? 7 : 0) + getPressedHash(Action::WHO, Action::CLOSE_SWAP);
					for (int k = 0; k < count; ++k)
						hash = hash * 3 + ((nullptr != other && isAlready(other->mNote, k)) ? 1 : 0);
					if (!begin(LIST, LIST_RECT, hash))
						return;
					const uint32 gold = rgb(0xffc820);
					mDraw.drawPanel(LIST_RECT, gold, 34, 8);
					mDraw.drawText(global::mOxyfontSmall, Recti(LIST_RECT.x + 9, LIST_RECT.y + 4, 150, 14), "GOLDEN SWITCHEROO", 4, gold);
					mDraw.drawPanel(CLOSE_SWAP_RECT, rgb(0xf04838), isPressed(Action::CLOSE_SWAP) ? 256 : 90, 4);
					mDraw.drawText(global::mOxyfontSmall, CLOSE_SWAP_RECT, "X", 5, rgb(0xffffff));
					mDraw.drawText(global::mOxyfontTiny, Recti(LIST_RECT.x + 9, LIST_RECT.y + 18, LIST_RECT.width - 14, 10), fitText(global::mOxyfontTiny, "Who will " + getNameOf(mSwap.mTarget) + " be?", LIST_RECT.width - 18), 1, rgb(0xffffff));
					for (int k = 0; k < count; ++k)
					{
						const Recti rect = getWhoRect(k, count);
						const bool chosen = (mSwap.mChoice == k);
						const bool pressed = isPressed(Action::WHO, k);
						const bool already = (nullptr != other && isAlready(other->mNote, k));
						mDraw.drawPanel(rect, already ? rgb(0x707890) : gold, pressed ? 256 : chosen ? 190 : already ? 20 : 50, 6);
						drawFace((uint8)((k == 3) ? 1 : (k + 1)), (k == 3) ? norbert::getLook() : Look(), rect.x + 9, rect.y + 5 + (pressed ? 1 : 0), already ? 90 : (chosen || pressed) ? 256 : 190);
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 32 + (pressed ? 1 : 0), rect.width, 10), GOLDEN_NAMES[k], 5, already ? rgb(0x9098a8) : rgb(0xffffff));
					}
					const std::string money = (paid > 0) ? std::string("One is paid already: it's free!") : (gPlayCoins >= 0) ? ("You have " + std::to_string(gPlayCoins) + " Play Coins.") : (gPlayCoins == -2) ? std::string("Your Play Coins can't be read.") : std::string();
					mDraw.drawText(global::mOxyfontTiny, Recti(LIST_RECT.x, LIST_RECT.y + 78, LIST_RECT.width, 11), money, 5, (paid > 0) ? rgb(0x80ffa0) : (gPlayCoins >= GOLDEN_PRICE) ? rgb(0xffe8a0) : WARNING_COLOR);
					const auto drawSend = [&](const Recti& rect, const char* first, const char* second, uint32 neon, bool enabled, bool pressed)
					{
						mDraw.drawPanel(rect, enabled ? neon : rgb(0x707890), pressed ? 256 : enabled ? 110 : 30, 6);
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 2 + (pressed ? 1 : 0), rect.width, 10), first, 5, enabled ? rgb(0xffffff) : rgb(0x9098a8));
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 12 + (pressed ? 1 : 0), rect.width, 10), second, 5, enabled ? mix(neon, rgb(0xffffff), 170) : rgb(0x9098a8));
					};
					drawSend(SURPRISE_SWAP_RECT, "SURPRISE", hasSurprise ? "for free" : "locked", rgb(0xf04838), hasSurprise, isPressed(Action::SURPRISE_SWAP));
					drawSend(GOLDEN_SWAP_RECT, "GOLDEN: SEND!", (paid > 0) ? "for free" : "20 Play Coins", gold, mSwap.mChoice >= 0 && (paid > 0 || gPlayCoins >= GOLDEN_PRICE || gPlayCoins == -1), isPressed(Action::GOLDEN_SWAP));
				}

				void onTapped(const Button& button, const Vec2i& position)
				{
					int index = button.mIndex;
					const int armed = mArmed;
					mArmed = -1;
					if (button.mAction == Action::PRANKS || button.mAction == Action::PRANK_GROUP || button.mAction == Action::EMOTE || button.mAction == Action::GIFT || button.mAction == Action::PRANK || button.mAction == Action::NEXT_PAGE)
						mSwap = Swap();
					switch (button.mAction)
					{
						case Action::BACK:
						{
							if (mView == View::FLICKBOOK && mFlickbook.goBack())
							{
								gearsounds::play(Sound::CLOSE);
								break;
							}
							if (mView != View::HOME)
							{
								openView((mView == View::CREW || (mView == View::DEFENSE && mDefense.isPractice())) ? View::RAID : (mView == View::UPGRADES || mView == View::DEFENSE || mView == View::VAULTS || mView == View::HEISTS) ? View::BANK : (mView == View::RAID) ? View::HEISTS : (mView == View::BADNIKS || mView == View::PET) ? View::RADAR : (mView == View::GADGETS) ? View::UPGRADES : (mView == View::KEYPAD) ? View::CODES : (mView == View::CODES) ? View::FRIENDS : (mView == View::REPORT) ? mReportCameFrom : (mView == View::RADAR || mView == View::RADIO || mView == View::PHOTOS) ? View::EXTRAS : View::HOME, true);
								break;
							}
							gearsounds::play(Sound::CLOSE);
							mWantsToClose = true;
							break;
						}

						case Action::VIEW:
						{
							const View view = (View)(index + 1);
							const Upgrade needed = (view == View::RADIO) ? Upgrade::RADIO : Upgrade::BADNIK_RADAR;
							if ((view == View::RADIO || view == View::RADAR) && !ringbank::has(needed))
							{
								// Straight to where it's for sale
								mUpgrade = (int)needed;
								openView(View::UPGRADES);
								break;
							}
							if (view == View::DEFENSE && (liverace::isActive() || liverace::isInAct()))
							{
								refuse("Robotnik: You're in a RACE! My vault can wait. I hope.");
								break;
							}
							if (view == View::PET && pet::get().getCurrent() < 0)
							{
								// Which one?
								if (badniks::get().getNumKinds() == 0)
								{
									refuse("Catch a badnik first! It can be your pet, then.");
									break;
								}
								openView(View::BADNIKS);
								setStatus("Choose your pet: tap one you've caught, then ADOPT!", rgb(0xffc0dc), 8.0f);
								break;
							}
							if (view == View::UPGRADES && findAffordableUpgrade() >= 0)
								mUpgrade = findAffordableUpgrade();
							openView(view);
							break;
						}

						case Action::THEME:
						{
							do
								mTheme = (mTheme + 1) % NUM_THEMES;
							while (!ringbank::hasTheme(mTheme));
							setTheme(mTheme);
							gearsounds::play(Sound::TAP);
							setStatus(std::string("Theme: ") + theme().mName, rgb(0xffffff));
							break;
						}

						case Action::POWER:
						{
							const Visibility next = (Visibility)index;
							const bool same = (next == friends::getVisibility());
							if (!same)
								friends::setVisibility(next);
							gearsounds::play(same ? Sound::TAP : (next == Visibility::OFF) ? Sound::POWER_OFF : (next >= Visibility::LIVE) ? Sound::POWER_ON : Sound::TAP);
							if (next == Visibility::ONLINE && online::getContacts().empty())
							{
								// Without friend codes, there's nobody to see
								openView(View::CODES);
								setStatus("Swap codes with a friend! You both have to enter the other's.", rgb(0xffffff), 8.0f);
								break;
							}
							openView(View::HOME, true);
							setStatus((next == Visibility::ONLINE) ? "ONLINE: friends from anywhere, over the Internet. Nobody nearby can see you." :
									  (next == Visibility::LIVE) ? "LIVE: always looking for friends. Uses more battery." :
									  (next == Visibility::SAVER) ? "SAVER: looks around every 2 minutes, and more often once a friend is nearby." : "OFF: nobody sees you, and you see nobody.", rgb(0xffffff), 5.0f);
							break;
						}

						case Action::NEXT_PAGE:
							mPage = (mPage + 1) % getNumPages();
							gearsounds::play(Sound::TAP);
							break;

						case Action::ROW:
						{
							const size_t k = (size_t)(mPage * MAX_ROWS + index);
							if (k < mFriends.size())
								select(mFriends[k].mNote.mId);
							break;
						}

						case Action::REFRESH:
						{
							if (friends::getVisibility() == Visibility::OFF)
							{
								refuse("The Gear is off. Go BACK and switch to LIVE!");
								break;
							}
							if (friends::isBlocked() || mRace.mState != racetalk::State::IDLE)
							{
								refuse("Not right now, the wireless is busy.");
								break;
							}
							friends::refresh();
							mRefreshTime = mTime;
							gearsounds::play(Sound::PING);
							setStatus(friends::isOnline() ? "Knocking at the server again..." : "Wireless off and on again... looking for friends!", rgb(0x80ffa0), 6.0f);
							break;
						}

						case Action::RADAR:
						{
							// The closest one to the finger
							uint64 closest = 0;
							int best = 18 * 18;
							for (const Friend& other : mFriends)
							{
								const Vec2i difference = getPlace(other.mNote.mId) + Vec2i(RADAR_RECT.x, RADAR_RECT.y) - position;
								const int distance = difference.x * difference.x + difference.y * difference.y;
								if (distance < best && isNearby(other))
								{
									best = distance;
									closest = other.mNote.mId;
								}
							}
							if (closest != 0)
								select(closest);
							break;
						}

						case Action::EMOTE:
						{
							if (!canSend())
								break;
							const Friend* other = findFriend(mSelected);
							if (!friends::sendEmote((uint8)index, (nullptr != other) ? mSelected : 0))
								break;		// Too fast
							gearsounds::play(Sound::SEND);
							setStatus(std::string(emotes::getText((uint8)index)) + "  to " + ((nullptr != other) ? other->mNote.mName : friends::isOnline() ? "everyone online" : "everyone nearby"), rgb(0xffffff));
							break;
						}

						case Action::GIFT:
						{
							const uint64 target = findTarget();
							if (target == 0)
								break;
							const Friend* other = findFriend(target);
							if (index == friends::GIFT_PARTNER && nullptr != other && !other->mNote.mKnowsPartners)
							{
								refuse(other->mNote.mName + " needs a newer build for that one.");
								break;
							}
							const uint64 wait = friends::getGiftWait(target);
							if (wait > 0 || !friends::sendGift((uint8)index, target))
							{
								refuse((wait > 0) ? String(0, "Tails is still on his way. Next gift in %d:%02d.", (int)(wait / 60000), (int)(wait / 1000 % 60)).toStdString() : std::string("Too much is on its way already."));
								break;
							}
							gearsounds::play(Sound::TAKE_OFF);
							setStatus((index == friends::GIFT_PARTNER) ? ("Tails flies somebody over to help " + getNameOf(target) + "!") : ("Tails takes off with your gift for " + getNameOf(target) + "!"), rgb(0xffe060));
							break;
						}

						case Action::PRANKS:
							mPrankRow = mPrankRow ? 0 : (mPrankGroup + 1);		// Back to where they were
							gearsounds::play(Sound::TAP);
							if (mPrankRow > 0)
								setStatus(getPrankGroup(mPrankGroup).mHint, rgb(0xffe060), 8.0f);
							else
								mStatusTime = 0.0f;
							break;

						case Action::PRANK_GROUP:
							mPrankGroup = index;
							mPrankRow = index + 1;
							gearsounds::play(Sound::TAP);
							setStatus(getPrankGroup(index).mHint, rgb(0xffe060), 8.0f);
							break;

						case Action::PRANK:
						{
							if (index == friends::PRANK_SWAP && armed != index && openSwap())
								break;
							if (!hasPrank(index))
							{
								refuse(getLockedText(index));
								break;
							}
							if (armed != index)
							{
								// The first tap tells what it is
								mArmed = index;
								gearsounds::play(Sound::TAP);
								setStatus(std::string(pranks::getName((uint8)index)) + ": " + pranks::getDescription((uint8)index) + ". Tap again to send!", rgb(0xffffff), 8.0f);
								break;
							}
							const uint64 target = findTarget();
							if (target == 0)
								break;
							const Friend* other = findFriend(target);
							if (nullptr != other && !other->mNote.mTakesPranks)
							{
								refuse(other->mNote.mName + ((other->mNote.mCanRace || other->mNote.mHasBank) ? " doesn't want any pranks." : " needs a newer build for pranks."));
								break;
							}
							if (nullptr != other && ((index >= friends::PRANK_RAIN && !other->mNote.mHasBank) || (index == friends::PRANK_WARP && !other->mNote.mTakesWarps) || (index >= friends::PRANK_BANISH && !other->mNote.mKnowsMorePranks) || (index >= friends::PRANK_TIMBER && !other->mNote.mKnowsBossPranks) || (index >= friends::PRANK_SWAP && !other->mNote.mKnowsPartners) || (index >= friends::PRANK_BANANA && !other->mNote.mKnowsMoreJobs) || (index >= friends::PRANK_BUTTONS && !other->mNote.mKnowsMischief) || (index == friends::PRANK_WAWARIO && !other->mNote.mKnowsWawario) || (index == friends::PRANK_KICK && !other->mNote.mKnowsKick)))
							{
								refuse(other->mNote.mName + " needs a newer build for that one.");
								break;
							}
							if (index == friends::SHOWN_WAWARIO_BOSS && nullptr != other && !other->mNote.mKnowsWawarioBoss)
							{
								refuse(other->mNote.mName + " needs a newer build for that one.");
								break;
							}
							if ((index == friends::SHOWN_WAWARIO_TAXES || index == friends::SHOWN_WAWARIO_WINDOW) && nullptr != other && other->mNote.mBuild < friends::WAWARIO_TAXES_BUILD && other->mNote.mBuild != (uint16)updater::getOwnBuild())
							{
								refuse(other->mNote.mName + " needs a newer build for that one.");
								break;
							}
							if ((index == friends::SHOWN_WAWARIO_PIN || index == friends::SHOWN_NO_AIR) && nullptr != other && other->mNote.mBuild < friends::WAWARIO_PIN_BUILD && other->mNote.mBuild != (uint16)updater::getOwnBuild())
							{
								refuse(other->mNote.mName + " needs a newer build for that one.");
								break;
							}
							if (index == friends::SHOWN_WAWARIO_RING && nullptr != other && other->mNote.mBuild < friends::WAWARIO_RING_BUILD && other->mNote.mBuild != (uint16)updater::getOwnBuild())
							{
								refuse(other->mNote.mName + " needs a newer build for that one.");
								break;
							}
							const uint8 job = (index == friends::SHOWN_WAWARIO_RING) ? friends::WAWARIO_RING_JOB : (index == friends::SHOWN_WAWARIO_PIN) ? friends::WAWARIO_PIN_JOB : (index == friends::SHOWN_NO_AIR) ? friends::NO_AIR_JOB : (index == friends::SHOWN_WAWARIO_BOSS) ? friends::WAWARIO_BOSS_JOB : (index == friends::SHOWN_WAWARIO_TAXES) ? friends::WAWARIO_TAXES_JOB : (index == friends::SHOWN_WAWARIO_WINDOW) ? friends::WAWARIO_WINDOW_JOB : 0;
							if (job != 0)
								index = (index == friends::SHOWN_NO_AIR) ? friends::PRANK_ALARM : friends::PRANK_WAWARIO;
							const uint64 wait = friends::getPrankWait(target, (uint8)index);
							const bool withCall = (index == friends::PRANK_VISIT || index == friends::PRANK_BOUNCE);		// Then it goes out during that
							if (wait > 0 || (!withCall && !friends::sendPrank((uint8)index, target, job)))
							{
								refuse((wait > 0) ? String(0, (index == friends::PRANK_BANISH) ? "The hole needs a break. Next banishment in %d:%02d." : "Let them calm down first. Next prank in %d:%02d.", (int)(wait / 60000), (int)(wait / 1000 % 60)).toStdString() : std::string("Too much is on its way already."));
								break;
							}
							if (withCall)
							{
								callRobotnik(target, (uint8)index);
								setStatus("Calling Robotnik... tap the phone to hang up.", rgb(0xffe060), 7.0f);
								break;
							}
							addSentPrank((uint8)index, target, job);
							gearsounds::play(Sound::SEND);
							setStatus("Hehe... that's on its way to " + getNameOf(target) + ".", rgb(0xffe060));
							break;
						}

						case Action::CANCEL_PRANKS:
						{
							// Those that got there already can't be called back. They only leave the list
							int numFree = 0;
							const std::vector<friends::Message> canceled = friends::cancelPranks();
							for (const friends::Message& message : canceled)
							{
								if (friends::isGolden(message.mValue, friends::getJob(message)))
									++numFree;
							}
							if (numFree > 0)
								changePaidSwaps(numFree);
							gSentPranks.clear();
							gearsounds::play(Sound::TAP);
							setStatus(canceled.empty() ? std::string("The list is clear again.") : ((canceled.size() == 1) ? std::string("Called it back.") : ("Called " + std::to_string(canceled.size()) + " pranks back.")) + ((numFree > 0) ? " The golden one stays paid!" : " Phew, nobody noticed."), rgb(0xffe060));
							break;
						}

						case Action::WHO:
						{
							const Friend* other = findFriend(mSwap.mTarget);
							if (nullptr != other && isAlready(other->mNote, index))
							{
								refuse(getNameOf(mSwap.mTarget) + " is " + GOLDEN_NAMES[index] + " already!");
								break;
							}
							if (index == 3 && nullptr != other && other->mNote.mActivity == Activity::PLAYING && emotes::getFace(other->mNote.mCharacters) != emotes::Face::SONIC)
							{
								refuse("Norbert can only stand in for his cousin Sonic.");
								break;
							}
							mSwap.mChoice = index;
							gearsounds::play(Sound::TAP);
							static const char* const LINES[4] = { "Back to basics: SONIC, whether they like it or not.", "TAILS! They'd better learn how to fly.", "KNUCKLES! Watch them glide into a wall. Hehe...", "NORBERT, for the rest of the act. You're EVIL." };
							setStatus(LINES[index], rgb(0xffe060), 6.0f);
							break;
						}

						case Action::SURPRISE_SWAP:
							if (!ringbank::hasPrank(friends::PRANK_SWAP))
								refuse(getLockedText(friends::PRANK_SWAP));
							else
								sendSwap(0);
							break;

						case Action::GOLDEN_SWAP:
							if (mSwap.mChoice < 0)
								refuse("Who will they be? Tap a face first.");
							else
								sendSwap((uint8)(friends::GOLDEN_SONIC + mSwap.mChoice));
							break;

						case Action::CLOSE_SWAP:
							mSwap = Swap();
							gearsounds::play(Sound::TAP);
							mStatusTime = 0.0f;
							break;

						case Action::HANG_UP:
							mCall = Call();
							gearsounds::play(Sound::PHONE);
							mStatusTime = 0.0f;
							break;

						case Action::JOB:
							if (mCall.mStep == Call::Step::CHOOSING)
							{
								gearsounds::play(Sound::TAP);
								if (mCall.mNumJobs > JOBS_PER_PAGE && index == JOBS_PER_PAGE - 1)
								{
									// He has more of those
									mCall.mFirstJob = (mCall.mFirstJob + JOBS_PER_PAGE - 1 < mCall.mNumJobs) ? (mCall.mFirstJob + JOBS_PER_PAGE - 1) : 0;
									mCall.mTime = 0.0f;
									static const char* const LINES[4] = { "Robotnik: Picky, aren't we? How about these?", "Robotnik: I have a HUNDRED more! Well, a few.", "Robotnik: Fine! But THESE are genius, too!", "Robotnik: You want EVIL? THIS is evil!" };
									setStatus(LINES[(friends::getTime() / 100) % 4], rgb(0xffd8b0), CALL_PATIENCE);
								}
								else if (mCall.mFirstJob + index < mCall.mNumJobs)
								{
									giveJob(mCall.mJobs[mCall.mFirstJob + index]);
								}
							}
							break;

						case Action::RACE_THEM:
							openView(View::RACE);
							break;

						case Action::OPEN_CODES:
							openView(View::CODES);
							break;

						case Action::OPEN_REPORT:
							mReportCameFrom = mView;
							openView(View::REPORT);
							break;

						case Action::PREVIOUS_PHOTO:
						case Action::NEXT_PHOTO:
						{
							// To the right, they get older, and after the last one there's "no photo"
							const int before = bugreport::getPage().mIndex;
							bugreport::choose(before + ((button.mAction == Action::NEXT_PHOTO) ? 1 : -1));
							gearsounds::play((bugreport::getPage().mIndex != before) ? Sound::TAP : Sound::REFUSED);
							break;
						}

						case Action::WITH_CLIP:
							if (bugreport::getPage().mClipMilliseconds == 0)
							{
								refuse(features::isOn(features::Feature::CLIPS) ? "No clip with this one. The newest few photos have them." : "Clips are off. Options > 3DS Buttons");
								break;
							}
							mReportWithClip = !mReportWithClip;
							gearsounds::play(mReportWithClip ? Sound::POWER_ON : Sound::POWER_OFF);
							break;

						case Action::WITH_LOG:
							mReportWithLog = !mReportWithLog;
							gearsounds::play(mReportWithLog ? Sound::POWER_ON : Sound::POWER_OFF);
							break;

						case Action::REPORT_TEXT:
							typeReport();
							break;

						case Action::SEND_REPORT:
							sendReport();
							break;

						case Action::DELETE_SENT_PHOTO:
						case Action::KEEP_SENT_PHOTO:
							bugreport::answerAboutPhoto(button.mAction == Action::DELETE_SENT_PHOTO);
							gearsounds::play((button.mAction == Action::DELETE_SENT_PHOTO) ? Sound::POWER_OFF : Sound::TAP);
							mEverything = true;
							break;

						case Action::SEND_AGAIN:
							if (!canReport())
								break;
							bugreport::setServer(online::getServerAddress());
							if (bugreport::sendWaiting())
								gearsounds::play(Sound::SEND);
							break;

						case Action::OPEN_KEYPAD:
							if (mContacts.size() >= online::MAX_CONTACTS)
								refuse("That's as many as fit. Tap a friend to remove one.");
							else
								openView(View::KEYPAD);
							break;

						case Action::CONTACT:
						{
							if (index >= (int)mContacts.size())
								break;
							const online::Contact contact = mContacts[index];
							const std::string name = contact.mName.empty() ? online::formatCode(contact.mCode) : contact.mName;
							if (armed != ARMED_CONTACT + index)
							{
								mArmed = ARMED_CONTACT + index;
								gearsounds::play(Sound::TAP);
								setStatus((contact.mName.empty() ? "Waiting for them to enter your code. " : online::formatCode(contact.mCode) + ". ") + "Tap again to remove!", rgb(0xffffff), 8.0f);
								break;
							}
							online::removeContact(contact.mCode);
							mContacts = online::getContacts();
							gearsounds::play(Sound::CLOSE);
							setStatus(name + " can't see you any more.", rgb(0xffffff));
							break;
						}

						case Action::KEY:
							if (mTyped.length() >= online::CODE_LENGTH)
							{
								refuse("That's all of it. Tap ADD!");
								break;
							}
							mTyped += online::getLetter(index);
							gearsounds::play(Sound::TAP);
							if (mTyped.length() == online::CODE_LENGTH && online::parseCode(mTyped) == 0)
								refuse("There's a typo in it. Compare it with your friend's.");
							else
								mStatusTime = 0.0f;
							break;

						case Action::DELETE_KEY:
							if (!mTyped.empty())
								mTyped.pop_back();
							mStatusTime = 0.0f;
							gearsounds::play(Sound::TAP);
							break;

						case Action::ENTER:
						{
							const online::Code code = online::parseCode(mTyped);
							if (code == 0)
							{
								refuse((mTyped.length() < online::CODE_LENGTH) ? "A friend code has 12 letters and digits." : "There's a typo in it. Compare it with your friend's.");
								break;
							}
							const online::Contacts::Result result = online::addContact(code);
							if (result == online::Contacts::Result::OWN_CODE)
							{
								refuse("That's your own code, silly!");
								break;
							}
							openView(View::CODES, true);
							if (result == online::Contacts::Result::ADDED)
								gearsounds::play(Sound::ARRIVED);
							setStatus((result == online::Contacts::Result::KNOWN) ? "You've got that one already." : (result == online::Contacts::Result::FULL) ? "That's as many as fit." :
									  "Added! Now your friend has to enter YOUR code, too.", rgb(0x80ffa0), 8.0f);
							online::retry();
							break;
						}

						case Action::PREVIOUS_ACT:
						case Action::NEXT_ACT:
						{
							const int count = mIsCoop ? coop::getNumChoices() : chaos::getNumActs();
							int& choice = mIsCoop ? mCoopAct : mAct;
							choice = (choice + ((button.mAction == Action::NEXT_ACT) ? 1 : count - 1)) % count;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::COOP_MODE:
							mIsCoop = !mIsCoop;
							gearsounds::play(Sound::TAP);
							break;

						case Action::JUMP:
							liverace::jump();
							break;

						case Action::NEXT_TOGETHER:
							liverace::wantNext();
							break;

						case Action::CHARACTER:
							if (index != 0)
								liverace::setCharacter((uint8)(index + 1));
							else if (getCharacterSlot() != 0)
								liverace::setCharacter(mSonicSlot);
							else
								liverace::setCharacter(getNextOfSonicSlot());
							if (index == 0)
								mSonicSlot = liverace::getCharacter();
							extrachars::onSelected(liverace::getCharacter());		// So friends see the right face with the invitation; in a level, who's played there counts
							gearsounds::play(Sound::TAP);
							break;

						case Action::RIVAL:
						{
							const std::vector<const Friend*> rivals = getRivals();
							if (index < (int)rivals.size())
							{
								mSelected = rivals[index]->mNote.mId;
								gearsounds::play(Sound::TAP);
							}
							break;
						}

						case Action::INVITE:
						{
							if (friends::isOnline())
							{
								refuse("This is for friends nearby. Go BACK and switch to LIVE!");
								break;
							}
							if (!canSend())
								break;
							const Friend* rival = getRival();
							if (nullptr == rival)
							{
								refuse(!getRivals().empty() ? "With whom? Tap a friend first." : !mIsCoop ? "They need build b120 or newer to race." : coop::isMadeChoice(mCoopAct) ? "They need the very same build as you." : "They need build b153 or newer.");
								break;
							}
							if (rival->mNote.mActivity == Activity::RACING || !friends::inviteToRace(rival->mNote.mId, mIsCoop ? (uint8)(mCoopAct | coop::INVITE_FLAG) : (uint8)mAct))
							{
								refuse("That doesn't work right now. Try again in a moment.");
								break;
							}
							gearsounds::play(Sound::SEND);
							break;
						}

						case Action::ACCEPT:
							gearsounds::play(Sound::ARRIVED);
							friends::answerRace(true);
							break;

						case Action::DECLINE:
							gearsounds::play(Sound::CLOSE);
							friends::answerRace(false);
							setStatus("Maybe later, then.", rgb(0xffffff));
							break;

						case Action::CANCEL:
							gearsounds::play(Sound::CLOSE);
							friends::cancelRace();
							liverace::cancel();
							break;

						case Action::GIVE_UP:
						{
							if (liverace::getView().mPhase == liverace::Phase::FINISHED)
							{
								liverace::leave();
								break;
							}
							if (armed != 100)
							{
								mArmed = 100;
								gearsounds::play(Sound::REFUSED);
								setStatus(liverace::getView().mIsCoop ? "Really? Tap again to leave." : "Really? Tap again to give up.", WARNING_COLOR);
								break;
							}
							liverace::cancel();
							break;
						}

						case Action::PERSON:
						{
							const size_t k = (size_t)(mPeoplePage * NUM_PEOPLE_ROWS + index);
							const std::vector<passersby::Person>& people = passersby::get().getPeople();
							if (k < people.size())
								mPerson = (mPerson == people[k].mId) ? 0 : people[k].mId;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::PREVIOUS_PEOPLE:
						case Action::NEXT_PEOPLE:
							mPeoplePage = (mPeoplePage + ((button.mAction == Action::NEXT_PEOPLE) ? 1 : getNumPeoplePages() - 1)) % getNumPeoplePages();
							gearsounds::play(Sound::TAP);
							break;

						case Action::KICK:
						{
							if (!ringbank::isFull())
							{
								refuse("Robotnik: Hands off! It isn't even full yet!");
								break;
							}
							mStatusTime = 0.0f;
							if (mBank.kick())
							{
								RMX_LOG_INFO("Ring Bank: prize " << ringbank::get().getNumTaken() << ", " << BankMachine::getName(mBank.getLastPrize()));
								gearsounds::play(Sound::PRANK);
								gearsounds::play(Sound::WIN);
								notificationlight::pulse(notificationlight::Color::PINK);
							}
							else
							{
								gearsounds::play(Sound::KICK);
							}
							break;
						}

						case Action::AGAIN:
							mDefense.again();
							gearsounds::play(Sound::TAP);
							break;

						case Action::PERK:
							mDefense.choosePerk(index);
							break;

						case Action::HEIST:
							if (index == 2)
							{
								openView(View::RAID);
								break;
							}
							if (liverace::isActive() || liverace::isInAct())
							{
								refuse("Robotnik: You're in a RACE! My vault can wait. I hope.");
								break;
							}
							mWantsDaily = (index == 1);
							openView(View::DEFENSE);
							break;

						case Action::SQUAD:
						{
							mCrewPart = index;
							openView(View::CREW);
							break;
						}

						case Action::CREW_PART:
							mCrewPart = PART_TWIST + index;
							openView(View::CREW);
							break;

						case Action::CREW_SLOT:
							raids::get().mCurrent = index;
							raids::save();
							mStatusTime = 0.0f;
							gearsounds::play(Sound::TAP);
							break;

						case Action::PREVIOUS_LEADER:
						case Action::NEXT_LEADER:
						{
							uint8& badnik = getCrew().mBadniks[mCrewPart];
							const int step = (button.mAction == Action::NEXT_LEADER) ? 1 : (badniks::NUM_BADNIKS - 1);
							int next = badnik;
							for (int k = 0; k < badniks::NUM_BADNIKS; ++k)
							{
								next = (next + step) % badniks::NUM_BADNIKS;
								if (hasLeader(next))
									break;
							}
							badnik = (uint8)next;
							mStatusTime = 0.0f;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::CREW_OPTION:
						{
							raids::Crew& crew = getCrew();
							if (mCrewPart < raids::NUM_WAVES)
								crew.mExtras[mCrewPart] = (raids::Extra)index;
							else if (mCrewPart == PART_TWIST)
								crew.mTwist = (heists::Twist)index;
							else if (mCrewPart == PART_BOSS)
								crew.mBoss = (heists::Boss)index;
							else
								crew.mTaunt = (uint8)index;
							mStatusTime = 0.0f;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::CREW_DONE:
							openView(View::RAID, true);
							break;

						case Action::TRY_RAID:
							if (!isCrewReady())
								break;
							if (liverace::isActive() || liverace::isInAct())
							{
								refuse("Robotnik: You're in a RACE! My vault can wait. I hope.");
								break;
							}
							if (isAlarm() || isRaid())
							{
								refuse("Robotnik: A drill? NOW? They're robbing us for REAL!");
								break;
							}
							mWantsToTry = true;
							openView(View::DEFENSE);
							break;

						case Action::PREVIOUS_TARGET:
						case Action::NEXT_TARGET:
						{
							const std::vector<const Friend*> targets = getRaidTargets();
							if (targets.empty())
							{
								refuse(friends::isOnline() ? "Nobody with a vault is online right now." : "Nobody with a vault is nearby right now.");
								break;
							}
							const int count = (int)targets.size();
							mTarget = targets[(size_t)((getTargetIndex(targets) + ((button.mAction == Action::NEXT_TARGET) ? 1 : count - 1)) % count)]->mNote.mId;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::SEND_RAID:
						{
							if (!canSend())
								break;
							const std::vector<const Friend*> targets = getRaidTargets();
							if (targets.empty())
							{
								refuse("Nobody here can be raided. It takes the latest build!");
								break;
							}
							const friends::Note& target = targets[(size_t)getTargetIndex(targets)]->mNote;
							const uint64 wait = friends::getRaidWait(target.mId);
							if (wait > 0)
							{
								refuse("The badniks need a break: " + std::to_string((wait + 59999) / 60000) + " more min.");
								break;
							}
							if (!isCrewReady())
								break;
							raids::Record& record = raids::get();
							const raids::Crew& crew = getCrew();
							uint8_t value = 0;
							uint32_t number = 0;
							raids::pack(crew, record.mSalt, value, number);
							if (raids::getCost(crew) > raids::OLD_BUDGET && target.mBuild < 175 && target.mBuild != (uint16)updater::getOwnBuild())
							{
								refuse("Their game is too old for more than 18 points. Pick a smaller crew!");
								break;
							}
							// Older builds only know what kind of badniks they are
							const bool knowsCrews = (target.mBuild >= 165 || target.mBuild == (uint16)updater::getOwnBuild());
							if (!knowsCrews)
							{
								value = raids::makeOldSquad(crew);
								number = 0;
							}
							if (!friends::sendRaid(value, target.mId, number))
							{
								refuse("Too much on the way already. In a moment!");
								break;
							}
							RMX_LOG_INFO("Gear: raid " << (int)value << "/" << (uint32)number << " goes to " << target.mName);
							++record.mSalt;
							++record.mSent;
							raids::save();
							if (std::find(gRaidsSent.begin(), gRaidsSent.end(), target.mId) == gRaidsSent.end())
								gRaidsSent.push_back(target.mId);
							setStatus("Off they go to " + target.mName + "'s vault! Hehehe...", rgb(0xffe060), 6.0f);
							gearsounds::play(Sound::SEND);
							break;
						}

						case Action::DONE:
							openView(mDefense.isPractice() ? View::RAID : View::BANK, true);
							break;

						case Action::GADGET:
							mGadget = index;
							mStatusTime = 0.0f;
							gearsounds::play(Sound::TAP);
							break;

						case Action::BUY_GADGET:
						{
							const ringbank::Gadget gadget = (ringbank::Gadget)mGadget;
							const int level = ringbank::get().getGadgetLevel(gadget);
							const uint64 balance = ringbank::getBalance();
							if (level >= ringbank::MAX_GADGET_LEVEL)
							{
								refuse("Robotnik: It can't get any better. I built it!");
								break;
							}
							const int raidPoints = getRaidBudget();
							if (!ringbank::buyGadget(gadget))
							{
								refuse("You need " + formatNumber(ringbank::getGadgetPrice(gadget, level) - balance) + " more rings for that.");
								break;
							}
							tellRaidPoints(raidPoints);
							RMX_LOG_INFO("Ring Bank: gadget " << mGadget << " is level " << (level + 1) << " now, " << ringbank::getBalance() << " rings left");
							gearsounds::play(Sound::BUY);
							notificationlight::pulse(notificationlight::Color::PINK);
							setStatus(std::string("Robotnik: ") + GADGETS[mGadget].mName + ((level == 0) ? ": SOLD! It works in every vault." : (level + 1 == ringbank::MAX_GADGET_LEVEL) ? ": as good as it gets!" : ": better than ever!"), rgb(0x80ffa0), 5.0f);
							break;
						}

						case Action::VAULT_PAGE:
							mVaultPage = (mVaultPage + 1) % ((ringbank::NUM_VAULTS + VAULTS_PER_PAGE - 1) / VAULTS_PER_PAGE);
							mVault = mVaultPage * VAULTS_PER_PAGE;
							mStatusTime = 0.0f;
							gearsounds::play(Sound::PAGE);
							break;

						case Action::VAULT:
							mVault = index;
							mStatusTime = 0.0f;
							gearsounds::play(Sound::TAP);
							break;

						case Action::BUY_VAULT:
						{
							const uint64 balance = ringbank::getBalance();
							const uint32 price = ringbank::getVaultPrice(mVault);
							const int raidPoints = getRaidBudget();
							if (!ringbank::buyVault(mVault))
							{
								refuse("Robotnik: Come back with " + formatNumber(price - balance) + " more rings!");
								break;
							}
							tellRaidPoints(raidPoints);
							RMX_LOG_INFO("Ring Bank: bought vault " << mVault << ", " << ringbank::getBalance() << " rings left");
							gearsounds::play(Sound::BUY);
							notificationlight::pulse(notificationlight::Color::PINK);
							setStatus(std::string("Robotnik: SOLD! The ") + getVaultTheme(mVault).mName + " is ours. I mean, yours.", rgb(0x80ffa0), 5.0f);
							break;
						}

						case Action::MOVE_IN:
							ringbank::setCurrentVault(mVault);
							openView(View::BANK);
							break;

						case Action::BETTER_VAULT:
						{
							const uint64 balance = ringbank::getBalance();
							const uint32 price = ringbank::getLevelPrice(ringbank::get().getVault(mVault).mLevel);
							const int raidPoints = getRaidBudget();
							if (!ringbank::upgradeVault(mVault))
							{
								refuse("Robotnik: You need " + formatNumber((price > balance) ? (price - balance) : 0) + " more rings for that.");
								break;
							}
							const uint32 level = ringbank::get().getVault(mVault).mLevel;
							tellRaidPoints(raidPoints);
							RMX_LOG_INFO("Ring Bank: vault " << mVault << " is level " << level << " now");
							gearsounds::play(Sound::BUY);
							setStatus("Robotnik: Say hello to the " + getLevelName(level) + "! It all makes " + formatNumber(ringbank::get().getRingsPerMinute()) + " rings a minute now.", rgb(0x80ffa0), 5.0f);
							break;
						}

						case Action::WEAR:
							setTheme(mBank.getLastPrize().mValue);
							mBank.closePrize();
							gearsounds::play(Sound::ARRIVED);
							break;

						case Action::PRIZE_OK:
							mBank.closePrize();
							gearsounds::play(Sound::TAP);
							break;

						case Action::UPGRADE:
							mUpgrade = index;
							mStatusTime = 0.0f;
							gearsounds::play(Sound::TAP);
							break;

						case Action::BUY:
							buyUpgrade();
							break;

						case Action::SCAN:
						{
							if (mBadnikRadar.getState() != BadnikRadar::State::IDLE)
							{
								mBadnikRadar.stop();
								gearsounds::play(Sound::TAP);
							}
							else if (badniks::getSignalsLeft() > 0)
								mBadnikRadar.start();
							else
								refuse(!badniks::wasFriendNearby() ? "No more signals today. But a friend nearby brings one!" : !ringbank::has(Upgrade::SECOND_DISH) ? "No more signals today. A second dish would find more!" : "Those were all of them for today. See you tomorrow!");
							break;
						}

						case Action::BADNIK:
							mAlbum.select(index);
							gearsounds::play(Sound::TAP);
							break;

						case Action::PREVIOUS_BADNIKS:
						case Action::NEXT_BADNIKS:
							mAlbum.turnPage((button.mAction == Action::NEXT_BADNIKS) ? 1 : -1);
							mEverything = true;
							gearsounds::play(Sound::TAP);
							break;

						case Action::ADOPT:
						{
							const int kind = mAlbum.getSelected();
							const int current = pet::get().getCurrent();
							if (kind < 0 && current >= 0)
							{
								openView(View::PET);
								break;
							}
							if (kind < 0 || !pet::adopt(kind))
							{
								refuse((kind < 0) ? "Tap one you've caught first!" : "You have to catch that one first!");
								break;
							}
							openView(View::PET);
							if (kind != current)
							{
								RMX_LOG_INFO("Pet: " << badniks::getInfo(kind).mName << " moved in");
								gearsounds::play(Sound::CATCH);
								mPetRoom.say(std::string(badniks::getInfo(kind).mName) + " is your pet now! Give it a color, and a pat.", 120);
							}
							break;
						}

						case Action::FEED:
						{
							if (ringbank::getBalance() < PET_MEAL && pet::getMealsLeft() > 0)
							{
								refuse("A meal is " + std::to_string(PET_MEAL) + " rings. The Ring Bank doesn't have them!");
								break;
							}
							if (!mPetRoom.feed())
							{
								gearsounds::play(Sound::REFUSED);
								break;
							}
							ringbank::spend(PET_MEAL);
							gearsounds::play(Sound::TAKE_OFF);
							break;
						}

						case Action::COLORS:
						case Action::HATS:
						{
							const Palette palette = (button.mAction == Action::COLORS) ? Palette::COLORS : Palette::HATS;
							mPetPalette = (mPetPalette == palette) ? Palette::NONE : palette;
							gearsounds::play(Sound::TAP);
							break;
						}

						case Action::FOLLOW:
						{
							const bool follow = !pet::get().isFollowing();
							pet::setFollowing(follow);
							gearsounds::play(follow ? Sound::POWER_ON : Sound::POWER_OFF);
							mPetRoom.say(follow ? "It comes along, right behind you in every act!" : "It stays at home and waits for you.");
							break;
						}

						case Action::PET_INFO:
							gearsounds::play(Sound::TAP);
							mPetRoom.tellSkills();
							break;

						case Action::SWATCH:
						{
							const pet::Color color = (pet::Color)index;
							const bool isAgain = (pet::get().getLook().mColor == color);
							if (!pet::setColor(color))
							{
								refuse((color == pet::Color::RAINBOW) ? "The rainbow is for best friends: level 5!" : "Gold is only for those you caught golden!");
								break;
							}
							if (isAgain || mPetRoom.isOwnColor(color))
							{
								// He can't believe it
								gearsounds::play(Sound::SEND);
								if (!isAgain)
									mPetRoom.changeLook();
								mPetRoom.wonder(color, isAgain);
								break;
							}
							mPetRoom.changeLook();
							gearsounds::play(Sound::SEND);
							static const char* const LINES[pet::NUM_COLORS] = { "Just like Robotnik made it.", "Red, the color of danger! And of Knuckles.", "Like a very angry tangerine.", "Robotnik: That's MY badnik! Why is it YELLOW?!", "Robotnik: GREEN?! It was so evil before!", "Teal. Very fashionable this season.",
								"Blue! Somebody has a favorite hedgehog.", "Purple, like only the finest robots.", "Robotnik: PINK?! My reputation is RUINED!", "Brr! A snow badnik.", "Ooh, mysterious.", "All that glitters IS gold!", "Best friends in ALL the colors! Robotnik fainted." };
							mPetRoom.say(LINES[index]);
							break;
						}

						case Action::HAT:
						{
							const pet::Hat hat = (pet::Hat)index;
							if (!pet::setHat(hat))
							{
								refuse((hat == pet::Hat::SANTA) ? std::string("Santa's hat is only there in December. Ho ho ho!") : (hat == pet::Hat::HALO) ? ("A halo takes " + std::to_string(pet::FRIENDS_FOR_HALO) + " best friends: pets at level 5!") : (std::string(pet::getHatName(hat)) + "s are for good friends: level " + std::to_string(pet::getHatLevel(hat)) + "!"));
								break;
							}
							mPetRoom.changeLook();
							gearsounds::play(Sound::SEND);
							mPetRoom.say((hat == pet::Hat::NONE) ? std::string("Au naturel!") : (std::string(pet::getHatName(hat)) + "! It looks at itself in the water."));
							break;
						}

						case Action::PREVIOUS_STATION:
						case Action::NEXT_STATION:
							tuneIn((mStation + ((button.mAction == Action::NEXT_STATION) ? 1 : radio::getNumStations() - 1)) % radio::getNumStations(), radio::getStation() >= 0);
							gearsounds::play(Sound::TAP);
							break;

						case Action::RADIO_POWER:
						{
							const bool on = (radio::getStation() < 0);
							tuneIn(mStation, on);
							gearsounds::play(on ? Sound::POWER_ON : Sound::POWER_OFF);
							break;
						}

						case Action::SURPRISE:
							tuneIn((mStation + 1 + (int)(svcGetSystemTick() / 7 % (radio::getNumStations() - 1))) % radio::getNumStations(), true);
							gearsounds::play(Sound::POWER_ON);
							break;

						default:
							break;
					}
				}

				void tuneIn(int station, bool on)
				{
					mStation = station;
					mStatusTime = 0.0f;
					radio::setStation(on ? station : -1);
				}

				void buyUpgrade()
				{
					const Upgrade upgrade = (Upgrade)mUpgrade;
					if (ringbank::has(upgrade))
					{
						// What it's for
						if (upgrade == Upgrade::RADIO)
							openView(View::RADIO);
						else if (upgrade != Upgrade::SAVINGS)
							openView(View::RADAR);
						else
							refuse("Robotnik: You already have it. Sadly.");
						return;
					}
					if (ringbank::needsBadnikRadar(upgrade) && !ringbank::has(Upgrade::BADNIK_RADAR))
					{
						refuse("That one needs the Badnik Radar first.");
						return;
					}
					const uint64 balance = ringbank::getBalance();
					if (!ringbank::buy(upgrade))
					{
						refuse("You need " + formatNumber(ringbank::getUpgradePrice(upgrade) - balance) + " more rings for that.");
						return;
					}
					RMX_LOG_INFO("Ring Bank: bought " << UPGRADES[mUpgrade].mName << ", " << ringbank::getBalance() << " rings left");
					gearsounds::play(Sound::BUY);
					notificationlight::pulse(notificationlight::Color::PINK);
					setStatus(std::string("Robotnik: Sold! Enjoy the ") + UPGRADES[mUpgrade].mName + ". No refunds.", rgb(0x80ffa0), 5.0f);
				}

				void setTheme(int newTheme)
				{
					mTheme = newTheme;
					friends::setGearTheme(mTheme);
					mDraw.makeBackground(theme());
					mEverything = true;
				}

				void select(uint64 id)
				{
					mSelected = (mSelected == id) ? 0 : id;
					gearsounds::play(Sound::TAP);
				}

				bool canSend()
				{
					if (friends::getVisibility() == Visibility::OFF)
						refuse("The Gear is off. Turn it on in its main screen.");
					else if (countNearby() == 0)
						refuse(friends::isOnline() ? "Nobody's online right now." : "Nobody's nearby right now.");
					else
						return true;
					return false;
				}

				uint64 findTarget()		// 0 if that's not possible, after saying why
				{
					if (!canSend())
						return 0;
					const uint64 target = getGiftTarget();
					if (target == 0)
					{
						const Friend* other = findFriend(mSelected);
						refuse((nullptr == other) ? std::string("Who is it for? Tap a friend first.") :
							   other->mNote.mTakesMessages ? (other->mNote.mName + (friends::isOnline() ? " isn't online any more." : " isn't nearby any more.")) : (other->mNote.mName + " needs a newer build for that."));
					}
					return target;
				}

				// ----- Drawing -----

				static void join(Area& area, const Recti& rect)
				{
					if (area.mWidth == 0)
					{
						area.mX = rect.x;  area.mY = rect.y;  area.mWidth = rect.width;  area.mHeight = rect.height;
						return;
					}
					const int right = std::max(area.mX + area.mWidth, rect.x + rect.width);
					const int bottom = std::max(area.mY + area.mHeight, rect.y + rect.height);
					area.mX = std::min(area.mX, rect.x);
					area.mY = std::min(area.mY, rect.y);
					area.mWidth = right - area.mX;
					area.mHeight = bottom - area.mY;
				}

				// True if this part has to be drawn again, on a fresh background
				bool begin(Part part, const Recti& rect, uint64 hash)
				{
					hash = hash * 31 + 1;
					if (mShown[part] == hash)
						return false;
					mShown[part] = hash;
					mDraw.drawBackground(rect);
					join(mArea, rect);
					return true;
				}

				uint64 getPressedHash(Action first, Action last) const
				{
					return (mPressed.mAction >= first && mPressed.mAction <= last) ? ((uint64)mPressed.mAction * 100 + (uint64)mPressed.mIndex + 1) * 1000003 : 0;
				}

				// A panel to press, with a text
				void drawTextButton(const Recti& rect, const std::string& text, uint32 neon, bool pressed, bool enabled = true, int corners = Canvas::SLANTED)
				{
					mDraw.drawPanel(rect, enabled ? neon : mix(neon, rgb(0x505868), 190), pressed ? 256 : enabled ? 110 : 40, 7, corners);
					mDraw.drawLabel(Recti(rect.x, rect.y + (pressed ? 1 : 0), rect.width, rect.height), text, enabled ? rgb(0xffffff) : rgb(0x9098a8));
				}

				void drawTitle()
				{
					const profile::LocalTime local = profile::getLocalTime();
					bool charging = false;
					const int battery = bottomscreen::getBattery(charging);
					const bool on = (friends::getVisibility() != Visibility::OFF);
					const bool broken = on && (friends::isUnavailable() || friends::isBlocked());
					const int bars = (!on || broken) ? 0 : std::min(countNearby() + 1, 4);
					if (!begin(TITLE, TITLE_RECT, (uint64)mView * 1000000000 + (uint64)local.mHour * 60 + local.mMinute + (uint64)(battery + 1) * 10000 + (charging ? 100000 : 0) + (uint64)bars * 1000000 + (broken ? 10000000 : 0) + (on ? 20000000 : 0)))
						return;

					static const char* const NAMES[23] = { "SONIC GEAR", "FRIENDS", "RACE & CO-OP", "LOG", "RING BANK", "UPGRADES", "BADNIK RADAR", "COLLECTION", "EGG RADIO", "VAULT DEFENSE", "VAULTS", "GADGETS", "HEISTS", "RAID A FRIEND", "MY PET", "FRIEND CODES", "ADD A FRIEND", "MY CREW", "PHOTOS", "FLICKBOOK", "REPORT A BUG", "EXTRAS", "CONNECTION" };
					const uint32 neon = getNeon(mView);
					// The bar in the middle, with a line to each side
					mDraw.fill(Recti(0, 23, WIDTH, 1), mix(rgb(0x000000), neon, 150));
					mDraw.drawPanel(Recti(88, 2, 144, 21), neon, 70, 9, Canvas::ALL);
					for (int side = -1; side <= 1; side += 2)
						mDraw.drawHexagon(160.0f + (float)side * 60.0f, 12.0f, 5.0f, neon, 256, true);
					mDraw.drawLabel(Recti(88, 2, 144, 21), NAMES[(int)mView], rgb(0xffffff));

					const uint32 light = mix(neon, rgb(0xffffff), 120);
					const std::string time = bottomscreen::uses12Hours() ? String(0, "%d:%02d %s", (local.mHour % 12 == 0) ? 12 : (local.mHour % 12), local.mMinute, (local.mHour < 12) ? "AM" : "PM").toStdString() : String(0, "%02d:%02d", local.mHour, local.mMinute).toStdString();
					mDraw.drawLabel(Recti(8, 2, pixelfont::getWidth(time.c_str()), 21), time, light);

					if (battery >= 0)
					{
						const uint32 color = charging ? rgb(0xffc030) : (battery <= 1) ? rgb(0xff5040) : light;
						mDraw.fill(Recti(248, 7, 25, 11), color);
						mDraw.fill(Recti(249, 8, 23, 9), rgb(0x04060c));
						mDraw.fill(Recti(273, 10, 2, 5), color);
						for (int k = 0; k < std::min(battery, 5); ++k)
							mDraw.fill(Recti(251 + k * 4, 10, 3, 5), color);
					}
					// Bars like for a phone: more with more friends
					for (int k = 0; k < 4; ++k)
						mDraw.fill(Recti(287 + k * 6, 16 - k * 3, 4, 3 + k * 3), (k < bars) ? light : mix(rgb(0x000000), light, 60));
					if (broken || !on)
						mDraw.drawText(global::mOxyfontSmall, Recti(282, 3, 12, 10), "x", 5, rgb(0xff6050));
				}

				void drawStatus(const Recti& whole, const std::string& otherwise, int alignment = 5)
				{
					// When Robotnik speaks, his face says who it is
					std::string text = (mStatusTime > 0.0f) ? mStatus : otherwise;
					static const std::string SPEAKER = "Robotnik: ";
					const size_t start = text.find(SPEAKER);
					const bool speaks = (start == 0 || start == 3);
					const SpriteFrame* face = nullptr;
					if (speaks)
						face = getRobotnik(getMoodOf(text));
					const int FACE_WIDTH = 36;
					Recti rect = whole;
					if (nullptr != face)
					{
						text = text.substr(start + SPEAKER.length());
						rect.x += FACE_WIDTH;
						rect.width -= FACE_WIDTH;
					}
					const uint32 color = (mStatusTime > 0.0f) ? mStatusColor : mix(getNeon(mView), rgb(0xffffff), 150);
					// What's too long moves along, so nothing gets cut off
					const int hidden = global::mOxyfontTiny.getWidth(text) - (rect.width - 8);
					int shift = 0;
					const bool twoRows = (hidden > 0 && rect.height >= 22);
					if (hidden > 0 && !twoRows)
					{
						if (mMovingText != text)
						{
							mMovingText = text;
							mMovingSince = mTime;
						}
						const float way = (float)(hidden + 4) / 38.0f;
						shift = roundToInt(clamp(std::fmod(mTime - mMovingSince, way + 3.6f) - 1.8f, 0.0f, way) * 38.0f);
					}
					if (!begin(STATUS, whole, rmx::getMurmur2_64(text) + color + (uint64)(shift / 2) * 7919 + ((nullptr != face) ? 77 : 0)))
						return;
					mDraw.fill(whole, rgb(0x04060c));
					if (nullptr != face)
					{
						const Recti window(whole.x, whole.y + 1, FACE_WIDTH - 2, whole.height - 2);
						mDraw.setClip(window);
						mDraw.fill(window, rgb(0x28182c));
						drawSprite(mDraw, *face, window.x + window.width / 2, window.y + face->mOrigin.y, true);		// From the top of his head on
						mDraw.resetClip();
						mDraw.fill(Recti(whole.x + FACE_WIDTH - 2, whole.y, 1, whole.height), mix(rgb(0x000000), getNeon(mView), 110));
					}
					mDraw.fill(Recti(whole.x, whole.y, whole.width, 1), mix(rgb(0x000000), getNeon(mView), 110));
					mDraw.fill(Recti(whole.x, whole.y + whole.height - 1, whole.width, 1), mix(rgb(0x000000), getNeon(mView), 110));
					if (mStatusTime > 0.0f)
						alignment = 5;
					if (twoRows)
					{
						// The first space after the middle, or the last one that still fits
						size_t split = text.find(' ', text.length() / 2);
						if (split == std::string::npos || global::mOxyfontTiny.getWidth(text.substr(0, split)) > rect.width - 8)
							split = text.rfind(' ', text.length() / 2);
						if (split != std::string::npos)
						{
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 4, rect.y + 2, rect.width - 8, rect.height / 2 - 2), text.substr(0, split), 5, color);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 4, rect.y + rect.height / 2, rect.width - 8, rect.height / 2 - 2), text.substr(split + 1), 5, color);
							return;
						}
					}
					if (hidden > 0)
					{
						mDraw.setClip(Recti(rect.x + 4, rect.y + 1, rect.width - 8, rect.height - 2));
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 4 - shift / 2 * 2, rect.y, hidden + rect.width, rect.height), text, 4, color);
						mDraw.resetClip();
						return;
					}
					mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 4, rect.y, rect.width - 8, rect.height), text, alignment, color);
				}

				void drawBack()
				{
					const bool pressed = isPressed(Action::BACK);
					if (!begin(BACK, BACK_RECT, 1 + (pressed ? 1 : 0)))
						return;
					const uint32 neon = theme().mLine;
					mDraw.drawPanel(BACK_RECT, neon, pressed ? 256 : 60, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
					// An arrow that turns around
					const float x = (float)(BACK_RECT.x + 18);
					const float y = (float)(BACK_RECT.y + BACK_RECT.height / 2) + (pressed ? 1.0f : 0.0f);
					const uint32 white = rgb(0xffffff);
					mDraw.drawLine(Vec2f(x - 6.0f, y - 3.0f), Vec2f(x + 5.0f, y - 3.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x + 5.0f, y - 3.0f), Vec2f(x + 7.0f, y), 1.0f, white);
					mDraw.drawLine(Vec2f(x + 7.0f, y), Vec2f(x + 5.0f, y + 4.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x + 5.0f, y + 4.0f), Vec2f(x - 1.0f, y + 4.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x - 6.0f, y - 3.0f), Vec2f(x - 2.0f, y - 7.0f), 1.0f, white);
					mDraw.drawLine(Vec2f(x - 6.0f, y - 3.0f), Vec2f(x - 2.0f, y + 1.0f), 1.0f, white);
					mDraw.drawLabel(Recti(BACK_RECT.x + 28, BACK_RECT.y + (pressed ? 1 : 0), BACK_RECT.width - 32, BACK_RECT.height), (mView == View::HOME) ? "EXIT" : "BACK", white);
				}

				void drawFace(uint8 characters, const Look& look, int x, int y, int strength = 256, uint8 emote = 5)		// The one with the smirk
				{
					mDraw.drawPicture(getFacePicture(getFaceIndex(characters, look, emote)).mPixels.data(), FACE_SIZE, x, y, strength);
				}

				// ----- Main screen -----

				void drawHome(bool animate)
				{
					static const char* const NAMES[3] = { "FRIENDS", "RACE", "LOG" };
					static const Icon ICONS[3] = { Icon::FRIENDS, Icon::RACE, Icon::LOG };
					const uint32 neons[3] = { theme().mFriends, theme().mRace, theme().mLog };
					const std::vector<passersby::Person>& people = passersby::get().getPeople();

					// Whose faces are in the petals: who's nearby, and who was met last
					int faces[3][6];
					uint64 hash = getPressedHash(Action::VIEW, Action::VIEW);
					for (int flower = 0; flower < 3; ++flower)
					{
						for (int k = 0; k < 6; ++k)
							faces[flower][k] = -1;
					}
					int count = 0;
					for (const Friend& other : mFriends)
					{
						if (isNearby(other) && count < 6)
							faces[0][count++] = getFaceIndex(other.mNote.mCharacters, other.mNote.mLook, 5);
					}
					for (int k = 0; k < std::min((int)people.size(), 6); ++k)
						faces[2][k] = getFaceIndex(people[k].mCharacters, people[k].mLook, 5);
					for (int k = 0; k < 6; ++k)
						hash = hash * 31 + (uint64)(faces[0][k] + 1) * 101 + (uint64)(faces[2][k] + 1);
					const bool fresh = begin(FIELD, FIELD_RECT, hash);
					if (fresh)
					{
						// Empty cells all around
						for (int column = 0; column < 13; ++column)
						{
							for (int row = -1; row < 6; ++row)
							{
								const int x = 52 + (column - 2) * FLOWER_STEP_X;
								const int y = 98 + (row - 2) * FLOWER_STEP_Y + ((column & 1) ? FLOWER_STEP_Y / 2 : 0);
								if (y > FIELD_RECT.y + 14 && y < FIELD_RECT.y + FIELD_RECT.height - 26)
									mDraw.drawHexagon((float)x, (float)y, 17.0f, theme().mLine, 0, false);
							}
						}
						for (int flower = 0; flower < 3; ++flower)
						{
							const bool pressed = isPressed(Action::VIEW, flower);
							for (int k = 0; k < 6; ++k)
							{
								const Vec2i petal = getPetal(flower, k);
								const int face = faces[flower][k];
								mDraw.drawHexagon((float)petal.x, (float)petal.y, 17.0f, neons[flower], pressed ? 256 : (face >= 0) ? 60 : 190, true);
								if (face >= 0)
									mDraw.drawPicture(getFacePicture(face).mPixels.data(), FACE_SIZE, petal.x - 12, petal.y - 12);
							}
							mDraw.drawPanel(getLabelRect(flower), neons[flower], pressed ? 256 : 50, 6, Canvas::ALL);
							mDraw.drawLabel(getLabelRect(flower), NAMES[flower], rgb(0xffffff));
						}
					}

					if (animate || fresh)
					{
						// The middle of each breathes. An invitation runs around the race's
						const bool invited = (mRace.mState == racetalk::State::INVITED);
						for (int flower = 0; flower < 3; ++flower)
						{
							const Vec2i center = getFlowerCenter(flower);
							const float glow = 0.5f + 0.5f * std::sin(mTime * ((invited && flower == 1) ? 9.0f : 2.4f) - (float)flower * 1.1f);
							const int lit = isPressed(Action::VIEW, flower) ? 256 : (30 + (int)(glow * 70.0f));
							mDraw.drawHexagon((float)center.x, (float)center.y, 17.0f, mix(neons[flower], rgb(0xffffff), 60), lit, true);
							mDraw.drawIcon(ICONS[flower], center.x - 8, center.y - 8);
							join(mArea, Recti(center.x - 18, center.y - 16, 37, 33));
						}
						if (invited)
						{
							const int runner = (int)(mTime * 9.0f) % 6;
							for (int k = 0; k < 6; ++k)
							{
								const Vec2i petal = getPetal(1, k);
								mDraw.drawHexagon((float)petal.x, (float)petal.y, 17.0f, neons[1], ((k + 6 - runner) % 3 == 0) ? 256 : 50, true);
								join(mArea, Recti(petal.x - 18, petal.y - 16, 37, 33));
							}
							mShown[FIELD] = 0;		// Back to normal afterwards
						}
					}

					const int nearby = countNearby();
					const std::string here = madezone::isInstalled() ? madeact::getNameFromCode((uint8)(madezone::getZoneAct() >> 8), madeact::getNameCode((uint8)(madezone::getZoneAct() >> 8), madezone::getName())) : std::string();
					drawStatus(Recti(6, 29, 308, 15), (mRace.mState == racetalk::State::INVITED) ? (mRace.mPartnerName + ((mRace.mAct & coop::INVITE_FLAG) ? " wants to play together! Tap RACE." : " wants to race! Tap RACE.")) :
												  ((friends::getVisibility() == Visibility::OFF) ? std::string("The Gear is off") : describeNearby(nearby)) + (here.empty() ? std::string() : ("  -  You're in " + here)));
					drawFlickbookButton();
					drawBankButton();
					drawExtrasButton();

					const int power = (int)friends::getVisibility();
					const bool pressed = isPressed(Action::VIEW, (int)View::CONNECTION - 1);
					if (begin(BOTTOM, Recti(0, 200, BACK_RECT.x - 2, 40), (uint64)power * 2 + (pressed ? 1 : 0)))
					{
						const Recti& rect = CONNECTION_BUTTON_RECT;
						const int y = pressed ? 1 : 0;
						const uint32 color = getPowerColor(power);
						mDraw.drawPanel(rect, color, pressed ? 256 : 70, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						drawWaves(rect.x + 17, rect.y + 20 + y, color, power);
						mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 36, rect.y + 4 + y, 110, 12), getPowerName(power), 4, rgb(0xffffff));
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 36, rect.y + 17 + y, 130, 10), getPowerHint(power), 4, mix(color, rgb(0xffffff), 170));
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + rect.width - 66, rect.y + y, 54, rect.height), "CHANGE", 6, mix(color, rgb(0xffffff), 170));
					}
					drawBack();
				}

				// ----- The connection -----

				static const char* getPowerName(int power)
				{
					static const char* const NAMES[NUM_POWERS] = { "OFF", "SAVER", "LIVE", "ONLINE" };
					return NAMES[power];
				}
				static const char* getPowerHint(int power)
				{
					static const char* const HINTS[NUM_POWERS] = { "No friends, no wireless", "Looks around now and then", "Finds friends nearby at once", "Friends over the Internet" };
					return HINTS[power];
				}
				static uint32 getPowerColor(int power)
				{
					const uint32 colors[NUM_POWERS] = { rgb(0x8890a8), rgb(0xffd020), rgb(0x40f080), rgb(0x48b0ff) };
					return colors[power];
				}

				// A little mast that sends, the more the busier
				void drawWaves(int x, int y, uint32 color, int strength)
				{
					const uint32 white = rgb(0xffffff);
					mDraw.fill(Recti(x - 1, y - 7, 2, 9), (strength > 0) ? white : color);
					mDraw.drawDisc((float)x, (float)(y - 8), 2.6f, (strength > 0) ? white : color);
					for (int k = 0; k < strength; ++k)
					{
						const float way = 5.0f + (float)k * 3.5f;
						for (int side = -1; side <= 1; side += 2)
						{
							const float edge = (float)x + (float)side * way;
							mDraw.drawLine(Vec2f(edge, (float)y - 11.0f - (float)k), Vec2f(edge + (float)side * 1.5f, (float)y - 8.0f), 1.0f, color);
							mDraw.drawLine(Vec2f(edge + (float)side * 1.5f, (float)y - 8.0f), Vec2f(edge, (float)y - 5.0f + (float)k), 1.0f, color);
						}
					}
				}

				void drawConnection()
				{
					static const char* const DETAILS[NUM_POWERS] = { "Nobody sees you, and you see nobody.", "Looks every 2 minutes. Easy on the battery.", "Emotes and pranks within seconds. Uses more battery.", "With friend codes, from anywhere. Needs Wi-Fi." };
					drawStatus(Recti(6, 29, 308, 15), "How does the Gear look for friends?");
					const int chosen = (int)friends::getVisibility();
					if (begin(LIST, Recti(0, 46, WIDTH, 156), (uint64)chosen + getPressedHash(Action::POWER, Action::POWER)))
					{
						for (int k = 0; k < NUM_POWERS; ++k)
						{
							const Recti rect = getPowerRect(k);
							const bool pressed = isPressed(Action::POWER, k);
							const bool isOn = (k == chosen);
							const int y = pressed ? 1 : 0;
							const uint32 color = getPowerColor(k);
							mDraw.drawPanel(rect, color, pressed ? 256 : isOn ? 150 : 25, 8);
							drawWaves(rect.x + 20, rect.y + 23 + y, color, k);
							mDraw.drawText(global::mOxyfontRegular, Recti(rect.x + 42, rect.y + 4 + y, 120, 14), getPowerName(k), 4, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 42, rect.y + 21 + y, rect.width - 50, 10), DETAILS[k], 4, mix(color, rgb(0xffffff), 170));
							if (isOn)
								mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + rect.width - 52, rect.y + 5 + y, 40, 12), "ON", 6, rgb(0xffffff));
						}
					}
					drawBack();
				}

				// ----- Extras -----

				void drawExtrasButton()
				{
					const int signals = ringbank::has(Upgrade::BADNIK_RADAR) ? badniks::getSignalsLeft() : 0;
					const bool blink = (signals > 0) && std::fmod(mTime, 1.6f) < 0.25f;
					const bool pressed = isPressed(Action::VIEW, (int)View::EXTRAS - 1);
					const Recti& rect = EXTRAS_BUTTON_RECT;
					if (!begin(UPPER, rect, (blink ? 1 : 0) + (signals > 0 ? 2 : 0) + (pressed ? 4 : 0)))
						return;
					mDraw.drawPanel(rect, theme().mLine, pressed ? 256 : 70, 6);
					// One little tile for each thing in there
					const uint32 colors[4] = { RADAR_COLOR, RADIO_COLOR, PHOTOS_COLOR, REPORT_COLOR };
					for (int k = 0; k < 4; ++k)
						mDraw.fill(Recti(rect.x + 8 + (k & 1) * 7, rect.y + 6 + (k >> 1) * 7 + (pressed ? 1 : 0), 6, 6), colors[k]);
					mDraw.drawLabel(Recti(rect.x + 24, rect.y + (pressed ? 1 : 0), rect.width - 28, rect.height), "EXTRAS", rgb(0xffffff));
					if (signals > 0)
						drawLamp(rect, blink);
				}

				// A large one, with what it does below its name
				void drawExtra(const Recti& rect, const char* name, const std::string& hint, uint32 neon, bool pressed, bool available = true)
				{
					const uint32 color = available ? neon : mix(neon, rgb(0x505868), 190);
					const int y = pressed ? 1 : 0;
					mDraw.drawPanel(rect, color, pressed ? 256 : available ? 60 : 20, 8);
					mDraw.drawText(global::mOxyfontRegular, Recti(rect.x + 34, rect.y + 8 + y, rect.width - 40, 14), name, 4, available ? rgb(0xffffff) : rgb(0xb0b8c8));
					mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 34, rect.y + 28 + y, rect.width - 40, 10), hint, 4, mix(color, rgb(0xffffff), 170));
				}

				void drawExtras()
				{
					drawStatus(Recti(6, 29, 308, 15), "What else the Gear can do");
					const int signals = badniks::getSignalsLeft();
					const bool hasRadar = ringbank::has(Upgrade::BADNIK_RADAR);
					const bool hasRadio = ringbank::has(Upgrade::RADIO);
					const bool playing = hasRadio && radio::isPlaying();
					const bool blink = hasRadar && (signals > 0) && std::fmod(mTime, 1.6f) < 0.25f;
					const int note = playing ? (int)(mTime * 6.0f) % 4 : 0;
					static const char* const FOR_SALE = "Buy it in the RING BANK";
					if (begin(UPPER, RADAR_BUTTON_RECT, (uint64)(blink ? 1 : 0) + (hasRadar ? 2 : 0) + (uint64)signals * 4 + getPressedHash(Action::VIEW, Action::VIEW)))
					{
						const bool pressed = isPressed(Action::VIEW, (int)View::RADAR - 1);
						drawExtra(RADAR_BUTTON_RECT, "RADAR", !hasRadar ? std::string(FOR_SALE) : (signals > 0) ? (std::to_string(signals) + ((signals == 1) ? " badnik" : " badniks") + " to catch!") : std::string("Catch badniks, get a pet"), RADAR_COLOR, pressed, hasRadar);
						mDraw.drawIcon(hasRadar ? Icon::UPGRADE_RADAR : Icon::LOCK, RADAR_BUTTON_RECT.x + 10, RADAR_BUTTON_RECT.y + 15 + (pressed ? 1 : 0));
						if (hasRadar && signals > 0)
							drawLamp(RADAR_BUTTON_RECT, blink);
					}
					if (begin(MIDDLE, RADIO_BUTTON_RECT, (uint64)note + (hasRadio ? 4 : 0) + (playing ? 8 : 0) + getPressedHash(Action::VIEW, Action::VIEW)))
					{
						const bool pressed = isPressed(Action::VIEW, (int)View::RADIO - 1);
						drawExtra(RADIO_BUTTON_RECT, "RADIO", !hasRadio ? std::string(FOR_SALE) : playing ? std::string("On air") : std::string("Music while you play"), RADIO_COLOR, pressed, hasRadio);
						if (playing)
						{
							// Instead of the picture
							static const int HEIGHTS[4][3] = { { 3, 8, 5 }, { 7, 4, 9 }, { 5, 9, 3 }, { 9, 6, 7 } };
							for (int k = 0; k < 3; ++k)
								mDraw.fill(Recti(RADIO_BUTTON_RECT.x + 12 + k * 4, RADIO_BUTTON_RECT.y + 28 - HEIGHTS[note][k], 3, HEIGHTS[note][k]), rgb(0xffe060));
						}
						else
							mDraw.drawIcon(hasRadio ? Icon::UPGRADE_RADIO : Icon::LOCK, RADIO_BUTTON_RECT.x + 10, RADIO_BUTTON_RECT.y + 15 + (pressed ? 1 : 0));
					}
					if (begin(LOWER, PHOTOS_BUTTON_RECT, 1 + getPressedHash(Action::VIEW, Action::VIEW)))
					{
						const bool pressed = isPressed(Action::VIEW, (int)View::PHOTOS - 1);
						drawExtra(PHOTOS_BUTTON_RECT, "PHOTOS", "Get them on your phone", PHOTOS_COLOR, pressed);
						drawCamera(PHOTOS_BUTTON_RECT.x + 10, PHOTOS_BUTTON_RECT.y + 15 + (pressed ? 1 : 0), pressed);
					}
					if (begin(SIDE, THEME_RECT, (uint64)mTheme + getPressedHash(Action::THEME, Action::THEME)))
					{
						const bool pressed = isPressed(Action::THEME);
						drawExtra(THEME_RECT, "COLORS", theme().mName, theme().mLine, pressed);
						const uint32 neons[3] = { theme().mFriends, theme().mRace, theme().mLog };
						for (int k = 0; k < 3; ++k)
							mDraw.drawHexagon((float)(THEME_RECT.x + 11 + k * 7), (float)(THEME_RECT.y + ((k == 1) ? 28 : 19) + (pressed ? 1 : 0)), 5.0f, neons[k], 256, true);
					}
					const bool pressed = isPressed(Action::OPEN_REPORT);
					if (begin(BOTTOM, EXTRAS_REPORT_RECT, pressed ? 2 : 1))
					{
						drawExtra(EXTRAS_REPORT_RECT, "REPORT A BUG", "Something's broken? Send a photo and a clip of it", REPORT_COLOR, pressed);
						drawLadybug(EXTRAS_REPORT_RECT.x + 10, EXTRAS_REPORT_RECT.y + 15 + (pressed ? 1 : 0));
					}
					drawBack();
				}

				static std::string describeNearby(int count)
				{
					const bool isOnline = friends::isOnline();
					if (isOnline && online::getState() != online::State::CONNECTED)
						return online::getStatus();
					const std::string where = isOnline ? " online" : " nearby";
					return (count == 0) ? ("Nobody" + where + " yet") : (count == 1) ? ("1 friend" + where) : (std::to_string(count) + " friends" + where);
				}

				// Of the size of the icons
				void drawCamera(int x, int y, bool flash)
				{
					const uint32 dark = rgb(0x182030);
					const uint32 body = rgb(0xd8e0ec);
					mDraw.fill(Recti(x + 4, y + 2, 8, 3), dark);
					mDraw.fill(Recti(x, y + 4, 16, 11), dark);
					mDraw.fill(Recti(x + 5, y + 3, 6, 2), body);
					mDraw.fill(Recti(x + 1, y + 5, 14, 9), body);
					mDraw.fill(Recti(x + 1, y + 11, 14, 3), rgb(0x98a4b8));
					mDraw.drawDisc((float)x + 7.5f, (float)y + 9.0f, 4.4f, dark);
					mDraw.drawDisc((float)x + 7.5f, (float)y + 9.0f, 3.2f, PHOTOS_COLOR);
					mDraw.fill(Recti(x + 6, y + 7, 2, 2), rgb(0xffffff));
					mDraw.fill(Recti(x + 12, y + 6, 2, 2), flash ? rgb(0xffffff) : rgb(0xffc828));
				}

				void drawFlickbookButton()
				{
					const int news = flickbook::get().countUnread() + flickbook::get().countNews();
					const bool pressed = isPressed(Action::VIEW, (int)View::FLICKBOOK - 1);
					if (!begin(BADGES, FLICKBOOK_BUTTON_RECT, (uint64)std::min(news, 10) * 2 + (pressed ? 1 : 0)))
						return;
					const Recti& rect = FLICKBOOK_BUTTON_RECT;
					mDraw.drawPanel(rect, FLICKBOOK_COLOR, pressed ? 256 : 70, 6);
					uint32 bird[16 * 16];
					flickbookart::paint((uint32_t*)bird, 16, flickbook::FLICKY);
					mDraw.drawPicture(bird, 16, rect.x + 4, rect.y + (pressed ? 5 : 4));
					mDraw.drawLabel(Recti(rect.x + 19, rect.y + (pressed ? 1 : 0), rect.width - 20, rect.height), "FLICKBOOK", rgb(0xffffff));
					if (news > 0)
					{
						mDraw.drawDisc((float)(rect.x + 16), (float)(rect.y + 6), 6.0f, rgb(0xff3050));
						mDraw.drawLabel(Recti(rect.x + 9, rect.y, 15, 13), (news > 9) ? "!" : std::to_string(news), rgb(0xffffff));
					}
				}

				void drawFlickbook()
				{
					const bool everything = (mShown[LIST] == 0);
					mShown[LIST] = 1;
					Recti area;
					if (mFlickbook.draw(mDraw, everything, area))
					{
						mShown[BACK] = 0;
						join(mArea, area);
					}
					drawBack();
				}

				// ----- Photos -----

				void drawPhotos(bool animate)
				{
					const photoshare::State state = photoshare::getState();
					const std::string address = photoshare::getAddress();
					const int dots = (state == photoshare::State::CONNECTING) ? (1 + (int)(mTime * 2.0f) % 3) : 0;
					if (begin(LIST, CODE_RECT, (uint64)state * 10 + (uint64)dots + rmx::getMurmur2_64(address)))
					{
						if (address.empty())
						{
							mDraw.drawPanel(CODE_RECT, PHOTOS_COLOR, 24, 8);
							drawCamera(CODE_RECT.x + 65, CODE_RECT.y + 44, false);
							const std::string text = (state == photoshare::State::IN_USE) ? std::string("Not now") : ("Connecting" + std::string((size_t)std::max(dots, 1), '.'));
							mDraw.drawText(global::mOxyfontSmall, Recti(CODE_RECT.x, CODE_RECT.y + 72, CODE_RECT.width, 12), text, 5, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(CODE_RECT.x, CODE_RECT.y + 88, CODE_RECT.width, 10), (state == photoshare::State::IN_USE) ? "The wireless is busy" : "The 3DS needs Wi-Fi", 5, rgb(0xa8b4c8));
						}
						else
						{
							// Squares as large as they get, with the white edge that phones need
							const qrcode::Code code = qrcode::encode(address);
							const int scale = std::max((CODE_RECT.width - 2) / (std::max(code.mSize, 1) + 8), 1);
							const int size = (code.mSize + 8) * scale;
							const int left = CODE_RECT.x + (CODE_RECT.width - size) / 2;
							const int top = CODE_RECT.y + (CODE_RECT.height - size) / 2;
							mDraw.fill(Recti(left, top, size, size), rgb(0xffffff));
							for (int y = 0; y < code.mSize; ++y)
							{
								for (int x = 0; x < code.mSize; ++x)
								{
									if (code.get(x, y))
										mDraw.fill(Recti(left + (x + 4) * scale, top + (y + 4) * scale, scale, scale), rgb(0x000000));
								}
							}
						}
					}

					const screenshot::Small& small = screenshot::getLatest();
					if (begin(SIDE, PHOTO_RECT, (uint64)small.mNumber + 1))
					{
						mDraw.drawPanel(PHOTO_RECT, PHOTOS_COLOR, 24, 8);
						if (small.mNumber == 0)
						{
							drawCamera(PHOTO_RECT.x + 70, PHOTO_RECT.y + 26, true);
							static const char* const LINES[5] = { "Press L + R anywhere in", "the game to take a photo", "of both screens!", "They're here afterwards,", "with all the older ones." };
							for (int k = 0; k < 5; ++k)
								mDraw.drawText(global::mOxyfontTiny, Recti(PHOTO_RECT.x, PHOTO_RECT.y + 56 + k * 12 + ((k >= 3) ? 6 : 0), PHOTO_RECT.width, 10), LINES[k], 5, (k >= 3) ? rgb(0xa8b4c8) : rgb(0xffffff));
						}
						else
						{
							const int left = PHOTO_RECT.x + (PHOTO_RECT.width - small.mWidth) / 2;
							const int top = PHOTO_RECT.y + 6;
							mDraw.fill(Recti(left - 2, top - 2, small.mWidth + 4, small.mHeight + 4), rgb(0xffffff));
							for (int y = 0; y < small.mHeight; ++y)
							{
								for (int x = 0; x < small.mWidth; ++x)
									mDraw.fill(Recti(left + x, top + y, 1, 1), rgb(small.mPixels[(size_t)(y * small.mWidth + x)]));
							}
							mDraw.drawText(global::mOxyfontTiny, Recti(PHOTO_RECT.x, PHOTO_RECT.y + PHOTO_RECT.height - 13, PHOTO_RECT.width, 10), "The newest one", 5, rgb(0xffffff));
						}
					}

					const int sent = photoshare::getNumSent();
					const bool canTake = features::isOn(features::Feature::SCREENSHOTS);
					drawStatus(RACE_STATUS_RECT, (state == photoshare::State::IN_USE) ? std::string("Local wireless and Wi-Fi don't go together. Come back after the round!") :
												 address.empty() ? std::string("Getting into the Wi-Fi. It can take a few seconds.") :
												 (sent > 0) ? std::string("Your phone has them! New ones appear there by themselves.") : std::string("Scan the code with a phone in the same Wi-Fi"));
					if (begin(MIDDLE, ADDRESS_RECT, rmx::getMurmur2_64(address) + (canTake ? 1 : 0)))
					{
						const std::string text = !canTake ? std::string("L + R photos are turned off in the 3DS menu") : address.empty() ? std::string("...") : (address + "  -  only while this is open");
						mDraw.drawText(global::mOxyfontTiny, ADDRESS_RECT, text, 5, canTake ? rgb(0xd8e0f0) : rgb(0xffb0a0));
					}
					const bool pressed = isPressed(Action::OPEN_REPORT);
					if (begin(BOTTOM, REPORT_RECT, pressed ? 2 : 1))
					{
						mDraw.drawPanel(REPORT_RECT, REPORT_COLOR, pressed ? 256 : 70, 8);
						drawLadybug(REPORT_RECT.x + 12, REPORT_RECT.y + (pressed ? 8 : 7));
						mDraw.drawText(global::mOxyfontSmall, Recti(REPORT_RECT.x + 30, REPORT_RECT.y + (pressed ? 4 : 3), REPORT_RECT.width - 36, 12), "REPORT A BUG", 5, rgb(0xffffff));
						mDraw.drawText(global::mOxyfontTiny, Recti(REPORT_RECT.x + 30, REPORT_RECT.y + (pressed ? 18 : 17), REPORT_RECT.width - 36, 10), "Send a photo and a clip of it", 5, rgb(0xffd0d4));
					}
					drawBack();
				}

				void drawLadybug(int x, int y)
				{
					static const char* const ROWS[14] =
					{
						"...k......k...",
						"....k....k....",
						".....kkkk.....",
						"....kkwkwk....",
						"...kkkkkkkk...",
						"..krrrkkrrrk..",
						".krhrrkkrrrrk.",
						".khrkkrrkkrrk.",
						"krrrkkrrkkrrrk",
						"krrrrrkkrrrrdk",
						"krkkrrkkrrkkdk",
						".kkkrrkkrrkkk.",
						"..kddrkkrddk..",
						"...kkkkkkkk..."
					};
					for (int row = 0; row < 14; ++row)
					{
						for (int k = 0; k < 14; ++k)
						{
							const char c = ROWS[row][k];
							if (c != '.')
								mDraw.fill(Recti(x + k, y + row, 1, 1), (c == 'k') ? rgb(0x181020) : (c == 'r') ? rgb(0xf02838) : (c == 'd') ? rgb(0xa81028) : (c == 'h') ? rgb(0xff9090) : rgb(0xffffff));
						}
					}
				}

				void drawSwitch(Part part, const Recti& rect, Action action, const std::string& name, const std::string& detail, bool isThere, bool on)
				{
					const bool pressed = isPressed(action);
					if (!begin(part, rect, rmx::getMurmur2_64(detail) + (isThere ? 1 : 0) + (on ? 2 : 0) + (pressed ? 4 : 0)))
						return;
					const uint32 neon = isThere ? rgb(0x40e080) : rgb(0x687088);
					mDraw.drawPanel(rect, neon, pressed ? 256 : (isThere && on) ? 80 : 12, 6);
					mDraw.fill(Recti(rect.x + 7, rect.y + 7, 10, 10), (isThere && on) ? neon : rgb(0x283040));
					if (isThere && on)
					{
						for (int k = 0; k < 7; ++k)		// A check mark
							mDraw.fill(Recti(rect.x + 9 + k, rect.y + ((k < 2) ? (11 + k) : (14 - k)) + 1, 1, 2), rgb(0xffffff));
					}
					const uint32 color = isThere ? rgb(0xffffff) : rgb(0x98a0b4);
					mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 22, rect.y + 2, rect.width - 24, 10), name, 4, color);
					mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 22, rect.y + 12, rect.width - 24, 10), detail, 4, mix(color, rgb(0x607090), 110));
				}

				void drawReport()
				{
					const bugreport::Page& page = bugreport::getPage();
					const bugreport::State state = bugreport::getState();
					const bool isBusy = (state == bugreport::State::PACKING || state == bugreport::State::SENDING);

					// Once, when it's through
					if (state != mReportState)
					{
						if (state == bugreport::State::SENT)
						{
							mReportText.clear();
							gearsounds::play(Sound::ARRIVED);
						}
						else if (state == bugreport::State::FAILED)
						{
							if (bugreport::isKept())
								mReportText.clear();		// It's in there, so nobody sends it twice
							gearsounds::play(Sound::REFUSED);
						}
						mReportState = state;
						mStatusTime = 0.0f;
					}

					// The photo
					const int numPhotos = (int)page.mPhotos.size();
					if (begin(SIDE, REPORT_PHOTO_RECT, (uint64)(page.mSmall.mNumber * 1000 + page.mIndex) * 100000 + (uint64)numPhotos * 10 + (page.mIsReady ? 1 : 0) + getPressedHash(Action::PREVIOUS_PHOTO, Action::NEXT_PHOTO)))
					{
						const Recti& rect = REPORT_PHOTO_RECT;
						mDraw.drawPanel(rect, PHOTOS_COLOR, 24, 8);
						const screenshot::Small& small = page.mSmall;
						const bool isNone = (page.mIsReady && page.mIndex >= numPhotos);
						if (small.mWidth > 0 && !isNone)
						{
							const int left = rect.x + (rect.width - small.mWidth) / 2;
							const int top = rect.y + 4 + (120 - small.mHeight) / 2;
							for (int y = 0; y < small.mHeight; ++y)
							{
								for (int x = 0; x < small.mWidth; ++x)
									mDraw.fill(Recti(left + x, top + y, 1, 1), rgb(small.mPixels[(size_t)(y * small.mWidth + x)]));
							}
						}
						else
						{
							drawCamera(rect.x + 50, rect.y + 34, false);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 60, rect.width, 10), isNone ? "No photo" : "One moment...", 5, rgb(0xffffff));
							if (isNone)
							{
								mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 78, rect.width, 10), "L + R takes one, at", 5, rgb(0xa8b4c8));
								mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 89, rect.width, 10), "the moment it happens", 5, rgb(0xa8b4c8));
							}
						}
						const int centerY = PREVIOUS_PHOTO_RECT.y + 11;
						if (page.mIndex > 0)
							mDraw.drawArrow(rect.x + 16, centerY, false, isPressed(Action::PREVIOUS_PHOTO) ? rgb(0xffffff) : PHOTOS_COLOR);
						if (page.mIndex < numPhotos)
							mDraw.drawArrow(rect.x + rect.width - 17, centerY, true, isPressed(Action::NEXT_PHOTO) ? rgb(0xffffff) : PHOTOS_COLOR);
						if (page.mIsReady && page.mIndex < numPhotos)
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 28, centerY - 5, rect.width - 56, 10), std::to_string(page.mIndex + 1) + " of " + std::to_string(numPhotos), 5, rgb(0xffffff));
					}

					// What they write
					const bool textPressed = isPressed(Action::REPORT_TEXT);
					if (begin(UPPER, REPORT_TEXT_RECT, rmx::getMurmur2_64(mReportText) + (textPressed ? 1 : 0)))
					{
						const Recti& rect = REPORT_TEXT_RECT;
						mDraw.drawPanel(rect, REPORT_COLOR, textPressed ? 160 : 24, 8);
						if (mReportText.empty())
						{
							drawLadybug(rect.x + rect.width / 2 - 7, rect.y + 12);
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 34, rect.width, 12), "What went wrong?", 5, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 52, rect.width, 10), "Tap here to write it down, and", 5, rgb(0xa8b4c8));
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 63, rect.width, 10), "what you did right before that", 5, rgb(0xa8b4c8));
						}
						else
						{
							const std::vector<std::string> rows = wrapText(gamebanana::toDisplayText(mReportText), rect.width - 18, 7);
							for (size_t k = 0; k < rows.size(); ++k)
								mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 9, rect.y + 6 + (int)k * 12, rect.width - 18, 10), rows[k], 4, rgb(0xffffff));
						}
					}

					const int seconds = (page.mClipMilliseconds + 500) / 1000;
					drawSwitch(MIDDLE, WITH_CLIP_RECT, Action::WITH_CLIP, "Clip", (seconds > 0) ? (std::to_string(seconds) + " seconds") : std::string("None here"), seconds > 0, mReportWithClip);
					drawSwitch(LOWER, WITH_LOG_RECT, Action::WITH_LOG, "Game log", "Its last steps", true, mReportWithLog);
					if (begin(LIST, REPORT_NOTE_RECT, 1))
					{
						mDraw.drawText(global::mOxyfontTiny, Recti(REPORT_NOTE_RECT.x, REPORT_NOTE_RECT.y + 1, REPORT_NOTE_RECT.width, 10), "Goes to those who fix the bugs, with", 5, rgb(0xa8b4c8));
						mDraw.drawText(global::mOxyfontTiny, Recti(REPORT_NOTE_RECT.x, REPORT_NOTE_RECT.y + 12, REPORT_NOTE_RECT.width, 10), "your level and mods. No names.", 5, rgb(0xa8b4c8));
					}

					const int percent = (int)(bugreport::getProgress() * 100.0f);
					std::string status = (state == bugreport::State::PACKING) ? std::string("Packing it up...") : (state == bugreport::State::SENDING) ? ("On its way... " + std::to_string(percent) + "%") : bugreport::getMessage();
					if (bugreport::isAskingAboutPhoto())
						status = "It's through, thank you! Delete the photo from the SD card?";
					else if (bugreport::isKept())
						status += " It's kept for later.";
					else if (status.empty())
						status = (photoshare::getState() == photoshare::State::IN_USE) ? "The wireless is busy. Come back after the round!" : (page.mNumWaiting > 0) ? "There's one that didn't get through yet." : "Nothing is sent before you press SEND.";
					drawStatus(RACE_STATUS_RECT, status);

					const bool hasWaiting = (page.mNumWaiting > 0);
					const bool pressed = isPressed(Action::SEND_REPORT);
					const bool isReady = !isBusy && !mReportText.empty();
					if (bugreport::isAskingAboutPhoto())
					{
						const bool deletePressed = isPressed(Action::DELETE_SENT_PHOTO), keepPressed = isPressed(Action::KEEP_SENT_PHOTO);
						if (begin(BOTTOM, REPORT_RECT, 0x5e470000 + (deletePressed ? 1 : 0) + (keepPressed ? 2 : 0)))
						{
							mDraw.drawPanel(SEND_REPORT_RECT, REPORT_COLOR, deletePressed ? 256 : 110, 8);
							mDraw.drawText(global::mOxyfontRegular, Recti(SEND_REPORT_RECT.x, SEND_REPORT_RECT.y + (deletePressed ? 7 : 6), SEND_REPORT_RECT.width, 18), "DELETE PHOTO", 5, rgb(0xffffff));
							mDraw.drawPanel(SEND_AGAIN_RECT, GOLD_COLOR, keepPressed ? 256 : 70, 8);
							mDraw.drawText(global::mOxyfontRegular, Recti(SEND_AGAIN_RECT.x, SEND_AGAIN_RECT.y + (keepPressed ? 7 : 6), SEND_AGAIN_RECT.width, 18), "KEEP", 5, rgb(0xffffff));
						}
					}
					else if (begin(BOTTOM, REPORT_RECT, (uint64)percent * 100 + (uint64)page.mNumWaiting * 100000 + (isBusy ? 1 : 0) + (isReady ? 2 : 0) + (pressed ? 4 : 0) + (isPressed(Action::SEND_AGAIN) ? 8 : 0)))
					{
						const Recti& rect = hasWaiting ? SEND_REPORT_RECT : REPORT_RECT;
						mDraw.drawPanel(rect, REPORT_COLOR, pressed ? 256 : isReady ? 110 : 20, 8);
						if (isBusy)
						{
							const int width = rect.width - 24;
							mDraw.fill(Recti(rect.x + 12, rect.y + 11, width, 8), rgb(0x04060c));
							mDraw.fill(Recti(rect.x + 12, rect.y + 11, width * percent / 100, 8), REPORT_COLOR);
						}
						else
						{
							mDraw.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + (pressed ? 7 : 6), rect.width, 18), "SEND", 5, isReady ? rgb(0xffffff) : rgb(0x98a0b4));
						}
						if (hasWaiting)
						{
							const bool againPressed = isPressed(Action::SEND_AGAIN);
							mDraw.drawPanel(SEND_AGAIN_RECT, GOLD_COLOR, againPressed ? 256 : isBusy ? 20 : 70, 8);
							mDraw.drawText(global::mOxyfontTiny, Recti(SEND_AGAIN_RECT.x, SEND_AGAIN_RECT.y + 5, SEND_AGAIN_RECT.width, 10), "SEND AGAIN", 5, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(SEND_AGAIN_RECT.x, SEND_AGAIN_RECT.y + 16, SEND_AGAIN_RECT.width, 10), std::to_string(page.mNumWaiting) + " waiting", 5, rgb(0xffe8b0));
						}
					}
					drawBack();
				}

				// In the corner of a button, when there's something to get
				void drawLamp(const Recti& rect, bool lit, bool isLeft = false)
				{
					const float x = (float)(isLeft ? (rect.x + 7) : (rect.x + rect.width - 8));
					mDraw.drawDisc(x, (float)(rect.y + 7), 4.6f, rgb(0x04060c));
					mDraw.drawDisc(x, (float)(rect.y + 7), 3.4f, lit ? rgb(0xffe060) : rgb(0x806010));
				}

				void drawBankButton()
				{
					uint64_t rings = 0;
					uint64_t size = 1;
					ringbank::get().getLevel(ringbank::getOwnRings(), rings, size);
					const bool full = (rings >= size);
					const bool pressed = isPressed(Action::VIEW, (int)View::BANK - 1);
					const int width = BANK_RECT.width - 28;
					const int filled = (int)(rings * (uint64)width / size);
					const bool blink = full && std::fmod(mTime, 0.6f) < 0.3f;
					const bool alarm = isAlarm() || isRaid();
					const bool heist = !alarm && (ringbank::isAnyHeistOpen() || ringbank::isDailyOpen());
					const bool lamp = (heist || alarm) && std::fmod(mTime, 1.0f) < 0.5f;
					if (!begin(SIDE, BANK_RECT, (uint64)filled + (pressed ? 1000 : 0) + (blink ? 2000 : 0) + (full ? 4000 : 0) + (heist ? 8000 : 0) + (lamp ? 16000 : 0) + (alarm ? 32000 : 0)))
						return;
					mDraw.drawPanel(BANK_RECT, alarm ? rgb(0xff3020) : GOLD_COLOR, (pressed || (alarm && lamp)) ? 256 : blink ? 200 : 50, 6);
					mDraw.drawIcon(Icon::RINGS, BANK_RECT.x + 4, BANK_RECT.y + (pressed ? 5 : 4));
					mDraw.drawLabel(Recti(BANK_RECT.x + 21, BANK_RECT.y + (pressed ? 1 : 0), width, BANK_RECT.height - 5), alarm ? "HELP!" : full ? "FULL!" : "RING BANK", rgb(0xffffff));
					mDraw.fill(Recti(BANK_RECT.x + 21, BANK_RECT.y + BANK_RECT.height - 7, width, 3), rgb(0x04060c));
					mDraw.fill(Recti(BANK_RECT.x + 21, BANK_RECT.y + BANK_RECT.height - 7, filled, 3), GOLD_COLOR);
					if (heist)
						drawLamp(BANK_RECT, lamp, true);
				}

				// ----- Friend codes -----

				void drawCodes()
				{
					const online::Code code = online::getMyCode();
					if (begin(UPPER, MY_CODE_RECT, code))
					{
						mDraw.drawPanel(MY_CODE_RECT, rgb(0x48b0ff), 40, 8);
						mDraw.drawText(global::mOxyfontTiny, Recti(MY_CODE_RECT.x, MY_CODE_RECT.y + 5, MY_CODE_RECT.width, 10), "Your friend code. Send it to your friends!", 5, rgb(0xb8dcff));
						mDraw.drawText(global::mOxyfontRegular, Recti(MY_CODE_RECT.x, MY_CODE_RECT.y + 17, MY_CODE_RECT.width, 18), (code == 0) ? std::string("---") : online::formatCode(code), 5, rgb(0xffffff));
					}

					// Names come in while it's shown
					if (mTime > mContactsTime + 1.0f || mTime < mContactsTime)
					{
						mContactsTime = mTime;
						mContacts = online::getContacts();
					}
					uint64 hash = getPressedHash(Action::CONTACT, Action::CONTACT) + (uint64)(mArmed + 1) * 31;
					for (const online::Contact& contact : mContacts)
						hash = (hash * 31 + contact.mCode) * 31 + rmx::getMurmur2_64(contact.mName) + (online::isThere(contact.mId) ? 1 : 0);
					if (begin(LIST, CONTACTS_RECT, hash))
					{
						for (int k = 0; k < (int)online::MAX_CONTACTS; ++k)
						{
							const Recti rect = getContactRect(k);
							if (k >= (int)mContacts.size())
							{
								mDraw.drawPanel(rect, mix(theme().mLine, rgb(0x303848), 200), 6, 5);
								continue;
							}
							const online::Contact& contact = mContacts[k];
							const bool isThere = online::isThere(contact.mId);
							mDraw.drawPanel(rect, (mArmed == ARMED_CONTACT + k) ? WARNING_COLOR : theme().mFriends, isPressed(Action::CONTACT, k) ? 200 : (mArmed == ARMED_CONTACT + k) ? 120 : 30, 5);
							mDraw.drawDisc((float)(rect.x + 11), (float)(rect.y + 12), 4.0f, rgb(0x04060c));
							mDraw.drawDisc((float)(rect.x + 11), (float)(rect.y + 12), 2.8f, isThere ? rgb(0x40f080) : contact.mName.empty() ? rgb(0xffc020) : rgb(0x606880));
							const std::string first = contact.mName.empty() ? online::formatCode(contact.mCode) : contact.mName;
							const std::string second = contact.mName.empty() ? "Hasn't been there yet" : isThere ? "Online" : "Offline";
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 20, rect.y + 1, rect.width - 26, 12), fitText(global::mOxyfontSmall, first, rect.width - 26), 1, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 20, rect.y + 13, rect.width - 26, 9), second, 1, isThere ? rgb(0x80ffa0) : rgb(0x98a0b8));
						}
					}
					drawStatus(RACE_STATUS_RECT, online::getStatus());
					if (begin(BOTTOM, INVITE_RECT, getPressedHash(Action::OPEN_KEYPAD, Action::OPEN_KEYPAD)))
						drawTextButton(INVITE_RECT, "ADD A FRIEND", rgb(0x48b0ff), isPressed(Action::OPEN_KEYPAD));
					drawBack();
				}

				void drawKeypad()
				{
					const bool blink = mTyped.length() < online::CODE_LENGTH && std::fmod(mTime, 0.8f) < 0.4f;
					const bool correct = (online::parseCode(mTyped) != 0);
					const uint32 blue = rgb(0x48b0ff);
					const Recti rect(MY_CODE_RECT.x, MY_CODE_RECT.y, MY_CODE_RECT.width, 29);
					if (begin(UPPER, rect, rmx::getMurmur2_64(mTyped) + (blink ? 1 : 0)))
					{
						const bool wrong = (mTyped.length() == online::CODE_LENGTH && !correct);
						mDraw.drawPanel(rect, correct ? rgb(0x40f080) : wrong ? WARNING_COLOR : blue, 40, 8);
						for (int k = 0; k < (int)online::CODE_LENGTH; ++k)
						{
							// In three groups
							const Recti cell(rect.x + 26 + k * 20 + (k / 4) * 10, rect.y + 4, 18, 18);
							if (k < (int)mTyped.length())
								mDraw.drawText(global::mOxyfontRegular, cell, mTyped.substr(k, 1), 5, rgb(0xffffff));
							const bool next = (k == (int)mTyped.length());
							mDraw.fill(Recti(cell.x + 2, rect.y + 23, 14, 2), (next && blink) ? rgb(0xffffff) : mix(rgb(0x04060c), blue, 150));
						}
					}
					if (begin(MIDDLE, KEYS_RECT, getPressedHash(Action::KEY, Action::KEY)))
					{
						for (int k = 0; k < 32; ++k)
						{
							const Recti key = getKeyRect(k);
							const bool pressed = isPressed(Action::KEY, k);
							mDraw.drawPanel(key, (k < 10) ? blue : theme().mFriends, pressed ? 256 : 46, 5);
							mDraw.drawLabel(Recti(key.x, key.y + (pressed ? 1 : 0), key.width, key.height), std::string(1, online::getLetter(k)), rgb(0xffffff));
						}
					}
					drawStatus(RACE_STATUS_RECT, correct ? "That's a real one. Tap ADD!" : "Enter your friend's code");
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::DELETE_KEY, Action::ENTER) + (correct ? 1 : 0) + (mTyped.empty() ? 2 : 0)))
					{
						drawTextButton(ACCEPT_RECT, "DELETE", rgb(0xffa030), isPressed(Action::DELETE_KEY), !mTyped.empty());
						drawTextButton(DECLINE_RECT, "ADD", rgb(0x40f080), isPressed(Action::ENTER), correct);
					}
					drawBack();
				}

				// ----- Friends -----

				void drawFriends(bool animate)
				{
					drawList();
					const uint64 target = getGiftTarget();
					drawEmotes();
					drawGifts(target);
					if (isShowingQueue())
						drawQueue();
					else if (animate)
						drawRadar();
					const int nearby = countNearby();
					const Friend* other = findFriend(mSelected);
					drawStatus(Recti(6, 152, 308, 15), (friends::getVisibility() == Visibility::OFF) ? std::string("The Gear is off") : (nullptr != other) ? ("Everything goes to " + other->mNote.mName) :
													   (describeNearby(nearby) + ((nearby > 1) ? ". Tap one to choose who gets it" : "")));
					if (friends::isOnline())
					{
						if (begin(SIDE, RACE_THEM_RECT, 5 + getPressedHash(Action::OPEN_CODES, Action::OPEN_CODES)))
							drawTextButton(RACE_THEM_RECT, "CODES", rgb(0x48b0ff), isPressed(Action::OPEN_CODES));
					}
					else if (begin(SIDE, RACE_THEM_RECT, getPressedHash(Action::RACE_THEM, Action::RACE_THEM)))
					{
						const bool pressed = isPressed(Action::RACE_THEM);
						mDraw.drawPanel(RACE_THEM_RECT, theme().mRace, pressed ? 256 : 90, 7);
						mDraw.drawIcon(Icon::RACE, RACE_THEM_RECT.x + 9, RACE_THEM_RECT.y + 6);
						mDraw.drawLabel(Recti(RACE_THEM_RECT.x + 25, RACE_THEM_RECT.y + (pressed ? 1 : 0), RACE_THEM_RECT.width - 30, RACE_THEM_RECT.height), "RACE", rgb(0xffffff));
					}
					drawBack();
				}

				// ----- The player's pranks, on their way -----

				inline bool isShowingQueue() const  { return mPrankRow > 0 && !gSentPranks.empty(); }		// Instead of the radar, while choosing pranks

				void addSentPrank(uint8 prank, uint64 to, uint8 job = 0)
				{
					SentPrank sent;
					sent.mPrank = prank;
					sent.mJob = job;
					sent.mTo = to;
					sent.mName = getNameOf(to);
					sent.mSince = friends::getTime();
					gSentPranks.push_back(sent);
				}

				void drawQueue()
				{
					typedef SentPrank::State State;
					const int MAX_SHOWN = 3;
					const int dots = (int)(mTime * 2.0f) % 4;
					uint64 hash = gSentPranks.size();
					bool flying = false;
					for (const SentPrank& sent : gSentPranks)
					{
						hash = hash * 31 + rmx::getMurmur2_64(sent.mName) + (uint64)sent.mPrank * 101 + (uint64)sent.mJob * 503 + (uint64)sent.mState * 1009;
						flying = flying || (sent.mState == State::FLYING);
					}
					const bool pressed = isPressed(Action::CANCEL_PRANKS, 0);
					if (!begin(UPPER, RADAR_RECT, hash * 62 + (flying ? dots * 2 : 0) + (pressed ? 1 : 0)))
						return;
					const uint32 neon = rgb(0xf04838);
					mDraw.drawPanel(RADAR_RECT, neon, 24, 8);
					const int more = (int)gSentPranks.size() - MAX_SHOWN;
					mDraw.drawText(global::mOxyfontTiny, Recti(RADAR_RECT.x, RADAR_RECT.y + 3, RADAR_RECT.width, 11), (more > 0) ? ("ON THE WAY  (+" + std::to_string(more) + ")") : std::string("ON THE WAY"), 5, mix(neon, rgb(0xffffff), 150));
					for (int k = 0; k < std::min((int)gSentPranks.size(), MAX_SHOWN); ++k)
					{
						const SentPrank& sent = gSentPranks[k];
						const int y = RADAR_RECT.y + 15 + k * 25;
						mDraw.fill(Recti(RADAR_RECT.x + 6, y, RADAR_RECT.width - 12, 1), mix(rgb(0x000000), neon, 90));
						const bool golden = friends::isGolden(sent.mPrank, sent.mJob);
						if (golden)
							mDraw.drawPanel(Recti(RADAR_RECT.x + 4, y + 3, 20, 20), rgb(0xffc820), 120, 5);
						mDraw.drawIcon((sent.mPrank == friends::PRANK_WAWARIO && sent.mJob == friends::WAWARIO_BOSS_JOB) ? Icon::PRANK_WAWARIO_BOSS : (sent.mPrank == friends::PRANK_WAWARIO && sent.mJob == friends::WAWARIO_TAXES_JOB) ? Icon::PRANK_WAWARIO_TAXES : (sent.mPrank == friends::PRANK_WAWARIO && sent.mJob == friends::WAWARIO_WINDOW_JOB) ? Icon::PRANK_WAWARIO_WINDOW : (sent.mPrank == friends::PRANK_WAWARIO && sent.mJob == friends::WAWARIO_PIN_JOB) ? Icon::PRANK_WAWARIO_PIN : (sent.mPrank == friends::PRANK_ALARM && sent.mJob == friends::NO_AIR_JOB) ? Icon::PRANK_NO_AIR : (sent.mPrank == friends::PRANK_WAWARIO && sent.mJob == friends::WAWARIO_RING_JOB) ? Icon::PRANK_WAWARIO_RING : (Icon)((int)Icon::PRANK_BOX + sent.mPrank), RADAR_RECT.x + 6, y + 5, (sent.mState == State::DODGED || sent.mState == State::LOST) ? 110 : 256);
						static const char* const TEXTS[] = { "flying", "there! Any second...", "waits for a level", "GOT THEM! Hehe", "they dodged it!", "got lost", "arrived!" };
						const uint32 COLORS[] = { rgb(0xffe060), rgb(0x60e0ff), rgb(0xffa040), rgb(0x60ff90), rgb(0xa0a8b8), rgb(0xff6050), rgb(0x60ff90) };
						std::string text = TEXTS[(int)sent.mState];
						if (sent.mState == State::FLYING)
							text += std::string((size_t)dots, '.');
						const int textX = RADAR_RECT.x + 26;
						const int width = RADAR_RECT.width - 30;
						mDraw.drawText(global::mOxyfontTiny, Recti(textX, y + 3, width, 10), fitText(global::mOxyfontTiny, "To " + sent.mName, width), 1, golden ? rgb(0xffd860) : rgb(0xffffff));
						mDraw.drawText(global::mOxyfontTiny, Recti(textX, y + 13, width, 10), fitText(global::mOxyfontTiny, text, width), 1, COLORS[(int)sent.mState]);
					}
					mDraw.drawPanel(CANCEL_RECT, pressed ? rgb(0xffffff) : neon, pressed ? 120 : 60, 6);
					mDraw.drawText(global::mOxyfontTiny, CANCEL_RECT, flying ? "CANCEL ALL" : "CLEAR LIST", 5, rgb(0xffffff));
				}

				// ----- Robotnik's phone -----

				void callRobotnik(uint64 target, uint8 prank)
				{
					// Nothing goes out before he knows what to do
					mCall = Call();
					mCall.mStep = Call::Step::DIALING;
					mCall.mTarget = target;
					mCall.mPrank = prank;
					mCall.mName = getNameOf(target);
					const Friend* other = findFriend(target);
					mCall.mInLevel = (nullptr != other && (other->mNote.mActivity == Activity::PLAYING || other->mNote.mActivity == Activity::TIME_ATTACK));
					const std::string zone = mCall.mInLevel ? getZoneText(other->mNote.mZone, other->mNote.mAct) : std::string();
					mCall.mPlace = !zone.empty() ? ("in " + zone) : mCall.mInLevel ? std::string("in some level") : std::string("in the menus");
					static const char* const HELLOS[5] = { "WHY are you calling me?! I'm BUSY!", "YOU again?! Who gave you this number?", "WHAT?! I was in the bathtub!", "No, I do NOT want a new phone plan!", "This better be about my PIZZA!" };
					mCall.mLine = HELLOS[friends::getTime() / 100 % 5];
					// The first five are the ones that every build knows
					const bool knowsAll = (nullptr != other && other->mNote.mKnowsMoreJobs);
					const int numKnown = !knowsAll ? (int)pranks::Job::VACUUM : other->mNote.mKnowsMischief ? (int)pranks::Job::_NUM : (int)pranks::Job::STAND_IN;
					mCall.mNumJobs = 0;
					for (int k = 0; k < numKnown; ++k)
					{
						if (k != (int)pranks::Job::STAND_IN)		// Nobody can ask for that one
							mCall.mJobs[mCall.mNumJobs++] = (uint8)k;
					}
					uint32 random = (uint32)(svcGetSystemTick() >> 6);
					const auto roll = [&](int count)  { random = random * 1103515245 + 12345;  return (int)((random >> 16) % (uint32)count); };
					for (int k = mCall.mNumJobs - 1; k > 0 && knowsAll; --k)
						std::swap(mCall.mJobs[k], mCall.mJobs[roll(k + 1)]);
					mCall.mIsStandIn = (knowsAll && prank == friends::PRANK_VISIT && roll(10) == 0);
					if (mCall.mIsStandIn)
						mCall.mLine = "HOHOHO! It is I, uh... EGG MAN! The doctor!";
					gearsounds::play(Sound::DIALING);
					RMX_LOG_INFO("Gear: calling Robotnik about " << mCall.mName << " " << mCall.mPlace);
				}

				void nextCallStep(Call::Step step)
				{
					mCall.mStep = step;
					mCall.mTime = 0.0f;
				}

				// He hears where they are and what to do, and the prank goes out
				void giveJob(uint8 job)
				{
					static const char* const GOODBYES[(int)pranks::Job::_NUM] = { "Everyone will hunt them! For FIVE whole rings!", "Load the airship! They won't know what hit them!", "My finest cage! It even has a doorbell!", "Charge the EGG RAY! And bring my good glasses!", "The CLAW! It lifts emeralds. It lifts PESTS, too!",
						"The EGG-VAC! It cleans up RINGS!", "My speed trap! I even have a little HAT!", "Paint! I'll make them FABULOUS!", "My new SONG! They'll cry! They ALL cry!", "Balloons! They'll never come DOWN!", "DISCO! I still have the moves!",
						"SNOW! I'll bring my long underwear!", "PIZZA! Forty of them! ...Who's paying?", "Fishing! I know just the BAIT!", "STATUES! Of the most handsome man alive!", "I'll send my badniks! I made them MYSELF! Hoho... ho?",
						"I'll need a WHISTLE! And a headband!", "Ice cream! Double scoops! Of DOOM!", "My magic HAT! The rabbit quit, but who needs him!", "SOAP! Finally I have a use for it!", "The REMOTE! It was in the couch ALL ALONG!", "EGGS! I've been sitting on those for WEEKS!" };
					const bool bouncy = (mCall.mPrank == friends::PRANK_BOUNCE);
					const bool sent = friends::sendPrank(mCall.mPrank, mCall.mTarget, job);
					if (sent)
						addSentPrank(mCall.mPrank, mCall.mTarget);
					mCall.mLine = !sent ? "There's nobody there! You're wasting my time!" : bouncy ? "I just had FOUR coffees! Boing! I'm on my way!" : GOODBYES[job];
					if (sent && mCall.mIsStandIn)
						setStatus("Wait... was that really Robotnik?", rgb(0xffe060), 6.0f);
					else if (sent)
						setStatus(mCall.mInLevel ? ("Hehe... he's on his way to " + mCall.mName + ".") : ("He'll wait until " + mCall.mName + " plays a level."), rgb(0xffe060), 6.0f);
					else
						setStatus(mCall.mName + (friends::isOnline() ? " isn't online any more." : " isn't nearby any more."), WARNING_COLOR);
					nextCallStep(Call::Step::GOODBYE);
				}

				void updateCall(float timeElapsed)
				{
					if (mCall.mStep == Call::Step::NONE)
						return;
					const float before = mCall.mTime;
					mCall.mTime += std::min(timeElapsed, 0.1f);
					const auto passes = [&](float time)  { return before < time && mCall.mTime >= time; };
					switch (mCall.mStep)
					{
						case Call::Step::DIALING:
							if (passes(CALL_RINGS))
								gearsounds::play(Sound::RINGING);
							if (passes(CALL_ANSWERED))
							{
								gearsounds::play(Sound::PHONE);
								nextCallStep(Call::Step::HELLO);
							}
							break;

						case Call::Step::HELLO:
							if (passes(2.6f))
							{
								mCall.mLine = mCall.mName + " is " + mCall.mPlace + "!";
								nextCallStep(Call::Step::TELLING);
							}
							break;

						case Call::Step::TELLING:
							if (passes(1.9f))
							{
								// Suddenly he has all the time in the world
								static const char* const REACTIONS[4] = { "...Oh? OHO! Do go on, my friend!", "WAIT. Really?! Hohoho! I'm all ears!", "They ARE?! Forget the bathtub!", "...You have my FULL attention." };
								mCall.mLine = mCall.mIsStandIn ? std::string("Oh, that's nice! I mean... HOW DARE THEY! Grrr!") : REACTIONS[friends::getTime() / 100 % 4];
								nextCallStep(Call::Step::CURIOUS);
							}
							break;

						case Call::Step::CURIOUS:
							if (passes(2.3f))
							{
								if (mCall.mPrank == friends::PRANK_BOUNCE)
									giveJob(0);
								else if (mCall.mIsStandIn)
									giveJob((uint8)pranks::Job::STAND_IN);
								else
								{
									nextCallStep(Call::Step::CHOOSING);
									setStatus("Robotnik: So! How shall we DESTROY them? Hohoho!", rgb(0xffd8b0), CALL_PATIENCE);
								}
							}
							break;

						case Call::Step::CHOOSING:
							if (passes(CALL_PATIENCE))
							{
								mCall.mLine = "Hello? HELLO? Prank calls. How childish!";
								nextCallStep(Call::Step::GOODBYE);
							}
							break;

						case Call::Step::GOODBYE:
							if (passes(2.9f))
							{
								gearsounds::play(Sound::PHONE);
								nextCallStep(Call::Step::OVER);
							}
							break;

						default:
							if (passes(0.7f))
								mCall = Call();
							break;
					}
				}

				void prepareCallPictures()
				{
					// His head three times as big, as seen through the camera of a cheap phone
					const int face = mCall.mIsStandIn ? 2 : (mCall.mStep == Call::Step::CURIOUS) ? 1 : 0;		// With his eyes wide open
					if (!mCallHead.empty() && mCallFace == face)
						return;
					Bitmap head;
					Vec2i origin;
					mCallFace = face;
					mCallHead.create(63, 45, rgb(0x28182c));
					if (mCall.mIsStandIn)
					{
						// Nobody will notice, with that mustache
						const auto put = [&](visitjobs::Picture picture, int fromX, int fromY)
						{
							Bitmap bitmap;
							visitjobs::paint(picture, bitmap);
							for (int y = 0; y < bitmap.getHeight(); ++y)
							{
								for (int x = 0; x < bitmap.getWidth(); ++x)
								{
									if ((bitmap.getPixel(x, y) >> 24) != 0 && fromX + x < 63 && fromY + y < 45)
										mCallHead.setPixel(fromX + x, fromY + y, bitmap.getPixel(x, y));
								}
							}
						};
						put(visitjobs::SPARK, 12, 3);
						put(visitjobs::MUSTACHE, 20, 24);
						return;
					}
					if (!facecam::drawHead(face, head, origin))
						return;
					for (int y = 0; y < 45; ++y)
					{
						for (int x = 0; x < 63; ++x)
						{
							const int fromX = x / 3 - 12 + origin.x;
							const int fromY = y / 3 - 8 + origin.y;
							const uint32 pixel = (fromX >= 0 && fromY >= 0 && fromX < head.getWidth() && fromY < head.getHeight()) ? head.getPixel(fromX, fromY) : 0;
							if ((pixel >> 24) != 0)
								mCallHead.setPixel(x, y, 0xff000000 | pixel);
						}
					}
				}

				void drawCall()
				{
					const float time = mCall.mTime;
					const Call::Step step = mCall.mStep;
					const bool dialing = (step == Call::Step::DIALING);
					const bool over = (step == Call::Step::OVER);
					// The keys, in time with celi's tones
					static const float STARTS[9] = { 0.04f, 0.155f, 0.27f, 0.38f, 0.50f, 0.74f, 0.97f, 1.20f, 1.67f };
					static const float ENDS[9]	 = { 0.14f, 0.23f, 0.35f, 0.46f, 0.58f, 0.81f, 1.09f, 1.62f, 2.09f };
					static const char NUMBER[10] = "124432363";
					int dialed = dialing ? 0 : 9;
					int key = -1;
					for (int k = 0; k < 9 && dialing && time >= STARTS[k]; ++k)
					{
						++dialed;
						key = (time < ENDS[k]) ? (NUMBER[k] - '1') : -1;
					}
					const bool ringing = dialing && time >= CALL_RINGS;
					const bool shake = ringing && ((int)(time * 10.0f) & 1);
					const size_t shown = dialing ? 0 : over ? mCall.mLine.length() : std::min((size_t)(time * 38.0f) + 1, mCall.mLine.length());
					const bool isPlayer = (step == Call::Step::TELLING);
					const int bob = (!isPlayer && !over && shown < mCall.mLine.length()) ? ((int)(time * 8.0f) & 1) : 0;
					const uint64 hash = 0x70e1 + (uint64)step * 1009 + (uint64)dialed * 3 + (uint64)(key + 1) * 101 + (uint64)shown * 10007 + (uint64)bob * 500009 + (uint64)mCall.mFirstJob * 7000003 + (ringing ? 77 : 0) + (shake ? 900007 : 0) + getPressedHash(Action::HANG_UP, Action::JOB);
					if (!begin(LIST, LIST_RECT, hash))
						return;

					const uint32 neon = rgb(0xf04838);
					mDraw.drawPanel(LIST_RECT, neon, 30, 8);
					const Recti screen(LIST_RECT.x + 8, LIST_RECT.y + 7, 106, 20);
					mDraw.fill(Recti(screen.x - 1, screen.y - 1, screen.width + 2, screen.height + 2), mix(rgb(0x000000), neon, 150));
					mDraw.fill(screen, rgb(0x04060c));
					std::string digits(NUMBER, (size_t)dialed);
					digits.resize(9, ' ');
					for (int k = 0; k < 3; ++k)
						mDraw.drawDigits(screen.x + 32 + k * 33, screen.y + 5, digits.substr((size_t)k * 3, 3), rgb(0x40f080));
					mDraw.drawText(global::mOxyfontSmall, Recti(screen.x + screen.width + 4, screen.y, 62, screen.height), over ? "BYE!" : ringing ? "RINGING" : dialing ? "DIALING" : "ON AIR", 5, over ? rgb(0x9098a8) : dialing ? rgb(0xffe060) : rgb(0x40f080));

					if (dialing)
					{
						// What a phone looks like
						for (int k = 0; k < 12; ++k)
						{
							const Recti rect(LIST_RECT.x + 10 + (k % 3) * 30, LIST_RECT.y + 33 + (k / 3) * 20, 28, 18);
							mDraw.drawPanel(rect, (k == key) ? rgb(0xffe060) : theme().mFriends, (k == key) ? 256 : 40, 4);
							static const char* const KEYS[12] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#" };
							mDraw.drawText(global::mOxyfontSmall, rect, KEYS[k], 5, rgb(0xffffff));
						}
						const Recti side(LIST_RECT.x + 104, LIST_RECT.y + 33, 74, 78);
						// That's him, from head to toe. He gets angry when it rings
						const SpriteFrame* photo = getRobotnik(!ringing ? Mood::STANDING : shake ? Mood::FUMING : Mood::MAD);
						if (nullptr != photo)
							drawSprite(mDraw, *photo, side.x + side.width / 2 + (shake ? 1 : 0), side.y + 53 - (photo->mBitmap.getHeight() - photo->mOrigin.y));
						else
							mDraw.drawIcon(Icon::PRANK_VISIT, side.x + side.width / 2 - 16 + (shake ? 2 : 0), side.y + 8, 256, 2);
						mDraw.drawText(global::mOxyfontTiny, Recti(side.x, side.y + 56, side.width, 10), "DR. ROBOTNIK", 5, rgb(0xffffff));
						mDraw.drawText(global::mOxyfontTiny, Recti(side.x, side.y + 67, side.width, 10), "Lair, 2nd floor", 5, rgb(0xb0b8d0));
						return;
					}

					if (step == Call::Step::CHOOSING)
					{
						static const char* const NAMES[(int)pranks::Job::_NUM] = { "PUT A BOUNTY ON THEM!", "BOMB THEM!", "LOCK THEM UP!", "FIRE THE EGG RAY!", "SEND THE CLAW!", "VACUUM THEIR RINGS!", "SPEED TRAP!",
							"PAINT THEM!", "SING FOR THEM!", "BALLOONS!", "DISCO!", "MAKE IT SNOW!", "ORDER 40 PIZZAS!", "GO FISHING!", "STATUES OF YOU!",
							"", "BE THEIR COACH!", "ICE CREAM!", "DO MAGIC TRICKS!", "BLOW BUBBLES!", "USE THE REMOTE!", "HATCH CHICKENS!" };
						for (int k = 0; k < JOBS_PER_PAGE; ++k)
						{
							const bool isMore = (mCall.mNumJobs > JOBS_PER_PAGE && k == JOBS_PER_PAGE - 1);
							const int number = mCall.mFirstJob + k;
							if (!isMore && number >= mCall.mNumJobs)
								continue;
							const Recti rect = getJobRect(k);
							const bool pressed = isPressed(Action::JOB, k);
							mDraw.drawPanel(rect, isMore ? rgb(0x40c0f0) : rgb(0xffb040), pressed ? 256 : 70, 5);
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + (pressed ? 1 : 0), rect.width, rect.height), isMore ? "OTHER IDEAS!" : NAMES[mCall.mJobs[number]], 5, rgb(0xffffff));
						}
						return;
					}

					prepareCallPictures();
					const Recti window(LIST_RECT.x + 9, LIST_RECT.y + 36, 63, 45);
					mDraw.fill(Recti(window.x - 2, window.y - 2, window.width + 4, window.height + 4), mix(rgb(0x000000), neon, 190));
					if (over)
					{
						mDraw.fill(window, rgb(0x101018));
						mDraw.fill(Recti(window.x + 6, window.y + window.height / 2, window.width - 12, 1), rgb(0xc0d0f0));		// An old screen going off
					}
					else
					{
						mDraw.setClip(window);
						mDraw.fill(window, rgb(0x28182c));
						mDraw.drawBitmap(mCallHead, window.x, window.y + bob * 2);
						mDraw.resetClip();
						for (int y = 1; y < window.height; y += 3)
						{
							for (int x = 0; x < window.width; ++x)
								mDraw.blend(window.x + x, window.y + y, rgb(0x000000), 40);
						}
					}
					mDraw.drawText(global::mOxyfontTiny, Recti(window.x - 4, window.y + window.height + 6, window.width + 8, 10), mCall.mIsStandIn ? "DR. ROBOTNIK?" : "DR. ROBOTNIK", 5, rgb(0xffffff));
					mDraw.drawText(global::mOxyfontTiny, Recti(window.x - 4, window.y + window.height + 17, window.width + 8, 10), "Tap: hang up", 5, rgb(0x9098a8));

					// Wrapped as the whole line, so no word jumps to the next one
					const Recti box(LIST_RECT.x + 80, LIST_RECT.y + 34, 99, 76);
					mDraw.fill(box, rgb(0x04060c));
					mDraw.drawText(global::mOxyfontTiny, Recti(box.x + 5, box.y + 4, box.width - 8, 10), isPlayer ? "YOU:" : mCall.mIsStandIn ? "ROBOTNIK?:" : "ROBOTNIK:", 1, rgb(0x9098a8));
					std::vector<std::wstring> lines;
					global::mOxyfontTiny.wordWrapText(lines, box.width - 9, String(mCall.mLine));
					size_t left = shown;
					for (size_t k = 0; k < lines.size() && k < 5 && left > 0; ++k)
					{
						const std::wstring part = lines[k].substr(0, left);
						left -= std::min(left, lines[k].length() + 1);
						mDraw.drawText(global::mOxyfontTiny, Recti(box.x + 5, box.y + 17 + (int)k * 11, box.width - 8, 10), WString(part).toString().toStdString(), 1, isPlayer ? rgb(0x60d8ff) : rgb(0xffd8b0));
					}
				}

				void drawList()
				{
					if (mSwap.mTarget != 0)
					{
						drawSwap();
						return;
					}
					if (mCall.mStep != Call::Step::NONE)
					{
						drawCall();
						return;
					}
					const Visibility visibility = friends::getVisibility();
					uint64 hash = rmx::getMurmur2_64(String(0, "%d %d %d", mPage, (int)visibility, (int)friends::isUnavailable() + (friends::isBlocked() ? 2 : 0) + (friends::isWirelessOff() ? 4 : 0) + (friends::isWirelessStuck() ? 8 : 0) + (int)online::getState() * 16));
					if (mFriends.empty())
						hash = hash * 31 + rmx::getMurmur2_64(friends::isOnline() ? online::getStatus() : friends::getRadioReport());
					for (const Friend& other : mFriends)
					{
						const friends::Note& note = other.mNote;
						const bool nearby = isNearby(other);
						hash = hash * 31 + rmx::getMurmur2_64(note.mName) + note.mId * 7 + (uint64)note.mActivity * 1001 + note.mZone * 5003 + note.mAct * 70001 + note.mCharacters * 900001 + note.mLook.getColorsKey() * 37 + rmx::getMurmur2_64(note.mLook.mName) +
							   (nearby ? 11 : 0) + (note.mHasMods ? 13 : 0) + (nearby ? 0 : ((mNow - other.mLastSeen) / 60000) * 17) + (note.mId == mSelected ? 19 : 0) + (note.mId == team::get().mPartnerId ? 23 : 0);
					}
					if (!begin(LIST, LIST_RECT, hash))
						return;
					const uint32 neon = theme().mFriends;
					mDraw.drawPanel(LIST_RECT, neon, 14, 8);
					if (mFriends.empty())
					{
						// Why there's nobody
						const bool noWireless = (visibility != Visibility::OFF) && (friends::isUnavailable() || friends::isBlocked());
						std::vector<std::string> lines;
						if (visibility == Visibility::OFF)
							lines = { "Friends nearby with", "Sonic 3 A.I.R. show", "up here.", "", "Go BACK and switch to LIVE!" };
						else if (friends::isOnline() && !friends::isBlocked() && !friends::isWirelessOff())
						{
							if (online::getState() == online::State::NO_SERVER)
								lines = { "There's no server for", "the online mode yet." };
							else if (noWireless)
								lines = { "No connection.", "Are you connected to", "Wi-Fi? Tap the round", "arrow to try again." };
							else if (online::getContacts().empty())
								lines = { "Friends from anywhere!", "", "Tap CODES and swap", "friend codes." };
							else
								lines = { "Nobody's online yet.", "", "You both need the", "other's friend code,", "and the Gear on ONLINE." };
						}
						else if (friends::isBlocked())
							lines = { "The Internet is in use,", "and a 3DS can't do", "both at once." };
						else if (friends::isWirelessOff())
							lines = { "Wireless is off.", "Turn it on in the", "HOME Menu." };
						else if (friends::isWirelessStuck())
							lines = { "Something keeps the", "wireless busy. Tap the", "round arrow! No luck?", "Restart the 3DS." };
						else if (noWireless)
							lines = { "No wireless right now.", "The Friends page says", "why: 3DS menu, Friends." };
						else if (std::fmod(mTime, 12.0f) >= 7.0f)
							lines = { "In another room?", "Set both Gears to LIVE.", "", "Still nothing? ONLINE", "works from anywhere!" };
						else
							lines = { "Looking for friends...", "", "They need the Gear, too,", "or the Friends page.", "", friends::getRadioReport() };
						const int top = LIST_RECT.y + (LIST_RECT.height - (int)lines.size() * 13) / 2;
						for (size_t k = 0; k < lines.size(); ++k)
							mDraw.drawText(global::mOxyfontSmall, Recti(LIST_RECT.x, top + (int)k * 13, LIST_RECT.width, 13), lines[k], 5, noWireless ? WARNING_COLOR : (k == 5) ? rgb(0x8090b8) : (k == 4) ? rgb(0xffe060) : rgb(0xd8e4ff));
						return;
					}

					for (int row = 0; row < MAX_ROWS; ++row)
					{
						const size_t k = (size_t)(mPage * MAX_ROWS + row);
						if (k >= mFriends.size())
							break;
						const Friend& other = mFriends[k];
						const bool nearby = isNearby(other);
						const Recti rect = getRowRect(row);
						if (other.mNote.mId == mSelected)
							mDraw.drawPanel(Recti(rect.x, rect.y + 1, rect.width, rect.height - 1), rgb(0xffd020), 70, 5);
						else if (row > 0)
							mDraw.fill(Recti(rect.x + 6, rect.y, rect.width - 12, 1), mix(rgb(0x000000), neon, 90));
						drawFace(other.mNote.mCharacters, other.mNote.mLook, rect.x + 5, rect.y + 3, nearby ? 256 : 90);
						mDraw.drawDisc((float)(rect.x + 28), (float)(rect.y + 24), 3.6f, rgb(0x04060c));
						mDraw.drawDisc((float)(rect.x + 28), (float)(rect.y + 24), 2.4f, nearby ? rgb(0x40f080) : rgb(0x606880));
						const bool partner = (other.mNote.mId == team::get().mPartnerId);
						const bool pageButton = (row == 0 && getNumPages() > 1);
						const int textX = rect.x + 36;
						const int textWidth = rect.width - 41;
						mDraw.drawText(global::mOxyfontSmall, Recti(textX, rect.y + 3, textWidth, 12), fitText(global::mOxyfontSmall, other.mNote.mName, textWidth - (pageButton ? 38 : 0)), 1, !nearby ? rgb(0x9098a8) : partner ? rgb(0xffe060) : rgb(0xffffff));
						const std::string what = nearby ? describe(other.mNote) : describeAgo(mNow - other.mLastSeen) + ": " + describe(other.mNote);
						mDraw.drawText(global::mOxyfontTiny, Recti(textX, rect.y + 16, textWidth, 10), fitText(global::mOxyfontTiny, what, textWidth), 1, nearby ? mix(neon, rgb(0xffffff), 160) : rgb(0x7880a0));
					}
					if (getNumPages() > 1)
					{
						mDraw.drawPanel(PAGE_RECT, neon, 160, 4);
						mDraw.drawText(global::mOxyfontTiny, PAGE_RECT, String(0, "%d/%d >", mPage + 1, getNumPages()).toStdString(), 5, rgb(0xffffff));
					}
				}

				void drawEmotes()
				{
					const Recti all(6, 170, 226, 28);
					if (!begin(EMOTES, all, getPressedHash(Action::EMOTE, Action::PRANK) + (uint64)mPrankRow * 7 + (uint64)(mArmed + 1) * 31 + (uint64)emotes::getFace(mCharacters) * 1009 + mLook.getColorsKey() * 7919 + rmx::getMurmur2_64(mLook.mName)))
						return;
					for (int place = 0; place < getNumInRow(); ++place)
					{
						const int k = getInRow(place);
						const Recti rect = getEmoteRect(place, isNarrowRow());
						if (k < 0)
							continue;
						const bool pressed = isPressed(mPrankRow ? Action::PRANK : Action::EMOTE, k);
						if (mPrankRow)
						{
							const bool locked = !hasPrank(k);
							mDraw.drawPanel(rect, (mArmed == k) ? rgb(0xffd020) : locked ? rgb(0x707890) : getPrankGroup(mPrankRow - 1).mColor, pressed ? 256 : (mArmed == k) ? 150 : locked ? 20 : 50, 5);
							mDraw.drawIcon(locked ? Icon::LOCK : (Icon)((int)Icon::PRANK_BOX + k), rect.x + (rect.width - 16) / 2, rect.y + (pressed ? 7 : 6), locked ? 190 : 256);
						}
						else
						{
							mDraw.drawPanel(rect, theme().mFriends, pressed ? 256 : 60, 6);
							drawFace(mCharacters, mLook, rect.x + 6, rect.y + (pressed ? 3 : 2), 256, (uint8)k);
						}
					}
				}

				void drawGifts(uint64 target)
				{
					const uint64 giftWait = (target != 0) ? friends::getGiftWait(target) : 0;
					const uint64 prankWait = (target != 0) ? friends::getPrankWait(target) : 0;
					if (!begin(GIFTS, Recti(6, 202, 228, 32), getPressedHash(Action::GIFT, Action::PRANKS) + getPressedHash(Action::PRANK_GROUP, Action::PRANK_GROUP) * 3 + (target == 0 ? 10 : 0) + ((giftWait + 999) / 1000) * 100 + ((prankWait + 999) / 1000) * 100000 + (uint64)mPrankRow * 7 + (uint64)gSentPranks.size() * 7919))
						return;
					static const int LAST = friends::NUM_GIFTS;			// The pranks
					static const char* const NAMES[LAST + 1] = { "RINGS", "SHIELD", "BUDDY", "PRANK" };
					static const Icon ICONS[LAST + 1] = { Icon::RINGS, Icon::SHIELD, Icon::PARTNER, Icon::PRANK };
					const uint32 neons[LAST + 1] = { rgb(0xffc020), rgb(0x40a8ff), rgb(0x40e080), rgb(0xf04838) };
					for (int k = 0; k < getNumPrankGroups() && mPrankRow; ++k)
					{
						// What kind of prank it's going to be
						const Recti rect = getGroupRect(k);
						const bool chosen = (k == mPrankRow - 1);
						const bool pressed = isPressed(Action::PRANK_GROUP, k);
						mDraw.drawPanel(rect, chosen ? getPrankGroup(k).mColor : mix(getPrankGroup(k).mColor, rgb(0x505868), 128), (chosen || pressed) ? 230 : 40, 4);
						mDraw.drawLabel(Recti(rect.x, rect.y + (pressed ? 1 : 0), rect.width, rect.height), getPrankGroup(k).mName, chosen ? rgb(0xffffff) : rgb(0xc0c8d8));
					}
					for (int k = mPrankRow ? LAST : 0; k <= LAST; ++k)
					{
						const Recti rect = getGiftRect(k);
						const bool isPranks = (k == LAST);
						const bool pressed = isPranks ? isPressed(Action::PRANKS) : isPressed(Action::GIFT, k);
						const uint64 wait = isPranks ? prankWait : giftWait;
						const uint64 pause = isPranks ? std::max<uint64>(Mailbox::PRANK_PAUSE, (prankWait > Mailbox::PRANK_PAUSE) ? Mailbox::BIG_PRANK_PAUSE : 0) : Mailbox::GIFT_PAUSE;
						const bool ready = (target != 0 && wait == 0);
						mDraw.drawPanel(rect, ready ? neons[k] : mix(neons[k], rgb(0x505868), 180), (pressed || (isPranks && mPrankRow)) ? 230 : ready ? 90 : 30, 7);
						const int down = (pressed ? 1 : 0);
						if (isPranks && mPrankRow)
							mDraw.drawLabel(Recti(rect.x, rect.y + down, rect.width, rect.height - ((wait > 0) ? 5 : 0)), "DONE", ready ? rgb(0xffffff) : rgb(0xa0a8b8));
						else
						{
							mDraw.drawIcon(ICONS[k], rect.x + (rect.width - 16) / 2, rect.y + ((wait > 0) ? 6 : 3) + down, ready ? 256 : 130);
							if (wait == 0)
								mDraw.drawLabel(Recti(rect.x, rect.y + 18 + down, rect.width, 12), NAMES[k], ready ? rgb(0xffffff) : rgb(0xa0a8b8));
							if (isPranks && !gSentPranks.empty())
							{
								// How many are on their way
								const Vec2f center((float)(rect.x + rect.width - 11), (float)(rect.y + 10));
								mDraw.drawDisc(center.x, center.y, 6.6f, rgb(0x04060c));
								mDraw.drawDisc(center.x, center.y, 5.6f, rgb(0xffd020));
								mDraw.drawText(global::mOxyfontTiny, Recti((int)center.x - 8, (int)center.y - 6, 17, 12), std::to_string(std::min<int>((int)gSentPranks.size(), 9)), 5, rgb(0x201000));
							}
						}
						if (wait > 0)
						{
							// Filling up again
							const int filled = (int)((pause - std::min(wait, pause)) * (uint64)(rect.width - 16) / pause);
							mDraw.fill(Recti(rect.x + 7, rect.y + rect.height - 7, rect.width - 16, 3), rgb(0x04060c));
							mDraw.fill(Recti(rect.x + 7, rect.y + rect.height - 7, filled, 3), neons[k]);
						}
					}
				}

				// Where someone is on it, in its pixels. A 3DS doesn't know how far away or where others are, so it's just always the same place
				static Vec2i getPlace(uint64 id)
				{
					const uint64 hash = rmx::getMurmur2_64((const uint8*)&id, sizeof(id));
					const float angle = (float)(hash & 0xffff) / 65536.0f * 6.2831853f;
					const float radius = 18.0f + (float)((hash >> 16) & 0xff) / 256.0f * 22.0f;
					return Vec2i(RADAR_RECT.width / 2 + roundToInt(std::cos(angle) * radius), RADAR_RECT.height / 2 + roundToInt(std::sin(angle) * radius));
				}

				void makeRadar()
				{
					// Its picture without the beam, and the direction of each pixel
					const int size = RADAR_RECT.width;
					const float middle = (float)size * 0.5f;
					const uint32 neon = theme().mFriends;
					mRadar.resize(size * size);
					mAngles.resize(size * size);
					mDraw.drawBackground(RADAR_RECT);
					mDraw.drawPanel(RADAR_RECT, neon, 14, 8, Canvas::ALL);
					for (int y = 0; y < size; ++y)
					{
						for (int x = 0; x < size; ++x)
						{
							const float dx = (float)x + 0.5f - middle;
							const float dy = (float)y + 0.5f - middle;
							const float distance = std::sqrt(dx * dx + dy * dy);
							uint32 color = mDraw.access(RADAR_RECT.x + x, RADAR_RECT.y + y);
							if (distance < middle - 4.0f)
							{
								const uint32 inside = mix(mix(rgb(0x000000), neon, 70), rgb(0x000000), (int)(distance * 3.4f));
								const float ring = std::max(std::max(saturate(1.0f - std::fabs(distance - 18.0f)), saturate(1.0f - std::fabs(distance - 36.0f))), std::max(saturate(1.0f - std::fabs(dx)), saturate(1.0f - std::fabs(dy))));
								color = mix(inside, neon, (int)(ring * 110.0f));
								const float edge = saturate(distance - (middle - 6.5f));
								if (edge > 0.0f)
									color = mix(color, mix(neon, rgb(0xffffff), 60), (int)(edge * 256.0f));
							}
							mRadar[x + y * size] = color;
							mAngles[x + y * size] = (distance < middle - 6.0f) ? (uint8)std::min((int)((std::atan2(dy, dx) + 3.1415927f) / 6.2831853f * 255.0f) + 1, 255) : 0;
						}
					}
				}

				void drawRadar()
				{
					mShown[UPPER] = 0;			// The queue takes its place now and then
					if (mRadar.empty())
						makeRadar();
					const int size = RADAR_RECT.width;
					const uint32 bright = mix(theme().mFriends, rgb(0xffffff), 90);
					const bool on = (friends::getVisibility() != Visibility::OFF) && !friends::isUnavailable() && !friends::isBlocked();
					const int beam = (int)(std::fmod(mTime / 3.0f, 1.0f) * 255.0f) + 1;
					for (int y = 0; y < size; ++y)
					{
						const uint32* src = &mRadar[y * size];
						const uint8* angles = &mAngles[y * size];
						uint32* dst = &mDraw.access(RADAR_RECT.x, RADAR_RECT.y + y);
						for (int x = 0; x < size; ++x)
						{
							uint32 color = src[x];
							if (angles[x] != 0)
							{
								if (!on)
								{
									color = mix(color, rgb(0x04060c), 130);
								}
								else
								{
									int behind = beam - (int)angles[x];
									if (behind < 0)
										behind += 255;
									if (behind < 64)
										color = mix(color, bright, (behind == 0) ? 190 : (64 - behind) * 2);
								}
							}
							dst[x] = color;
						}
					}

					// This console in the middle, and the others: they light up as the beam gets to them
					const int middle = size / 2;
					mDraw.drawDisc((float)(RADAR_RECT.x + middle), (float)(RADAR_RECT.y + middle), 2.6f, on ? rgb(0xffffff) : rgb(0x607080));
					for (const Friend& other : mFriends)
					{
						if (!on || !isNearby(other))
							continue;
						const Vec2i place = getPlace(other.mNote.mId);
						const int angle = (int)((std::atan2((float)(place.y - middle), (float)(place.x - middle)) + 3.1415927f) / 6.2831853f * 255.0f) + 1;
						int behind = beam - angle;
						if (behind < 0)
							behind += 255;
						const float glow = saturate(1.0f - (float)behind / 90.0f);
						const float centerX = (float)(RADAR_RECT.x + place.x);
						const float centerY = (float)(RADAR_RECT.y + place.y);
						const emotes::Face face = emotes::getFace(other.mNote.mCharacters);
						if (other.mNote.mId == mSelected)
							mDraw.drawDisc(centerX, centerY, 9.0f, rgb(0xffd020));
						mDraw.drawDisc(centerX, centerY, 7.0f + glow * 4.0f, rgb(0xffffff), 40 + (int)(glow * 120.0f));
						mDraw.drawDisc(centerX, centerY, 5.6f, rgb(0x081028));
						mDraw.drawDisc(centerX, centerY, 4.6f, other.mNote.mLook.isSet() ? other.mNote.mLook.getColor(Look::FUR) : (face == emotes::Face::TAILS) ? rgb(0xffa820) : (face == emotes::Face::KNUCKLES) ? rgb(0xff3838) : rgb(0x4080ff));
						mDraw.drawDisc(centerX - 1.4f, centerY - 1.6f, 1.2f, rgb(0xffffff), 190);
					}
					{
						// Off and on again: a round arrow, which turns while that goes on
						const float centerX = (float)REFRESH_RECT.x + 12.0f;
						const float centerY = (float)REFRESH_RECT.y + 12.0f;
						const bool busy = friends::isRefreshing() || (mTime >= mRefreshTime && mTime < mRefreshTime + 2.5f);
						const bool pressed = isPressed(Action::REFRESH);
						const float turn = busy ? (mTime * 7.0f) : 0.0f;
						mDraw.drawDisc(centerX, centerY, 11.6f, rgb(0x04060c));
						mDraw.drawDisc(centerX, centerY, 10.6f, mix(rgb(0x081028), theme().mFriends, (pressed || busy) ? 200 : 110));
						Vec2f last;
						for (int k = 0; k <= 12; ++k)
						{
							const float angle = turn + 0.5f + (float)k / 12.0f * 4.9f;
							const Vec2f point(centerX + std::cos(angle) * 5.6f, centerY + std::sin(angle) * 5.6f);
							if (k > 0)
								mDraw.drawLine(last, point, 1.0f, rgb(0xffffff));
							last = point;
						}
						const float end = turn + 0.5f + 4.9f;
						const Vec2f along(-std::sin(end), std::cos(end));
						const Vec2f out(std::cos(end), std::sin(end));
						const Vec2f tip = last + along * 3.6f;
						for (int k = -3; k <= 3; ++k)
							mDraw.drawLine(last + out * (float)k, tip, 0.7f, rgb(0xffffff));
					}
					join(mArea, RADAR_RECT);
				}

				// ----- Race -----

				void drawRace()
				{
					const RaceStep step = getRaceStep();
					if (step != mLastStep)
					{
						// Other panels in other places
						mLastStep = step;
						mDraw.drawBackground(Recti(0, 26, WIDTH, HEIGHT - 26));
						join(mArea, Recti(0, 26, WIDTH, HEIGHT - 26));
						for (int k = TITLE + 1; k < _NUM_PARTS; ++k)
							mShown[k] = 0;
						if (step != RaceStep::SETUP)
							mStatusTime = 0.0f;
					}
					switch (step)
					{
						case RaceStep::SETUP:	 drawRaceSetup();  break;
						case RaceStep::INVITED:	 drawRaceInvitation();  break;
						case RaceStep::WAITING:	 drawRaceWaiting();  break;
						case RaceStep::RUNNING:	 drawRaceMap();  break;
					}
					drawBack();
				}

				// Sonic's button is also for the characters of a mod: each tap goes on to the next one
				static int getCharacterSlot()
				{
					const uint8 character = liverace::getCharacter();
					return (character == 2 || character == 3) ? (character - 1) : 0;
				}

				static uint8 getNextOfSonicSlot()
				{
					const uint8 character = liverace::getCharacter();
					const size_t next = (character < extrachars::FIRST) ? 0 : (size_t)(character - extrachars::FIRST + 1);
					return (next < extrachars::getAll().size()) ? (uint8)(extrachars::FIRST + next) : 1;
				}

				void drawCharacters(int y)
				{
					const std::vector<extrachars::ExtraCharacter>& extras = extrachars::getAll();
					if (mSonicSlot >= extrachars::FIRST + extras.size())
						mSonicSlot = 1;			// The mod is off by now
					const int extra = (mSonicSlot >= extrachars::FIRST) ? (mSonicSlot - extrachars::FIRST) : -1;
					if (!begin(MIDDLE, Recti(6, y, 308, 36), liverace::getCharacter() + mSonicSlot * 1000 + extras.size() * 100000 + extrachars::getLook(extra).getColorsKey() * 7 + getPressedHash(Action::CHARACTER, Action::CHARACTER)))
						return;
					const uint32 neons[3] = { rgb(0x3878ff), rgb(0xffa020), rgb(0xff3838) };
					for (int k = 0; k < 3; ++k)
					{
						const Recti rect = getCharacterRect(k, y);
						const bool chosen = (getCharacterSlot() == k);
						const Look look = (k == 0 && extra >= 0) ? extrachars::getLook(extra) : Look();
						const uint32 neon = look.isSet() ? mix(look.getColor(Look::FUR), rgb(0xffffff), 40) : neons[k];
						mDraw.drawPanel(rect, chosen ? neon : mix(neon, rgb(0x404858), 170), isPressed(Action::CHARACTER, k) ? 256 : chosen ? 130 : 20, 7);
						drawFace((uint8)(k + 1), look, rect.x + 7, rect.y + 6, chosen ? 256 : 130);
						const bool more = (k == 0 && !extras.empty());
						mDraw.drawLabel(Recti(rect.x + 31, rect.y - (more ? 4 : 0), rect.width - 34, rect.height), (k == 0 && extra >= 0) ? extras[extra].mName : std::string(CHARACTER_NAMES[k]), chosen ? rgb(0xffffff) : rgb(0xa0a8b8));
						if (more)
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 31, rect.y + 23, rect.width - 34, 10), String(0, "%d / %d >", extra + 2, (int)extras.size() + 1).toStdString(), 5, mix(neon, rgb(0xffffff), 150));
					}
				}

				void drawRaceSetup()
				{
					const uint32 neon = theme().mRace;
					const int choice = mIsCoop ? mCoopAct : mAct;
					if (begin(UPPER, ACT_RECT, (uint64)choice + (mIsCoop ? 500 : 0) + getPressedHash(Action::PREVIOUS_ACT, Action::NEXT_ACT)))
					{
						mDraw.drawPanel(PREVIOUS_ACT_RECT, neon, isPressed(Action::PREVIOUS_ACT) ? 256 : 90, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
						mDraw.drawPanel(NEXT_ACT_RECT, neon, isPressed(Action::NEXT_ACT) ? 256 : 90, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						mDraw.drawArrow(PREVIOUS_ACT_RECT.x + 21, PREVIOUS_ACT_RECT.y + 23, false, rgb(0xffffff));
						mDraw.drawArrow(NEXT_ACT_RECT.x + 21, NEXT_ACT_RECT.y + 23, true, rgb(0xffffff));
						const Recti middle(ACT_RECT.x + 46, ACT_RECT.y, ACT_RECT.width - 92, ACT_RECT.height);
						mDraw.drawPanel(middle, neon, 30, 0, 0);
						mDraw.drawText(global::mOxyfontTiny, Recti(middle.x, middle.y + 5, middle.width, 10), String(0, "%s  -  %d / %d", !mIsCoop ? "FIRST ONE THROUGH" : coop::isGoalChoice(mCoopAct) ? "TOGETHER, IT'S HIDDEN" : coop::isMadeChoice(mCoopAct) ? "TOGETHER, BRAND-NEW ACTS" : "TOGETHER, ONE WORLD", choice + 1, mIsCoop ? coop::getNumChoices() : chaos::getNumActs()).toStdString(), 5, mix(neon, rgb(0xffffff), 130));
						mDraw.drawText(global::mOxyfontRegular, Recti(middle.x, middle.y + 16, middle.width, 24), getActText(mIsCoop ? (uint8)(mCoopAct | coop::INVITE_FLAG) : (uint8)mAct), 5, rgb(0xffffff));
					}
					drawCharacters(82);

					const std::vector<const Friend*> rivals = getRivals();
					const Friend* chosen = getRival();
					uint64 hash = getPressedHash(Action::RIVAL, Action::RIVAL) + ((nullptr != chosen) ? chosen->mNote.mId : 0) * 3;
					for (const Friend* rival : rivals)
						hash = hash * 31 + rmx::getMurmur2_64(rival->mNote.mName) + rival->mNote.mCharacters + rival->mNote.mLook.getColorsKey() * 7;
					const Recti rivalsRect(6, 124, 308, 44);
					if (begin(LOWER, rivalsRect, hash * 31 + rivals.size() + (mIsCoop ? (coop::isMadeChoice(mCoopAct) ? 200 : 100) : 0) + (friends::getVisibility() == Visibility::OFF ? 5 : friends::isOnline() ? 6 : 0)))
					{
						if (rivals.empty())
						{
							mDraw.drawPanel(rivalsRect, theme().mFriends, 14, 8);
							mDraw.drawText(global::mOxyfontSmall, Recti(rivalsRect.x, rivalsRect.y + 7, rivalsRect.width, 14), (friends::getVisibility() == Visibility::OFF) ? "The Gear is off: go BACK and switch to LIVE." : friends::isOnline() ? "This is for friends nearby: tap LIVE." : mIsCoop ? "Nobody nearby to play with yet." : "Nobody nearby to race yet.", 5, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(rivalsRect.x, rivalsRect.y + 24, rivalsRect.width, 12), !mIsCoop ? "Your friend needs build b120 or newer, too." : coop::isMadeChoice(mCoopAct) ? "Your friend needs the very same build as you." : "Your friend needs build b153 or newer, too.", 5, mix(theme().mFriends, rgb(0xffffff), 150));
						}
						for (int k = 0; k < (int)rivals.size(); ++k)
						{
							const Recti rect = getRivalRect(k);
							const bool isChosen = (rivals[k] == chosen);
							mDraw.drawPanel(rect, isChosen ? theme().mFriends : mix(theme().mFriends, rgb(0x404858), 170), isPressed(Action::RIVAL, k) ? 256 : isChosen ? 120 : 20, 7);
							drawFace(rivals[k]->mNote.mCharacters, rivals[k]->mNote.mLook, rect.x + 7, rect.y + 10, isChosen ? 256 : 130);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 32, rect.y + 7, rect.width - 36, 12), mIsCoop ? "WITH" : "AGAINST", 5, mix(theme().mFriends, rgb(0xffffff), 130));
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 32, rect.y + 19, rect.width - 36, 14), fitText(global::mOxyfontSmall, rivals[k]->mNote.mName, rect.width - 38), 5, isChosen ? rgb(0xffffff) : rgb(0xa0a8b8));
						}
					}
					drawStatus(RACE_STATUS_RECT, "This ends the game you're in, so save first");
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::INVITE, Action::INVITE) + getPressedHash(Action::COOP_MODE, Action::COOP_MODE) + (nullptr != chosen ? 3 : 0) + (mIsCoop ? 5 : 0)))
					{
						// A switch with both words on it
						const bool pressed = isPressed(Action::COOP_MODE);
						for (int side = 0; side < 2; ++side)
						{
							const bool isOn = (mIsCoop == (side == 1));
							const Recti half(COOP_MODE_RECT.x + side * 52, COOP_MODE_RECT.y, 52, COOP_MODE_RECT.height);
							mDraw.drawPanel(half, isOn ? theme().mFriends : rgb(0x586070), (isOn || pressed) ? 200 : 20, 7, (side == 0) ? (Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT) : (Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT));
							mDraw.drawText(global::mOxyfontSmall, Recti(half.x, half.y + (pressed ? 1 : 0), half.width, half.height), (side == 0) ? "RACE" : "CO-OP", 5, isOn ? rgb(0xffffff) : rgb(0x98a0b0));
						}
						drawTextButton(INVITE_SMALL_RECT, "INVITE!", neon, isPressed(Action::INVITE), nullptr != chosen);
					}
				}

				void drawRaceInvitation()
				{
					const uint32 neon = theme().mRace;
					const Recti rect(6, 30, 308, 90);
					if (begin(UPPER, rect, mRace.mNumber))
					{
						mDraw.drawPanel(rect, neon, 40, 10);
						const Friend* other = findFriend(mRace.mPartner);
						drawFace((nullptr != other) ? other->mNote.mCharacters : 0, (nullptr != other) ? other->mNote.mLook : Look(), rect.x + 142, rect.y + 6, 256, 1);
						mDraw.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + 32, rect.width, 16), mRace.mPartnerName + ((mRace.mAct & coop::INVITE_FLAG) ? " wants to play together!" : " wants to race!"), 5, rgb(0xffffff));
						mDraw.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + 52, rect.width, 16), getActText(mRace.mAct), 5, mix(neon, rgb(0xffffff), 110));
						const passersby::Person* person = passersby::get().find(mRace.mPartner);
						if ((mRace.mAct & coop::INVITE_FLAG) != 0)
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 72, rect.width, 10), "Co-op: rings, badniks and star posts are for both", 5, rgb(0xd8e4ff));
						else if (nullptr != person && person->mRacesWon + person->mRacesLost > 0)
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 72, rect.width, 10), String(0, "So far: %d won, %d lost", (int)person->mRacesWon, (int)person->mRacesLost).toStdString(), 5, rgb(0xd8e4ff));
					}
					drawCharacters(128);
					drawStatus(RACE_STATUS_RECT, "Pick who you play. The game you're in ends, so save first");
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::ACCEPT, Action::DECLINE)))
					{
						drawTextButton(ACCEPT_RECT, "LET'S GO!", rgb(0x40e070), isPressed(Action::ACCEPT));
						drawTextButton(DECLINE_RECT, "NOT NOW", rgb(0xf04848), isPressed(Action::DECLINE));
					}
				}

				void drawRaceWaiting()
				{
					const uint32 neon = theme().mRace;
					const bool connecting = liverace::isActive() || mRace.mState != racetalk::State::INVITING;
					const std::string& name = liverace::isActive() ? liverace::getView().mName : mRace.mPartnerName;
					const Recti rect(6, 30, 308, 138);
					const int step = (int)(mTime * 6.0f) % 6;
					if (begin(UPPER, rect, rmx::getMurmur2_64(name) + (uint64)mRace.mSecondsLeft * 10 + (uint64)step * 100003 + (connecting ? 7 : 0)))
					{
						mDraw.drawPanel(rect, neon, 30, 10);
						for (int k = 0; k < 6; ++k)
							mDraw.drawHexagon((float)(rect.x + 154 + (k * 2 - 5) * 17), (float)(rect.y + 36), 13.0f, neon, ((step - k + 6) % 6 < 2) ? 256 : 30, true);
						mDraw.drawText(global::mOxyfontRegular, Recti(rect.x, rect.y + 64, rect.width, 18), connecting ? ("Connecting to " + name) : ("Waiting for " + name), 5, rgb(0xffffff));
						if (!connecting)
						{
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 86, rect.width, 14), getActText(mRace.mAct), 5, mix(neon, rgb(0xffffff), 110));
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 106, rect.width, 14), String(0, "%d:%02d", mRace.mSecondsLeft / 60, mRace.mSecondsLeft % 60).toStdString(), 5, rgb(0xd8e4ff));
						}
						else
						{
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 88, rect.width, 14), "Stay close to each other!", 5, mix(neon, rgb(0xffffff), 110));
						}
					}
					drawStatus(RACE_STATUS_RECT, connecting ? std::string("It starts on its own in a moment") : ("You can keep playing until " + name + " says yes"));
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::CANCEL, Action::CANCEL)))
						drawTextButton(INVITE_RECT, "CANCEL", rgb(0xf04848), isPressed(Action::CANCEL));
				}

				void drawRaceMap()
				{
					// Where both went so far
					const liverace::View& race = liverace::getView();
					const uint32 mine = rgb(0xffe040);
					const uint32 others = mix(theme().mFriends, rgb(0xffffff), 60);
					const Recti rect(6, 30, 308, 138);
					if (begin(UPPER, rect, (uint64)(mTime * 2.0f) + (uint64)race.mPhase * 1000003))
					{
						mDraw.drawPanel(rect, theme().mRace, 10, 10);
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 6, 200, 10), "You", 1, mine);
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 12, rect.y + 17, 200, 10), race.mName, 1, others);
						Vec2i low(0x7fffffff, 0x7fffffff);
						Vec2i high(-0x7fffffff, -0x7fffffff);
						for (const std::vector<Vec2i>* way : { &race.mWay, &race.mOtherWay })
						{
							for (const Vec2i& position : *way)
							{
								low.x = std::min(low.x, position.x);
								low.y = std::min(low.y, position.y);
								high.x = std::max(high.x, position.x);
								high.y = std::max(high.y, position.y);
							}
						}
						if (high.x >= low.x)
						{
							const Recti inner(rect.x + 14, rect.y + 32, rect.width - 28, rect.height - 44);
							const float scale = std::min(std::min((float)inner.width / (float)std::max(high.x - low.x, 1), (float)inner.height / (float)std::max(high.y - low.y, 1)), 0.08f);
							const Vec2f origin((float)inner.x + ((float)inner.width - (float)(high.x - low.x) * scale) * 0.5f, (float)inner.y + ((float)inner.height - (float)(high.y - low.y) * scale) * 0.5f);
							for (int who = 0; who < 2; ++who)
							{
								const std::vector<Vec2i>& way = (who == 0) ? race.mOtherWay : race.mWay;
								const uint32 color = (who == 0) ? others : mine;
								Vec2f last;
								for (size_t k = 0; k < way.size(); ++k)
								{
									const Vec2f position = origin + Vec2f((float)(way[k].x - low.x), (float)(way[k].y - low.y)) * scale;
									if (k > 0 && std::abs(way[k].x - way[k - 1].x) + std::abs(way[k].y - way[k - 1].y) < 800)		// Not from where a try was lost to the star post
										mDraw.drawLine(last, position, 0.6f, color, 170);
									last = position;
								}
								if (!way.empty())
								{
									mDraw.drawDisc(last.x, last.y, 4.2f, rgb(0x04060c));
									mDraw.drawDisc(last.x, last.y, 3.2f, color);
								}
							}
						}
					}
					if (race.mIsCoop)
					{
						drawCoopButtons(race);
						return;
					}
					drawStatus(RACE_STATUS_RECT, (race.mOtherFinish != 0) ? (race.mName + " is there after " + liverace::getTimeText(race.mOtherFinish)) : ("Racing " + race.mName + " in " + getZoneText((uint8)(race.mZoneAndAct >> 8), (uint8)(race.mZoneAndAct & 0xff))));
					const bool finished = (race.mPhase == liverace::Phase::FINISHED);
					const bool hasResult = (race.mOutcome != race::Outcome::NONE);
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::GIVE_UP, Action::GIVE_UP) + (finished ? 3 : 0) + (hasResult ? 5 : 0)))
						drawTextButton(INVITE_RECT, finished ? "BACK TO THE MENU" : "GIVE UP", finished ? theme().mLine : rgb(0xf04848), isPressed(Action::GIVE_UP), !finished || hasResult);
				}

				void drawCoopButtons(const liverace::View& race)
				{
					const CoopButton extra = getCoopButton();
					const bool finished = (race.mPhase == liverace::Phase::FINISHED);
					std::string text = "With " + race.mName + " in " + race.mActText;
					if (race.mIsAlone)
						text = race.mName + " is gone, but the act isn't over";
					else if (race.mWantsNext)
						text = "Waiting for " + race.mName + "...";
					else if (race.mOtherWantsNext)
						text = race.mName + " wants to go on!";
					else if (race.mShowsResult)
						text = "Done! On to the next act?";
					else if (race.mOtherFinish != 0)
						text = race.mName + " waits at the goal";
					else if (finished)
						text = race.mName + " is still on the way";
					drawStatus(RACE_STATUS_RECT, text);
					if (begin(BOTTOM, Recti(6, 204, 236, 30), getPressedHash(Action::GIVE_UP, Action::GIVE_UP) + getPressedHash(Action::JUMP, Action::NEXT_TOGETHER) + (finished ? 3 : 0) + (race.mWantsNext ? 5 : 0) + (uint64)extra * 11))
					{
						if (extra != CoopButton::NONE)
							drawTextButton(ACCEPT_RECT, (extra == CoopButton::NEXT) ? "NEXT ACT" : (extra == CoopButton::GOAL) ? "TO THE GOAL" : "CATCH UP", rgb(0x40e070), isPressed(Action::JUMP) || isPressed(Action::NEXT_TOGETHER), !race.mWantsNext);
						drawTextButton((extra != CoopButton::NONE) ? DECLINE_RECT : INVITE_RECT, finished ? "TO THE MENU" : "LEAVE", finished ? theme().mLine : rgb(0xf04848), isPressed(Action::GIVE_UP));
					}
				}

				// ----- Log -----

				void drawLog()
				{
					const uint32 neon = theme().mLog;
					const std::vector<passersby::Person>& people = passersby::get().getPeople();
					mPeoplePage = clamp(mPeoplePage, 0, getNumPeoplePages() - 1);
					uint64 hash = (uint64)mPeoplePage + mPerson * 3 + getPressedHash(Action::PERSON, Action::PERSON);
					for (int row = 0; row < NUM_PEOPLE_ROWS && mPeoplePage * NUM_PEOPLE_ROWS + row < (int)people.size(); ++row)
					{
						const passersby::Person& person = people[mPeoplePage * NUM_PEOPLE_ROWS + row];
						hash = hash * 31 + person.mId + person.mMeetings * 7 + rmx::getMurmur2_64(person.mName) + person.mCharacters + person.mLook.getColorsKey() * 7;
					}
					if (begin(LIST, PEOPLE_RECT, hash))
					{
						mDraw.drawPanel(PEOPLE_RECT, neon, 14, 8);
						if (people.empty())
						{
							static const char* const LINES[4] = { "Everyone you meet", "with the Gear on", "gets a page here.", "Go out and play!" };
							for (int k = 0; k < 4; ++k)
								mDraw.drawText(global::mOxyfontSmall, Recti(PEOPLE_RECT.x, PEOPLE_RECT.y + 52 + k * 15 + (k == 3 ? 8 : 0), PEOPLE_RECT.width, 14), LINES[k], 5, (k == 3) ? rgb(0xffe060) : rgb(0xd8e4ff));
						}
						for (int row = 0; row < NUM_PEOPLE_ROWS && mPeoplePage * NUM_PEOPLE_ROWS + row < (int)people.size(); ++row)
						{
							const passersby::Person& person = people[mPeoplePage * NUM_PEOPLE_ROWS + row];
							const Recti rect = getPersonRect(row);
							if (person.mId == mPerson)
								mDraw.drawPanel(Recti(rect.x, rect.y + 1, rect.width, rect.height - 1), rgb(0xffd020), 70, 5);
							else if (row > 0)
								mDraw.fill(Recti(rect.x + 6, rect.y, rect.width - 12, 1), mix(rgb(0x000000), neon, 90));
							drawFace(person.mCharacters, person.mLook, rect.x + 4, rect.y + 2);
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 32, rect.y + 3, rect.width - 36, 12), fitText(global::mOxyfontSmall, person.mName, rect.width - 36), 1, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 32, rect.y + 16, rect.width - 36, 10), (person.mMeetings <= 1) ? std::string("Met once") : String(0, "Met %d times", (int)person.mMeetings).toStdString(), 1, mix(neon, rgb(0xffffff), 160));
						}
					}

					const passersby::Person* person = passersby::get().find(mPerson);
					if (nullptr != person)
						drawPerson(*person);
					else
						drawTotals();

					if (begin(BOTTOM, Recti(6, 204, 150, 30), (uint64)mPeoplePage * 100 + getNumPeoplePages() + getPressedHash(Action::PREVIOUS_PEOPLE, Action::NEXT_PEOPLE)) && getNumPeoplePages() > 1)
					{
						mDraw.drawPanel(PREVIOUS_PEOPLE_RECT, neon, isPressed(Action::PREVIOUS_PEOPLE) ? 256 : 90, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
						mDraw.drawPanel(NEXT_PEOPLE_RECT, neon, isPressed(Action::NEXT_PEOPLE) ? 256 : 90, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						mDraw.drawArrow(PREVIOUS_PEOPLE_RECT.x + 22, PREVIOUS_PEOPLE_RECT.y + 14, false, rgb(0xffffff));
						mDraw.drawArrow(NEXT_PEOPLE_RECT.x + 22, NEXT_PEOPLE_RECT.y + 14, true, rgb(0xffffff));
						mDraw.drawLabel(Recti(56, 204, 50, 30), String(0, "%d/%d", mPeoplePage + 1, getNumPeoplePages()).toStdString(), rgb(0xffffff));
					}
					drawBack();
				}

				void drawCard(const std::vector<std::pair<std::string, std::string>>& lines, int y, int step)
				{
					const uint32 light = mix(theme().mLog, rgb(0xffffff), 140);
					for (const auto& line : lines)
					{
						mDraw.drawText(global::mOxyfontTiny, Recti(CARD_RECT.x + 10, y, 80, 12), line.first, 4, light);
						mDraw.drawText(global::mOxyfontSmall, Recti(CARD_RECT.x + 50, y, CARD_RECT.width - 60, 12), line.second, 6, rgb(0xffffff));
						y += step;
					}
				}

				void drawPerson(const passersby::Person& person)
				{
					uint64 hash = person.mId + person.mMeetings;
					for (uint32 value : { (uint32)person.mMedalLevel, (uint32)person.mGiftsSent, (uint32)person.mGiftsGot, (uint32)person.mPranksSent, (uint32)person.mPranksGot, (uint32)person.mRacesWon, (uint32)person.mRacesLost, (uint32)person.mRacesDrawn, (uint32)person.mCharacters })
						hash = hash * 1009 + value;
					hash = hash * 31 + person.mLook.getColorsKey() + rmx::getMurmur2_64(person.mLook.mName);
					if (!begin(SIDE, CARD_RECT, hash))
						return;
					mDraw.drawPanel(CARD_RECT, theme().mLog, 30, 10);
					const uint64 face = person.mLook.isSet() ? (person.mLook.getColorsKey() ^ rmx::getMurmur2_64(person.mLook.mName)) : (uint64)emotes::getFace(person.mCharacters);		// The fur's color is never that dark
					if (mBigFaceOf != face)
					{
						mBigFace.resize(48 * 48);
						extrachars::paintFace(mBigFace.data(), 48, person.mCharacters, person.mLook, 0);
						mBigFaceOf = face;
					}
					mDraw.drawPicture(mBigFace.data(), 48, CARD_RECT.x + 8, CARD_RECT.y + 6);
					mDraw.drawText(global::mOxyfontRegular, Recti(CARD_RECT.x + 60, CARD_RECT.y + 12, CARD_RECT.width - 66, 16), fitText(global::mOxyfontRegular, person.mName, CARD_RECT.width - 66), 1, rgb(0xffffff));
					if (person.mMedalLevel != 0)
						mDraw.drawText(global::mOxyfontTiny, Recti(CARD_RECT.x + 60, CARD_RECT.y + 32, CARD_RECT.width - 66, 12), String(0, "Medal level %d", (int)person.mMedalLevel).toStdString(), 1, rgb(0xffe060));
					if (!person.mLook.mName.empty())
						mDraw.drawText(global::mOxyfontTiny, Recti(CARD_RECT.x + 60, CARD_RECT.y + 44, CARD_RECT.width - 66, 12), "Plays as " + person.mLook.mName, 1, mix(theme().mLog, rgb(0xffffff), 140));
					std::vector<std::pair<std::string, std::string>> lines;
					lines.emplace_back("FIRST MET", passersby::describeDate(person.mFirstMet));
					lines.emplace_back("LAST MET", passersby::describeDate(person.mLastMet));
					lines.emplace_back("MEETINGS", std::to_string(person.mMeetings));
					lines.emplace_back("RACES", String(0, "%d won, %d lost", (int)person.mRacesWon, (int)person.mRacesLost).toStdString());
					lines.emplace_back("GIFTS", String(0, "%d out, %d in", (int)person.mGiftsSent, (int)person.mGiftsGot).toStdString());
					lines.emplace_back("PRANKS", String(0, "%d out, %d in", (int)person.mPranksSent, (int)person.mPranksGot).toStdString());
					drawCard(lines, CARD_RECT.y + 62, 17);
				}

				void drawTotals()
				{
					uint32 meetings = 0, won = 0, lost = 0, gifts = 0, pranks = 0;
					const std::vector<passersby::Person>& people = passersby::get().getPeople();
					for (const passersby::Person& person : people)
					{
						meetings += person.mMeetings;
						won += person.mRacesWon;
						lost += person.mRacesLost;
						gifts += person.mGiftsSent + person.mGiftsGot;
						pranks += person.mPranksSent + person.mPranksGot;
					}
					const uint64 rings = journal::get().mRings;
					uint64 hash = 77;
					for (uint64 value : { (uint64)people.size(), (uint64)meetings, (uint64)won, (uint64)lost, (uint64)gifts, (uint64)pranks, rings })
						hash = hash * 1009 + value;
					if (!begin(SIDE, CARD_RECT, hash))
						return;
					mDraw.drawPanel(CARD_RECT, theme().mLog, 30, 10);
					mDraw.drawIcon(Icon::RINGS, CARD_RECT.x + 14, CARD_RECT.y + 16);
					mDraw.drawText(global::mOxyfontRegular, Recti(CARD_RECT.x + 38, CARD_RECT.y + 10, CARD_RECT.width - 46, 16), formatNumber(rings), 1, rgb(0xffe060));
					mDraw.drawText(global::mOxyfontTiny, Recti(CARD_RECT.x + 38, CARD_RECT.y + 27, CARD_RECT.width - 46, 10), "rings collected", 1, rgb(0xd8e4ff));
					std::vector<std::pair<std::string, std::string>> lines;
					lines.emplace_back("PEOPLE MET", std::to_string(people.size()));
					lines.emplace_back("MEETINGS", std::to_string(meetings));
					lines.emplace_back("RACES WON", std::to_string(won));
					lines.emplace_back("RACES LOST", std::to_string(lost));
					lines.emplace_back("GIFTS", std::to_string(gifts));
					lines.emplace_back("PRANKS", std::to_string(pranks));
					drawCard(lines, CARD_RECT.y + 50, 18);
				}

				// ----- Ring Bank -----

				// Like "begin", in Robotnik's vault
				bool beginInRoom(Part part, const Recti& rect, uint64 hash)
				{
					if (!begin(part, rect, hash))
						return false;
					mBank.drawRoom(mDraw, rect);
					return true;
				}

				void drawBank(bool animate)
				{
					if (mBank.prepare())
						mShown[FIELD] = 0;
					if (animate)
					{
						mBank.step();
						// He moves all the time, the tank only needs a new picture when something happens in it
						mShown[MIDDLE] = 0;
						mShown[EMOTES] = 0;
					}
					if (mShown[LIST] == 0)
					{
						mShown[LIST] = 1;
						const Recti room(0, 26, WIDTH, 152);
						mBank.drawRoom(mDraw, room);
						join(mArea, room);
					}
					const bool visited = mBank.hasVisitor();
					if (animate && (visited || mVisited))
					{
						mBank.drawRoom(mDraw, VISIT_RECT);
						join(mArea, VISIT_RECT);
						mShown[FIELD] = 0;
						mShown[MIDDLE] = 0;
						mVisited = visited;
					}
					bool covered = false;
					if (beginInRoom(FIELD, TANK_RECT, mBank.getTankHash()))
					{
						mBank.drawTank(mDraw, TANK_RECT);
						covered = true;
					}
					if (beginInRoom(MIDDLE, ROBOTNIK_RECT, 1))
					{
						mBank.drawRobotnik(mDraw, ROBOTNIK_RECT);
						covered = true;
					}
					if (covered)
						mBank.drawVisitor(mDraw);

					const ringbank::Bank& bank = ringbank::get();
					const uint64 own = ringbank::getOwnRings();
					const uint64 balance = bank.getBalance(own);
					const bool won = mBank.hasPrize();
					const ringbank::Prize prize = won ? mBank.getLastPrize() : ringbank::getPrize(bank.getNumTaken());
					if (beginInRoom(UPPER, PRIZE_RECT, own * 1000003 + bank.getTotal(own) * 7919 + balance * 31 + bank.getNumTaken() * 2 + (won ? 1 : 0)))
					{
						const Recti& rect = PRIZE_RECT;
						const uint32 light = mix(GOLD_COLOR, rgb(0xffffff), 150);
						mDraw.drawPanel(rect, GOLD_COLOR, won ? 110 : 24, 10);
						mDraw.drawLabel(Recti(rect.x, rect.y + 5, rect.width, 12), won ? "YOU GOT" : "NEXT PRIZE", won ? rgb(0xffffff) : light);
						mDraw.drawText(global::mOxyfontSmall, Recti(rect.x, rect.y + 64, rect.width, 14), BankMachine::getName(prize), 5, rgb(0xffffff));
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x, rect.y + 77, rect.width, 10), BankMachine::getDescription(prize), 5, light);
						const std::pair<const char*, std::string> lines[2] = { { "FROM YOU", formatNumber(own) }, { "FROM FRIENDS", formatNumber(bank.getFromFriends()) } };
						for (int k = 0; k < 2; ++k)
						{
							const int y = rect.y + 91 + k * 12;
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 9, y, 70, 12), lines[k].first, 4, light);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 40, y, rect.width - 49, 12), lines[k].second, 6, rgb(0xffffff));
						}
						drawBalance(Recti(rect.x + 7, rect.y + 119, rect.width - 14, 19), balance);
						mShown[EMOTES] = 0;
					}
					if (begin(EMOTES, CASE_RECT, 1))
						mBank.drawCase(mDraw, CASE_RECT, prize, won ? rgb(0xffe060) : GOLD_COLOR);

					drawStatus(Recti(6, 181, 308, 16), "Robotnik: " + mBank.getSpokenLine(), 4);

					uint64_t rings = 0;
					uint64_t size = 1;
					bank.getLevel(own, rings, size);
					const bool full = (rings >= size);
					const bool blink = full && std::fmod(mTime, 0.6f) < 0.3f;
					const bool offer = (findAffordableUpgrade() >= 0);
					const bool alarm = isAlarm() || isRaid();
					const bool heist = !alarm && (ringbank::isHeistOpen(bank.getCurrentVault()) || ringbank::isDailyOpen());
					const bool lamp = (offer || heist || alarm) && std::fmod(mTime, 1.0f) < 0.5f;
					if (begin(BOTTOM, Recti(6, 204, 240, 30), (getPressedHash(Action::KICK, Action::PRIZE_OK) + getPressedHash(Action::VIEW, Action::VIEW)) * 31 + rings * 1009 + size * 13 + (won ? 1 : 0) + (blink ? 2 : 0) + (offer ? 4 : 0) + (lamp ? 8 : 0) + (heist ? 16 : 0) + (alarm ? 32 : 0)))
					{
						if (won && prize.mKind == ringbank::Prize::Kind::THEME)
						{
							drawTextButton(ACCEPT_RECT, "USE IT NOW", rgb(0x40f080), isPressed(Action::WEAR));
							drawTextButton(DECLINE_RECT, "LATER", theme().mLine, isPressed(Action::PRIZE_OK));
						}
						else if (won)
						{
							drawTextButton(INVITE_RECT, "NICE!", rgb(0x40f080), isPressed(Action::PRIZE_OK));
						}
						else
						{
							if (full)
							{
								const bool pressed = isPressed(Action::KICK, 0) || isPressed(Action::KICK, 1);
								mDraw.drawPanel(KICK_RECT, rgb(0xff5030), pressed ? 256 : blink ? 190 : 110, 7);
								mDraw.drawLabel(Recti(KICK_RECT.x, KICK_RECT.y + (pressed ? 1 : 0), KICK_RECT.width, KICK_RECT.height), "KICK IT!", rgb(0xffffff));
							}
							else
							{
								const int width = (int)(rings * (uint64)(KICK_RECT.width - 12) / size);
								mDraw.drawPanel(KICK_RECT, GOLD_COLOR, 10, 7);
								for (int y = KICK_RECT.y + 6; y < KICK_RECT.y + KICK_RECT.height - 6; ++y)
									mDraw.fill(Recti(KICK_RECT.x + 6, y, width, 1), mix(rgb(0x100800), GOLD_COLOR, (y & 1) ? 120 : 150));
								mDraw.drawLabel(Recti(KICK_RECT.x, KICK_RECT.y - 4, KICK_RECT.width, KICK_RECT.height), formatNumber(rings) + " / " + formatNumber(size), rgb(0xffffff));
								mDraw.drawText(global::mOxyfontTiny, Recti(KICK_RECT.x, KICK_RECT.y + 17, KICK_RECT.width, 9), "+" + std::to_string(bank.getRingsPerMinute()) + " A MINUTE", 5, rgb(0xffe890));
							}
							const bool pressed = isPressed(Action::VIEW, (int)View::UPGRADES - 1);
							mDraw.drawPanel(UPGRADES_RECT, RADAR_COLOR, pressed ? 256 : offer ? 130 : 60, 7);
							mDraw.drawLabel(Recti(UPGRADES_RECT.x, UPGRADES_RECT.y + (pressed ? 1 : 0), UPGRADES_RECT.width, UPGRADES_RECT.height), "UPGRADES", rgb(0xffffff));
							const bool defends = isPressed(Action::VIEW, (int)View::DEFENSE - 1) || isPressed(Action::VIEW, (int)View::HEISTS - 1);
							mDraw.drawPanel(DEFEND_RECT, rgb(0xff5030), (defends || (alarm && lamp)) ? 256 : heist ? 130 : 60, 7);
							mDraw.drawLabel(Recti(DEFEND_RECT.x, DEFEND_RECT.y + (defends ? 1 : 0), DEFEND_RECT.width, DEFEND_RECT.height), alarm ? "HURRY!" : "DEFEND", rgb(0xffffff));
							if (heist)
								drawLamp(DEFEND_RECT, lamp);
							if (offer)
								drawLamp(UPGRADES_RECT, lamp);
						}
					}
					drawBack();
				}

				// ----- Vault Defense -----

				void drawDefense()
				{
					const Recti room(0, 26, WIDTH, 152);
					if (mDefense.takeChanged() || mShown[LIST] == 0)
					{
						mShown[LIST] = 1;
						mDefense.draw(mDraw, room);
						join(mArea, room);
					}
					const std::string hint = mDefense.getHint();
					drawStatus(Recti(6, 181, 308, 16), hint.empty() ? ("Robotnik: " + mBank.getSpokenLine()) : hint, hint.empty() ? 4 : 5);

					const bool result = (mDefense.getPhase() == VaultDefense::Phase::RESULT);
					const Recti bottom(6, 204, 240, 30);
					if (begin(BOTTOM, bottom, getPressedHash(Action::AGAIN, Action::DONE) + (result ? 1 : 0) + (uint64)mDefense.getRings() * 1009 + (uint64)mDefense.getWave() * 100003 + (uint64)mDefense.getScore() * 1000003))
					{
						if (result)
						{
							drawTextButton(ACCEPT_RECT, "AGAIN", rgb(0x40f080), isPressed(Action::AGAIN));
							drawTextButton(DECLINE_RECT, "DONE", theme().mLine, isPressed(Action::DONE));
						}
						else
						{
							mDraw.drawPanel(bottom, GOLD_COLOR, 10, 7);
							const int rings = mDefense.getRings();
							mDraw.drawIcon(Icon::RINGS, bottom.x + 8, bottom.y + 7);
							mDraw.drawDigits(bottom.x + 48, bottom.y + 10, std::to_string(rings), (rings <= 9) ? rgb(0xff4030) : rgb(0xff8020));
							for (int k = 0; k < mDefense.getNumWaves(); ++k)
							{
								const bool lit = (k <= mDefense.getWave());
								mDraw.drawDisc((float)(bottom.x + 68 + k * 11), (float)(bottom.y + 15), 4.6f, rgb(0x04060c));
								mDraw.drawDisc((float)(bottom.x + 68 + k * 11), (float)(bottom.y + 15), 3.6f, lit ? rgb(0xff5030) : rgb(0x401810));
							}
							mDraw.drawText(global::mOxyfontTiny, Recti(bottom.x + 126, bottom.y, 40, bottom.height), "SCORE", 4, mix(GOLD_COLOR, rgb(0xffffff), 150));
							mDraw.drawDigits(bottom.x + bottom.width - 10, bottom.y + 10, formatNumber((uint64)mDefense.getScore()), rgb(0xff8020));
						}
					}
					drawBack();
				}

				// The rings that can be spent, on a display
				void drawBalance(const Recti& rect, uint64 balance)
				{
					mDraw.fill(rect, rgb(0x100806));
					mDraw.fill(Recti(rect.x, rect.y, rect.width, 1), mix(rgb(0x000000), GOLD_COLOR, 130));
					mDraw.fill(Recti(rect.x, rect.y + rect.height - 1, rect.width, 1), mix(rgb(0x000000), GOLD_COLOR, 130));
					mDraw.drawIcon(Icon::RINGS, rect.x + 4, rect.y + (rect.height - 16) / 2);
					const uint32 color = rgb(0xff8020);
					mDraw.drawDigits(rect.x + rect.width - 6, rect.y + (rect.height - 11) / 2, formatNumber(balance), color);
				}

				// ----- Upgrades -----

				// The game's own monitors, with something in them that fits
				const SpriteFrame& getMonitor(uint8 frame)
				{
					SpriteFrame& monitor = mMonitors[frame];
					if (monitor.mBitmap.getWidth() == 0 && !drawMonitor(frame, monitor))
						monitor.mBitmap.create(1, 1, 0);
					return monitor;
				}

				void drawUpgradePicture(int upgrade, int x, int y, bool locked)
				{
					static const uint8 FRAMES[ringbank::NUM_UPGRADES] = { 0, 3, 4, 0, 7, 10 };
					const SpriteFrame& monitor = getMonitor(FRAMES[upgrade]);
					const int left = x + 16 - monitor.mBitmap.getWidth() / 2;
					const int top = y + 32 - monitor.mBitmap.getHeight();
					drawSprite(mDraw, monitor.mBitmap, left, top, false, 0, 2, ((Upgrade)upgrade == Upgrade::GOLD_DETECTOR) ? rgb(0xf8b818) : 0);
					const Recti screen(left + 6, top + 3, 16, 14);
					if ((Upgrade)upgrade == Upgrade::BADNIK_RADAR || (Upgrade)upgrade == Upgrade::SECOND_DISH)
					{
						// Its picture tube shows the radar
						for (int row = 0; row < screen.height; ++row)
						{
							for (int column = 0; column < screen.width; ++column)
							{
								const float dx = (float)column - 7.5f;
								const float dy = (float)row - 6.5f;
								const float distance = std::sqrt(dx * dx + dy * dy);
								const bool ring = std::fabs(distance - 5.8f) < 0.5f || std::fabs(distance - 2.6f) < 0.4f;
								const float angle = std::atan2(dy, dx) * 0.159155f + 1.12f;
								const float sweep = (distance < 6.0f) ? (angle - std::floor(angle)) : 0.0f;
								uint32 color = mix(rgb(0x002010), rgb(0x20c050), (int)(sweep * sweep * 220.0f));
								if (ring)
									color = mix(color, rgb(0x60ff90), 170);
								mDraw.fill(Recti(screen.x + column, screen.y + row, 1, 1), color);
							}
						}
						mDraw.fill(Recti(screen.x + 10, screen.y + 3, 2, 2), rgb(0xf83020));
						if ((Upgrade)upgrade == Upgrade::SECOND_DISH)
							mDraw.fill(Recti(screen.x + 4, screen.y + 9, 2, 2), rgb(0xffe038));
					}
					else if ((Upgrade)upgrade == Upgrade::RADIO)
					{
						static const char* const NOTE[9] = { "...KKKK", "...KYYK", "...KKYK", "...K.KK", "...K...", ".KKK...", "KYYK...", "KYYK...", ".KK...." };
						for (int k = 0; k < 2; ++k)
						{
							for (int row = 0; row < 9; ++row)
							{
								for (int column = 0; column < 7; ++column)
								{
									if (NOTE[row][column] != '.')
										mDraw.fill(Recti(left + ((k == 0) ? 23 : -3) + column, top + ((k == 0) ? -1 : 6) + row, 1, 1), (NOTE[row][column] == 'K') ? rgb(0x201008) : rgb(0xffe038));
								}
							}
						}
					}
					if (locked)
					{
						for (int k = 0; k < 36 * 33; ++k)
							mDraw.blend(x - 2 + k % 36, y + k / 36, rgb(0x141828), 150);
					}
				}

				void drawGadgetPicture(int gadget, int x, int y)
				{
					switch ((ringbank::Gadget)gadget)
					{
						case ringbank::Gadget::FLICKY:
						{
							if (mFlickyPicture.mBitmap.getWidth() == 0 && !drawCritter(true, 0, mFlickyPicture))
								mFlickyPicture.mBitmap.create(1, 1, 0);
							const Bitmap& bitmap = mFlickyPicture.mBitmap;
							drawSprite(mDraw, bitmap, x + 16 - bitmap.getWidth(), y + 16 - bitmap.getHeight(), true, 0, 4);
							break;
						}
						case ringbank::Gadget::SHIELD:
						{
							const Bitmap& bitmap = getMonitor(8).mBitmap;
							drawSprite(mDraw, bitmap, x + 16 - bitmap.getWidth() / 2, y + 32 - bitmap.getHeight());
							break;
						}
						default:
							mDraw.drawIcon((Icon)((int)Icon::GADGET_ZAPPER + gadget), x, y, 256, 2);
							break;
					}
				}

				void drawUpgrades()
				{
					const uint64 balance = ringbank::getBalance();
					uint64 owned = 0;
					for (int k = 0; k < ringbank::NUM_UPGRADES; ++k)
						owned |= ringbank::has((Upgrade)k) ? (1ull << k) : 0;
					const uint32 light = mix(GOLD_COLOR, rgb(0xffffff), 150);

					const Recti top(6, 29, 308, 19);
					if (begin(UPPER, top, balance * 31))
					{
						mDraw.fill(top, rgb(0x100806));
						mDraw.drawLabel(Recti(top.x + 6, top.y, 110, top.height), "RINGS TO SPEND", light);
						drawBalance(Recti(top.x + 176, top.y, top.width - 176, top.height), balance);
					}

					if (begin(LIST, Recti(6, 51, 308, 87), balance * 1000 + owned * 7 + (uint64)mUpgrade * 131 + getPressedHash(Action::UPGRADE, Action::UPGRADE)))
					{
						for (int k = 0; k < ringbank::NUM_UPGRADES; ++k)
						{
							const Upgrade upgrade = (Upgrade)k;
							const Recti rect = getUpgradeRect(k);
							const bool has = ringbank::has(upgrade);
							const bool locked = !has && ringbank::needsBadnikRadar(upgrade) && !ringbank::has(Upgrade::BADNIK_RADAR);
							const uint32 price = ringbank::getUpgradePrice(upgrade);
							const bool chosen = (mUpgrade == k);
							const uint32 neon = has ? RADAR_COLOR : locked ? rgb(0x606880) : GOLD_COLOR;
							mDraw.drawPanel(rect, chosen ? mix(neon, rgb(0xffffff), 90) : neon, isPressed(Action::UPGRADE, k) ? 256 : chosen ? 130 : 20, 8);
							drawUpgradePicture(k, rect.x + 7, rect.y + 5, locked);
							if (has)
								mDraw.drawLabel(Recti(rect.x + 40, rect.y + 5, 58, 14), "OWNED", rgb(0x90ffb0));
							else if (locked)
								mDraw.drawIcon(Icon::LOCK, rect.x + 60, rect.y + 5, 230);
							else
								mDraw.drawDigits(rect.x + 93, rect.y + 8, formatNumber(price), (balance >= price) ? rgb(0xffc030) : rgb(0xc05030), false);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 39, rect.y + 24, rect.width - 41, 12), UPGRADES[k].mName, 5, locked ? rgb(0xa0a8b8) : rgb(0xffffff));
						}
					}

					// More to buy
					if (begin(LOWER, Recti(6, 141, 308, 33), getPressedHash(Action::VIEW, Action::VIEW)))
					{
						for (int k = 0; k < 2; ++k)
						{
							const Recti& rect = (k == 0) ? VAULTS_BAR_RECT : GADGETS_BAR_RECT;
							mDraw.drawPanel(rect, GOLD_COLOR, isPressed(Action::VIEW, (int)((k == 0) ? View::VAULTS : View::GADGETS) - 1) ? 256 : 70, 8);
							mDraw.drawIcon((k == 0) ? Icon::RINGS : Icon::GADGET_ZAPPER, rect.x + 12, rect.y + 8);
							mDraw.drawLabel(Recti(rect.x + 34, rect.y, 84, rect.height), (k == 0) ? "VAULTS" : "GADGETS", rgb(0xffffff));
							mDraw.drawArrow(rect.x + rect.width - 16, rect.y + rect.height / 2, true, rgb(0xffffff));
						}
					}

					drawStatus(Recti(6, 180, 308, 16), std::string("Robotnik: ") + UPGRADES[mUpgrade].mDescription);
					if (begin(BOTTOM, INVITE_RECT, balance * 1000 + owned * 7 + (uint64)mUpgrade + getPressedHash(Action::BUY, Action::BUY)))
					{
						const Upgrade upgrade = (Upgrade)mUpgrade;
						const uint32 price = ringbank::getUpgradePrice(upgrade);
						const bool pressed = isPressed(Action::BUY);
						if (ringbank::has(upgrade))
							drawTextButton(INVITE_RECT, (upgrade == Upgrade::RADIO) ? std::string("OPEN THE RADIO") : (upgrade == Upgrade::SAVINGS) ? ("PAYS " + std::to_string(ringbank::get().getDailyPay()) + " RINGS A DAY") : "OPEN THE RADAR", RADAR_COLOR, pressed, upgrade != Upgrade::SAVINGS);
						else if (ringbank::needsBadnikRadar(upgrade) && !ringbank::has(Upgrade::BADNIK_RADAR))
							drawTextButton(INVITE_RECT, "NEEDS THE RADAR", GOLD_COLOR, pressed, false);
						else if (balance < price)
							drawTextButton(INVITE_RECT, formatNumber(price - balance) + " RINGS TO GO", GOLD_COLOR, pressed, false);
						else
							drawTextButton(INVITE_RECT, "BUY FOR " + formatNumber(price) + " RINGS", GOLD_COLOR, pressed);
					}
					drawBack();
				}

				// ----- Gadgets -----

				void drawGadgets()
				{
					const ringbank::Bank& bank = ringbank::get();
					const uint64 balance = ringbank::getBalance();
					const uint32 light = mix(GOLD_COLOR, rgb(0xffffff), 150);
					const Recti top(6, 29, 308, 19);
					if (begin(UPPER, top, balance * 31))
					{
						mDraw.fill(top, rgb(0x100806));
						mDraw.drawLabel(Recti(top.x + 6, top.y, 110, top.height), "RINGS TO SPEND", light);
						drawBalance(Recti(top.x + 176, top.y, top.width - 176, top.height), balance);
					}

					uint64 hash = balance * 1009 + (uint64)mGadget;
					for (int k = 0; k < ringbank::NUM_GADGETS; ++k)
						hash = hash * 7 + (uint64)bank.getGadgetLevel((ringbank::Gadget)k);
					if (begin(LIST, Recti(6, 51, 308, 123), hash * 31 + getPressedHash(Action::GADGET, Action::GADGET)))
					{
						for (int k = 0; k < ringbank::NUM_GADGETS; ++k)
						{
							const Recti rect = getVaultRect(k);
							const int level = bank.getGadgetLevel((ringbank::Gadget)k);
							const bool chosen = (mGadget == k);
							const uint32 neon = (level > 0) ? RADAR_COLOR : GOLD_COLOR;
							mDraw.drawPanel(rect, chosen ? mix(neon, rgb(0xffffff), 90) : neon, isPressed(Action::GADGET, k) ? 256 : chosen ? 130 : 20, 8);
							drawGadgetPicture(k, rect.x + 9, rect.y + 14);
							mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 50, rect.y + 6, 98, 14), GADGETS[k].mName, 4, rgb(0xffffff));
							for (int pip = 0; pip < ringbank::MAX_GADGET_LEVEL; ++pip)
							{
								const Recti box(rect.x + 51 + pip * 18, rect.y + 25, 15, 7);
								mDraw.fill(box, rgb(0x10141c));
								mDraw.fill(Recti(box.x + 1, box.y + 1, box.width - 2, box.height - 2), (pip < level) ? rgb(0x60ff90) : rgb(0x303848));
							}
							if (level >= ringbank::MAX_GADGET_LEVEL)
							{
								mDraw.drawLabel(Recti(rect.x + 50, rect.y + 38, 90, 14), "MAX", rgb(0x90ffb0));
							}
							else
							{
								const uint32 price = ringbank::getGadgetPrice((ringbank::Gadget)k, level);
								mDraw.drawDigits(rect.x + 139, rect.y + 40, formatNumber(price), (balance >= price) ? rgb(0xffc030) : rgb(0xc05030), false);
							}
						}
					}

					drawStatus(Recti(6, 180, 308, 16), std::string("Robotnik: ") + GADGETS[mGadget].mDescription);
					if (begin(BOTTOM, INVITE_RECT, hash * 31 + getPressedHash(Action::BUY_GADGET, Action::BUY_GADGET)))
					{
						const int level = bank.getGadgetLevel((ringbank::Gadget)mGadget);
						const uint32 price = ringbank::getGadgetPrice((ringbank::Gadget)mGadget, level);
						const bool best = (level >= ringbank::MAX_GADGET_LEVEL);
						const bool affordable = (balance >= price);
						drawTextButton(INVITE_RECT, best ? "AS GOOD AS IT GETS" : !affordable ? (formatNumber(price - balance) + " RINGS TO GO") : ((level == 0) ? "BUY FOR " : ("LEVEL " + std::to_string(level + 1) + " FOR ")) + formatNumber(price) + " RINGS",
									   best ? RADAR_COLOR : GOLD_COLOR, isPressed(Action::BUY_GADGET), !best && affordable);
					}
					drawBack();
				}

				// ----- Heists -----

				// A piece of a vault's picture
				void drawVaultPiece(const Recti& rect, const std::vector<uint32>& card)
				{
					for (int y = 0; y < rect.height && !card.empty(); ++y)
					{
						for (int x = 0; x < std::min(rect.width, VAULT_CARD_WIDTH); ++x)
						{
							const int fade = std::max((x - rect.width + 40) * 6, 0);
							mDraw.blend(rect.x + x, rect.y + y, card[(size_t)(x + (y + (VAULT_CARD_HEIGHT - rect.height) / 2) * VAULT_CARD_WIDTH)], std::max(255 - fade, 0));
						}
					}
				}

				bool prepareSquad()
				{
					for (int k = 0; k < raids::NUM_WAVES; ++k)
					{
						mCrewPictures[k].set(getCrew().mBadniks[k]);
						if (mCrewPictures[k].prepare())
							return true;
					}
					return false;
				}
				int countSquad() const
				{
					int count = 0;
					for (const BadnikPicture& picture : mCrewPictures)
						count = count * 4 + picture.mPrepared;
					return count;
				}

				void drawHeists()
				{
					const ringbank::Bank& bank = ringbank::get();
					const int vaults[2] = { bank.getCurrentVault(), heists::getDailyVault(getToday(), ringbank::NUM_VAULTS) };
					int cards = 0;
					while (cards < 2 && !mVaultCards[vaults[cards]].empty())
						++cards;
					if (cards < 2)
						drawVaultCard(vaults[cards], VAULT_CARD_WIDTH, VAULT_CARD_HEIGHT, mVaultCards[vaults[cards]]);
					else
						prepareSquad();

					const ringbank::Vault& vault = bank.getVault(vaults[0]);
					const uint32 best = ringbank::getDailyBest();
					const friends::Note* rival = getBestOfTheDay();
					const std::vector<const Friend*> targets = getRaidTargets();
					uint64 hash = (uint64)cards * 7 + (uint64)countSquad() * 31 + (uint64)best * 1009 + ((nullptr != rival) ? (uint64)rival->mDailyScore * 7919 : 0) + targets.size() * 100003 + vault.mHeist * 1000003;
					if (!targets.empty())
						hash += targets[0]->mNote.mId;
					if (begin(LIST, Recti(6, 30, 308, 146), hash * 31 + getPressedHash(Action::HEIST, Action::HEIST)))
					{
						for (int k = 0; k < 3; ++k)
						{
							const Recti rect = getHeistRect(k);
							const uint32 neon = (k == 0) ? GOLD_COLOR : (k == 1) ? rgb(0x48b8ff) : RAID_COLOR;
							const bool open = (k == 0) ? ringbank::isHeistOpen(vaults[0]) : (k == 1) ? ringbank::isDailyOpen() : !targets.empty();
							mDraw.drawPanel(rect, neon, isPressed(Action::HEIST, k) ? 256 : open ? 70 : 24, 8);
							const Recti picture(rect.x + 5, rect.y + 4, 118, rect.height - 8);
							if (k < 2)
							{
								drawVaultPiece(picture, mVaultCards[vaults[k]]);
							}
							else
							{
								for (int j = 0; j < 3; ++j)
									mCrewPictures[j].draw(mDraw, picture.x + 20 + j * 37, picture.y + picture.height / 2, 34, 32, 0);
							}
							std::string title, first, second;
							if (k == 0)
							{
								title = "HEIST " + std::to_string(vault.mHeist) + ((vault.mHeist % heists::BOSS_EVERY == 0) ? ": BOSS!" : "");
								first = std::string("In your ") + ((vaults[0] == 0) ? "first" : getVaultTheme(vaults[0]).mName) + " vault";
								second = open ? ("Bonus: up to " + formatNumber(ringbank::getHeistBonus(ringbank::HEIST_RINGS, vaults[0], vault.mLevel, vault.mHeist)) + " rings") : ("Paid today. Record: " + formatNumber(vault.mBestScore));
							}
							else if (k == 1)
							{
								title = "HEIST OF THE DAY";
								first = (nullptr != rival) ? (rival->mName + ": " + formatNumber(rival->mDailyScore)) : std::string("The same one for everybody");
								second = (best > 0) ? ("You: " + formatNumber(best)) : std::string("Bonus: up to 200 rings");
							}
							else
							{
								title = "RAID A FRIEND";
								first = "Send badniks to their vault";
								const std::string where = friends::isOnline() ? "online" : "nearby";
								second = targets.empty() ? ("Nobody " + where + " right now") : (targets[0]->mNote.mName + ((targets.size() > 1) ? (" and " + std::to_string(targets.size() - 1) + " more " + where) : (" is " + where + "!")));
							}
							const int x = rect.x + 128;
							const int width = rect.x + rect.width - 8 - x;
							mDraw.drawLabel(Recti(x, rect.y + 5, pixelfont::getWidth(title.c_str()), 12), title, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(x, rect.y + 19, width, 11), fitText(global::mOxyfontTiny, first, width), 4, mix(neon, rgb(0xffffff), 170));
							mDraw.drawText(global::mOxyfontTiny, Recti(x, rect.y + 31, width, 11), fitText(global::mOxyfontTiny, second, width), 4, open ? rgb(0xffe060) : rgb(0xa0a8b8));
						}
					}
					drawStatus(Recti(6, 181, 308, 16), "Robotnik: Three ways to protect... or to ROB! Hohoho!");
					if (begin(BOTTOM, Recti(6, 204, 236, 30), bank.getInterest() + 1))
						drawBalance(Recti(6, 208, 132, 22), ringbank::getBalance());
					drawBack();
				}

				void drawRaid()
				{
					prepareSquad();
					const raids::Record& record = raids::get();
					const raids::Crew& crew = getCrew();
					const int cost = raids::getCost(crew);
					const int budget = getRaidBudget();
					const int fromVault = raids::getVaultPoints(ringbank::get().getVaultSteps()), nextStep = raids::getStepsToNext(ringbank::get().getVaultSteps());
					uint64 hash = (uint64)countSquad();
					for (int k = 0; k < raids::NUM_WAVES; ++k)
						hash = (hash * 41 + (uint64)crew.mBadniks[k]) * 9 + (uint64)crew.mExtras[k];

					if (begin(UPPER, CREWS_RECT, (uint64)(record.mCurrent * 10000 + cost * 100 + budget + 1) + getPressedHash(Action::CREW_SLOT, Action::CREW_SLOT)))
					{
						for (int k = 0; k < raids::NUM_CREWS; ++k)
						{
							const bool chosen = (k == record.mCurrent);
							mDraw.drawPanel(getCrewRect(k), RAID_COLOR, chosen ? 200 : isPressed(Action::CREW_SLOT, k) ? 256 : 20, 4);
							mDraw.drawLabel(getCrewRect(k), "CREW " + std::to_string(k + 1), chosen ? rgb(0xffffff) : rgb(0xc89888));
						}
						// One light for each point
						const bool over = (cost > budget);
						const int dots = std::max(budget, std::min(cost, 26));
						const int step = clamp(90 / dots, 3, 5);
						for (int k = 0; k < dots; ++k)
							mDraw.fill(Recti(180 + k * step, CREWS_RECT.y + 4, step - 1, 9), (k >= budget) ? rgb(0xff3030) : (k < cost) ? GOLD_COLOR : rgb(0x40383c));
						mDraw.drawText(global::mOxyfontTiny, Recti(272, CREWS_RECT.y + 3, 42, 11), std::to_string(cost) + "/" + std::to_string(budget), 6, over ? rgb(0xff6050) : rgb(0xffe8a0));
					}

					const int frame = (int)(mTime * 3.0f) & 1;
					if (begin(LIST, SQUAD_RECT, (hash * 2 + frame) * 31 + getPressedHash(Action::SQUAD, Action::SQUAD)))
					{
						for (int k = 0; k < raids::NUM_WAVES; ++k)
						{
							const Recti rect = getSquadRect(k);
							mDraw.drawPanel(rect, RAID_COLOR, isPressed(Action::SQUAD, k) ? 256 : 40, 9);
							mDraw.drawLabel(Recti(rect.x, rect.y + 3, rect.width, 12), "WAVE " + std::to_string(k + 1), rgb(0xffd0c0));
							mCrewPictures[k].draw(mDraw, rect.x + rect.width / 2, rect.y + 35, 80, 38, frame);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 3, rect.y + 56, rect.width - 6, 11), fitText(global::mOxyfontTiny, badniks::getInfo(crew.mBadniks[k]).mName, rect.width - 8), 5, rgb(0xffffff));
							const bool tricks = (crew.mExtras[k] != raids::Extra::NONE);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 3, rect.y + 67, rect.width - 6, 11), tricks ? (std::string("+ ") + raids::getExtraText(crew.mExtras[k]).mName) : getJobName(crew.mBadniks[k]), 5, tricks ? rgb(0xffe060) : rgb(0xc89888));
						}
					}

					if (begin(LOWER, PLAN_RECT, (uint64)crew.mTwist * 10000 + (uint64)crew.mBoss * 100 + crew.mTaunt + 1 + getPressedHash(Action::CREW_PART, Action::CREW_PART)))
					{
						static const char* const TITLES[3] = { "TWIST", "BOSS", "THEY SAY" };
						const std::string texts[3] = { raids::getTwistText(crew.mTwist).mName, raids::getBossText(crew.mBoss).mName, raids::getTaunt(crew.mTaunt) };
						for (int k = 0; k < 3; ++k)
						{
							const Recti rect = getPlanRect(k);
							mDraw.drawPanel(rect, GOLD_COLOR, isPressed(Action::CREW_PART, k) ? 256 : 36, 6);
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 3, rect.y + 2, rect.width - 6, 10), TITLES[k], 5, rgb(0xd0b070));
							mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 4, rect.y + 12, rect.width - 8, 11), fitText(global::mOxyfontTiny, texts[k], rect.width - 10), 5, rgb(0xffffff));
						}
					}

					const std::vector<const Friend*> targets = getRaidTargets();
					const friends::Note* target = targets.empty() ? nullptr : &targets[(size_t)getTargetIndex(targets)]->mNote;
					const uint64 wait = (nullptr != target) ? friends::getRaidWait(target->mId) : 0;
					if (begin(MIDDLE, TARGET_RECT, ((nullptr != target) ? target->mId : 1) * 31 + targets.size() + getPressedHash(Action::PREVIOUS_TARGET, Action::NEXT_TARGET)))
					{
						mDraw.drawPanel(PREVIOUS_TARGET_RECT, RAID_COLOR, isPressed(Action::PREVIOUS_TARGET) ? 256 : 60, 6, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
						mDraw.drawPanel(NEXT_TARGET_RECT, RAID_COLOR, isPressed(Action::NEXT_TARGET) ? 256 : 60, 6, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						mDraw.drawArrow(PREVIOUS_TARGET_RECT.x + 16, PREVIOUS_TARGET_RECT.y + 10, false, rgb(0xffffff));
						mDraw.drawArrow(NEXT_TARGET_RECT.x + 16, NEXT_TARGET_RECT.y + 10, true, rgb(0xffffff));
						const Recti middle(TARGET_RECT.x + 36, TARGET_RECT.y, TARGET_RECT.width - 72, TARGET_RECT.height);
						mDraw.fill(middle, mix(rgb(0x000000), RAID_COLOR, 110));
						mDraw.fill(Recti(middle.x + 1, middle.y + 1, middle.width - 2, middle.height - 2), rgb(0x100806));
						mDraw.drawText(global::mOxyfontSmall, Recti(middle.x + 4, middle.y + 1, middle.width - 8, middle.height - 2), fitText(global::mOxyfontSmall, (nullptr != target) ? ("To " + target->mName + "'s vault") : std::string(friends::isOnline() ? "Nobody online with a vault" : "Nobody nearby with a vault"), middle.width - 8), 5, rgb(0xffffff));
					}
					const int next = raids::getRingsToNext(record.mStolen);
					drawStatus(Recti(6, 185, 308, 16), (cost > budget) ? std::string("Too expensive! Tap something to change it.") : ((int)(mTime / 6.0f) % 3 == 2) ? ((fromVault > 0) ? ("Your vaults give you +" + std::to_string(fromVault) + ((nextStep > 0) ? (". One more after " + std::to_string(nextStep) + ((nextStep == 1) ? " upgrade." : " upgrades.")) : std::string(" points. That's all of them!"))) : std::string("Upgrade your vault to get more points here!")) : (next > 0 && (int)(mTime / 6.0f) % 3 == 1) ? ("One more point after " + std::to_string(next) + " more stolen rings.") : std::string("Tap anything to change it. TRY your crew first!"));
					const int minutes = (int)((wait + 59999) / 60000);
					const bool ready = (cost <= budget);
					if (begin(BOTTOM, INVITE_RECT, (uint64)minutes * 7 + ((nullptr != target) ? 1 : 0) + (ready ? 100000 : 200000) + getPressedHash(Action::TRY_RAID, Action::SEND_RAID)))
					{
						drawTextButton(TRY_RAID_RECT, "TRY IT", GOLD_COLOR, isPressed(Action::TRY_RAID), ready);
						drawTextButton(SEND_RAID_RECT, (minutes > 0) ? ("BACK IN " + std::to_string(minutes) + " MIN") : std::string("SEND THE RAID!"), RAID_COLOR, isPressed(Action::SEND_RAID), nullptr != target && minutes == 0 && ready);
					}
					drawBack();
				}

				void drawCrew()
				{
					prepareSquad();
					const raids::Crew& crew = getCrew();
					const int part = mCrewPart;
					const int budget = getRaidBudget();
					const int cost = raids::getCost(crew);
					const int chosen = (part < raids::NUM_WAVES) ? (int)crew.mExtras[part] : (part == PART_TWIST) ? (int)crew.mTwist : (part == PART_BOSS) ? (int)crew.mBoss : (int)crew.mTaunt;
					if (part < raids::NUM_WAVES)
					{
						const int badnik = crew.mBadniks[part];
						const int frame = (int)(mTime * 3.0f) & 1;
						if (begin(LIST, LEADER_RECT, (uint64)((badnik * 10 + mCrewPictures[part].mPrepared) * 2 + frame + 1) + getPressedHash(Action::PREVIOUS_LEADER, Action::NEXT_LEADER)))
						{
							const badniks::Info& info = badniks::getInfo(badnik);
							mDraw.drawPanel(LEADER_RECT, RAID_COLOR, 30, 9);
							mDraw.drawLabel(Recti(LEADER_RECT.x, LEADER_RECT.y + 5, LEADER_RECT.width, 12), "WAVE " + std::to_string(part + 1), rgb(0xffd0c0));
							mDraw.drawText(global::mOxyfontSmall, Recti(LEADER_RECT.x + 4, LEADER_RECT.y + 19, LEADER_RECT.width - 8, 13), info.mName, 5, rgb(0xffffff));
							const int points = raids::getCost(badnik);
							mDraw.drawText(global::mOxyfontTiny, Recti(LEADER_RECT.x + 4, LEADER_RECT.y + 33, LEADER_RECT.width - 8, 11), std::string(getJobName(badnik)) + ", " + std::to_string(points) + ((points == 1) ? " point" : " points"), 5, getRarityColor(info.mRarity));
							mCrewPictures[part].draw(mDraw, LEADER_RECT.x + LEADER_RECT.width / 2, LEADER_RECT.y + 88, 78, 58, frame, Canvas::Look::NORMAL, 0, true);
							mDraw.drawPanel(PREVIOUS_LEADER_RECT, RAID_COLOR, isPressed(Action::PREVIOUS_LEADER) ? 256 : 60, 6, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
							mDraw.drawPanel(NEXT_LEADER_RECT, RAID_COLOR, isPressed(Action::NEXT_LEADER) ? 256 : 60, 6, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
							mDraw.drawArrow(PREVIOUS_LEADER_RECT.x + 15, PREVIOUS_LEADER_RECT.y + 22, false, rgb(0xffffff));
							mDraw.drawArrow(NEXT_LEADER_RECT.x + 15, NEXT_LEADER_RECT.y + 22, true, rgb(0xffffff));
							int count = 0;
							int all = 0;
							for (int k = 0; k < badniks::NUM_BADNIKS; ++k)
							{
								all += raids::canLead(k) ? 1 : 0;
								count += hasLeader(k) ? 1 : 0;
							}
							mDraw.drawText(global::mOxyfontTiny, Recti(LEADER_RECT.x + 4, LEADER_RECT.y + 131, LEADER_RECT.width - 8, 11), std::to_string(count) + " of " + std::to_string(all) + " work for you", 5, rgb(0xc89888));
						}
					}
					const Recti area = (part < raids::NUM_WAVES) ? Recti(158, 30, 156, 146) : OPTIONS_RECT;
					if (begin(SIDE, area, (uint64)(part * 100 + chosen + 1) * 100 + (uint64)std::max(cost - budget, 0) + getPressedHash(Action::CREW_OPTION, Action::CREW_OPTION)))
					{
						for (int k = 0; k < getNumOptions(part); ++k)
						{
							const Recti rect = getOptionRect(part, k);
							const bool isChosen = (k == chosen);
							mDraw.drawPanel(rect, isChosen ? GOLD_COLOR : RAID_COLOR, isPressed(Action::CREW_OPTION, k) ? 256 : isChosen ? 130 : 24, (part == PART_TAUNT) ? 4 : 6);
							const uint32 color = isChosen ? rgb(0xffffff) : rgb(0xe0c8c0);
							if (part == PART_TAUNT)
							{
								mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 5, rect.y + 3, rect.width - 10, 11), fitText(global::mOxyfontTiny, raids::getTaunt(k), rect.width - 10), 5, color);
								continue;
							}
							const raids::Text& text = (part < raids::NUM_WAVES) ? raids::getExtraText((raids::Extra)k) : (part == PART_TWIST) ? raids::getTwistText((heists::Twist)k) : raids::getBossText((heists::Boss)k);
							const int price = (part < raids::NUM_WAVES) ? raids::getCost((raids::Extra)k) : (part == PART_TWIST) ? raids::getCost((heists::Twist)k) : raids::getCost((heists::Boss)k);
							const std::string points = (price == 0) ? std::string("FREE") : (price < 0) ? ("+" + std::to_string(-price)) : std::to_string(price);
							if (part < raids::NUM_WAVES)
							{
								mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 3, rect.y + 6, rect.width - 6, 11), text.mName, 5, color);
								mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 3, rect.y + 19, rect.width - 6, 11), (price == 0) ? points : (points + ((price == 1) ? " point" : " points")), 5, (price == 0) ? rgb(0x80ffa0) : rgb(0xffe060));
							}
							else
							{
								mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 7, rect.y + 4, rect.width - 40, 13), text.mName, 4, color);
								mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + rect.width - 38, rect.y + 4, 32, 13), points, 6, (price <= 0) ? rgb(0x80ffa0) : rgb(0xffe060));
								mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 7, rect.y + 19, rect.width - 12, 11), fitText(global::mOxyfontTiny, text.mDescription, rect.width - 12), 4, isChosen ? rgb(0xfff0c0) : rgb(0xb09890));
							}
						}
					}
					const std::string points = std::to_string(cost) + " of " + std::to_string(budget) + " points";
					const std::string about = (part == PART_TAUNT) ? "They read this when the alarm goes off." : (part < raids::NUM_WAVES) ? (std::string(raids::getExtraText(crew.mExtras[part]).mDescription) + ". " + points + ".") : (cost > budget) ? ("Too expensive! " + points + ".") : (points + " used. More rings stolen or a better vault give you more!");
					drawStatus(Recti(6, 181, 308, 16), about);
					if (begin(BOTTOM, INVITE_RECT, 1 + getPressedHash(Action::CREW_DONE, Action::CREW_DONE)))
						drawTextButton(INVITE_RECT, "DONE", GOLD_COLOR, isPressed(Action::CREW_DONE));
					drawBack();
				}

				// ----- Vaults -----

				void drawVaults()
				{
					const ringbank::Bank& bank = ringbank::get();
					const uint64 balance = ringbank::getBalance();
					const uint32 light = mix(GOLD_COLOR, rgb(0xffffff), 150);
					const Recti top(6, 29, 308, 19);
					if (begin(UPPER, Recti(6, 28, 308, 21), balance * 31 + (uint64)mVaultPage * 7 + getPressedHash(Action::VAULT_PAGE, Action::VAULT_PAGE)))
					{
						mDraw.fill(top, rgb(0x100806));
						const int pages = (ringbank::NUM_VAULTS + VAULTS_PER_PAGE - 1) / VAULTS_PER_PAGE;
						drawTextButton(VAULT_PAGE_RECT, "MORE VAULTS " + std::to_string(mVaultPage + 1) + "/" + std::to_string(pages) + ((mVaultPage + 1 < pages) ? " >" : " <"), light, isPressed(Action::VAULT_PAGE));
						drawBalance(Recti(top.x + 176, top.y, top.width - 176, top.height), balance);
					}

					// One picture each time, they take a moment
					const int firstCard = mVaultPage * VAULTS_PER_PAGE;
					const int lastCard = std::min(firstCard + VAULTS_PER_PAGE, (int)ringbank::NUM_VAULTS);
					int cards = firstCard;
					while (cards < lastCard && !mVaultCards[cards].empty())
						++cards;
					if (cards < lastCard)
					{
						drawVaultCard(cards, VAULT_CARD_WIDTH, VAULT_CARD_HEIGHT, mVaultCards[cards]);
						++cards;
					}

					uint64 hash = (uint64)cards * 7 + (uint64)mVault * 131 + (uint64)bank.getCurrentVault() * 1009 + balance * 100003 + getPressedHash(Action::VAULT, Action::VAULT);
					for (int k = 0; k < ringbank::NUM_VAULTS; ++k)
						hash = hash * 31 + bank.getVault(k).mLevel * 2 + (ringbank::isHeistOpen(k) ? 1 : 0);
					if (begin(LIST, Recti(6, 51, 308, 123), hash))
					{
						if (cards < lastCard)			// Not the ones of the other page
							mDraw.fill(Recti(6, 51, 308, 123), rgb(0x100806));
						for (int k = firstCard; k < cards; ++k)
						{
							const Recti rect = getVaultRect(k);
							const ringbank::Vault& vault = bank.getVault(k);
							const bool owned = (vault.mLevel > 0);
							const bool chosen = (mVault == k);
							const bool current = (bank.getCurrentVault() == k);
							const uint32 neon = current ? RADAR_COLOR : owned ? GOLD_COLOR : rgb(0x606880);
							mDraw.drawPanel(rect, chosen ? rgb(0xffffff) : neon, (chosen || isPressed(Action::VAULT, k)) ? 256 : 40, 4);
							const Recti picture(rect.x + 2, rect.y + 2, VAULT_CARD_WIDTH, VAULT_CARD_HEIGHT);
							mDraw.setClip(picture);
							for (int y = 0; y < picture.height; ++y)
							{
								for (int x = 0; x < picture.width; ++x)
								{
									// It gets darker behind the text
									const int dark = std::max((y - 30) * 6, 0) + (owned ? 0 : 70);
									mDraw.blend(picture.x + x, picture.y + y, mix(mVaultCards[k][(size_t)(x + y * picture.width)], rgb(0x04060c), std::min(dark, 210)), 255);
								}
							}
							mDraw.drawText(global::mOxyfontSmall, Recti(picture.x + 5, picture.y + 40, 100, 14), getVaultTheme(k).mName, 4, rgb(0xffffff));
							mDraw.drawText(global::mOxyfontTiny, Recti(picture.x + 5, picture.y + 32, 90, 10), "+" + formatNumber(ringbank::getVaultRate(k, std::max<uint32>(vault.mLevel, 1))) + " A MINUTE", 4, owned ? rgb(0xffe890) : rgb(0xe0e0e8));
							if (owned)
							{
								mDraw.drawText(global::mOxyfontSmall, Recti(picture.x + 80, picture.y + 40, picture.width - 85, 14), "LV " + std::to_string(vault.mLevel), 6, rgb(0xffe060));
								if (current)
									mDraw.drawText(global::mOxyfontTiny, Recti(picture.x + 5, picture.y + 4, 60, 10), "YOU ARE HERE", 4, rgb(0x90ffb0));
								if (ringbank::isHeistOpen(k))
									drawLamp(rect, true);
							}
							else
							{
								const uint32 price = ringbank::getVaultPrice(k);
								mDraw.drawDigits(picture.x + picture.width - 6, picture.y + 42, formatNumber(price), (balance >= price) ? rgb(0xffc030) : rgb(0xe06040), false);
								mDraw.drawIcon(Icon::LOCK, picture.x + picture.width - 21, picture.y + 4, 240);
							}
							mDraw.resetClip();
						}
					}

					const ringbank::Vault& vault = bank.getVault(mVault);
					drawStatus(Recti(6, 180, 308, 16), (vault.mLevel == 0) ? (std::string("Robotnik: ") + getVaultTheme(mVault).mDescription) :
							   (getLevelName(vault.mLevel) + ". Heist " + std::to_string(vault.mHeist) + " is next. Bonus: up to " + formatNumber(ringbank::getHeistBonus(ringbank::HEIST_RINGS, mVault, vault.mLevel, vault.mHeist)) + " rings"));
					if (begin(BOTTOM, Recti(6, 204, 236, 30), hash * 31 + getPressedHash(Action::BUY_VAULT, Action::BETTER_VAULT)))
					{
						const uint32 price = (vault.mLevel == 0) ? ringbank::getVaultPrice(mVault) : ringbank::getLevelPrice(vault.mLevel);
						const bool affordable = (balance >= price);
						if (vault.mLevel == 0)
						{
							drawTextButton(INVITE_RECT, affordable ? ("BUY FOR " + formatNumber(price) + " RINGS") : (formatNumber(price - balance) + " RINGS TO GO"), GOLD_COLOR, isPressed(Action::BUY_VAULT), affordable);
						}
						else if (mVault == bank.getCurrentVault())
						{
							drawTextButton(INVITE_RECT, "LEVEL " + std::to_string(vault.mLevel + 1) + " FOR " + formatNumber(price) + " RINGS", GOLD_COLOR, isPressed(Action::BETTER_VAULT), affordable);
						}
						else
						{
							drawTextButton(ACCEPT_RECT, "MOVE IN", rgb(0x40f080), isPressed(Action::MOVE_IN));
							drawTextButton(DECLINE_RECT, "LV " + std::to_string(vault.mLevel + 1) + ": " + formatNumber(price), GOLD_COLOR, isPressed(Action::BETTER_VAULT), affordable);
						}
					}
					drawBack();
				}

				// ----- Badnik Radar -----

				void drawBadnikRadar(bool animate)
				{
					mBadnikRadar.prepare();
					if (animate)
					{
						mBadnikRadar.step(SCOPE_RECT, mFingerDown && mTouched.mAction == Action::NONE, mFinger);
						mBadnikRadar.drawScope(mDraw, SCOPE_RECT, RADAR_COLOR);
						join(mArea, SCOPE_RECT);
					}
					if (begin(SIDE, SIGNAL_RECT, mBadnikRadar.getInfoHash()))
						mBadnikRadar.drawInfo(mDraw, SIGNAL_RECT, RADAR_COLOR);
					drawStatus(Recti(6, 180, 308, 16), mBadnikRadar.getStatus());

					const BadnikRadar::State state = mBadnikRadar.getState();
					const bool available = (badniks::getSignalsLeft() > 0);
					if (begin(BOTTOM, Recti(6, 204, 236, 30), (uint64)state * 4 + (available ? 1 : 0) + getPressedHash(Action::SCAN, Action::SCAN) + getPressedHash(Action::VIEW, Action::VIEW)))		// The pet is on the same page
					{
						const bool pressed = isPressed(Action::SCAN);
						if (state == BadnikRadar::State::IDLE)
							drawTextButton(SCAN_RECT, available ? "SCAN!" : "NO SIGNAL", RADAR_COLOR, pressed, available);
						else if (state == BadnikRadar::State::CAUGHT)
							drawTextButton(SCAN_RECT, "NICE!", GOLD_COLOR, pressed);
						else
							drawTextButton(SCAN_RECT, "STOP", rgb(0xf04848), pressed);
						drawTextButton(PET_RECT, "PET", PET_COLOR, isPressed(Action::VIEW, (int)View::PET - 1), badniks::get().getNumKinds() > 0);
						drawTextButton(COLLECTION_RECT, "COLLECTION", theme().mLine, isPressed(Action::VIEW, (int)View::BADNIKS - 1));
					}
					drawBack();
				}

				void drawAlbum(bool animate)
				{
					if (mAlbum.prepare())
						mShown[LIST] = 0;
					if (animate)
					{
						++mAlbumTick;
						if (mAlbum.getSelected() >= 0 && mAlbumTick % 5 == 0)
							mShown[LIST] = 0;
					}
					if (begin(LIST, Recti(6, 30, 308, 146), (uint64)(mAlbum.getPage() * 100 + mAlbum.getSelected() + 1) + getPressedHash(Action::BADNIK, Action::BADNIK)))
					{
						for (int k = 0; k < BadnikAlbum::CELLS; ++k)
							mAlbum.drawCell(mDraw, getBadnikRect(k), k, mAlbumTick, isPressed(Action::BADNIK, k));
					}
					drawStatus(Recti(6, 180, 308, 16), mAlbum.getStatus());
					if (begin(BOTTOM, Recti(6, 204, 236, 30), (uint64)mAlbum.getPage() + (uint64)(mAlbum.getSelected() + 1) * 100 + getPressedHash(Action::PREVIOUS_BADNIKS, Action::ADOPT)))
					{
						mDraw.drawPanel(PREVIOUS_PEOPLE_RECT, RADAR_COLOR, isPressed(Action::PREVIOUS_BADNIKS) ? 256 : 90, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
						mDraw.drawPanel(NEXT_PEOPLE_RECT, RADAR_COLOR, isPressed(Action::NEXT_BADNIKS) ? 256 : 90, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						mDraw.drawArrow(PREVIOUS_PEOPLE_RECT.x + 22, PREVIOUS_PEOPLE_RECT.y + 14, false, rgb(0xffffff));
						mDraw.drawArrow(NEXT_PEOPLE_RECT.x + 22, NEXT_PEOPLE_RECT.y + 14, true, rgb(0xffffff));
						const int kind = mAlbum.getSelected();
						const bool mine = (pet::get().getCurrent() >= 0 && (kind < 0 || kind == pet::get().getCurrent()));
						drawTextButton(ADOPT_RECT, mine ? "MY PET" : "ADOPT", PET_COLOR, isPressed(Action::ADOPT), mine || (kind >= 0 && badniks::get().getCount(kind) > 0));
						mDraw.drawLabel(Recti(56, 204, 50, 30), String(0, "%d/%d", mAlbum.getPage() + 1, BadnikAlbum::NUM_PAGES).toStdString(), rgb(0xffffff));
					}
					drawBack();
				}

				// ----- The pet -----

				void drawPet(bool animate)
				{
					const pet::Look look = pet::get().getLook();
					if (!look.isValid())
						return;
					const bool busy = mPetRoom.prepare();
					if (animate || busy)
					{
						// Somebody's pet that's nearby comes along
						const Friend* visitor = nullptr;
						for (const Friend& other : mFriends)
						{
							if (nullptr == visitor && isNearby(other) && pet::Look::unpack(other.mNote.mPet).isValid())
								visitor = &other;
						}
						mPetRoom.setVisitor((nullptr != visitor) ? visitor->mNote.mId : 0, (nullptr != visitor) ? visitor->mNote.mName : std::string(), (nullptr != visitor) ? pet::Look::unpack(visitor->mNote.mPet) : pet::Look());
						const Vec2i finger((mFinger.x - ROOM_RECT.x) / 2, (mFinger.y - ROOM_RECT.y) / 2);
						mPetRoom.step(mFingerDown && mTouched.mAction == Action::NONE && ROOM_RECT.contains(mFinger), finger);
						mPetRoom.draw(mDraw, ROOM_RECT.x, ROOM_RECT.y);
						join(mArea, ROOM_RECT);
					}

					const pet::Keeper::Pet& state = pet::get().getPet(look.mKind);
					const uint64 month = (uint64)(pet::isHatThere(pet::Hat::SANTA) ? 1 : 0);
					if (begin(MIDDLE, PET_INFO_RECT, (((uint64)look.pack() * 1000003 + state.mFriendship) * 4 + (uint64)mPetPalette) * 32 + (uint64)pet::getMealsLeft() * 2 + month + getPressedHash(Action::SWATCH, Action::PET_INFO)))
						drawPetInfo(look, state);
					drawStatus(Recti(6, 182, 308, 16), mPetRoom.getStatus());

					const bool follows = pet::get().isFollowing();
					if (begin(BOTTOM, Recti(6, 204, 236, 30), (uint64)mPetPalette * 8 + (follows ? 4 : 0) + (pet::getMealsLeft() > 0 ? 1 : 0) + getPressedHash(Action::FEED, Action::FOLLOW)))
					{
						drawTextButton(getPetButtonRect(0), "FEED", GOLD_COLOR, isPressed(Action::FEED), pet::getMealsLeft() > 0);
						drawTextButton(getPetButtonRect(1), "COLOR", PET_COLOR, isPressed(Action::COLORS) || mPetPalette == Palette::COLORS);
						drawTextButton(getPetButtonRect(2), "HAT", PET_COLOR, isPressed(Action::HATS) || mPetPalette == Palette::HATS);
						drawTextButton(getPetButtonRect(3), follows ? "COMES" : "STAYS", follows ? rgb(0x40f080) : theme().mLine, isPressed(Action::FOLLOW));
					}
					drawBack();
				}

				void drawPetInfo(const pet::Look& look, const pet::Keeper::Pet& state)
				{
					const Recti& rect = PET_INFO_RECT;
					if (mPetPalette == Palette::NONE)
					{
						mDraw.drawPanel(rect, PET_COLOR, isPressed(Action::PET_INFO) ? 110 : 24, 7);
						mDraw.drawText(global::mOxyfontSmall, Recti(rect.x + 10, rect.y + 2, 120, rect.height - 3), badniks::getInfo(look.mKind).mName, 4, rgb(0xffffff));
						// A heart for each level, and how far it is to the next one
						const Bitmap& heart = getPetThing(PetThing::HEART);
						for (int k = 0; k < pet::MAX_LEVEL; ++k)
							mDraw.drawBitmap(heart, rect.x + 128 + k * 12, rect.y + 5, (k < look.mLevel) ? Canvas::Look::NORMAL : Canvas::Look::SILHOUETTE, rgb(0xffc8e8));
						const uint32 from = pet::getFriendshipFor(look.mLevel);
						const uint32 to = pet::getFriendshipFor(look.mLevel + 1);
						const int width = 57;
						mDraw.fill(Recti(rect.x + 128, rect.y + 17, width, 4), rgb(0x04060c));
						mDraw.fill(Recti(rect.x + 128, rect.y + 17, (to > from) ? (int)((state.mFriendship - from) * (uint32)width / (to - from)) : width, 4), (to > from) ? PET_COLOR : GOLD_COLOR);
						// Today's meals
						const int meals = pet::getMealsLeft();
						mDraw.drawText(global::mOxyfontTiny, Recti(rect.x + 200, rect.y + 1, 60, rect.height - 2), "MEALS", 4, mix(PET_COLOR, rgb(0xffffff), 150));
						const Bitmap& ring = getPetThing(PetThing::RING);
						for (int k = 0; k < 3; ++k)
							mDraw.drawBitmap(ring, rect.x + 252 + k * 15, rect.y + 9, (k < meals) ? Canvas::Look::NORMAL : Canvas::Look::SILHOUETTE, rgb(0xfff0a0));
						return;
					}
					if (mPetPalette == Palette::COLORS)
					{
						for (int k = 0; k < pet::NUM_COLORS; ++k)
						{
							const pet::Color color = (pet::Color)k;
							const Recti cell = getSwatchRect(k);
							const bool chosen = (look.mColor == color);
							const bool there = (color == pet::Color::GOLD) ? badniks::get().hasGold(look.mKind) : (color != pet::Color::RAINBOW || look.mLevel >= pet::MAX_LEVEL);
							const float x = (float)(cell.x + 11);
							const float y = (float)(cell.y + 13);
							if (chosen || isPressed(Action::SWATCH, k))
								mDraw.drawDisc(x, y, 11.5f, rgb(0xffffff));
							mDraw.drawDisc(x, y, 9.5f, rgb(0x04060c));
							if (color == pet::Color::NORMAL)
							{
								// As it was: a bit of everything
								static const uint32 PARTS[4] = { rgb(0xf03030), rgb(0xf8d020), rgb(0x30c050), rgb(0x3078f8) };
								for (int py = -8; py <= 8; ++py)
								{
									for (int px = -8; px <= 8; ++px)
									{
										if (px * px + py * py <= 64)
											mDraw.fill(Recti((int)x + px, (int)y + py, 1, 1), PARTS[(px < 0 ? 0 : 1) + (py < 0 ? 0 : 2)]);
									}
								}
							}
							else if (color == pet::Color::RAINBOW)
							{
								for (int py = -8; py <= 8; ++py)
								{
									const uint32 stripe = getPetSwatch((pet::Color)(1 + (py + 8) * 8 / 17));
									const int reach = (int)std::sqrt((float)(64 - py * py));
									mDraw.fill(Recti((int)x - reach, (int)y + py, reach * 2 + 1, 1), there ? stripe : mix(stripe, rgb(0x101018), 170));
								}
							}
							else
							{
								const uint32 swatch = getPetSwatch(color);
								mDraw.drawDisc(x, y, 8.0f, there ? swatch : mix(swatch, rgb(0x101018), 170));
								mDraw.drawDisc(x - 2.5f, y - 3.0f, 2.0f, rgb(0xffffff), there ? 130 : 40);
							}
							if (!there)
								mDraw.drawIcon(Icon::LOCK, cell.x + 3, cell.y + 5, 256);
						}
						return;
					}
					for (int k = 0; k < pet::NUM_HATS; ++k)
					{
						const pet::Hat hat = (pet::Hat)k;
						const Recti cell = getHatRect(k);
						const bool there = pet::isHatThere(hat);
						mDraw.drawPanel(Recti(cell.x, cell.y, cell.width - 2, cell.height), PET_COLOR, isPressed(Action::HAT, k) ? 256 : (look.mHat == hat) ? 170 : there ? 30 : 6, 5);
						const Bitmap icon = makeHatIcon(hat);
						if (icon.empty())
							mDraw.drawText(global::mOxyfontTiny, Recti(cell.x, cell.y, cell.width - 2, cell.height), "NONE", 5, rgb(0xffffff));
						else
							mDraw.drawBitmap(icon, cell.x + 18 - icon.getWidth() / 2 - (there ? 0 : 8), cell.y + 13 - icon.getHeight() / 2, there ? Canvas::Look::NORMAL : Canvas::Look::SILHOUETTE, rgb(0xffd8f0));
						if (!there)
							mDraw.drawText(global::mOxyfontTiny, Recti(cell.x + 17, cell.y, 19, cell.height), (hat == pet::Hat::SANTA) ? std::string("DEC") : (hat == pet::Hat::HALO) ? std::string("x5") : ("LV" + std::to_string(pet::getHatLevel(hat))), 5, rgb(0xb090a0));
					}
				}

				// ----- Egg Radio -----

				void drawRadio(bool animate)
				{
					const bool on = (radio::getStation() >= 0);
					const bool playing = on && radio::isPlaying();
					const radio::Station& station = radio::getStation(mStation);
					const uint32 glow = on ? rgb(0xffb040) : rgb(0x705040);

					// The needle glides to the next station
					if (animate)
					{
						const float goal = (float)mStation;
						mNeedle += clamp((goal - mNeedle) * 0.35f, -4.0f, 4.0f);
						if (std::fabs(goal - mNeedle) < 0.02f)
							mNeedle = goal;
					}
					if (begin(UPPER, DIAL_RECT, (uint64)(mNeedle * 100.0f) * 100 + (uint64)mStation * 1000003 + (on ? 1 : 0) + getPressedHash(Action::PREVIOUS_STATION, Action::NEXT_STATION)))
					{
						mDraw.drawPanel(PREVIOUS_STATION_RECT, RADIO_COLOR, isPressed(Action::PREVIOUS_STATION) ? 256 : 90, 8, Canvas::TOP_LEFT | Canvas::BOTTOM_LEFT);
						mDraw.drawPanel(NEXT_STATION_RECT, RADIO_COLOR, isPressed(Action::NEXT_STATION) ? 256 : 90, 8, Canvas::TOP_RIGHT | Canvas::BOTTOM_RIGHT);
						mDraw.drawArrow(PREVIOUS_STATION_RECT.x + 21, PREVIOUS_STATION_RECT.y + 36, false, rgb(0xffffff));
						mDraw.drawArrow(NEXT_STATION_RECT.x + 21, NEXT_STATION_RECT.y + 36, true, rgb(0xffffff));
						const Recti display(DIAL_RECT.x + 47, DIAL_RECT.y, DIAL_RECT.width - 94, DIAL_RECT.height);
						mDraw.fill(display, mix(rgb(0x000000), RADIO_COLOR, 150));
						for (int y = 1; y < display.height - 1; ++y)
							mDraw.fill(Recti(display.x + 1, display.y + y, display.width - 2, 1), mix(rgb(0x140a06), glow, (on ? 60 : 14) - y / 3 + ((y & 1) ? 0 : 6)));
						const float frequency = 87.5f + (float)mStation * 0.5f;
						mDraw.drawText(global::mOxyfontTiny, Recti(display.x + 8, display.y + 5, 80, 10), String(0, "%.1f MHz", frequency).toStdString(), 4, glow);
						mDraw.drawText(global::mOxyfontTiny, Recti(display.x + 8, display.y + 5, display.width - 16, 10), on ? "ON AIR" : "OFF", 6, on ? rgb(0xff6050) : glow);
						mDraw.drawText(global::mOxyfontRegular, Recti(display.x, display.y + 18, display.width, 18), station.mName, 5, on ? rgb(0xffffff) : rgb(0xb0a090));
						// The scale
						const int left = display.x + 12;
						const float step = (float)(display.width - 24) / (float)(radio::getNumStations() - 1);
						for (int k = 0; k < radio::getNumStations(); ++k)
						{
							const bool large = (k % 5 == 0);
							mDraw.fill(Recti(left + roundToInt((float)k * step), display.y + (large ? 46 : 51), 1, large ? 14 : 9), mix(rgb(0x140a06), glow, 200));
						}
						const int x = left + roundToInt(mNeedle * step);
						mDraw.fill(Recti(x - 1, display.y + 42, 3, 24), rgb(0xff4030));
						mDraw.fill(Recti(x, display.y + 42, 1, 24), rgb(0xffc0a0));
					}

					// The speakers left and right, with the bars in between
					if (animate)
						mShown[MIDDLE] = 0;
					if (begin(MIDDLE, SPEAKER_RECT, 1))
					{
						const Recti& rect = SPEAKER_RECT;
						mDraw.drawPanel(rect, RADIO_COLOR, 14, 10);
						const float beat = playing ? std::fabs(std::sin(mTime * 7.0f)) : 0.0f;
						for (int side = 0; side < 2; ++side)
						{
							const float x = (float)(side ? (rect.x + rect.width - 36) : (rect.x + 36));
							const float y = (float)rect.y + 33.0f;
							mDraw.drawDisc(x, y, 26.0f, rgb(0x0a0c14));
							mDraw.drawDisc(x, y, 24.5f, rgb(0x787f92));
							mDraw.drawDisc(x, y, 22.0f, rgb(0x14161e));
							mDraw.drawDisc(x, y, 17.0f + beat * 1.6f, rgb(0x343a4a));
							mDraw.drawDisc(x, y, 8.0f + beat * 1.6f, mix(rgb(0x202430), RADIO_COLOR, on ? 200 : 60));
							mDraw.drawDisc(x - 2.0f, y - 2.5f, 3.0f, rgb(0xffffff), 90);
						}
						const int bars = 18;
						for (int k = 0; k < bars; ++k)
						{
							const float wave = std::sin(mTime * (3.1f + (float)(k * 7 % 5) * 0.9f) + (float)k * 1.7f) * 0.5f + 0.5f;
							const float level = playing ? (0.15f + 0.85f * wave * (0.55f + 0.45f * std::sin(mTime * 9.0f + (float)k * 0.4f))) : 0.0f;
							for (int j = 0; j < 9; ++j)
							{
								const uint32 color = (j >= 7) ? rgb(0xff4030) : (j >= 5) ? rgb(0xffc030) : rgb(0x40e070);
								const bool lit = playing && ((float)j < level * 9.0f || j == 0);
								mDraw.fill(Recti(rect.x + 74 + k * 9, rect.y + rect.height - 12 - j * 6, 7, 4), lit ? color : mix(rgb(0x06080e), color, 34));
							}
						}
					}
					drawStatus(Recti(6, 177, 308, 24), !on ? std::string("DJ Robotnik: Turn me on! The show must go on!") : playing ? (std::string("DJ Robotnik: ") + station.mLine) : std::string("It plays in an act. Boss fights keep their own music."));

					if (begin(BOTTOM, Recti(6, 204, 236, 30), (on ? 1 : 0) + getPressedHash(Action::RADIO_POWER, Action::SURPRISE)))
					{
						drawTextButton(ACCEPT_RECT, on ? "TURN OFF" : "PLAY", on ? rgb(0xf04848) : rgb(0x40f080), isPressed(Action::RADIO_POWER));
						drawTextButton(DECLINE_RECT, "SURPRISE ME", RADIO_COLOR, isPressed(Action::SURPRISE));
					}
					drawBack();
				}

			public:
				uint8 mCharacters = 0;			// This player's, for the emotes
				Look mLook;

			private:
				Canvas mDraw;
				Area mArea;
				int mTheme = 0;
				View mView = View::HOME;
				View mReportCameFrom = View::PHOTOS;
				bool mEverything = false;
				uint64 mShown[_NUM_PARTS] = { 0 };		// What each part showed last
				uint64 mNow = 0;
				float mTime = 0.0f;
				float mRefreshTime = -100.0f;
				float mAnimationTime = -1.0f;

				std::vector<Button> mButtons;
				Button mPressed;				// With the finger on it right now
				Button mTouched;				// Where the touch started
				Swap mSwap;
				int mArmed = -1;				// The prank that was explained and goes out with the next tap; 100 for giving up

				std::vector<uint32> mRadar;
				std::vector<uint8> mAngles;		// 0 outside of it
				std::vector<Friend> mFriends;
				float mFriendsTime = 0.0f;
				uint64 mSelected = 0;			// 0 for everyone
				std::vector<online::Contact> mContacts;
				float mContactsTime = 0.0f;
				std::string mTyped;				// Of a friend code
				int mPage = 0;
				SpriteFrame mMonitors[12];
				SpriteFrame mFlickyPicture;
				int mPrankRow = 0;			// None (the faces are there), or 1 and up: see getPrankGroup
				int mPrankGroup = 0;		// The last one that was open

				Call mCall;
				Bitmap mCallHead;
				int mCallFace = 0;

				friends::Race mRace;
				RaceStep mLastStep = RaceStep::SETUP;
				int mAct = 0;
				bool mIsCoop = false;
				int mCoopAct = 0;

				BankMachine mBank;
				bool mVisited = false;			// Someone has to be wiped away
				VaultDefense mDefense;
				int mVault = 0;					// The chosen one
				int mVaultPage = 0;
				int mGadget = 0;				// This one, too
				bool mWantsDaily = false;		// The heist of the day, not the vault's own
				int mCrewPart = 0;				// Which wave, or one of the parts after them
				bool mWantsToTry = false;
				uint64 mTarget = 0;
				BadnikPicture mCrewPictures[raids::NUM_WAVES];
				std::vector<uint32> mVaultCards[ringbank::NUM_VAULTS];
				float mDefenseTime = 0.0f;
				int mUpgrade = 0;				// The chosen one
				BadnikRadar mBadnikRadar;
				BadnikAlbum mAlbum;
				PetRoom mPetRoom;
				FlickbookApp mFlickbook;
				float mFlickbookCheck = 0.0f;	// Since the last look at what's new there
				enum class Palette { NONE, COLORS, HATS };
				Palette mPetPalette = Palette::NONE;	// Instead of its hearts
				int mAlbumTick = 0;
				int mStation = 10;				// Of the radio, also while it's off. IceCap, as anybody would think that Angel Island's is a mistake
				float mNeedle = 0.0f;
				Vec2i mFinger;
				bool mFingerDown = false;

				uint64 mPerson = 0;				// In the log
				int mPeoplePage = 0;
				std::vector<uint32> mBigFace;
				uint64 mBigFaceOf = ~(uint64)0;
				uint8 mSonicSlot = 1;			// For the race: Sonic, or one of a mod

				std::string mStatus;
				uint32 mStatusColor = 0;
				float mStatusTime = 0.0f;
				std::string mReportText;		// Of a bug report. It stays until it has arrived, also if they look something up in between
				bool mReportWithClip = true;
				bool mReportWithLog = true;
				bugreport::State mReportState = bugreport::State::IDLE;
				std::string mMovingText;		// The one that's too long
				float mMovingSince = 0.0f;
			};

			GearPage gPage;
			bool gOpen = false;
			bool gLent = false;				// The screen, to something else
			float gNewsTime = 0.0f;		// The light of the button
			int gNearby = 0;

			const char* const ALARM_NAMES[ringbank::NUM_VAULTS] = { "RING BANK", "SKY DECK", "ENGINE ROOM", "CARGO BELT", "MUSHROOM CELLAR", "SUNKEN PALACE", "ICE BOX", "LAS EGGAS" };

			void updateAlarm(float timeElapsed)
			{
				if (gAlarmVault < 0 || (gOpen && gPage.isDefending()))
					return;
				const float before = gAlarmTime;
				gAlarmTime += timeElapsed;
				if (gAlarmTime < ALARM_DELAY)
					return;
				if (before < ALARM_DELAY)
				{
					notificationlight::pulse(notificationlight::Color::PINK);
					addPopup("Robotnik", "ALARM! They're robbing my vault! HURRY!", -1);
				}
				const float since = gAlarmTime - ALARM_DELAY;
				if (since < 3.6f && (before < ALARM_DELAY || std::floor(since / 0.9f) != std::floor((before - ALARM_DELAY) / 0.9f)))
					AudioOut::instance().playAudioDirect(0x86, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND);		// Launch Base's alarm
				gNewsTime += (gNewsTime < 0.5f) ? 1.0f : 0.0f;		// The button blinks until someone comes
				if (gAlarmTime >= ALARM_DELAY + ALARM_TIME)
				{
					RMX_LOG_INFO("Ring Bank: nobody came to help");
					gAlarmVault = -1;
					addPopup("Robotnik", "Too late. They took my LUNCH, too!", -1);
				}
			}

			void updateRaid(float timeElapsed)
			{
				// The ones that left with an answer
				int stolen = 0;
				if (gPage.takeRaidResult(stolen) && gRaid.mFrom != 0)
				{
					RMX_LOG_INFO("Gear: " << gRaid.mName << "'s raid is over, " << stolen << " rings stolen");
					answerRaid(gRaid.mFrom, stolen);
					gRaid = Raid();
				}
				for (size_t k = 0; k < gRaidAnswers.size(); ++k)
				{
					RaidAnswer& answer = gRaidAnswers[k];
					answer.mTime += timeElapsed;
					if (friends::sendRaidResult(answer.mResult, answer.mTo) || answer.mTime > 600.0f)
					{
						gRaidAnswers.erase(gRaidAnswers.begin() + k);
						break;
					}
				}

				if (gRaid.mFrom == 0 || (gOpen && gPage.isDefending()))
					return;
				if (gRaid.mIsFighting)			// It was over before it started
				{
					answerRaid(gRaid.mFrom, 10);
					gRaid = Raid();
					return;
				}
				const float before = gRaid.mTime;
				gRaid.mTime += timeElapsed;
				if (gRaid.mTime < RAID_DELAY)
					return;
				if (before < RAID_DELAY)
				{
					notificationlight::pulse(notificationlight::Color::PINK);
					addPopup(gRaid.mName, gOpen ? "is raiding your vault! DEFEND it!" : "is raiding your vault! Open the Gear!", -1);
					if (gRaid.mHasCrew)
						addPopup(gRaid.mName, std::string("\"") + raids::getTaunt(gRaid.mCrew.mTaunt) + "\"", -1);
				}
				const float since = gRaid.mTime - RAID_DELAY;
				if (since < 2.7f && (before < RAID_DELAY || std::floor(since / 0.9f) != std::floor((before - RAID_DELAY) / 0.9f)))
					AudioOut::instance().playAudioDirect(0x86, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_MENU + AudioOut::CONTEXT_SOUND);
				gNewsTime += (gNewsTime < 0.5f) ? 1.0f : 0.0f;
				if (since >= RAID_TIME)
				{
					RMX_LOG_INFO("Gear: nobody defended the vault against " << gRaid.mName);
					addPopup("Robotnik", gRaid.mName + "'s badniks went home. BORED!", -1);
					answerRaid(gRaid.mFrom, heists::RAID_NOBODY_CAME);
					gRaid = Raid();
				}
			}

			void onRaid(const Mailbox::Received& received)
			{
				RMX_LOG_INFO("Gear: raid " << (int)received.mMessage.mValue << " from " << received.mName);
				if (!features::isOn(features::Feature::RAIDS) || gRaid.mFrom != 0)
				{
					answerRaid(received.mFrom, heists::RAID_BUSY);
					return;
				}
				passersby::onEvent(received.mFrom, passersby::Event::PRANK_GOT);
				gRaid = Raid();
				gRaid.mFrom = received.mFrom;
				gRaid.mName = received.mName;
				gRaid.mSquad = received.mMessage.mValue;
				gRaid.mHasCrew = raids::unpack(received.mMessage.mValue, received.mMessage.mNumber, gRaid.mCrew);
				gPage.setTarget(received.mFrom);		// For the revenge
			}

			void onRaidResult(const Mailbox::Received& received)
			{
				const auto it = std::find(gRaidsSent.begin(), gRaidsSent.end(), received.mFrom);
				if (it == gRaidsSent.end())
					return;
				gRaidsSent.erase(it);
				const uint8 result = received.mMessage.mValue;
				RMX_LOG_INFO("Gear: result of the raid from " << received.mName << ": " << (int)result);
				if (result == heists::RAID_BUSY)
				{
					addPopup(received.mName, "is being robbed already! Try later.", -1);
					return;
				}
				const int stolen = (result == heists::RAID_NOBODY_CAME) ? 5 : (int)result;
				const uint32 paid = ringbank::payRaid((uint32)stolen * 2);
				{
					raids::Record& record = raids::get();
					const int before = getRaidBudget();
					record.mStolen += (uint32)stolen;
					raids::save();
					if (getRaidBudget() > before)
						addPopup("Raid crew", "One more point: " + std::to_string(getRaidBudget()) + " for your next raid!", -1);
				}
				const std::string share = (paid > 0) ? (" +" + std::to_string(paid) + " for you!") : std::string();
				addPopup(received.mName, (result == heists::RAID_NOBODY_CAME) ? ("wasn't home." + share) : (stolen == 0) ? std::string("kept every single ring! Grr!") : ("lost " + std::to_string(stolen) + " of 30 rings!" + share), getFaceIndex(received.mCharacters, received.mLook, (stolen == 0) ? 0 : 1));
				gPage.setStatus((stolen == 0) ? (received.mName + " beat your raid! Every ring is still there.") : ("Your badniks are back with " + std::to_string(stolen) + " rings!" + share), (stolen == 0) ? WARNING_COLOR : rgb(0x80ffa0), 8.0f);
				gearsounds::play((stolen == 0) ? Sound::LOSE : Sound::WIN);
			}

			void updateRaceNews()
			{
				friends::Race race;
				const racetalk::News news = friends::takeRaceNews(race);
				switch (news)
				{
					case racetalk::News::INVITED:
					{
						if (liverace::isActive())		// One at a time
						{
							friends::answerRace(false);
							break;
						}
						const std::string wish = (race.mAct & coop::INVITE_FLAG) ? "wants to play together!" : "wants to race!";
						RMX_LOG_INFO("Gear: " << race.mPartnerName << " " << wish);
						addPopup(race.mPartnerName, gOpen ? wish : (wish + " Open the Gear."), -1);
						gearsounds::play(Sound::MESSAGE);
						notificationlight::pulse(notificationlight::Color::PINK);
						break;
					}
					case racetalk::News::DECLINED:
					case racetalk::News::NO_ANSWER:
					case racetalk::News::CANCELLED:
					case racetalk::News::LOST:
					{
						const std::string text = (news == racetalk::News::DECLINED) ? "can't play right now." : (news == racetalk::News::NO_ANSWER) ? "didn't answer." : (news == racetalk::News::CANCELLED) ? "took it back." : "couldn't be reached.";
						addPopup(race.mPartnerName, text, -1);
						gPage.setStatus(race.mPartnerName + " " + text, WARNING_COLOR);
						gearsounds::play(Sound::REFUSED);
						break;
					}
					default:
						break;
				}
				if (friends::getRace().mState == racetalk::State::INVITED)
					gNewsTime += (gNewsTime < 0.5f) ? 1.0f : 0.0f;		// The button blinks until there's an answer
			}
		}


		void onActCompleted()
		{
			// Rare, so it stays a surprise
			static uint32 random = (uint32)svcGetSystemTick() | 1;
			random ^= random << 13;
			random ^= random >> 17;
			random ^= random << 5;
			random ^= (uint32)(svcGetSystemTick() >> 4);
			if (gAlarmVault >= 0 || !features::isOn(features::Feature::SONIC_GEAR) || !features::isOn(features::Feature::BANK_ALARM) || (random >> 4) % ALARM_CHANCE != 0 || liverace::isActive())
				return;
			int vaults[ringbank::NUM_VAULTS];
			int count = 0;
			for (int k = 0; k < ringbank::NUM_VAULTS; ++k)
			{
				if (ringbank::get().ownsVault(k))
					vaults[count++] = k;
			}
			gAlarmVault = vaults[(random >> 16) % count];
			gAlarmTime = 0.0f;
			RMX_LOG_INFO("Ring Bank: alarm in vault " << gAlarmVault);
		}

		std::string getZoneText(uint8 zoneIndex, uint8 act)
		{
			const SharedDatabase::Zone* zone = SharedDatabase::getZoneByInternalIndex(zoneIndex);
			if (nullptr == zone)
				return std::string();
			if (act >= 0x80)		// One of the Act Machine's
			{
				const std::string madeName = madeact::getNameFromCode(zoneIndex, act);
				if (!madeName.empty())
					return madeName;
			}
			std::string name = zone->mDisplayName;
			if (name.length() > 5 && name.compare(name.length() - 5, 5, " Zone") == 0)
				name.resize(name.length() - 5);
			return name + ((zone->mActsNormal > 1 && act < 2) ? (" " + std::to_string(act + 1)) : std::string());
		}

		void showNotice(const std::string& name, const std::string& text)
		{
			addPopup(name, text, -1);
		}

		std::string getSparkLine(uint32 count)
		{
			static const char* const LINES[8] = { "Shh! I'm holding this wall up.", "You found me! I only live here.", "Oh, hi! Mind the wires.", "Again?! I need better hiding spots.",
												  "I was counting pixels. 61,440 so far!", "Robotnik doesn't know I'm here. Shh!", "Psst... your ring count looks great!", "Caught! OK, your turn to hide." };
			if (count <= 1)
				return "You found me! I hid in here. Have some rings!";
			if (count % 10 == 0)
				return "That's " + std::to_string(count) + " times now! You're good at this.";
			return LINES[count % 8];
		}

		void setStatus(const std::string& text)
		{
			gPage.setStatus(text, WARNING_COLOR, 8.0f);
		}

		void lendScreen(bottomscreen::Page* page)
		{
			// Without the Gear, that's just the one page
			gLent = (nullptr != page);
			bottomscreen::showPage(gLent ? page : gOpen ? &gPage : nullptr);
		}

		uint8 getCharacters()	{ return gPage.mCharacters; }
		bool isBusy()			{ return gOpen && !gPage.isAtHome(); }
		bool isDefending()		{ return gOpen && gPage.isDefending(); }
		Look getLook()			{ return gPage.mLook; }

		void setCharacters(uint8 characters, const Look& look)
		{
			gPage.mCharacters = characters;
			if (gPage.mLook != look)
				gPage.mLook = look;
		}

		void open()
		{
			if (gOpen || gLent)
				return;
			gPage.reset();
			if (!bottomscreen::showPage(&gPage))
			{
				gPage.release();
				RMX_LOG_INFO("Gear: not enough memory");
				return;
			}
			gOpen = true;
			if (isAlarm())		// Straight there
			{
				ringbank::setCurrentVault(gAlarmVault);
				gPage.openBank("HELP! They're in the vault! Don't just stand there!");
			}
			else if (isRaid())
			{
				gPage.openBank(gRaid.mName + "'s badniks are at the door! DO something!");
			}
			friends::setGearOpen(true);
			gearsounds::play(Sound::OPEN);
		}

		void update(float timeElapsed)
		{
			gearsounds::update(timeElapsed);

			if (gLent)
			{
				gPage.updateFriends(timeElapsed);
				return;
			}

			// Something else, like the preview of a theme, can close it as well
			const bool switchedOn = features::isOn(features::Feature::SONIC_GEAR);
			if (gOpen && (gPage.mWantsToClose || !switchedOn || !bottomscreen::isShowingPage()))
			{
				bottomscreen::showPage(nullptr);
				gPage.release();
				gOpen = false;
				friends::setGearOpen(false);
			}

			if (!switchedOn)
			{
				// What friends send goes nowhere
				Mailbox::Received received;
				friends::takeReceived(received);
				Mailbox::Delivery delivery;
				friends::takeDelivery(delivery);
				gPopups.clear();
				gAlarmVault = -1;
				gRaid = Raid();
				return;
			}
			gPage.updateFriends(timeElapsed);
			updateSentPranks();
			updateUnlocks(timeElapsed);

			// Someone came (the Friends page has its own sound for that)
			const int nearby = gPage.countNearby();
			if (nearby > gNearby && !friends::isPageOpen())
			{
				gearsounds::play(Sound::FRIEND);
				gNewsTime = std::max(gNewsTime, 2.0f);
			}
			gNearby = nearby;

			Mailbox::Received received;
			if (gPopups.size() < 3 && friends::takeReceived(received))
			{
				if (received.mMessage.mKind == Message::Kind::EMOTE)
				{
					const std::string text = emotes::getText(received.mMessage.mValue);
					RMX_LOG_INFO("Gear: " << received.mName << " says " << text);
					addPopup(received.mName, text, getFaceIndex(received.mCharacters, received.mLook, received.mMessage.mValue));
					gPage.setStatus(received.mName + ": " + text, rgb(0xffe060));
					gearsounds::play(Sound::MESSAGE);
				}
				else if (received.mMessage.mKind == Message::Kind::RAID)
				{
					onRaid(received);
				}
				else if (received.mMessage.mKind == Message::Kind::RAID_RESULT)
				{
					onRaidResult(received);
				}
				else if (received.mMessage.mKind == Message::Kind::PRANK_NEWS)
				{
					uint8 prank = 0;
					friends::PrankResult result = friends::PrankResult::CAUGHT;
					if (friends::readPrankNews(received.mMessage.mValue, prank, result))
					{
						const bool hole = (prank == friends::PRANK_BANISH);
						const uint8 job = setSentPrank(prank, received.mFrom, (result == friends::PrankResult::WAITING) ? SentPrank::State::WAITING : (result == friends::PrankResult::DODGED) ? SentPrank::State::DODGED :
															(result == friends::PrankResult::LOST) ? SentPrank::State::LOST : SentPrank::State::HIT);
						const std::string title = pranks::getName(prank);
						const bool golden = friends::isGolden(prank, job);
						if (golden && result == friends::PrankResult::LOST)
							changePaidSwaps(1);
						const std::string text = (golden && result == friends::PrankResult::WENT_OFF) ? (std::string("is ") + GOLDEN_NAMES[job - friends::GOLDEN_SONIC] + " now! Money well spent.") :
												 (golden && result == friends::PrankResult::LOST) ? std::string("couldn't be switched. Your next golden one is free!") :
												 (result == friends::PrankResult::WENT_OFF) ? (title + ((title.back() == '!') ? "" : "!") + " It got them. Hehe...") :
												 (result == friends::PrankResult::LOST) ? (title + ": something was always in the way. Try again!") :
												 (result == friends::PrankResult::CAUGHT) ? (hole ? "fell into your hole! HAHA!" : "is on that trip! Hehe...") :
												 (result == friends::PrankResult::DODGED && !hole && prank != friends::PRANK_WARP) ? (title + ": they got away from it!") :
												 (result == friends::PrankResult::DODGED) ? (hole ? "was too fast for your hole!" : "was too fast for your ring!") : "is busy. Your prank waits there!";
						RMX_LOG_INFO("Gear: " << received.mName << " " << text);
						addPopup(received.mName, text, getFaceIndex(received.mCharacters, received.mLook, (result == friends::PrankResult::CAUGHT || result == friends::PrankResult::WENT_OFF) ? 2 : 1));
						gPage.setStatus(received.mName + " " + text, rgb(0xffe060), 6.0f);
						gearsounds::play(Sound::ARRIVED);
					}
				}
				else if (received.mMessage.mKind == Message::Kind::PRANK && received.mMessage.mValue != friends::PRANK_BOX)
				{
					RMX_LOG_INFO("Gear: prank " << (int)received.mMessage.mValue << " from " << received.mName);
					passersby::onEvent(received.mFrom, passersby::Event::PRANK_GOT);
					if (friends::areWelcomePranks())
						pranks::add(received.mMessage.mValue, received.mName, received.mFrom, friends::getJob(received.mMessage));
					gPage.setStatus(received.mName + " is up to something...", rgb(0xffe060));
				}
				else
				{
					// A prank that looks like a gift gives nothing away here
					const bool prank = (received.mMessage.mKind == Message::Kind::PRANK);
					RMX_LOG_INFO("Gear: a gift from " << received.mName);
					passersby::onEvent(received.mFrom, prank ? passersby::Event::PRANK_GOT : passersby::Event::GIFT_GOT);
					if (prank)
						pranks::add(received.mMessage.mValue, received.mName, received.mFrom, friends::getJob(received.mMessage));
					else
						giftdrop::add(received.mMessage.mValue, received.mName);
					addPopup(received.mName, "has a gift for you!", getFaceIndex(received.mCharacters, received.mLook, 1));
					gPage.setStatus(received.mName + " has a gift for you! It comes while you play.", rgb(0xffe060));
					gearsounds::play(Sound::GIFT);
				}
				notificationlight::pulse(notificationlight::Color::PINK);
				gNewsTime = 5.0f;
			}

			Mailbox::Delivery delivery;
			const bool delivered = friends::takeDelivery(delivery);
			if (delivered && delivery.mMessage.mKind == Message::Kind::RAID)
			{
				const std::string name = gPage.getNameOf(delivery.mBy);
				gPage.setStatus(delivery.mArrived ? ("Your badniks are at " + name + "'s vault! Now wait...") : (name + " was gone. The badniks are back."), delivery.mArrived ? rgb(0x80ffa0) : WARNING_COLOR, 6.0f);
				if (delivery.mArrived)
					gearsounds::play(Sound::ARRIVED);
				else
					gRaidsSent.erase(std::remove(gRaidsSent.begin(), gRaidsSent.end(), delivery.mBy), gRaidsSent.end());
			}
			if (delivered && (delivery.mMessage.mKind == Message::Kind::GIFT || delivery.mMessage.mKind == Message::Kind::PRANK))
			{
				const bool prank = (delivery.mMessage.mKind == Message::Kind::PRANK);
				const std::string name = gPage.getNameOf(delivery.mBy);
				const bool golden = prank && friends::isGolden(delivery.mMessage.mValue, friends::getJob(delivery.mMessage));
				if (golden && !delivery.mArrived)
					changePaidSwaps(1);
				if (prank)
				{
					// Older builds don't tell what happened then, except for a ring or a hole
					const std::vector<Friend> others = friends::getFriends();
					const bool tells = delivery.mMessage.mValue != friends::PRANK_BOX && (delivery.mMessage.mValue == friends::PRANK_WARP || delivery.mMessage.mValue == friends::PRANK_BANISH ||
									   std::any_of(others.begin(), others.end(), [&](const Friend& other) { return other.mNote.mId == delivery.mBy && other.mNote.mKnowsPrankNews; }));
					setSentPrank(delivery.mMessage.mValue, delivery.mBy, !delivery.mArrived ? SentPrank::State::LOST : tells ? SentPrank::State::ARRIVED : SentPrank::State::DONE);
				}
				if (delivery.mArrived)
				{
					passersby::onEvent(delivery.mBy, prank ? passersby::Event::PRANK_SENT : passersby::Event::GIFT_SENT);
					gPage.setStatus(prank ? gPage.getPrankNews(delivery.mBy, delivery.mMessage.mValue, name) : (name + " got your gift!"), rgb(0x80ffa0));
					gearsounds::play(Sound::ARRIVED);
				}
				else
				{
					// Not only for whoever looks at the Gear right now: up to here, it said that it's on its way
					addPopup(name, golden ? std::string("was out of reach. Your next golden Switcheroo is free!") : prank ? (std::string("was out of reach. ") + pranks::getName(delivery.mMessage.mValue) + " didn't get there!") : std::string("was out of reach. Your gift is back!"), -1);
					gPage.setStatus(prank ? (name + " was gone. Lucky!") : (name + " was gone, the gift is back."), WARNING_COLOR);
				}
			}

			updateRaceNews();

			{
				static int wasFull = -1;
				const bool full = ringbank::isFull();
				if (full && wasFull == 0)
				{
					RMX_LOG_INFO("Ring Bank: full with " << ringbank::get().getTotal(ringbank::getOwnRings()) << " rings");
					if (!gOpen || !gPage.isBankOpen())
						addPopup("Robotnik", "My Ring Bank is FULL! Nobody kick it!", -1);
					gearsounds::play(Sound::ARRIVED);
					gNewsTime = std::max(gNewsTime, 4.0f);
				}
				wasFull = full ? 1 : 0;

				static float interestTime = 5.0f;
				interestTime -= timeElapsed;
				if (interestTime <= 0.0f)
				{
					interestTime = 10.0f;
					const uint32 interest = ringbank::payInterest();
					if (interest > 0)
						addPopup("Robotnik", "Here's your interest: " + std::to_string(interest) + " rings. Hmpf!", -1);
				}
			}

			updateAlarm(timeElapsed);
			updateRaid(timeElapsed);
			gNewsTime = std::max(gNewsTime - timeElapsed, 0.0f);
			const bool blink = std::fmod(gNewsTime, 0.5f) > 0.25f;
			bottomscreen::setGearLight((gNewsTime > 0.0f && blink) ? bottomscreen::GearLight::NEWS : (friends::getVisibility() == Visibility::OFF) ? bottomscreen::GearLight::OFF :
									   (nearby > 0) ? bottomscreen::GearLight::FRIENDS : bottomscreen::GearLight::ON);

			if (!gPopups.empty())
			{
				gPopupTime += timeElapsed;
				if (gPopupTime >= getPopupTime())
				{
					gPopups.erase(gPopups.begin());
					gPopupTime = 0.0f;
				}
			}
		}

		void render(Drawer& drawer, int width)
		{
			const bool raid = !isAlarm() && isRaid();
			const float alarmTime = raid ? (gRaid.mTime - RAID_DELAY) : (gAlarmTime - ALARM_DELAY);
			if ((isAlarm() || raid) && alarmTime < ALARM_BANNER_TIME)
			{
				const float time = alarmTime;
				const float alpha = saturate(std::min(time / 0.15f, (ALARM_BANNER_TIME - time) / 0.25f));
				const bool flash = std::fmod(time, 0.5f) < 0.25f;
				const int top = 58;
				drawer.drawRect(Recti(0, top, width, 36), Color(0.0f, 0.0f, 0.0f, 0.75f * alpha));
				drawer.drawRect(Recti(0, top + 2, width, 32), Color(0.55f, 0.0f, 0.0f, (flash ? 0.6f : 0.25f) * alpha));
				drawer.drawRect(Recti(0, top, width, 2), Color(1.0f, 0.2f, 0.1f, alpha));
				drawer.drawRect(Recti(0, top + 34, width, 2), Color(1.0f, 0.2f, 0.1f, alpha));
				drawer.printText(global::mSonicFontC, Recti(0, top + 3, width, 18), raid ? "RAID ALARM" : "BANK ALARM", 5, flash ? Color(1.0f, 0.3f, 0.25f, alpha) : Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(0, top + 22, width, 10), raid ? String(gRaid.mName + "'s badniks want your rings! Open the Sonic Gear!") : String(0, "THE %s IS BEING ROBBED! OPEN THE SONIC GEAR", ALARM_NAMES[gAlarmVault]), 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}

			if (gPopups.empty())
				return;
			const Popup& popup = gPopups.front();
			const float length = getPopupTime();
			const float in = saturate(gPopupTime / 0.18f);
			const float out = saturate((length - gPopupTime) / 0.18f);
			const float shown = in * out;
			const float alpha = shown;

			// A card at the top right, slanted like the menus'
			const bool isRobotnik = (popup.mFace < 0 && popup.mName == "Robotnik");
			static DrawerTexture robotnikFaces[4];
			const int mood = isRobotnik ? (int)getMoodOf(popup.mText) : 0;
			const SpriteFrame* robotnik = isRobotnik ? getRobotnik((Mood)mood) : nullptr;
			const bool isSpark = (popup.mFace < 0 && popup.mName == "Claude");
			const int textX = (popup.mFace >= 0 || popup.mIsUnlock || isSpark) ? 34 : (nullptr != robotnik) ? 43 : 12;
			const int cardWidth = std::max(global::mOxyfontSmall.getWidth(popup.mName), global::mOxyfontSmall.getWidth(popup.mText)) + textX + 16;
			const bool hasBar = (popup.mGoal > 0);
			const int cardHeight = hasBar ? 40 : 30;
			const int x = width - cardWidth + roundToInt((1.0f - shown) * 40.0f);
			const int y = 8;
			for (int k = 0; k < cardHeight; ++k)
			{
				const int slant = (cardHeight - 1 - k) / 3;
				drawer.drawRect(Recti(x - 10 + slant, y + k, cardWidth + 60, 1), (k < 2) ? Color(1.0f, 0.82f, 0.13f, alpha) : Color(0.08f, 0.12f, 0.32f, alpha * 0.92f));
			}
			if (nullptr != robotnik)
			{
				DrawerTexture& texture = robotnikFaces[mood];
				if (texture.getWidth() == 0)
				{
					texture.accessBitmap() = robotnik->mBitmap;
					texture.bitmapUpdated();
				}
				const float hop = std::fabs(std::sin(std::min(gPopupTime * 7.0f, 6.2831853f))) * 4.0f;
				drawer.drawRect(Recti(x + 5, y + 9 - roundToInt(hop), robotnik->mBitmap.getWidth(), robotnik->mBitmap.getHeight()), texture, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			if (popup.mIsUnlock || isSpark)
			{
				static DrawerTexture pictures[3];
				const bool staysShut = (hasBar && popup.mProgress < popup.mGoal);
				const int frame = isSpark ? 2 : (gPopupTime < 0.7f || staysShut) ? 0 : 1;
				DrawerTexture& texture = pictures[frame];
				if (texture.getWidth() == 0)
				{
					Bitmap& bitmap = texture.accessBitmap();
					if (isSpark)
						bitmap = makeSpark(0);
					else
						paintLock(bitmap, frame == 1);
					texture.bitmapUpdated();
				}
				// The lock rattles, then it jumps open. The spark just hops
				const float since = isSpark ? gPopupTime : staysShut ? std::min(gPopupTime - 0.7f, 0.0f) : (gPopupTime - 0.7f);
				const float hop = (since > 0.0f) ? std::fabs(std::sin(std::min(since * 7.0f, 6.2831853f))) * 5.0f : 0.0f;
				const int rattle = (!isSpark && since < 0.0f) ? ((int)(gPopupTime * 24.0f) % 2 * 2 - 1) : 0;
				drawer.drawRect(Recti(x + (isSpark ? 6 : 9) + rattle, y + (isSpark ? 4 : 6) - roundToInt(hop), texture.getWidth(), texture.getHeight()), texture, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			if (hasBar)
			{
				// One part for each, and the last one fills up while one is looking
				const int parts = popup.mGoal;
				const int barWidth = cardWidth - textX - 16;
				const float filled = (float)popup.mProgress - 1.0f + saturate((gPopupTime - 0.4f) / 0.5f);
				for (int k = 0; k < parts; ++k)
				{
					const int left = x + textX + barWidth * k / parts, right = x + textX + barWidth * (k + 1) / parts - 2;
					drawer.drawRect(Recti(left, y + 29, right - left, 6), Color(0.0f, 0.02f, 0.10f, alpha));
					const int part = roundToInt((float)(right - left - 2) * saturate(filled - (float)k));
					if (part <= 0)
						continue;
					const bool isNew = (k == popup.mProgress - 1 && gPopupTime < 1.5f && std::fmod(gPopupTime, 0.2f) < 0.1f);
					drawer.drawRect(Recti(left + 1, y + 30, part, 4), isNew ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(1.0f, 0.72f, 0.08f, alpha));
					drawer.drawRect(Recti(left + 1, y + 30, part, 1), Color(1.0f, 0.95f, 0.55f, alpha));
				}
			}
			if (popup.mFace >= 0)
			{
				FacePicture& face = getFacePicture(popup.mFace);
				if (!face.mHasTexture)
				{
					face.mHasTexture = true;
					Bitmap& bitmap = face.mTexture.accessBitmap();
					bitmap.create(FACE_SIZE, FACE_SIZE, 0);
					memcpy(bitmap.getData(), face.mPixels.data(), face.mPixels.size() * 4);
					face.mTexture.bitmapUpdated();
				}
				// It hops in
				const float hop = std::fabs(std::sin(std::min(gPopupTime * 7.0f, 6.2831853f))) * 4.0f;
				drawer.drawRect(Recti(x + 5, y + 4 - roundToInt(hop), FACE_SIZE, FACE_SIZE), face.mTexture, Color(1.0f, 1.0f, 1.0f, alpha));
			}
			drawer.printText(global::mOxyfontSmall, Recti(x + textX, y + 5, 0, 10), popup.mName, 1, Color(1.0f, 0.88f, 0.35f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(x + textX, y + 17, 0, 10), popup.mText, 1, Color(1.0f, 1.0f, 1.0f, alpha));
		}
	}
}

#endif
