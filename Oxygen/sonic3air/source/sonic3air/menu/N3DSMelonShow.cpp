/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Dr. Robotnik's Mean Melon Machine on the top screen (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSMelonShow.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/application/input/InputManager.h"

#include <3ds.h>


namespace n3ds
{
	namespace melon
	{
		namespace
		{
			const uint8 MUSIC_PLAY = 0x1e;			// The gumball machine's
			const uint8 MUSIC_ROBOTNIK = 0x2b;		// An emerald
			const uint8 SFX_BACK = 0xad;
			const uint8 SFX_NO = 0xb2;
			const uint8 SFX_DROP = 0x62;
			const uint8 SFX_LAND = 0x5d;
			const uint8 SFX_POP = 0x3d;
			const uint8 SFX_LARGE = 0x63;
			const uint8 SFX_BOOM = 0xb4;
			const uint8 SFX_KICK = 0x6e;
			const uint8 SFX_OVER = 0x35;

			const int TANK_X = 124;					// On the screen: the tank's inside
			const int TANK_Y = 62;
			const int TANK_BOTTOM = TANK_Y + TANK_HEIGHT;

			// Of the glass: what's shown behind somebody, from the dark edge to the light
			const uint32 COLORS[NUM_KINDS] = { 0x48b4fc, 0xfcb448, 0x9090b4, 0xfc6c24, 0xd8d8fc, 0x48d848, 0x2448fc, 0x24d8d8, 0xd82448, 0xfcd824, 0xb424d8 };
			// In the radar's numbers, for those from it
			const int BADNIKS[NUM_KINDS] = { -1, -1, 31, 26, 14, 22, 13, 18, 17, 36, -1 };

			const char* const HELLOS[] = { "Welcome to my MEAN MELON MACHINE!", "Two of a kind make a BIGGER one. That's science!", "No melons here. Only ME!" };
			const char* const MERGES[] = { "Snug in there!", "Recycling! I invented that.", "Two for the price of one!", "They grow up so fast.", "Hmm. That one's new.", "Careful! That's real glass!" };
			const char* const LARGE_ONES[] = { "Now THAT is a badnik!", "Ohoho! Bigger! BIGGER!", "Is the tank supposed to creak?", "My best work, in a ball!" };
			const char* const CHAINS[] = { "WHAT?! All of those at once?!", "Stop showing off!", "You're just lucky!" };
			const char* const ROBOTNIKS[] = { "It's ME! What a handsome melon!", "At last! Perfection!", "Look at that mustache!" };
			const char* const BLOWN_UP[] = { "TWO of me?! There's only ONE genius!", "MY TANK!! MY BEAUTIFUL ME!!" };
			const char* const DANGERS[] = { "It's getting FULL! Hohoho!", "Going to spill? Please spill.", "Not over MY floor!" };
			const char* const KICKS[] = { "HEY! No kicking!", "That's MY machine, hedgehog!", "I saw that!" };
			const char* const OVERS[] = { "Full! Who's going to clean that up?", "HOHOHO! Beaten by glass balls!", "The machine always wins!" };
			const char* const BESTS[] = { "A new record?! It must be broken.", "I'm not impressed. Much." };

			template<int COUNT> constexpr int getCount(const char* const (&)[COUNT])  { return COUNT; }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			void playSound(uint8 sfx)  { GameMenuBase::playMenuSound(sfx); }

			Color withAlpha(uint32 rgb, float alpha, float light = 1.0f)
			{
				const auto part = [&](int shift)  { return saturate((float)((rgb >> shift) & 0xff) / 255.0f * light); };
				return Color(part(16), part(8), part(0), alpha);
			}

			// Hard steps, like all the spheres in the game
			uint32 getGlass(uint32 rgb, int step)
			{
				static const int LIGHT[6] = { 40, 92, 138, 186, 236, 256 };
				static const int WHITE[6] = { 0, 0, 0, 0, 40, 130 };
				uint32 result = 0xff000000;
				for (int k = 0; k < 3; ++k)
				{
					const int part = (int)(rgb >> (16 - k * 8) & 0xff) * LIGHT[step] / 256;
					result |= (uint32)(part + (255 - part) * WHITE[step] / 256) << (k * 8);
				}
				return result;
			}

			void drawFrame(Drawer& drawer, const Recti& rect, const Color& border, const Color& inside)
			{
				drawer.drawRect(Recti(rect.x + 2, rect.y, rect.width - 4, rect.height), border);
				drawer.drawRect(Recti(rect.x, rect.y + 2, rect.width, rect.height - 4), border);
				drawer.drawRect(Recti(rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4), inside);
			}
		}


		void Show::start()
		{
			stop();
			if (!mGame.fromText(getRecord().mGame))
				mGame.start((uint32)svcGetSystemTick());
			mPhase = Phase::READY;
			mTime = mClock = mTicksLeft = 0.0f;
			mAim = mGame.getAim();
			mAimSpeed = mShake = mFlash = 0.0f;
			mShownPoints = mGame.getPointsSoFar();
			mAlarm = 0;
			mIsBest = mWasPaid = false;
			mSparks.clear();
			mLabels.clear();
			AudioOut::instance().setMenuMusic(MUSIC_PLAY);
			say(HELLOS, getCount(HELLOS));
			setRunning(&mGame);
		}

		void Show::stop()
		{
			setRunning(nullptr);
			mIsReady = false;
			mBackground.reset();
			for (auto& picture : mHost)
				picture.reset();
			for (auto& picture : mBalls)
				picture.reset();
		}

		void Show::say(const char* const* lines, int count)
		{
			int index = (int)random((uint32)count);
			if (lines[index] == mLine)
				index = (index + 1) % count;
			mLine = lines[index];
			mLineTime = 0.0f;
		}

		bool Show::paintBall(int kind, Bitmap& outBitmap)
		{
			// Who's in there
			gear::SpriteFrame inside;
			bool found = false;
			if (kind == ROBOTNIK)
				found = robotnikraid::paintRobotnik(0, false, inside.mBitmap, inside.mOrigin);
			else if (BADNIKS[kind] < 0)
				found = gear::drawCritter(kind == 0, 0, inside);
			else
			{
				gear::BadnikPicture picture;
				picture.set(BADNIKS[kind]);
				while (picture.mFrames[0].empty() && picture.prepare()) {}
				found = !picture.mFrames[0].empty();
				if (found)
					inside.mBitmap = picture.mFrames[0];
			}

			const int radius = roundToInt(getRadius(kind));
			const int size = radius * 2;
			outBitmap.create(size, size, 0);
			const float center = (float)radius - 0.5f;
			for (int y = 0; y < size; ++y)
			{
				for (int x = 0; x < size; ++x)
				{
					const float dx = ((float)x - center) / (float)radius;
					const float dy = ((float)y - center) / (float)radius;
					const float distance = std::sqrt(dx * dx + dy * dy);
					if (distance > 1.0f)
						continue;
					const float edge = (1.0f - distance) * (float)radius;
					const float light = 1.0f - std::sqrt((dx + 0.34f) * (dx + 0.34f) + (dy + 0.38f) * (dy + 0.38f)) / 1.5f;
					int step = (light > 0.72f) ? 4 : (light > 0.5f) ? 3 : (light > 0.28f) ? 2 : 1;
					// Light falls through, and comes out at the other side
					if (edge < 1.1f)
						step = 0;
					else if (edge < 2.6f && dx + dy > 0.55f)
						step = 4;
					outBitmap.setPixel(x, y, getGlass(COLORS[kind], step));
				}
			}
			if (!found)
				return false;

			// Only as much as there is, without the empty space around
			Recti used(inside.mBitmap.getWidth(), inside.mBitmap.getHeight(), 0, 0);
			int right = 0, bottom = 0;
			for (int y = 0; y < inside.mBitmap.getHeight(); ++y)
			{
				for (int x = 0; x < inside.mBitmap.getWidth(); ++x)
				{
					if ((inside.mBitmap.getPixel(x, y) >> 24) == 0)
						continue;
					used.x = std::min(used.x, x);
					used.y = std::min(used.y, y);
					right = std::max(right, x + 1);
					bottom = std::max(bottom, y + 1);
				}
			}
			used.width = right - used.x;
			used.height = bottom - used.y;
			if (used.width <= 0 || used.height <= 0)
				return false;
			// The corners may touch the glass, and nobody gets enlarged
			const float half = std::sqrt((float)(used.width * used.width + used.height * used.height)) * 0.5f;
			const float scale = std::min(((float)radius * 1.12f) / half, 1.0f);
			const int width = std::max(roundToInt((float)used.width * scale), 1);
			const int height = std::max(roundToInt((float)used.height * scale), 1);
			const int left = (size - width) / 2;
			const int top = (size - height) / 2;
			for (int y = 0; y < height; ++y)
			{
				for (int x = 0; x < width; ++x)
				{
					const float dx = ((float)(left + x) - center) / (float)radius;
					const float dy = ((float)(top + y) - center) / (float)radius;
					if (dx * dx + dy * dy > 0.93f * 0.93f)
						continue;
					// Everything that ends up in this pixel
					const int x0 = used.x + x * used.width / width, x1 = std::max(used.x + (x + 1) * used.width / width, x0 + 1);
					const int y0 = used.y + y * used.height / height, y1 = std::max(used.y + (y + 1) * used.height / height, y0 + 1);
					uint32 sums[3] = { 0, 0, 0 };
					uint32 count = 0, all = 0;
					for (int sy = y0; sy < y1; ++sy)
					{
						for (int sx = x0; sx < x1; ++sx)
						{
							++all;
							const uint32 pixel = inside.mBitmap.getPixel(sx, sy);
							if ((pixel >> 24) == 0)
								continue;
							++count;
							for (int k = 0; k < 3; ++k)
								sums[k] += pixel >> (k * 8) & 0xff;
						}
					}
					if (count * 2 >= all && count > 0)
						outBitmap.setPixel(left + x, top + y, 0xff000000 | (sums[2] / count) << 16 | (sums[1] / count) << 8 | (sums[0] / count));
				}
			}

			// The shine goes over it
			for (int y = 0; y < size; ++y)
			{
				for (int x = 0; x < size; ++x)
				{
					const float dx = ((float)x - center) / (float)radius;
					const float dy = ((float)y - center) / (float)radius;
					const float distance = std::sqrt(dx * dx + dy * dy);
					const float angle = std::atan2(dy, dx);
					const bool isArc = (distance > 0.74f && distance < 0.88f && angle > -2.75f && angle < -1.95f);
					const bool isDot = (distance > 0.76f && distance < 0.87f && angle > -1.78f && angle < -1.62f);
					if (isArc || isDot)
						outBitmap.setPixel(x, y, 0xffffffff);
				}
			}
			return true;
		}

		bool Show::prepare()
		{
			if (mIsReady)
				return false;
			if (!mBackground)
			{
				mBackground.reset(new Picture());
				romsprites::LevelView view;
				view.mZone = 0x13;
				view.mBackgroundX = 40;
				view.mBackgroundY = 10;
				Bitmap& bitmap = mBackground->mTexture.accessBitmap();
				if (romsprites::drawLevel(view, 400, 240, bitmap))
				{
					mBackground->mSize = bitmap.getSize();
					mBackground->mTexture.bitmapUpdated();
				}
				return true;
			}
			for (int k = 0; k < NUM_KINDS; ++k)
			{
				if (mBalls[k])
					continue;
				mBalls[k].reset(new Picture());
				Bitmap& bitmap = mBalls[k]->mTexture.accessBitmap();
				if (!paintBall(k, bitmap))
					RMX_LOG_INFO("Melon: " << getName(k) << " could not be drawn from the ROM");
				mBalls[k]->mSize = bitmap.getSize();
				mBalls[k]->mTexture.bitmapUpdated();
				return true;
			}
			for (int k = 0; k < 2; ++k)
			{
				if (mHost[k])
					continue;
				mHost[k].reset(new Picture());
				if (robotnikraid::paintRobotnik(k, false, mHost[k]->mTexture.accessBitmap(), mHost[k]->mOrigin))
				{
					mHost[k]->mSize = mHost[k]->mTexture.accessBitmap().getSize();
					mHost[k]->mTexture.bitmapUpdated();
				}
				return true;
			}
			mIsReady = true;
			return false;
		}


		void Show::onEvent(const Event& event)
		{
			const float x = (float)TANK_X + event.mX;
			const float y = (float)TANK_Y + event.mY;
			const auto addSparks = [&](int count, float speed, uint32 color)
			{
				for (int k = 0; k < count && mSparks.size() < 80; ++k)
				{
					const float angle = (float)k * 6.2832f / (float)count + (float)random(100) * 0.01f;
					const float way = speed * (0.6f + (float)random(100) * 0.006f);
					mSparks.push_back({ x, y, std::cos(angle) * way, std::sin(angle) * way, 0.5f, color });
				}
			};
			switch (event.mType)
			{
				case Event::Type::LANDED:
					playSound(SFX_LAND);
					break;

				case Event::Type::MERGED:
				{
					playSound((event.mKind >= 7) ? SFX_LARGE : SFX_POP);
					addSparks(6 + event.mKind * 2, 60.0f + (float)event.mKind * 12.0f, COLORS[event.mKind]);
					std::string text = "+" + std::to_string(event.mPoints);
					if (event.mChain > 1)
						text += "  x" + std::to_string(event.mChain) + "!";
					mLabels.push_back({ x, y, 0.0f, text, event.mChain > 2 || event.mKind >= 8 });
					if (event.mKind >= 8)
						mShake = std::max(mShake, 0.3f);
					if (event.mKind == ROBOTNIK)
					{
						mFlash = 1.0f;
						mWasPaid = onRobotnik() || mWasPaid;
						if (mWasPaid)
							mLabels.push_back({ x, y - 16.0f, -0.4f, "+1 VOUCHER!", true });
						say(ROBOTNIKS, getCount(ROBOTNIKS));
						AudioOut::instance().playAudioDirect(MUSIC_ROBOTNIK, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_SOUND);
					}
					else if (event.mChain >= 4)
						say(CHAINS, getCount(CHAINS));
					else if (event.mKind >= 7)
						say(LARGE_ONES, getCount(LARGE_ONES));
					else if (mLineTime > 7.0f && random(3) == 0)
						say(MERGES, getCount(MERGES));
					break;
				}

				case Event::Type::BLOWN_UP:
					playSound(SFX_BOOM);
					addSparks(40, 260.0f, 0xfcd824);
					mLabels.push_back({ x, y, 0.0f, "+" + std::to_string(event.mPoints), true });
					mFlash = 1.0f;
					mShake = 1.0f;
					say(BLOWN_UP, getCount(BLOWN_UP));
					break;

				case Event::Type::OVER:
					playSound(SFX_OVER);
					mIsBest = onOver(mGame);
					mPhase = Phase::OVER;
					mTime = 0.0f;
					if (mIsBest)
						say(BESTS, getCount(BESTS));
					else
						say(OVERS, getCount(OVERS));
					break;

				default:
					break;
			}
		}

		void Show::playStep(float timeElapsed)
		{
			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);

			// Slow at first, for the last pixel
			const int direction = (keys.Right.isPressed() ? 1 : 0) - (keys.Left.isPressed() ? 1 : 0);
			if (direction == 0)
				mAimSpeed = 0.0f;
			else
			{
				mAimSpeed = clamp(((mAimSpeed * (float)direction < 0.0f) ? 0.0f : mAimSpeed) + (float)direction * timeElapsed * 620.0f, -190.0f, 190.0f);
				if (std::fabs(mAimSpeed) < 46.0f)
					mAimSpeed = (float)direction * 46.0f;
			}
			mGame.setAim(mGame.getAim() + mAimSpeed * timeElapsed);
			mAim = mGame.getAim();

			if (keys.A.justPressed() || keys.Down.justPressed())
			{
				if (mGame.drop())
					playSound(SFX_DROP);
			}
			else if (keys.X.justPressed())
			{
				if (mGame.kick())
				{
					playSound(SFX_KICK);
					mShake = 0.7f;
					say(KICKS, getCount(KICKS));
				}
				else
					playSound(SFX_NO);
			}

			mTicksLeft = std::min(mTicksLeft + timeElapsed * 60.0f, 5.0f);
			while (mTicksLeft >= 1.0f && mPhase == Phase::PLAYING)
			{
				mTicksLeft -= 1.0f;
				mEvents.clear();
				mGame.step(mEvents);
				for (const Event& event : mEvents)
					onEvent(event);
			}

			const int danger = mGame.getDanger();
			if (danger < 20)
				mAlarm = 0;
			else if (danger / 30 >= mAlarm)
			{
				if (mAlarm == 0 && mLineTime > 4.0f)
					say(DANGERS, getCount(DANGERS));
				mAlarm = danger / 30 + 1;
				playSound(0x68);
			}
		}

		bool Show::update(float timeElapsed)
		{
			timeElapsed = std::min(timeElapsed, 0.1f);
			prepare();
			mClock += timeElapsed;
			mTime += timeElapsed;
			mLineTime += timeElapsed;
			mShake = std::max(mShake - timeElapsed * 1.6f, 0.0f);
			mFlash = std::max(mFlash - timeElapsed * 1.8f, 0.0f);
			mShownPoints += (mGame.getPointsSoFar() - mShownPoints + 5) / 6;
			for (Spark& spark : mSparks)
			{
				spark.mX += spark.mSpeedX * timeElapsed;
				spark.mY += spark.mSpeedY * timeElapsed;
				spark.mSpeedY += 300.0f * timeElapsed;
				spark.mLeft -= timeElapsed;
			}
			mSparks.erase(std::remove_if(mSparks.begin(), mSparks.end(), [](const Spark& spark)  { return spark.mLeft <= 0.0f; }), mSparks.end());
			for (Label& label : mLabels)
				label.mTime += timeElapsed;
			mLabels.erase(std::remove_if(mLabels.begin(), mLabels.end(), [](const Label& label)  { return label.mTime > 1.1f; }), mLabels.end());

			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const bool back = (keys.Back.justPressed() || keys.B.justPressed());
			switch (mPhase)
			{
				case Phase::READY:
					if (mIsReady && mTime > 0.4f)
					{
						mPhase = Phase::PLAYING;
						mTime = 0.0f;
					}
					else if (back && mTime > 0.15f)
					{
						playSound(SFX_BACK);
						return false;
					}
					break;

				case Phase::PLAYING:
					if (back || keys.Start.justPressed())
					{
						playSound(SFX_BACK);
						mPhase = Phase::PAUSED;
						mTime = 0.0f;
						break;
					}
					playStep(timeElapsed);
					break;

				case Phase::PAUSED:
					if (keys.A.justPressed() || keys.Start.justPressed())
					{
						playSound(SFX_POP);
						mPhase = Phase::PLAYING;
					}
					else if (back)
					{
						playSound(SFX_BACK);
						keepGame(mGame);
						return false;
					}
					break;

				case Phase::OVER:
					if (mTime < 1.2f)
						break;
					if (keys.A.justPressed() || keys.Start.justPressed())
					{
						playSound(SFX_LARGE);
						mGame.start((uint32)svcGetSystemTick());
						mAim = mGame.getAim();
						mShownPoints = 0;
						mIsBest = mWasPaid = false;
						mPhase = Phase::PLAYING;
						mTime = 0.0f;
						say(HELLOS, getCount(HELLOS));
					}
					else if (back)
					{
						playSound(SFX_BACK);
						return false;
					}
					break;
			}
			return true;
		}


		void Show::drawPicture(const Picture& picture, int x, int y, const Color& color)
		{
			if (picture.mSize.x > 0)
				EngineMain::instance().getDrawer().drawRect(Recti(x - picture.mOrigin.x, y - picture.mOrigin.y, picture.mSize.x, picture.mSize.y), const_cast<DrawerTexture&>(picture.mTexture), color);
		}

		void Show::drawBall(int kind, float x, float y, float radius, const Color& color)
		{
			const Picture* picture = mBalls[kind].get();
			if (nullptr == picture || picture->mSize.x <= 0)
				return;
			const int size = (radius >= getRadius(kind)) ? picture->mSize.x : std::max(roundToInt(radius * 2.0f), 2);
			EngineMain::instance().getDrawer().drawRect(Recti(roundToInt(x - (float)size * 0.5f), roundToInt(y - (float)size * 0.5f), size, size), const_cast<DrawerTexture&>(picture->mTexture), color);
		}

		void Show::renderTank(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int shakeX = (mShake > 0.0f) ? roundToInt(std::sin(mClock * 70.0f) * mShake * 5.0f) : 0;
			const int shakeY = (mShake > 0.0f) ? roundToInt(std::sin(mClock * 53.0f) * mShake * 3.0f) : 0;
			const int left = TANK_X + shakeX;
			const int top = TANK_Y + shakeY;
			const Color white(1.0f, 1.0f, 1.0f, alpha);

			// Glass, in a golden frame
			drawer.drawRect(Recti(left, top, TANK_WIDTH, TANK_HEIGHT), Color(0.04f, 0.05f, 0.2f, alpha * 0.82f));
			for (int k = 0; k < 3; ++k)
				drawer.drawRect(Recti(left + 8 + k * 7, top + 4, 3 - k / 2, TANK_HEIGHT - 8), Color(0.6f, 0.8f, 1.0f, alpha * 0.07f));
			const int danger = mGame.getDanger();
			const bool isBlinking = (danger > 20 && ((int)(mClock * 10.0f) & 1) != 0);
			for (int x = 0; x < TANK_WIDTH; x += 8)
				drawer.drawRect(Recti(left + x + 1, top, 5, 1), isBlinking ? Color(1.0f, 0.2f, 0.1f, alpha) : Color(1.0f, 0.5f, 0.3f, alpha * 0.55f));

			if (mPhase != Phase::OVER || mTime < 1.0f)
			{
				// Where it would fall
				if (mPhase == Phase::PLAYING && mGame.canDrop())
				{
					for (int y = ((int)(mClock * 20.0f)) % 10; y < TANK_HEIGHT; y += 10)
						drawer.drawRect(Recti(left + roundToInt(mAim), top + y, 1, 4), Color(1.0f, 1.0f, 1.0f, alpha * 0.28f));
				}
			}
			for (const Ball& ball : mGame.getBalls())
			{
				const float light = (mPhase == Phase::OVER) ? std::max(1.0f - mTime * 0.6f, 0.45f) : 1.0f;
				const bool isWarned = (ball.mAbove > 20 && ((int)(mClock * 10.0f) & 1) != 0);
				drawBall(ball.mKind, (float)left + ball.mX, (float)top + ball.mY, ball.getSize(), isWarned ? Color(1.0f, 0.5f, 0.5f, alpha) : Color(light, light, light, alpha));
			}

			const auto drawBar = [&](const Recti& rect, bool isStanding)
			{
				static const uint32 GOLD[5] = { 0x482400, 0xb46c00, 0xfcd824, 0xfcfcb4, 0xd89000 };
				drawer.drawRect(rect, withAlpha(GOLD[0], alpha));
				for (int k = 0; k < 4; ++k)
				{
					const Recti line = isStanding ? Recti(rect.x + 1 + k, rect.y + 1, 1, rect.height - 2) : Recti(rect.x + 1, rect.y + 1 + k, rect.width - 2, 1);
					drawer.drawRect(line, withAlpha(GOLD[(k == 0) ? 2 : (k == 1) ? 3 : (k == 2) ? 4 : 1], alpha));
				}
			};
			drawBar(Recti(left - 6, top - 6, 6, TANK_HEIGHT + 12), true);
			drawBar(Recti(left + TANK_WIDTH, top - 6, 6, TANK_HEIGHT + 12), true);
			drawBar(Recti(left - 6, top + TANK_HEIGHT, TANK_WIDTH + 12, 6), false);

			// He carries the next one himself
			if (mPhase != Phase::OVER)
			{
				const float x = (float)left + mAim;
				const int held = mGame.getHeld();
				const float bob = std::sin(mClock * 3.0f) * 1.5f;
				const bool isTalking = (mLineTime < 1.6f);
				const Picture* host = mHost[isTalking ? ((int)(mLineTime * 7.0f) & 1) : 0].get();
				if (nullptr != host && host->mSize.x > 0)
				{
					// Behind the ball, and low enough that his head stays in the picture
					const int bottom = std::max(top - 2 - (int)(getRadius(held) * 1.4f), host->mSize.y + 3) + roundToInt(bob);
					drawer.drawRect(Recti(roundToInt(x) - host->mSize.x / 2, bottom - host->mSize.y, host->mSize.x, host->mSize.y), const_cast<DrawerTexture&>(host->mTexture), white);
				}
				if (mGame.canDrop())
					drawBall(held, x, (float)top - getRadius(held) - 4.0f + bob * 0.5f, getRadius(held), white);
			}

			for (const Spark& spark : mSparks)
			{
				const int size = (spark.mLeft > 0.3f) ? 3 : 2;
				drawer.drawRect(Recti(roundToInt(spark.mX), roundToInt(spark.mY), size, size), withAlpha(spark.mColor, alpha * saturate(spark.mLeft * 4.0f), 1.2f));
			}
			for (const Label& label : mLabels)
			{
				if (label.mTime < 0.0f)
					continue;
				const float shown = saturate((1.1f - label.mTime) * 3.0f) * alpha;
				const int x = clamp(roundToInt(label.mX), TANK_X + 18, TANK_X + TANK_WIDTH - 18);
				drawer.printText(label.mIsLarge ? global::mOxyfontRegular : global::mOxyfontSmall, Recti(x, roundToInt(label.mY - label.mTime * 26.0f) - 5, 0, 10), label.mText, 5, label.mIsLarge ? Color(1.0f, 0.9f, 0.3f, shown) : Color(1.0f, 1.0f, 1.0f, shown));
			}
		}

		void Show::renderLeft(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Color gold(1.0f, 0.85f, 0.3f, alpha);
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			const Recti box(6, 26, 106, 74);
			drawFrame(drawer, box, gold, Color(0.05f, 0.05f, 0.24f, alpha * 0.9f));
			drawer.printText(global::mOxyfontSmall, Recti(box.x + 8, box.y + 7, 0, 10), "POINTS", 1, gold);
			drawer.printText(global::mOxyfontRegular, Recti(box.x + box.width - 8, box.y + 18, 0, 10), std::to_string(mShownPoints), 3, white);
			drawer.printText(global::mOxyfontSmall, Recti(box.x + 8, box.y + 38, 0, 10), "BEST", 1, gold);
			drawer.printText(global::mOxyfontRegular, Recti(box.x + box.width - 8, box.y + 49, 0, 10), std::to_string(std::max(getRecord().mBest, mShownPoints)), 3, (mShownPoints > getRecord().mBest) ? Color(0.5f, 1.0f, 0.5f, alpha) : white);

			const Recti next(6, 106, 106, 58);
			drawFrame(drawer, next, gold, Color(0.05f, 0.05f, 0.24f, alpha * 0.9f));
			drawer.printText(global::mOxyfontSmall, Recti(next.x + 8, next.y + 7, 0, 10), "NEXT", 1, gold);
			drawBall(mGame.getNext(), (float)next.x + 70.0f, (float)next.y + 29.0f, getRadius(mGame.getNext()), white);

			const Recti help(6, 170, 106, 62);
			drawFrame(drawer, help, Color(0.5f, 0.55f, 0.8f, alpha), Color(0.05f, 0.05f, 0.24f, alpha * 0.9f));
			drawer.printText(global::mOxyfontSmall, Recti(help.x + 8, help.y + 7, 0, 10), "A: Drop it", 1, white);
			const int kicks = mGame.getKicks();
			drawer.printText(global::mOxyfontSmall, Recti(help.x + 8, help.y + 24, 0, 10), String(0, "X: Kick it! (%d)", kicks), 1, (kicks > 0) ? white : Color(0.5f, 0.5f, 0.6f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(help.x + 8, help.y + 41, 0, 10), "B: Pause", 1, white);
		}

		void Show::renderRight(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Recti box(288, 26, 106, 56);
			drawFrame(drawer, box, Color(0.95f, 0.35f, 0.25f, alpha), Color(0.2f, 0.03f, 0.07f, alpha * 0.95f));
			std::vector<std::wstring> lines;
			global::mOxyfontTiny.wordWrapText(lines, box.width - 12, String(mLine));
			size_t left = (size_t)(mLineTime * 45.0f) + 1;
			const int top = box.y + (box.height - (int)lines.size() * 10) / 2 + 1;
			for (size_t k = 0; k < lines.size() && left > 0; ++k)
			{
				const std::wstring part = lines[k].substr(0, left);
				left -= std::min(left, lines[k].length() + 1);
				drawer.printText(global::mOxyfontTiny, Recti(box.x + 7, top + (int)k * 10, 0, 10), WString(part), 1, Color(1.0f, 0.95f, 0.85f, alpha));
			}

			// Who comes after whom. The ones nobody has made yet are only shadows
			const Recti list(288, 88, 106, 144);
			drawFrame(drawer, list, Color(0.5f, 0.55f, 0.8f, alpha), Color(0.05f, 0.05f, 0.24f, alpha * 0.9f));
			const int known = std::max(std::max(getRecord().mLargest, mGame.getLargest()), NUM_DROPPED - 1);
			static const int8 PLACES[NUM_KINDS][3] = { { 14, 126, 8 }, { 33, 125, 9 }, { 54, 124, 10 }, { 77, 122, 11 }, { 92, 100, 12 }, { 66, 97, 12 }, { 40, 97, 13 }, { 16, 88, 13 }, { 24, 58, 15 }, { 56, 62, 16 }, { 72, 26, 21 } };
			for (int k = 0; k < NUM_KINDS; ++k)
			{
				const int8* place = PLACES[k];
				const bool isKnown = (k <= known);
				const bool isNewest = (k == mGame.getLargest() && ((int)(mClock * 3.0f) & 1) != 0);
				drawBall(k, (float)(list.x + place[0]), (float)(list.y + place[1]) + (isNewest ? -1.0f : 0.0f), (float)place[2], isKnown ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.03f, 0.03f, 0.1f, alpha));
				if (!isKnown)
					drawer.printText(global::mOxyfontTiny, Recti(list.x + place[0] + 1, list.y + place[1] - 5, 0, 10), "?", 5, Color(0.6f, 0.65f, 0.9f, alpha));
			}
			drawer.printText(global::mOxyfontTiny, Recti(list.x + 7, list.y + 6, 0, 10), "TWO MAKE", 1, Color(0.75f, 0.8f, 1.0f, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(list.x + 7, list.y + 16, 0, 10), "THE NEXT", 1, Color(0.75f, 0.8f, 1.0f, alpha));
		}

		void Show::renderBox(float alpha)
		{
			if (mPhase != Phase::PAUSED && (mPhase != Phase::OVER || mTime < 0.9f))
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isOver = (mPhase == Phase::OVER);
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.05f, alpha * 0.45f));
			const Recti box(90, isOver ? 70 : 84, 220, isOver ? 112 : 78);
			drawFrame(drawer, box, Color(1.0f, 0.8f, 0.2f, alpha), Color(0.06f, 0.06f, 0.28f, alpha * 0.97f));
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			drawer.printText(global::mSonicFontB, Recti(200, box.y + 12, 0, 10), isOver ? (mIsBest ? "NEW RECORD!" : "THE TANK IS FULL") : "PAUSE", 5, Color(1.0f, 0.9f, 0.3f, alpha));
			if (isOver)
			{
				drawer.printText(global::mOxyfontRegular, Recti(200, box.y + 34, 0, 10), String(0, "%d points", mGame.getPointsSoFar()), 5, white);
				drawBall(mGame.getLargest(), (float)box.x + 26.0f, (float)box.y + 54.0f, 17.0f, white);
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 54, 0, 10), String(0, "Largest: %s", getName(mGame.getLargest())), 5, Color(0.8f, 0.85f, 1.0f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 74, 0, 10), "A: Once more", 5, white);
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 90, 0, 10), "B: Back to the menu", 5, white);
			}
			else
			{
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 34, 0, 10), "A: Go on", 5, white);
				drawer.printText(global::mOxyfontSmall, Recti(200, box.y + 52, 0, 10), "B: Leave. The tank stays as it is", 5, white);
			}
		}

		void Show::render(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			if (mBackground && mBackground->mSize.x > 0)
				drawPicture(*mBackground, 0, 0, Color(0.75f, 0.75f, 0.75f, alpha));
			else
				drawer.drawRect(Recti(0, 0, 400, 240), Color(0.1f, 0.1f, 0.35f, alpha));
			renderLeft(alpha);
			renderRight(alpha);
			drawer.drawRect(Recti(0, 0, 400, 17), Color(0.35f, 0.02f, 0.08f, alpha));
			drawer.drawRect(Recti(0, 17, 400, 1), Color(1.0f, 0.8f, 0.2f, alpha));
			drawer.printText(global::mSonicFontB, Recti(6, 4, 0, 10), "MEAN MELON MACHINE", 1, Color(1.0f, 0.9f, 0.3f, alpha));
			renderTank(alpha);
			if (mFlash > 0.0f)
				drawer.drawRect(Recti(0, 0, 400, 240), Color(1.0f, 1.0f, 1.0f, alpha * mFlash * 0.7f));
			renderBox(alpha);
		}
	}
}

#endif
