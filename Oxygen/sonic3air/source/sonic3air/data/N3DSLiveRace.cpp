/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a live race against a friend nearby (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSLiveRace.h"
#include "sonic3air/helper/GameUtils.h"
#include "sonic3air/menu/GameApp.h"
#include "oxygen/application/gameview/GameView.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/Game.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSPassersby.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/palette/Palette.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"


namespace n3ds
{
	namespace liverace
	{
		namespace
		{
			using gearsounds::Sound;
			using race::LinkState;
			using race::Outcome;

			// How the character is drawn, like in GhostSync
			const uint8 FLAG_PRIORITY = 0x04;
			const uint8 FLAG_ACT_TRANSITION = 0x10;		// The act number and the one shown differ: the level's positions have moved

			const float RESULT_TIME = 20.0f;			// Then it's back to the menu by itself
			const size_t MAX_WAY = 600;

			View gView;
			uint8 gCharacter = 1;
			uint64 gPartner = 0;
			bool gStarting = false;			// The act that starts right now is the race's
			bool gFading = false;			// Out, to start it or to go back to the menu
			bool gAnnounced = false;		// The result was told
			bool gHeld = false;				// The game stands still
			bool gStopped = false;			// It did so because of something else, like the options
			float gPhaseTime = 0.0f;
			int gCount = 0;					// What the countdown showed last
			float gGoTime = 0.0f;			// For the "GO!"
			std::string gBigText;
			DrawerTexture gBigTexture;
			PaletteBase gOtherPalettes[2];	// For the other one's character, if it's one of a mod

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Simulation& simulation()	{ return Application::instance().getSimulation(); }

			void setPhase(Phase phase)
			{
				gView.mPhase = phase;
				gPhaseTime = 0.0f;
			}

			void hold(bool on)
			{
				if (gHeld == on)
					return;
				gHeld = on;
				simulation().setSpeed(on ? 0.0f : simulation().getDefaultSpeed());
			}

			// The game goes on without the race
			void stopRace()
			{
				race::end();
				if (gView.mPhase == Phase::NONE)
					return;
				hold(false);
				if (gFading)
					GameApp::instance().getGameView().setFadedIn();
				gFading = false;
				setPhase(Phase::NONE);
			}

			void announce(Outcome outcome)
			{
				gAnnounced = true;
				gView.mOutcome = outcome;
				passersby::onEvent(gPartner, (outcome == Outcome::WON) ? passersby::Event::RACE_WON : (outcome == Outcome::LOST) ? passersby::Event::RACE_LOST : passersby::Event::RACE_DRAWN);
				gearsounds::play((outcome == Outcome::LOST) ? Sound::LOSE : Sound::WIN);
				RMX_LOG_INFO("Live race: " << ((outcome == Outcome::WON) ? "won" : (outcome == Outcome::LOST) ? "lost" : "a draw") << ", " << getTimeText(gView.mFinish) << " against " << getTimeText(gView.mOtherFinish));
			}

			// Angel Island 1 and Ice Cap 1 move all positions when they go on in another place: this makes them the same everywhere
			Vec2i getCommonPosition(int x, int y, uint8 flags, uint16 zoneAndAct)
			{
				if ((flags & FLAG_ACT_TRANSITION) != 0)
				{
					if ((zoneAndAct >> 8) == 0x00)
						return Vec2i(x + 0x2f00, y + 0x80);
					if ((zoneAndAct >> 8) == 0x05)
						return Vec2i(x + 0x6880, y - 0x100);
				}
				return Vec2i(x, y);
			}

			void addToWay(std::vector<Vec2i>& way, const Vec2i& position)
			{
				if (!way.empty() && std::abs(way.back().x - position.x) + std::abs(way.back().y - position.y) < 24)
					return;
				if (way.size() >= MAX_WAY)
				{
					// Every other one is enough then
					for (size_t k = 0; k < way.size() / 2; ++k)
						way[k] = way[k * 2];
					way.resize(way.size() / 2);
				}
				way.push_back(position);
			}

			void drawGhost(const race::Frame& frame, uint16 zoneAndAct, uint32 index, uint8 myFlags)
			{
				const Vec2i position = getCommonPosition(frame.mX, frame.mY, frame.mFlags, zoneAndAct);
				const Vec2i camera = getCommonPosition(emu().readMemory16(0xffffee80), emu().readMemory16(0xffffee84), myFlags, zoneAndAct);
				int px = position.x - camera.x;
				int py = position.y - camera.y;
				if (emu().readMemory16(0xffffee18) != 0)		// The level goes round and round vertically
				{
					const int mask = emu().readMemory16(0xffffeeaa);
					py &= mask;
					if (py >= mask / 2)
						py -= (mask + 1);
				}
				const uint8 renderFlags = (frame.mFlags & 0x03) | (((frame.mFlags & FLAG_PRIORITY) != 0) ? 0x40 : 0);
				const uint16 frameNumber = (uint16)index;
				const Color color(1.25f, 1.25f, 1.25f, 0.8f);
				uint8 characterIndex = clamp(gView.mOtherCharacter, 1, 3) - 1;
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				if (characterIndex == 0 && (gView.mOtherLook.isSet() || extrachars::getPlaying() >= 0))
				{
					// With the same mod, it's the character itself. Without, Sonic in those colors
					const int extra = extrachars::find(gView.mOtherLook);
					if (extra >= 0)
						characterIndex = (uint8)(3 + extra);
					extrachars::updatePalettes(gOtherPalettes, extra, gView.mOtherLook);
					spriteManager.setCustomSpritePaletteOverride(&gOtherPalettes[0], &gOtherPalettes[1]);
				}
				s3air::drawPlayerSprite(emu(), characterIndex, Vec2i(px, py), (float)frame.mDirection / 128.0f * PI_FLOAT, frame.mSprite, renderFlags, frame.mRotation, color, &frameNumber, Color(1.25f, 1.25f, 1.25f, 0.6f), 0x99980000);
				spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);

				// Off the screen, it's a small one at the screen's border, with the name next to it (see "s3air::drawPlayerSprite")
				static const std::string FONT_KEY = "oxyfont_small";
				static const uint64 FONT_KEY_HASH = rmx::getMurmur2_64(FONT_KEY);
				const Vec2i screen(VideoOut::instance().getScreenWidth(), VideoOut::instance().getScreenHeight());
				const float rx = (float)px / (float)(screen.x - 1) * 2.0f - 1.0f;
				const float ry = (float)py / (float)(screen.y - 1) * 2.0f - 1.0f;
				const float scale = std::max(std::max(std::abs(rx), std::abs(ry)) / 0.95f, 1.0f);
				Vec2i textPosition(px, py - 34);
				if (scale > 1.0f)
				{
					textPosition.x = roundToInt((1.0f + rx / scale) / 2.0f * (float)(screen.x - 1));
					textPosition.y = roundToInt((1.0f + ry / scale) / 2.0f * (float)(screen.y - 1)) - 20;
				}
				const int alignment = (textPosition.x < 40) ? 1 : (textPosition.x > screen.x - 40) ? 3 : 2;		// Not over the edge
				textPosition.x = clamp(textPosition.x, 4, screen.x - 4);
				textPosition.y = clamp(textPosition.y, 2, screen.y - 12);
				for (int pass = 0; pass < 2; ++pass)		// With a shadow, to be readable anywhere
					RenderParts::instance().getSpriteManager().addText(FONT_KEY, FONT_KEY_HASH, textPosition + ((pass == 0) ? Vec2i(1, 1) : Vec2i()), gView.mName, rmx::getMurmur2_64(gView.mName), (pass == 0) ? Color(0.0f, 0.0f, 0.1f, 0.9f) : Color(1.0f, 0.9f, 0.4f, 1.0f), alignment, 0, (pass == 0) ? 0x9eff : 0x9f00, SpacesManager::Space::SCREEN, false);
			}

			void updateRacing(float timeElapsed, race::Session& session)
			{
				// The clock runs on while the game stands still, e.g. in the options
				const bool stopped = (simulation().getSpeed() <= 0.0f);
				if (stopped && gStopped && gView.mPhase == Phase::RACING)
					session.addWaiting((uint32)roundToInt(timeElapsed * 60.0f));
				gStopped = stopped;

				// That a mod changed Sonic can only be seen once the level runs
				if (gView.mCharacter == 1 && extrachars::getPlaying() < 0 && extrachars::getSonicLook().isSet())
					session.setLook(extrachars::getSonicLook());

				gView.mTime = session.getTime();
				gView.mOtherFinish = session.getOtherFinish();
			}

			void updateWaiting(int countdown)
			{
				const int count = (countdown < 0) ? 0 : (countdown + 999) / 1000;
				if (countdown == 0)
				{
					{
						race::LockedSession session;
						session->go();
					}
					hold(false);
					gStopped = false;
					gGoTime = 1.0f;
					gearsounds::play(Sound::GO);
					setPhase(Phase::RACING);
				}
				else if (count != gCount && count >= 1 && count <= 3)
				{
					gearsounds::play(Sound::COUNT);
				}
				gCount = count;
			}

			void leaveForMenu()
			{
				gFading = true;
				GameApp::instance().getGameView().startFadingOut();
			}

			// ----- Drawing -----

			// In big pixels, like the title cards
			void drawBig(Drawer& drawer, const std::string& text, int centerX, int centerY, int scale, const Color& color)
			{
				if (gBigText != text)
				{
					gBigText = text;
					Vec2i position;
					global::mSonicFontC.printBitmap(gBigTexture.accessBitmap(), position, Recti(0, 0, 0, 0), text, 1);
					gBigTexture.bitmapUpdated();
				}
				const Vec2i size = gBigTexture.getSize() * scale;
				drawer.drawRect(Recti(centerX - size.x / 2, centerY - size.y / 2, size.x, size.y), gBigTexture, color);
			}

			// The slanted stripe the messages are on
			void drawStripe(Drawer& drawer, int width, int y, int height, float shown)
			{
				const int offset = roundToInt((1.0f - shown) * (float)(width + 60));
				for (int k = 0; k < height; ++k)
				{
					const bool edge = (k < 2 || k >= height - 2);
					drawer.drawRect(Recti(-60 - offset - k / 3, y + k, width + 60, 1), edge ? Color(1.0f, 0.82f, 0.13f) : Color(0.06f, 0.10f, 0.30f, 0.88f));
				}
			}

			void drawVersus(Drawer& drawer, int centerX, int y)
			{
				std::string myName = profile::getNickname();
				if (myName.empty())
					myName = "You";
				const Color yellow(1.0f, 0.88f, 0.35f);
				drawer.printText(global::mOxyfontRegular, Recti(centerX - 24, y, 0, 10), myName, 3, Color::WHITE);
				drawer.printText(global::mOxyfontRegular, Recti(centerX, y, 0, 10), "VS", 5, yellow);
				drawer.printText(global::mOxyfontRegular, Recti(centerX + 24, y, 0, 10), gView.mName, 1, Color::WHITE);
				drawer.printText(global::mOxyfontTiny, Recti(centerX - 24, y + 13, 0, 10), gView.mCharacterName, 3, Color(0.7f, 0.85f, 1.0f));
				drawer.printText(global::mOxyfontTiny, Recti(centerX + 24, y + 13, 0, 10), gView.mOtherCharacterName, 1, Color(0.7f, 0.85f, 1.0f));
			}
		}


		const View& getView()
		{
			return gView;
		}

		uint8 getCharacter()
		{
			if (gCharacter >= extrachars::FIRST + extrachars::getAll().size())
				gCharacter = 1;			// The mod is off by now
			return gCharacter;
		}

		void setCharacter(uint8 character)
		{
			gCharacter = (character >= extrachars::FIRST) ? character : clamp(character, 1, 3);
		}

		std::string getTimeText(uint32 frames)
		{
			return String(0, "%u:%02u.%02u", (unsigned)(frames / 3600), (unsigned)(frames / 60 % 60), (unsigned)(frames % 60 * 100 / 60)).toStdString();
		}

		bool isInAct()
		{
			return (gView.mPhase >= Phase::LOADING);
		}

		void cancel()
		{
			if (gView.mPhase == Phase::RACING && !gAnnounced)
				announce(Outcome::LOST);
			stopRace();
		}

		void leave()
		{
			if (gView.mPhase == Phase::FINISHED && gAnnounced && !gFading)
				leaveForMenu();
		}

		void onGameStarts()
		{
			if (!gStarting && isInAct())
				cancel();
		}

		void onGameLeft()
		{
			if (isInAct())
				cancel();
		}

		void onActCompleted(uint8 zone, uint8 act)
		{
			if (gView.mPhase != Phase::RACING || gView.mZoneAndAct != (((uint16)zone << 8) | act))
				return;
			{
				race::LockedSession session;
				session->finish();
				gView.mFinish = session->getFinish();
			}
			RMX_LOG_INFO("Live race: there after " << getTimeText(gView.mFinish));
			setPhase(Phase::FINISHED);
		}

		void update(float timeElapsed)
		{
			gPhaseTime += timeElapsed;
			gGoTime = std::max(gGoTime - timeElapsed, 0.0f);

			friends::Race start;
			if (friends::takeRaceStart(start))
			{
				if (isActive())
					stopRace();
				uint8 zone = 0;
				uint8 act = 0;
				chaos::getAct(start.mAct, zone, act);
				gView = View();
				gView.mName = start.mPartnerName;
				gView.mZoneAndAct = ((uint16)zone << 8) | act;
				gView.mCharacter = getCharacter();
				Look look;
				if (gView.mCharacter >= extrachars::FIRST)
					look = extrachars::getLook(gView.mCharacter - extrachars::FIRST);
				else if (gView.mCharacter == 1)
					look = extrachars::getSonicLook();
				gView.mCharacterName = extrachars::getLookName(gView.mCharacter, look);
				gPartner = start.mPartner;
				gFading = gAnnounced = false;
				race::Request request;
				request.mIsHost = start.mIsHost;
				request.mMyId = journal::getSwapId();
				request.mMyName = profile::getNickname();
				request.mPartner = start.mPartner;
				request.mNumber = start.mNumber;
				request.mCharacter = (gView.mCharacter >= extrachars::FIRST) ? 1 : gView.mCharacter;
				request.mLook = look;
				race::start(request);
				setPhase(Phase::CONNECTING);
				RMX_LOG_INFO("Live race: against " << gView.mName << " in " << rmx::hexString(gView.mZoneAndAct, 4));
			}
			if (!isActive())
				return;

			const LinkState link = race::getLinkState();
			int countdown = -1;
			Outcome outcome = Outcome::NONE;
			bool otherLeft = false;
			{
				race::LockedSession session;
				if (link == LinkState::CONNECTED)
				{
					const uint8 character = session->getOtherCharacter();
					const Look& look = session->getOtherLook();
					if (gView.mOtherCharacterName.empty() || gView.mOtherCharacter != character || gView.mOtherLook != look)
					{
						gView.mOtherCharacter = character;
						gView.mOtherLook = look;
						gView.mOtherCharacterName = extrachars::getLookName(clamp(character, 1, 3), look);
						if (look.isSet())
							RMX_LOG_INFO("Live race: " << gView.mName << " plays " << gView.mOtherCharacterName << ((extrachars::find(look) >= 0) ? ", which is here as well" : ", which isn't here"));
					}
				}
				if (gView.mPhase == Phase::RACING || gView.mPhase == Phase::FINISHED)
				{
					updateRacing(timeElapsed, *session.operator->());
					outcome = session->getOutcome();
				}
				countdown = session->getCountdown(friends::getTime());
				otherLeft = session->hasOtherLeft();
			}

			if (!gAnnounced && outcome != Outcome::NONE)
			{
				announce(outcome);
				if (gView.mPhase == Phase::RACING)
				{
					if (outcome == Outcome::WON)
					{
						gear::showNotice(gView.mName, "gave up. You win!");
						stopRace();
						return;
					}
					gear::showNotice(gView.mName, "is there! " + getTimeText(gView.mOtherFinish) + ". Keep going!");
				}
			}

			// Without the other one: only a result that's clear already counts
			if (!gAnnounced && (link == LinkState::FAILED || link == LinkState::OFF || otherLeft))
			{
				const std::string problem = otherLeft ? "changed their mind." : (gView.mPhase == Phase::CONNECTING) ? "couldn't be reached." : "is gone. This race doesn't count.";
				gear::showNotice(gView.mName, problem);
				if (!otherLeft)
					gear::setStatus(race::getProblem());
				gearsounds::play(Sound::REFUSED);
				stopRace();
				return;
			}

			switch (gView.mPhase)
			{
				case Phase::CONNECTING:
				{
					if (!gFading)
					{
						if (link != LinkState::CONNECTED)
							break;
						gFading = true;
						GameApp::instance().getGameView().startFadingOut();
					}
					else if (GameApp::instance().getGameView().isFadedOut())
					{
						gFading = false;
						gHeld = false;
						setPhase(Phase::LOADING);
						gStarting = true;
						GameApp::instance().startRace(gView.mZoneAndAct, gView.mCharacter);
						gStarting = false;
					}
					break;
				}

				case Phase::WAITING:
				{
					const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
					if (countdown < 0 && gPhaseTime > 1.0f && keys.B.justPressed())
						cancel();
					else
						updateWaiting(countdown);
					break;
				}

				case Phase::FINISHED:
				{
					if (gFading)
					{
						if (GameApp::instance().getGameView().isFadedOut())
						{
							stopRace();
							Game::instance().returnToMainMenu();
						}
						break;
					}
					if (!gAnnounced)
					{
						gPhaseTime = std::min(gPhaseTime, 3.0f);
						break;
					}
					const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
					if (gPhaseTime > RESULT_TIME || (gPhaseTime > 1.5f && (keys.A.justPressed() || keys.Start.justPressed())))
						leaveForMenu();
					break;
				}

				default:
					break;
			}
		}

		void onPostFrame()
		{
			if (!isInAct())
				return;
			const uint8 gameMode = emu().readMemory8(0xfffff600);
			const uint16 zoneAndAct = emu().readMemory16(0xffffee4e);			// The one it looks like
			const bool levelRunning = (gameMode == 0x0c) && (int8)emu().readMemory8(0xfffff711) > 0;		// global.level_started

			if (gView.mPhase == Phase::LOADING)
			{
				if (levelRunning)
				{
					// Not one frame earlier than the other one
					hold(true);
					gCount = 0;
					setPhase(Phase::WAITING);
					race::LockedSession session;
					session->setReady(friends::getTime());
				}
				return;
			}
			if (gView.mPhase == Phase::FINISHED && (gameMode != 0x0c || zoneAndAct != gView.mZoneAndAct))
			{
				hold(true);			// It would go on to the next act
				return;
			}
			if (gView.mPhase != Phase::RACING && gView.mPhase != Phase::FINISHED)
				return;

			race::Frame frame;
			frame.mX = emu().readMemory16(0xffffb010);
			frame.mY = emu().readMemory16(0xffffb014);
			frame.mSprite = emu().readMemory16(0x801002);
			frame.mRotation = emu().readMemory8(0xffffb026);
			frame.mFlags = (emu().readMemory8(0xffffb004) & 0x03);
			if (emu().readMemory16(0xffffb00a) & 0x8000)
				frame.mFlags |= FLAG_PRIORITY;
			if (emu().readMemory16(0xfffffe10) != zoneAndAct)
				frame.mFlags |= FLAG_ACT_TRANSITION;
			frame.mDirection = (uint8)roundToInt(std::atan2((float)(int16)emu().readMemory16(0xffffb01a), (float)(int16)emu().readMemory16(0xffffb018)) * 128.0f / PI_FLOAT);

			race::Frame otherFrame;
			uint16 otherZoneAndAct = 0;
			uint32_t otherIndex = 0;
			bool hasOther = false;
			{
				race::LockedSession session;
				session->addFrame(frame, levelRunning ? zoneAndAct : 0xffff);
				hasOther = session->getNextFrame(otherFrame, otherZoneAndAct, otherIndex);
			}
			if (!levelRunning)
				return;			// Loading again after losing a life
			if (gView.mPhase == Phase::RACING)
				addToWay(gView.mWay, getCommonPosition(frame.mX, frame.mY, frame.mFlags, zoneAndAct));
			if (hasOther && otherZoneAndAct == zoneAndAct)
			{
				if (gView.mOtherFinish == 0)
					addToWay(gView.mOtherWay, getCommonPosition(otherFrame.mX, otherFrame.mY, otherFrame.mFlags, zoneAndAct));
				drawGhost(otherFrame, zoneAndAct, otherIndex, frame.mFlags);
			}
		}

		void render(Drawer& drawer, int width, int height)
		{
			const int centerX = width / 2;
			const Color yellow(1.0f, 0.88f, 0.35f);
			const Color blue(0.7f, 0.85f, 1.0f);
			const float shown = saturate(gPhaseTime / 0.2f);
			switch (gView.mPhase)
			{
				case Phase::CONNECTING:
				{
					if (gFading)
						break;
					drawStripe(drawer, width, 10, 24, shown);
					if (shown >= 1.0f)
						drawer.printText(global::mOxyfontRegular, Recti(centerX, 12, 0, 20), "Connecting to " + gView.mName + std::string((size_t)(gPhaseTime * 2.0f) % 4, '.'), 5, Color::WHITE);
					break;
				}

				case Phase::WAITING:
				{
					drawStripe(drawer, width, height / 2 - 62, 116, shown);
					if (shown < 1.0f)
						break;
					drawer.printText(global::mOxyfontRegular, Recti(centerX, height / 2 - 54, 0, 14), "LIVE RACE", 5, yellow);
					drawVersus(drawer, centerX, height / 2 - 34);
					if (gCount >= 1 && gCount <= 3)
					{
						drawBig(drawer, std::to_string(gCount), centerX, height / 2 + 22, 3, Color::WHITE);
					}
					else if (gCount == 0)
					{
						drawer.printText(global::mOxyfontSmall, Recti(centerX, height / 2 + 8, 0, 12), "Waiting for " + gView.mName + std::string((size_t)(gPhaseTime * 2.0f) % 4, '.'), 5, Color::WHITE);
						if (gPhaseTime > 4.0f)
							drawer.printText(global::mOxyfontTiny, Recti(centerX, height / 2 + 30, 0, 12), "B: Don't wait", 5, blue);
					}
					break;
				}

				case Phase::RACING:
				{
					if (gGoTime > 0.0f)
						drawBig(drawer, "GO!", centerX, height / 2 - 20, 3, Color(1.0f, 1.0f, 1.0f, saturate(gGoTime * 3.0f)));
					break;
				}

				case Phase::FINISHED:
				{
					if (gFading)
						break;
					if (!gAnnounced)
					{
						drawStripe(drawer, width, 10, 24, shown);
						if (shown >= 1.0f)
							drawer.printText(global::mOxyfontRegular, Recti(centerX, 12, 0, 20), getTimeText(gView.mFinish) + "!  " + gView.mName + " is still running...", 5, Color::WHITE);
						break;
					}
					drawStripe(drawer, width, 10, 116, shown);
					if (shown < 1.0f)
						break;
					drawBig(drawer, (gView.mOutcome == Outcome::WON) ? "YOU WIN!" : (gView.mOutcome == Outcome::LOST) ? "YOU LOSE" : "A DRAW!", centerX, 40, 2, Color::WHITE);
					const std::string otherTime = (gView.mOtherFinish != 0) ? getTimeText(gView.mOtherFinish) : std::string("not there yet");
					drawer.printText(global::mOxyfontRegular, Recti(centerX - 8, 64, 0, 12), "You", 3, (gView.mOutcome != Outcome::LOST) ? yellow : Color::WHITE);
					drawer.printText(global::mOxyfontRegular, Recti(centerX + 8, 64, 0, 12), getTimeText(gView.mFinish), 1, (gView.mOutcome != Outcome::LOST) ? yellow : Color::WHITE);
					drawer.printText(global::mOxyfontRegular, Recti(centerX - 8, 80, 0, 12), gView.mName, 3, (gView.mOutcome != Outcome::WON) ? yellow : Color::WHITE);
					drawer.printText(global::mOxyfontRegular, Recti(centerX + 8, 80, 0, 12), otherTime, 1, (gView.mOutcome != Outcome::WON) ? yellow : Color::WHITE);
					const passersby::Person* person = passersby::get().find(gPartner);
					if (nullptr != person)
						drawer.printText(global::mOxyfontTiny, Recti(centerX, 99, 0, 10), String(0, "Against %s so far: %d won, %d lost", gView.mName.c_str(), (int)person->mRacesWon, (int)person->mRacesLost), 5, blue);
					drawer.printText(global::mOxyfontTiny, Recti(centerX, 111, 0, 10), "A: Back to the menu", 5, Color::WHITE);
					break;
				}

				default:
					break;
			}
		}
	}
}

#endif
