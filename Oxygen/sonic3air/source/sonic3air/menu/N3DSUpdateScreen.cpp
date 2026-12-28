/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the page for updating the port itself (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSUpdateScreen.h"
#include "sonic3air/menu/GameApp.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/N3DSNearbyArt.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/N3DSUpdateShow.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/application/gameview/GameView.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/helper/Utils.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSUpdater.h"

#include <3ds.h>


namespace n3ds
{
	namespace updatescreen
	{
		namespace
		{
			using romsprites::ArtLoad;
			using romsprites::LevelPiece;
			using updater::Phase;

			const int GROUND_Y = 158;				// Where Sonic's feet are
			const int PANEL_Y = 184;
			const int SONIC_X = 150;
			const int CONSOLE_X = 300;				// The middle of the 3DS that comes in at the end
			const int CONSOLE_SCALE = 2;
			const int LOOP_WIDTH = 512;				// Of the background
			const int FLOOR_WIDTH = 128;
			const int FLOOR_ABOVE = 24;				// How much of the floor's picture is above the ground, like grass
			const int FLOOR_HEIGHT = PANEL_Y - GROUND_Y + FLOOR_ABOVE;
			const int JUMP_WIDTH = 120;
			const int LINES_PER_PAGE = 14;

			// Places that look the same again after the width above
			struct Place
			{
				uint8 mZone;
				int16 mBackgroundY;
				int16 mFloorX;
				int16 mFloorY;						// Of the ground
				int mAbove;							// How much to take from above that
			};
			const Place PLACES[] =
			{
				{ 0, 0x0100, 0x2980, 0x0470, 24 },	// Angel Island
				{ 1, 0x0070, 0x0600, 0x047f, 0 },	// Hydrocity
				{ 7, 0x0100, 0x0380, 0x067c, 0 },	// Mushroom Hill
				{ 3, 0x0110, 0x1100, 0x093f, 0 }	// Carnival Night
			};

			const int NUM_FRAMES = 11;
			const uint16 FRAMES[NUM_FRAMES] = { 0x21, 0x22, 0x23, 0x24,  0x96, 0x97, 0x98, 0x99, 0x9a,  0xba, 0xba };		// Running, and as a ball
			const int BALL_ORDER[8] = { 5, 4, 6, 4, 7, 4, 8, 4 };

			struct Pictures
			{
				DrawerTexture mBackground;
				DrawerTexture mFloor;
				DrawerTexture mSonic[NUM_FRAMES];
				Vec2i mOrigins[NUM_FRAMES];
				DrawerTexture mRing[8];
				DrawerTexture mConsole;
				bool mHasLevel = false;
				bool mHasSonic = true;
				bool mHasRing = false;

				void loadPlace(int index)
				{
					const Place& place = PLACES[index % 4];
					const LevelPiece background[] = { { true, 0, place.mBackgroundY, Recti(0, 0, LOOP_WIDTH, PANEL_Y), 40, 0 } };
					const LevelPiece floor[] = { { false, place.mFloorX, (int16)(place.mFloorY - place.mAbove), Recti(0, FLOOR_ABOVE - place.mAbove, FLOOR_WIDTH, FLOOR_HEIGHT - FLOOR_ABOVE + place.mAbove), 0, 0 } };
					mHasLevel = romsprites::drawLevelPieces(place.mZone, 0, background, 1, LOOP_WIDTH, PANEL_Y, mBackground.accessBitmap()) &&
								romsprites::drawLevelPieces(place.mZone, 0, floor, 1, FLOOR_WIDTH, FLOOR_HEIGHT, mFloor.accessBitmap(), 0);
					mBackground.bitmapUpdated();
					mFloor.bitmapUpdated();
				}

				explicit Pictures(int build)
				{
					loadPlace(build);

					// Regular Sonic's art and mappings
					for (int k = 0; k < NUM_FRAMES; ++k)
					{
						const romsprites::RomSprite sprite = { { { ArtLoad::Type::CHARACTER_FRAME, 0x148182, FRAMES[k], 0x100000 } }, 0x0a8a3c, { { 0x146620, 0x0000, (uint8)FRAMES[k], 0, 0, 0x100 } } };
						mHasSonic = mHasSonic && romsprites::draw(sprite, false, mSonic[k].accessBitmap(), &mOrigins[k]);
						mSonic[k].bitmapUpdated();
					}

					Bitmap rings;
					if (FileHelper::loadBitmap(rings, L"data/sprites/objects/rings.bmp", false) && rings.getWidth() >= 128 && rings.getHeight() >= 16)
					{
						mHasRing = true;
						for (int k = 0; k < 8; ++k)
						{
							Bitmap& bitmap = mRing[k].accessBitmap();
							bitmap.create(16, 16);
							for (int y = 0; y < 16; ++y)
							{
								for (int x = 0; x < 16; ++x)
								{
									const uint32 color = rings.getPixel(k * 16 + x, y);
									bitmap.setPixel(x, y, ((color & 0xffffff) == 0) ? 0 : (color | 0xff000000));
								}
							}
							mRing[k].bitmapUpdated();
						}
					}

					const n3dsart::Picture console = n3dsart::drawConsole(0x2a6ee8, true);
					Bitmap& bitmap = mConsole.accessBitmap();
					bitmap.create(console.mWidth, console.mHeight);
					memcpy(bitmap.getData(), console.mPixels.data(), console.mPixels.size() * sizeof(uint32));
					mConsole.bitmapUpdated();
				}
			};

			struct Ring
			{
				float mX = 0.0f;
				float mHeight = 0.0f;
				bool mIsBonus = false;				// Not one of the hundred
			};
			struct Sparkle
			{
				float mX = 0.0f;
				float mY = 0.0f;
				float mAge = 0.0f;
			};

			struct Screen
			{
				bool mOpen = false;
				bool mInstalling = false;			// The player said yes: from there on it's the scene
				float mTime = 0.0f;
				float mSceneTime = 0.0f;
				float mLeavingTime = -1.0f;			// Until the game ends
				std::vector<std::pair<std::string, int>> mLines;		// With 0 for a build, 1 for a point's start, 2 for more of it
				int mScroll = 0;

				// The scene
				std::unique_ptr<Pictures> mPictures;
				float mSpeed = 0.0f;				// Pixels per second
				float mDistance = 0.0f;
				float mJump = -1.0f;				// How far into the jump along an arc of rings, in pixels
				Runner mRunner;
				std::unique_ptr<Show> mShow;
				int mPlace = 0;
				std::vector<Ring> mRings;
				std::vector<Sparkle> mSparkles;
				int mCollected = 0;					// That's the percent that's gone by
				int mCaught = 0;					// And those he's really got
				float mIdle = 100.0f;				// Since somebody has pressed something. For the first ten seconds, he doesn't do anything by himself
				bool mHasPlayed = false;
				float mTurnTime = 100.0f;			// Since it's somebody's turn
				int mBest = 0;						// Only what somebody has played themselves
				bool mIsNewBest = false;			// Still to be saved
				int mBonusPause = 0;
				float mReadyTime = 0.0f;
				int mSentRings = 0;
				float mNextRings = 0.0f;			// Distance until the next ones
				float mConsole = 0.0f;				// How far the 3DS has come in, 0 to 1
				float mHop = -1.0f;					// Sonic's way into it, 0 to 1
				float mSmoothBytes = 0.0f;			// Per second
				uint64 mLastBytes = 0;
				float mLastBytesTime = 0.0f;
			};
			Screen gScreen;

			void playSound(uint8 sound)
			{
				GameMenuBase::playMenuSound(sound);
			}

			void makeLines()
			{
				gScreen.mLines.clear();
				gScreen.mScroll = 0;
				for (const whatsnew::Entry& entry : updater::getNewsSince(updater::getInfo(), updater::getOwnBuild()))
				{
					gScreen.mLines.emplace_back("Build " + entry.mBuild.substr(entry.mBuild.compare(0, 1, "b") == 0 ? 1 : 0), 0);
					for (const std::string& point : entry.mPoints)
					{
						std::vector<std::string_view> lines;
						utils::splitTextIntoLines(lines, point, global::mOxyfontTiny, 340);
						for (size_t k = 0; k < lines.size(); ++k)
							gScreen.mLines.emplace_back(std::string(lines[k]), (k == 0) ? 1 : 2);
					}
				}
			}

			const char* const BEST_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_update_best.txt";

			int getScore()		{ return (gScreen.mShow ? gScreen.mShow->getScore() : 0) + gScreen.mCaught * 10; }

			void saveBest()
			{
				if (!gScreen.mIsNewBest)
					return;
				gScreen.mIsNewBest = false;
				const std::string text = std::to_string(gScreen.mBest);
				filewriter::writeFile(BEST_PATH, std::vector<uint8>(text.begin(), text.end()));
			}

			void close()
			{
				if (gScreen.mInstalling)
					AudioOut::instance().setMenuMusic(0x2f);
				gScreen = Screen();
				updater::acknowledge();
			}

			void startInstalling()
			{
				const updater::Info info = updater::getInfo();
				if (!gScreen.mPictures)
					gScreen.mPictures.reset(new Pictures(info.mBuild));
				std::unique_ptr<Pictures> pictures = std::move(gScreen.mPictures);
				const std::vector<std::pair<std::string, int>> lines = gScreen.mLines;
				gScreen = Screen();
				gScreen.mOpen = true;
				gScreen.mInstalling = true;
				gScreen.mPictures = std::move(pictures);
				gScreen.mLines = lines;
				gScreen.mPlace = info.mBuild % 4;
				gScreen.mShow.reset(new Show(GROUND_Y, SONIC_X));
				gScreen.mShow->setPlace(gScreen.mPlace);
				if (FILE* file = fopen(BEST_PATH, "r"))
				{
					if (fscanf(file, "%d", &gScreen.mBest) != 1 || gScreen.mBest < 0)
						gScreen.mBest = 0;
					fclose(file);
				}
				AudioOut::instance().setModBrowserMusic();
				playSound(0x63);
				updater::install();
			}

			int getPercent(const updater::Status& status)
			{
				if (status.mPhase == Phase::CONNECTING || status.mPhase == Phase::CHECKING || status.mTotalBytes == 0)
					return 0;
				return (status.mPhase == Phase::DOWNLOADING) ? (int)std::min<uint64>(status.mBytes * 100 / status.mTotalBytes, 100) : 100;
			}

			float getJumpHeight(float distance)
			{
				const float t = distance / (float)JUMP_WIDTH;
				return (t <= 0.0f || t >= 1.0f) ? 0.0f : (4.0f * t * (1.0f - t) * 62.0f);
			}

			void updateScene(float timeElapsed, const updater::Status& status)
			{
				Screen& screen = gScreen;
				screen.mSceneTime += timeElapsed;
				const uint32 pressed = hidKeysDown();
				const uint32 held = hidKeysHeld();
				const uint32 JUMP_KEYS = KEY_A | KEY_X | KEY_Y | KEY_UP | KEY_TOUCH;
				const bool jump = (pressed & JUMP_KEYS) != 0;

				// Whoever's waiting can play. If nobody does for ten seconds, he goes on by himself
				const float IDLE_TIME = 10.0f;
				const bool canPlay = (status.mPhase == Phase::DOWNLOADING && screen.mSpeed > 60.0f);
				screen.mIdle += timeElapsed;
				screen.mTurnTime += timeElapsed;
				if (canPlay && (jump || (pressed & KEY_DOWN) || ((held & (JUMP_KEYS | KEY_DOWN)) && screen.mIdle < IDLE_TIME)))
				{
					if (screen.mIdle >= IDLE_TIME)
					{
						screen.mTurnTime = 0.0f;
						// From zero
						screen.mHasPlayed = true;
						screen.mCaught = 0;
						screen.mShow->startPlaying();
					}
					screen.mIdle = 0.0f;
				}
				Runner& runner = screen.mRunner;
				const bool wasPlayed = runner.mIsPlayed;
				runner.mIsPlayed = canPlay && screen.mIdle < IDLE_TIME;
				if (runner.mIsPlayed && getScore() > screen.mBest)
				{
					screen.mBest = getScore();
					screen.mIsNewBest = true;
				}
				if (wasPlayed && !runner.mIsPlayed)
					saveBest();
				const bool running = (status.mPhase <= Phase::DOWNLOADING || status.mPhase == Phase::VERIFYING);

				// How fast it's coming in
				if (status.mPhase == Phase::DOWNLOADING)
				{
					screen.mLastBytesTime += timeElapsed;
					if (screen.mLastBytesTime >= 0.5f)
					{
						const float rate = (float)(status.mBytes - std::min(status.mBytes, screen.mLastBytes)) / screen.mLastBytesTime;
						screen.mSmoothBytes = (screen.mSmoothBytes <= 0.0f) ? rate : (screen.mSmoothBytes * 0.8f + rate * 0.2f);
						screen.mLastBytes = status.mBytes;
						screen.mLastBytesTime = 0.0f;
					}
				}

				// Sonic runs as fast as the Internet lets him. Once everything's there, he gets all of the rings and comes to a stop
				const int percent = getPercent(status);
				const bool ringsLeft = (screen.mCollected < percent);
				const float target = (running || ringsLeft) ? (300.0f + std::min(screen.mSmoothBytes / 4000.0f, 300.0f) + (float)std::min(percent - screen.mCollected, 40) * 6.0f + ((screen.mShow && screen.mShow->isFast()) ? 220.0f : 0.0f)) : 0.0f;
				screen.mSpeed += clamp(target - screen.mSpeed, -timeElapsed * 500.0f, timeElapsed * 300.0f);
				const float way = screen.mSpeed * timeElapsed;
				screen.mDistance = std::fmod(screen.mDistance + way, (float)(LOOP_WIDTH * 4));

				if (runner.mIsPlayed)
				{
					// Higher for those who hold it, as always
					if (jump && !runner.mIsJumping)
					{
						runner.mHeight = std::max(runner.mHeight, 0.0f);
						screen.mJump = -1.0f;
						runner.jump(400.0f);
						playSound(0x62);
					}
					else if (runner.mIsJumping && runner.mHurt < 1.0f && (held & JUMP_KEYS) == 0)
						runner.mRise = std::min(runner.mRise, 170.0f);
					if ((pressed & KEY_DOWN) && !runner.mIsJumping && runner.mRoll <= 0.0f)
					{
						runner.mRoll = 0.6f;
						playSound(0x3c);
					}
				}
				runner.update(timeElapsed);

				// A ring for each percent, in rows and in arcs to jump along
				screen.mNextRings -= way;
				const int waiting = percent - screen.mSentRings;
				if (waiting > 0 && screen.mNextRings <= 0.0f && (waiting >= 5 || percent == 100))
				{
					const int count = std::min(waiting, 5);
					const bool arc = (count == 5 && (screen.mSentRings / 5) % 3 == 2);
					for (int k = 0; k < count; ++k)
					{
						const float x = (float)k * 22.0f;
						screen.mRings.push_back({ 412.0f + x, arc ? (getJumpHeight(16.0f + x) + 2.0f) : 0.0f });
					}
					screen.mSentRings += count;
					screen.mNextRings = 145.0f;
				}
				else if (runner.mIsPlayed && screen.mNextRings <= -260.0f)
				{
					// Some more for those who play, all of them in arcs or up in the air
					const int kind = (screen.mBonusPause++) % 3;
					for (int k = 0; k < 5; ++k)
					{
						const float x = (float)k * 22.0f;
						screen.mRings.push_back({ 412.0f + x, (kind == 1) ? 52.0f : (getJumpHeight(16.0f + x) + 2.0f), true });
					}
					screen.mNextRings = 145.0f;
				}
				for (size_t k = 0; k < screen.mRings.size(); )
				{
					Ring& ring = screen.mRings[k];
					ring.mX -= way;
					if (runner.mIsPlayed)
					{
						// Only those he touches
						if (std::fabs(ring.mX - (float)SONIC_X) < 15.0f + way * 0.5f && std::fabs(ring.mHeight - runner.mHeight) < 24.0f)
						{
							screen.mSparkles.push_back({ ring.mX, (float)(GROUND_Y - 18) - ring.mHeight, 0.0f });
							++screen.mCaught;
							playSound((screen.mCaught & 1) ? 0x33 : 0x34);
							screen.mCollected += ring.mIsBonus ? 0 : 1;
							screen.mRings.erase(screen.mRings.begin() + k);
						}
						else if (ring.mX < -12.0f)
						{
							screen.mCollected += ring.mIsBonus ? 0 : 1;
							screen.mRings.erase(screen.mRings.begin() + k);
						}
						else
							++k;
						continue;
					}
					if (ring.mHeight > 0.0f && screen.mJump < 0.0f && !screen.mRunner.mIsJumping && ring.mX <= (float)SONIC_X + 16.0f && ring.mX > (float)SONIC_X - 10.0f && ring.mHeight < 42.0f)
						screen.mJump = 0.0f;
					if (ring.mX <= (float)SONIC_X)
					{
						if (ring.mX > (float)SONIC_X - 40.0f)
						{
							screen.mSparkles.push_back({ ring.mX, (float)(GROUND_Y - 18) - ring.mHeight, 0.0f });
							screen.mCaught += screen.mHasPlayed ? 0 : 1;
						}
						screen.mCollected += ring.mIsBonus ? 0 : 1;
						if (screen.mCollected % 10 == 0 && !ring.mIsBonus)
							playSound((screen.mCollected % 20 == 0) ? 0x34 : 0x33);
						screen.mRings.erase(screen.mRings.begin() + k);
						continue;
					}
					++k;
				}
				if (screen.mJump >= 0.0f)
				{
					screen.mJump += way;
					if (screen.mJump >= (float)JUMP_WIDTH || way <= 0.0f)
						screen.mJump = -1.0f;
				}
				if (!screen.mRunner.mIsJumping)
				{
					screen.mRunner.mIsOnArc = (screen.mJump >= 0.0f);
					screen.mRunner.mHeight = getJumpHeight(screen.mJump);
				}
				if (screen.mShow)
				{
					if (screen.mShow->update(timeElapsed, way, status.mPhase == Phase::DOWNLOADING, percent, screen.mRunner))
					{
						screen.mPlace = (screen.mPlace + 1) % 4;
						screen.mPictures->loadPlace(screen.mPlace);
						screen.mShow->setPlace(screen.mPlace);
					}
					if (screen.mRunner.mIsJumping)
						screen.mJump = -1.0f;
					if (screen.mShow->takeHits() > 0)
					{
						// There they go
						const int lost = std::min(screen.mCaught, 10);
						screen.mCaught -= lost;
						for (int k = 0; k < lost; ++k)
							screen.mSparkles.push_back({ (float)(SONIC_X + (k * 13) % 50 - 25), (float)(GROUND_Y - 24 - (k * 7) % 30), 0.0f });
					}
				}
				for (size_t k = 0; k < screen.mSparkles.size(); )
				{
					Sparkle& sparkle = screen.mSparkles[k];
					sparkle.mX -= way * 0.5f;
					sparkle.mAge += timeElapsed;
					if (sparkle.mAge > 0.35f)
						screen.mSparkles.erase(screen.mSparkles.begin() + k);
					else
						++k;
				}

				// The 3DS that gets the new build
				if ((status.mPhase == Phase::INSTALLING || status.mPhase == Phase::INSTALLED) && screen.mSpeed < 60.0f)
					screen.mConsole = std::min(screen.mConsole + timeElapsed * 1.4f, 1.0f);
				if (status.mPhase == Phase::INSTALLED && screen.mConsole >= 1.0f && screen.mHop < 1.0f)
				{
					if (screen.mHop < 0.0f)
						playSound(0x62);
					screen.mHop = std::min(std::max(screen.mHop, 0.0f) + timeElapsed * 1.6f, 1.0f);
					if (screen.mHop >= 1.0f)
						playSound(0x63);
				}
			}

			void drawPlus(Drawer& drawer, int x, int y, int size, const Color& color)
			{
				drawer.drawRect(Recti(x - size, y, size * 2 + 1, 1), color);
				drawer.drawRect(Recti(x, y - size, 1, size * 2 + 1), color);
			}

			void drawHud(Drawer& drawer, int y, const char* name, const std::string& value)
			{
				drawer.printText(global::mSonicFontB, Recti(17, y + 1, 0, 10), name, 1, Color(0.0f, 0.0f, 0.0f, 0.8f));
				drawer.printText(global::mSonicFontB, Recti(16, y, 0, 10), name, 1, Color(1.0f, 0.9f, 0.1f));
				drawer.printText(global::mSonicFontB, Recti(131, y + 1, 0, 10), value, 3, Color(0.0f, 0.0f, 0.0f, 0.8f));
				drawer.printText(global::mSonicFontB, Recti(130, y, 0, 10), value, 3, Color::WHITE);
			}

			void drawSonic(Drawer& drawer, bool ball, float x, float y, float scale, float alpha = 1.0f)
			{
				Pictures& pictures = *gScreen.mPictures;
				if (!pictures.mHasSonic || scale <= 0.05f)
					return;
				const float time = gScreen.mSceneTime;
				const int frame = ball ? BALL_ORDER[(int)(time * 30.0f) & 7] : ((int)(time * (10.0f + gScreen.mSpeed * 0.02f)) & 3);
				DrawerTexture& texture = pictures.mSonic[frame];
				const Vec2i& origin = pictures.mOrigins[frame];
				drawer.drawRect(Recti(roundToInt(x - (float)origin.x * scale), roundToInt(y - (float)origin.y * scale), std::max(roundToInt((float)texture.getWidth() * scale), 1), std::max(roundToInt((float)texture.getHeight() * scale), 1)), texture, Color(1.0f, 1.0f, 1.0f, alpha));
			}

			void renderScene(Drawer& drawer, int width, int height, const updater::Status& status)
			{
				Screen& screen = gScreen;
				Pictures& pictures = *screen.mPictures;

				// The zone goes by
				drawer.drawRect(Recti(0, 0, width, height), Color(0.02f, 0.05f, 0.2f));
				if (pictures.mHasLevel)
				{
					for (int x = -(roundToInt(screen.mDistance * 0.25f) % LOOP_WIDTH); x < width; x += LOOP_WIDTH)
						drawer.drawRect(Recti(x, 0, LOOP_WIDTH, PANEL_Y), pictures.mBackground);
					for (int x = -(roundToInt(screen.mDistance) % FLOOR_WIDTH); x < width; x += FLOOR_WIDTH)
						drawer.drawRect(Recti(x, GROUND_Y - FLOOR_ABOVE, FLOOR_WIDTH, FLOOR_HEIGHT), pictures.mFloor);
				}

				// The 3DS drops in at the end
				if (screen.mConsole > 0.0f)
				{
					const float t = screen.mConsole;
					const float drop = (t < 0.6f) ? (1.0f - (t / 0.6f) * (t / 0.6f)) : (0.12f * std::sin((t - 0.6f) / 0.4f * PI_FLOAT));
					const float landed = (screen.mHop >= 1.0f) ? std::max(1.0f - (screen.mSceneTime - std::floor(screen.mSceneTime)) * 3.0f, 0.0f) * 0.25f : 0.0f;
					const int consoleWidth = n3dsart::CONSOLE_WIDTH * CONSOLE_SCALE;
					const int consoleHeight = n3dsart::CONSOLE_HEIGHT * CONSOLE_SCALE;
					const int x = CONSOLE_X - consoleWidth / 2;
					const int y = GROUND_Y + 4 - consoleHeight - roundToInt(drop * 180.0f);
					drawer.drawRect(Recti(CONSOLE_X - 38, GROUND_Y + 2, 76, 4), Color(0.0f, 0.0f, 0.05f, 0.35f * (1.0f - drop)));
					drawer.drawRect(Recti(x, y, consoleWidth, consoleHeight), pictures.mConsole, Color(1.0f + landed, 1.0f + landed, 1.0f + landed));
					const Recti inside(x + n3dsart::SCREEN_X * CONSOLE_SCALE, y + n3dsart::SCREEN_Y * CONSOLE_SCALE, n3dsart::SCREEN_WIDTH * CONSOLE_SCALE, n3dsart::SCREEN_HEIGHT * CONSOLE_SCALE);
					drawer.drawRect(inside, Color(0.01f, 0.03f, 0.1f));
					if (status.mPhase == Phase::INSTALLED)
					{
						drawer.printText(global::mOxyfontSmall, Recti(inside.x + inside.width / 2, inside.y + inside.height / 2 - 5, 0, 10), (screen.mHop >= 1.0f) ? "NEW!" : "READY", 5, Color(1.0f, 0.85f, 0.2f));
					}
					else
					{
						const int full = inside.width - 12;
						const int done = (status.mTotalBytes > 0) ? (int)(status.mBytes * (uint64)full / status.mTotalBytes) : 0;
						drawer.drawRect(Recti(inside.x + 6, inside.y + inside.height / 2 - 2, full, 5), Color(0.2f, 0.25f, 0.4f));
						drawer.drawRect(Recti(inside.x + 6, inside.y + inside.height / 2 - 2, std::min(done, full), 5), Color(0.3f, 0.9f, 0.4f));
					}
				}

				if (screen.mShow)
					screen.mShow->drawBehind(drawer, screen.mRunner);

				// Rings
				for (const Ring& ring : screen.mRings)
				{
					if (pictures.mHasRing)
						drawer.drawRect(Recti(roundToInt(ring.mX) - 8, GROUND_Y - 26 - roundToInt(ring.mHeight), 16, 16), pictures.mRing[(int)(screen.mSceneTime * 12.0f) & 7]);
				}

				// Sonic. While it installs, he waits as a ball, ready to go
				if (screen.mHop >= 0.0f)
				{
					if (screen.mHop < 1.0f)
					{
						const float t = screen.mHop;
						const float startY = (float)(GROUND_Y - 14);
						const float endY = (float)(GROUND_Y + 4 - n3dsart::CONSOLE_HEIGHT * CONSOLE_SCALE + (n3dsart::SCREEN_Y + n3dsart::SCREEN_HEIGHT / 2) * CONSOLE_SCALE);
						drawSonic(drawer, true, (float)SONIC_X + (float)(CONSOLE_X - SONIC_X) * t, startY + (endY - startY) * t - std::sin(t * PI_FLOAT) * 40.0f, 1.0f - 0.7f * t * t);
					}
				}
				else if (screen.mSpeed < 40.0f && screen.mSceneTime > 1.0f)
				{
					// Dust behind him
					for (int k = 0; k < 4; ++k)
					{
						const float t = std::fmod(screen.mSceneTime * 2.5f + (float)k * 0.25f, 1.0f);
						const int size = 3 + roundToInt(t * 5.0f);
						drawer.drawRect(Recti(SONIC_X - 14 - roundToInt(t * 26.0f) - size / 2, GROUND_Y - 3 - roundToInt(t * 9.0f) - size / 2, size, size), Color(0.95f, 0.92f, 0.85f, 0.6f * (1.0f - t)));
					}
					drawSonic(drawer, true, (float)SONIC_X, (float)(GROUND_Y - 14), 1.0f);
				}
				else
				{
					const bool ball = screen.mRunner.isBall();
					const float y = (float)(GROUND_Y - (ball ? 14 : 19)) - screen.mRunner.mHeight;
					if (screen.mShow && screen.mShow->isFast())
					{
						for (int k = 2; k > 0; --k)
							drawSonic(drawer, ball, (float)(SONIC_X - k * 15), y, 1.0f, 0.5f - (float)k * 0.15f);
					}
					if (screen.mRunner.mHurt <= 0.0f || std::fmod(screen.mRunner.mHurt, 0.14f) < 0.08f)
						drawSonic(drawer, ball, (float)SONIC_X, y, 1.0f);
				}
				for (const Sparkle& sparkle : screen.mSparkles)
				{
					const float t = sparkle.mAge / 0.35f;
					for (int k = 0; k < 3; ++k)
						drawPlus(drawer, roundToInt(sparkle.mX) + (k - 1) * (3 + roundToInt(t * 6.0f)), roundToInt(sparkle.mY) + ((k & 1) ? -1 : 1) * roundToInt(3.0f + t * 4.0f), 1 + roundToInt((1.0f - t) * 2.0f), Color(1.0f, 0.95f, 0.5f, 1.0f - t));
				}

				if (screen.mShow)
				{
					screen.mShow->drawInFront(drawer, screen.mRunner);
					screen.mShow->drawFlash(drawer, Recti(0, 0, width, PANEL_Y));
				}

				// Like in the game: what has arrived, how long it's been, and the percent
				drawHud(drawer, 10, "SCORE", std::to_string(getScore()));
				drawHud(drawer, 26, "TIME", String(0, "%d:%02d", (int)screen.mSceneTime / 60, (int)screen.mSceneTime % 60).toStdString());
				drawHud(drawer, 42, "RINGS", std::to_string(screen.mCaught));
				if (screen.mHasPlayed || screen.mBest > 0)
					drawHud(drawer, 58, "BEST", std::to_string(screen.mBest));
				if (screen.mTurnTime < 2.0f)
				{
					const Color color(1.0f, 0.85f, 0.2f, std::min((2.0f - screen.mTurnTime) * 2.0f, 1.0f));
					drawer.printText(global::mSonicFontB, Recti(250, 72, 0, 10), "YOUR TURN", 5, color);
				}
				else if (!screen.mRunner.mIsPlayed && status.mPhase == Phase::DOWNLOADING && screen.mSpeed > 60.0f && std::fmod(screen.mSceneTime, 1.2f) < 0.8f && screen.mSceneTime > 3.0f)
					drawer.printText(global::mOxyfontSmall, Recti(330, 160, 0, 10), "Press A to play!", 5, Color(1.0f, 1.0f, 1.0f, 0.9f));

				// The panel with the bar
				drawer.drawRect(Recti(0, PANEL_Y, width, height - PANEL_Y), Color(0.02f, 0.06f, 0.22f));
				drawer.drawRect(Recti(0, PANEL_Y, width, 2), Color(0.6f, 0.8f, 1.0f));
				std::string title;
				std::string detail;
				const std::string build = "b" + std::to_string(updater::getInfo().mBuild);
				const auto inMegabytes = [](uint64 bytes) { return String(0, "%.1f", (float)bytes / (1024.0f * 1024.0f)).toStdString(); };
				switch (status.mPhase)
				{
					case Phase::DOWNLOADING:
						title = "Downloading " + build;
						detail = inMegabytes(status.mBytes) + " / " + inMegabytes(status.mTotalBytes) + " MB";
						if (screen.mSmoothBytes > 1000.0f && screen.mSceneTime > 3.0f)
						{
							const int seconds = (int)((float)(status.mTotalBytes - std::min(status.mBytes, status.mTotalBytes)) / screen.mSmoothBytes) + 1;
							detail += (seconds >= 90) ? (", " + std::to_string((seconds + 30) / 60) + " minutes left") : (seconds > 3) ? (", " + std::to_string((seconds + 4) / 5 * 5) + " seconds left") : std::string();
						}
						break;
					case Phase::VERIFYING:	title = "Checking that everything's there...";  break;
					case Phase::INSTALLING:	title = "Installing " + build + "...";  detail = "Don't turn off the 3DS!";  break;
					case Phase::INSTALLED:	title = build + " is ready!";  break;
					default:				title = "Going online...";  break;
				}
				const Color white = Color::WHITE;
				const Color yellow(1.0f, 0.85f, 0.2f);
				drawer.printText(global::mOxyfontRegular, Recti(12, PANEL_Y + 7, 0, 10), title, 1, (status.mPhase == Phase::INSTALLED) ? yellow : white);
				drawer.printText(global::mOxyfontTiny, Recti(width - 12, PANEL_Y + 8, 0, 10), detail, 3, (status.mPhase == Phase::INSTALLING) ? yellow : Color(0.8f, 0.85f, 0.95f));
				if (status.mPhase == Phase::INSTALLED)
				{
					drawer.printText(global::mOxyfontSmall, Recti(12, PANEL_Y + 23, 0, 10), !updater::canRestart() ? "A: Close the game, then start it again" : "A: Restart the game", 1, white);
				}
				else
				{
					const Recti bar(12, PANEL_Y + 24, width - 24 - ((status.mPhase == Phase::INSTALLING) ? 0 : 104), 8);
					const float share = (status.mTotalBytes > 0 && status.mPhase >= Phase::DOWNLOADING) ? std::min((float)status.mBytes / (float)status.mTotalBytes, 1.0f) : 0.0f;
					const int filled = roundToInt((float)(bar.width - 2) * share);
					drawer.drawRect(bar, Color(0.6f, 0.8f, 1.0f));
					drawer.drawRect(Recti(bar.x + 1, bar.y + 1, bar.width - 2, bar.height - 2), Color(0.05f, 0.08f, 0.2f));
					drawer.drawRect(Recti(bar.x + 1, bar.y + 1, filled, bar.height - 2), (status.mPhase == Phase::INSTALLING) ? Color(0.3f, 0.85f, 0.4f) : Color(1.0f, 0.75f, 0.1f));
					drawer.drawRect(Recti(bar.x + 1, bar.y + 1, filled, 2), Color(1.0f, 1.0f, 1.0f, 0.45f));
					if (pictures.mHasRing && status.mPhase != Phase::INSTALLING)
						drawer.drawRect(Recti(bar.x + 1 + filled - 8, bar.y - 4, 16, 16), pictures.mRing[(int)(screen.mSceneTime * 12.0f) & 7]);
					if (status.mPhase != Phase::INSTALLING)
						drawer.printText(global::mOxyfontTiny, Recti(width - 12, bar.y - 1, 0, 10), screen.mRunner.mIsPlayed ? "A: Jump   Down: Roll" : "A: Play   B: Cancel", 3, Color(0.8f, 0.85f, 0.95f));
				}
			}

			void renderBox(Drawer& drawer, int width, int height, const updater::Status& status)
			{
				const bool showsNews = (updater::isAvailable() && status.mPhase != Phase::FAILED && !updater::needsInternet());
				const Color white = Color::WHITE;
				const Color yellow(1.0f, 0.85f, 0.2f);
				const Color soft(0.8f, 0.85f, 0.95f);
				drawer.drawRect(Recti(0, 0, width, height), Color(0.0f, 0.0f, 0.0f, 0.6f));
				const Recti box = showsNews ? Recti(8, 5, 384, 214) : Recti(40, 56, 320, 112);
				drawer.drawRect(Recti(box.x - 2, box.y - 2, box.width + 4, box.height + 4), Color(0.6f, 0.8f, 1.0f));
				drawer.drawRect(box, Color(0.02f, 0.1f, 0.35f));

				if (!showsNews)
				{
					drawer.printText(global::mSonicFontB, Recti(200, box.y + 8, 0, 10), "UPDATE", 5, white);
					std::string text;
					const char* buttons = "B: Back";
					if (updater::needsInternet())
					{
						text = std::string((status.mPhase == Phase::CONNECTING) ? "Going online" : "Looking for a new build") + std::string(1 + (int)(gScreen.mTime * 2.5f) % 3, '.');
					}
					else if (status.mPhase == Phase::FAILED)
					{
						text = status.mError;
						buttons = "A: Try again        B: Back";
					}
					else
					{
						text = (updater::getOwnBuild() > 0) ? ("You have the newest build, b" + std::to_string(updater::getOwnBuild()) + "!") : std::string("This is a build of your own. There's nothing newer.");
					}
					std::vector<std::string_view> lines;
					utils::splitTextIntoLines(lines, text, global::mOxyfontSmall, 290);
					for (size_t k = 0; k < lines.size() && k < 4; ++k)
						drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 48 - (int)std::min<size_t>(lines.size(), 4) * 7 + 7 + (int)k * 14, 0, 10), lines[k], 5, white);
					drawer.printText(global::mOxyfontSmall, Recti(200, box.y + box.height - 18, 0, 10), buttons, 5, yellow);
					return;
				}

				const std::string build = "B" + std::to_string(updater::getInfo().mBuild);
				drawer.printText(global::mSonicFontB, Recti(200, box.y + 8, 0, 10), "BUILD " + build.substr(1) + " IS OUT!", 5, yellow);
				const Recti textArea(box.x + 12, box.y + 26, box.width - 24, LINES_PER_PAGE * 11 + 6);
				drawer.pushScissor(textArea);
				int y = textArea.y;
				for (size_t k = (size_t)gScreen.mScroll; k < gScreen.mLines.size() && y < textArea.y + textArea.height; ++k)
				{
					const auto& [text, kind] = gScreen.mLines[k];
					if (kind == 0)
					{
						drawer.printText(global::mOxyfontSmall, Recti(textArea.x, y + 1, 0, 10), text, 1, yellow);
						drawer.drawRect(Recti(textArea.x, y + 12, textArea.width - 8, 1), Color(0.6f, 0.8f, 1.0f, 0.5f));
						y += 15;
						continue;
					}
					if (kind == 1)
						drawPlus(drawer, textArea.x + 3, y + 5, 1, Color(0.6f, 0.9f, 1.0f));
					drawer.printText(global::mOxyfontTiny, Recti(textArea.x + 10, y, 0, 10), text, 1, white);
					y += 11;
				}
				drawer.popScissor();
				const int lines = (int)gScreen.mLines.size();
				if (lines > LINES_PER_PAGE)
				{
					const int thumbHeight = std::max(12, textArea.height * LINES_PER_PAGE / lines);
					const int thumbY = textArea.y + (textArea.height - thumbHeight) * gScreen.mScroll / (lines - LINES_PER_PAGE);
					drawer.drawRect(Recti(textArea.x + textArea.width - 3, textArea.y, 3, textArea.height), Color(0.2f, 0.3f, 0.5f));
					drawer.drawRect(Recti(textArea.x + textArea.width - 3, thumbY, 3, thumbHeight), Color(0.6f, 0.9f, 1.0f));
				}
				drawer.drawRect(Recti(box.x, box.y + box.height - 25, box.width, 1), Color(0.6f, 0.8f, 1.0f, 0.5f));
				drawer.printText(global::mOxyfontSmall, Recti(box.x + 12, box.y + box.height - 17, 0, 10), String(0, "A: Download and install (%.0f MB)", (float)updater::getDownloadSize() / (1024.0f * 1024.0f)).toStdString(), 1, white);
				drawer.printText(global::mOxyfontSmall, Recti(box.x + box.width - 12, box.y + box.height - 17, 0, 10), "B: Later", 3, soft);
			}
		}

		void open()
		{
			gScreen = Screen();
			gScreen.mOpen = true;
			updater::acknowledge();
			if (updater::getStatus().mPhase == Phase::INSTALLED)
			{
				// It only needs the restart
				gScreen.mInstalling = true;
				gScreen.mPictures.reset(new Pictures(updater::getInfo().mBuild));
				gScreen.mCollected = gScreen.mSentRings = 100;
			}
			else if (updater::isAvailable())
				makeLines();
			else
				updater::check();
			playSound(0x63);
		}

		void announce()
		{
			static const char* const PATH = "sdmc:/3ds/sonic3air/savedata/3ds_update_announced.txt";
			static int announced = -1;
			static int frames = 0;
			if (++frames < 60 || isOpen())
				return;
			frames = 0;
			const int own = updater::getOwnBuild();
			if (own <= 0)				// A build of one's own
				return;
			if (announced < 0)
			{
				announced = 0;
				if (FILE* file = fopen(PATH, "r"))
				{
					if (fscanf(file, "%d", &announced) != 1 || announced < 0)
						announced = 0;
					fclose(file);
				}
			}

			int build = updater::isAvailable() ? updater::getInfo().mBuild : 0;
			std::string friendName;
			for (const friends::Friend& other : friends::getFriends())
			{
				if (other.mNote.mBuild > std::max(build, own) && other.mNote.mBuild < own + 1000)
				{
					build = other.mNote.mBuild;
					friendName = other.mNote.mName;
				}
			}
			if (build <= std::max(own, announced))
				return;
			announced = build;
			const std::string text = std::to_string(build);
			filewriter::writeFile(PATH, std::vector<uint8>(text.begin(), text.end()));
			if (!friendName.empty())
				updater::lookSoon();
			RMX_LOG_INFO("Updater: telling about build " << build << (friendName.empty() ? "" : ", a friend has it"));
			GameApp::instance().showUnlockedWindow(SecretUnlockedWindow::EntryType::ACHIEVEMENT, "Build " + text + " is out",
				(friendName.empty() ? std::string("There's an update!") : (friendName + " has it already!")) + " Press Y in the main menu to get it.");
		}

		bool isOpen()
		{
			return gScreen.mOpen;
		}

		void update(float timeElapsed)
		{
			gScreen.mTime += timeElapsed;
			if (gScreen.mLeavingTime >= 0.0f)
			{
				gScreen.mLeavingTime += timeElapsed;
				if (gScreen.mLeavingTime >= 0.35f && gScreen.mLeavingTime - timeElapsed < 0.35f)
					FTX::System->quit();
				return;
			}

			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const bool accept = (gScreen.mTime > 0.2f && (keys.Start.justPressed() || keys.A.justPressed() || keys.X.justPressed()));
			const bool back = (gScreen.mTime > 0.2f && (keys.Back.justPressed() || keys.B.justPressed()));
			const updater::Status status = updater::getStatus();
			const bool isBusy = updater::needsInternet();

			if (gScreen.mInstalling)
			{
				if (status.mPhase == Phase::INSTALLED)
				{
					// Not by accident, for those who've been jumping until the end
					gScreen.mReadyTime += timeElapsed;
					saveBest();
					if ((accept && gScreen.mReadyTime > 1.5f) || (back && gScreen.mHop >= 1.0f))
					{
						playSound(0xaf);
						if (back)
						{
							close();				// It can wait: the next start is the new one
							return;
						}
						updater::prepareRestart();
						friends::requestStop();
						AudioOut::instance().fadeOutChannel(0, 0.3f);
						GameApp::instance().getGameView().startFadingOut(0.3f);
						gScreen.mLeavingTime = 0.0f;
						return;
					}
				}
				else if (!isBusy)
				{
					// It failed, or was cancelled, or there's nothing new after all
					AudioOut::instance().setMenuMusic(0x2f);
					gScreen.mInstalling = false;
					gScreen.mPictures.reset();
					gScreen.mLines.clear();		// It may be an even newer build by now
					if (status.mPhase == Phase::FAILED)
						playSound(0xad);
					return;
				}
				else if (back)
				{
					playSound(0xad);
					updater::cancel();
				}
				updateScene(std::min(timeElapsed, 0.1f), status);
				return;
			}

			if (isBusy)
			{
				if (back)
				{
					playSound(0xad);
					updater::cancel();
					gScreen = Screen();
				}
				return;
			}
			if (back)
			{
				playSound(0xad);
				close();
				return;
			}
			if (status.mPhase == Phase::FAILED)
			{
				if (accept)
				{
					playSound(0x63);
					if (updater::isAvailable())
						startInstalling();
					else
						updater::check();
				}
				return;
			}
			if (!updater::isAvailable())
			{
				if (accept)
				{
					playSound(0xad);
					close();
				}
				return;
			}

			if (gScreen.mLines.empty())
				makeLines();
			if (accept)
			{
				startInstalling();
				return;
			}
			int scroll = gScreen.mScroll + (keys.Down.justPressedOrRepeat() ? 1 : 0) - (keys.Up.justPressedOrRepeat() ? 1 : 0) + (keys.Right.justPressedOrRepeat() ? (LINES_PER_PAGE - 1) : 0) - (keys.Left.justPressedOrRepeat() ? (LINES_PER_PAGE - 1) : 0);
			scroll = clamp(scroll, 0, std::max((int)gScreen.mLines.size() - LINES_PER_PAGE, 0));
			if (scroll != gScreen.mScroll)
			{
				gScreen.mScroll = scroll;
				playSound(0x5b);
			}
		}

		void render(int width, int height)
		{
			if (!gScreen.mOpen)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const updater::Status status = updater::getStatus();
			if (gScreen.mInstalling)
				renderScene(drawer, width, height, status);
			else
				renderBox(drawer, width, height, status);
		}
	}
}

#endif
