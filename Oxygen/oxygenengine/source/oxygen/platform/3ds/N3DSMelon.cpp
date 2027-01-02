/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Dr. Robotnik's Mean Melon Machine, the rules and the physics (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMelon.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>


namespace n3ds
{
	namespace melon
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_melon.txt";
			const char* const FIRST_LINE = "melon 1";

			struct Kind
			{
				float mRadius;
				const char* mName;
			};
			const Kind KINDS[NUM_KINDS] =
			{
				{ 10.0f, "Flicky" },
				{ 13.0f, "Ricky" },
				{ 17.0f, "Rock'n" },
				{ 20.0f, "Mushmeanie" },
				{ 23.0f, "Sparkle" },
				{ 27.0f, "Ribot" },
				{ 31.0f, "Clamer" },
				{ 35.0f, "Penguinator" },
				{ 40.0f, "Blaster" },
				{ 46.0f, "Egg Robo" },
				{ 53.0f, "Robotnik" }
			};

			const float TICK = 1.0f / 60.0f;
			const int STEPS = 4;					// Of a tick
			const int ROUNDS = 3;					// Of pushing apart, in each step
			const float GRAVITY = 620.0f;
			const float MAX_SPEED = 420.0f;
			const float MAX_PUSH = 1.6f;			// Pixels in each round. A new large one gently makes room for itself
			const int GROWING_TICKS = 10;
			const int DROP_WAIT = 32;
			const int CHAIN_TICKS = 70;
			const size_t MAX_BALLS = 90;

			inline float clampTo(float value, float low, float high)  { return std::max(low, std::min(value, high)); }

			uint32_t getToday()
			{
				const profile::LocalTime local = profile::getLocalTime();
				return (uint32_t)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
			}

			Record gRecord;
			bool gLoaded = false;

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr == file)
					return;
				std::string text;
				char buffer[1024];
				size_t size = 0;
				while (text.size() < 0x4000 && (size = fread(buffer, 1, sizeof(buffer), file)) > 0)
					text.append(buffer, size);
				fclose(file);
				gRecord.fromText(text);
			}

			const Game* gRunning = nullptr;

			void save()
			{
				const std::string text = gRecord.toText();
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Melon: could not save " << FILE_PATH);
				});
			}
		}

		float getRadius(int kind)			{ return KINDS[std::max(0, std::min(kind, NUM_KINDS - 1))].mRadius; }
		const char* getName(int kind)		{ return KINDS[std::max(0, std::min(kind, NUM_KINDS - 1))].mName; }
		int getPoints(int kind)				{ return (kind >= NUM_KINDS) ? 500 : kind * (kind + 1) / 2; }

		float Ball::getSize() const
		{
			const float radius = getRadius(mKind);
			return (mAge >= GROWING_TICKS) ? radius : radius * (0.78f + 0.22f * (float)mAge / (float)GROWING_TICKS);
		}


		void Game::start(uint32_t seed)
		{
			*this = Game();
			mRandom = seed * 2654435761u | 1;
			mHeld = pick();
			mNext = pick();
			setAim(mAim);
		}

		uint32_t Game::random(uint32_t range)
		{
			mRandom ^= mRandom << 13;
			mRandom ^= mRandom >> 17;
			mRandom ^= mRandom << 5;
			return (mRandom >> 4) % range;
		}

		int Game::pick()
		{
			// The first ones are small, so there's something to do right away
			static const uint8_t CHANCES[NUM_DROPPED] = { 22, 22, 21, 18, 17 };
			int roll = (int)random((mDrops < 3) ? 50 : 100);
			for (int k = 0; k < NUM_DROPPED; ++k)
			{
				roll -= CHANCES[k];
				if (roll < 0)
					return k;
			}
			return 0;
		}

		void Game::setAim(float x)
		{
			const float radius = getRadius(mHeld);
			mAim = clampTo(x, radius, (float)TANK_WIDTH - radius);
		}

		bool Game::drop()
		{
			if (!canDrop())
				return false;
			if (mBalls.size() >= MAX_BALLS)
				return false;
			Ball ball;
			ball.mKind = mHeld;
			ball.mX = mAim + ((float)random(101) - 50.0f) * 0.004f;		// Nothing stands on top of a ball forever
			ball.mY = -getRadius(mHeld) - 6.0f;
			ball.mAge = GROWING_TICKS;
			mBalls.push_back(ball);
			++mDrops;
			mHeld = mNext;
			mNext = pick();
			mWait = DROP_WAIT;
			setAim(mAim);
			return true;
		}

		bool Game::kick()
		{
			if (mIsOver || mKicks <= 0 || mBalls.empty())
				return false;
			--mKicks;
			for (Ball& ball : mBalls)
			{
				ball.mSpeedX += ((float)random(201) - 100.0f) * 1.3f;
				ball.mSpeedY -= 110.0f + (float)random(70);
			}
			return true;
		}

		int Game::getDanger() const
		{
			int ticks = 0;
			for (const Ball& ball : mBalls)
				ticks = std::max(ticks, ball.mAbove);
			return ticks;
		}

		void Game::move(float seconds)
		{
			for (Ball& ball : mBalls)
			{
				ball.mSpeedY += GRAVITY * seconds;
				const float speed = std::sqrt(ball.mSpeedX * ball.mSpeedX + ball.mSpeedY * ball.mSpeedY);
				if (speed > MAX_SPEED)
				{
					ball.mSpeedX *= MAX_SPEED / speed;
					ball.mSpeedY *= MAX_SPEED / speed;
				}
				ball.mX += ball.mSpeedX * seconds;
				ball.mY += ball.mSpeedY * seconds;
			}
		}

		void Game::merge(size_t first, size_t second, std::vector<Event>& outEvents)
		{
			Ball& ball = mBalls[first];
			const Ball& other = mBalls[second];
			mChain = (mChainTicks > 0) ? (mChain + 1) : 1;
			mChainTicks = CHAIN_TICKS;
			Event event;
			event.mX = (ball.mX + other.mX) * 0.5f;
			event.mY = (ball.mY + other.mY) * 0.5f;
			event.mKind = ball.mKind + 1;
			event.mChain = mChain;
			event.mPoints = getPoints(ball.mKind + 1) * 2 + (mChain - 1) * 5;
			mPoints += event.mPoints;
			if (ball.mKind == ROBOTNIK)
			{
				// Too much ego in one tank
				event.mType = Event::Type::BLOWN_UP;
				for (Ball& victim : mBalls)
				{
					const float dx = victim.mX - event.mX, dy = victim.mY - event.mY;
					const float distance = std::max(std::sqrt(dx * dx + dy * dy), 1.0f);
					victim.mSpeedX += dx / distance * 200.0f;
					victim.mSpeedY += dy / distance * 200.0f - 60.0f;
				}
				mBalls.erase(mBalls.begin() + std::max(first, second));
				mBalls.erase(mBalls.begin() + std::min(first, second));
			}
			else
			{
				event.mType = Event::Type::MERGED;
				ball.mX = event.mX;
				ball.mY = event.mY;
				ball.mSpeedX = (ball.mSpeedX + other.mSpeedX) * 0.25f;
				ball.mSpeedY = (ball.mSpeedY + other.mSpeedY) * 0.25f - 24.0f;
				ball.mKind = event.mKind;
				ball.mAge = 0;
				ball.mAbove = 0;
				ball.mHasLanded = true;
				mLargest = std::max(mLargest, event.mKind);
				if (event.mKind == ROBOTNIK)
					++mRobotniks;
				mBalls.erase(mBalls.begin() + second);
			}
			outEvents.push_back(event);
		}

		void Game::collide(std::vector<Event>& outEvents)
		{
			for (size_t i = 0; i < mBalls.size(); ++i)
			{
				for (size_t j = i + 1; j < mBalls.size(); ++j)
				{
					Ball& a = mBalls[i];
					Ball& b = mBalls[j];
					const float dx = b.mX - a.mX;
					const float dy = b.mY - a.mY;
					const float radiusA = a.getSize();
					const float radiusB = b.getSize();
					const float sum = radiusA + radiusB;
					const float square = dx * dx + dy * dy;
					// Same ones don't need to overlap, otherwise they might just lie next to each other
					const float reach = (a.mKind == b.mKind) ? (sum + 0.8f) : sum;
					if (square >= reach * reach)
						continue;
					if (a.mKind == b.mKind && a.mAge >= 4 && b.mAge >= 4)
					{
						merge(i, j, outEvents);
						return;					// The next one in the next round
					}
					if (square >= sum * sum)
						continue;

					const float distance = std::max(std::sqrt(square), 0.01f);
					const float normalX = (square < 0.0001f) ? 0.0f : (dx / distance);
					const float normalY = (square < 0.0001f) ? 1.0f : (dy / distance);
					const float massA = radiusA * radiusA;
					const float massB = radiusB * radiusB;
					const float shareA = massB / (massA + massB);
					const float shareB = 1.0f - shareA;
					const float push = std::min((sum - distance) * 0.55f, MAX_PUSH);
					a.mX -= normalX * push * shareA;
					a.mY -= normalY * push * shareA;
					b.mX += normalX * push * shareB;
					b.mY += normalY * push * shareB;

					const float speedX = b.mSpeedX - a.mSpeedX;
					const float speedY = b.mSpeedY - a.mSpeedY;
					const float along = speedX * normalX + speedY * normalY;
					if (along < 0.0f)
					{
						const float bounce = (along < -90.0f) ? 1.18f : 1.0f;
						// Glass on glass: hardly any grip
						const float slideX = (speedX - along * normalX) * 0.02f;
						const float slideY = (speedY - along * normalY) * 0.02f;
						const float changeX = along * normalX * bounce + slideX;
						const float changeY = along * normalY * bounce + slideY;
						a.mSpeedX += changeX * shareA;
						a.mSpeedY += changeY * shareA;
						b.mSpeedX -= changeX * shareB;
						b.mSpeedY -= changeY * shareB;
						a.mHasLanded = a.mHasLanded || b.mHasLanded;
						b.mHasLanded = b.mHasLanded || a.mHasLanded;
					}
				}
			}
			for (Ball& ball : mBalls)
			{
				const float radius = ball.getSize();
				if (ball.mY > (float)TANK_HEIGHT - radius)
				{
					ball.mY = (float)TANK_HEIGHT - radius;
					if (!ball.mHasLanded)
					{
						ball.mHasLanded = true;
						Event event;
						event.mType = Event::Type::LANDED;
						event.mX = ball.mX;
						event.mY = ball.mY;
						event.mKind = ball.mKind;
						outEvents.push_back(event);
					}
					if (ball.mSpeedY > 0.0f)
						ball.mSpeedY *= (ball.mSpeedY > 90.0f) ? -0.18f : 0.0f;
					ball.mSpeedX *= 0.992f;
				}
				if (ball.mX < radius)
				{
					ball.mX = radius;
					ball.mSpeedX = std::max(ball.mSpeedX, -ball.mSpeedX * 0.2f);
				}
				else if (ball.mX > (float)TANK_WIDTH - radius)
				{
					ball.mX = (float)TANK_WIDTH - radius;
					ball.mSpeedX = std::min(ball.mSpeedX, -ball.mSpeedX * 0.2f);
				}
			}
		}

		void Game::step(std::vector<Event>& outEvents)
		{
			if (mIsOver)
				return;
			mWait = std::max(mWait - 1, 0);
			mChainTicks = std::max(mChainTicks - 1, 0);
			for (int k = 0; k < STEPS; ++k)
			{
				move(TICK / (float)STEPS);
				for (int round = 0; round < ROUNDS; ++round)
					collide(outEvents);
			}
			bool isTooHigh = false;
			for (Ball& ball : mBalls)
			{
				++ball.mAge;
				ball.mSpeedX *= 0.994f;
				// Only what rests there. Not what's just falling in, or hopping
				const bool isAbove = ball.mY - ball.getSize() < 0.0f && ball.mAge > 45 && std::fabs(ball.mSpeedY) < 60.0f;
				ball.mAbove = isAbove ? (ball.mAbove + 1) : std::max(ball.mAbove - 3, 0);
				isTooHigh = isTooHigh || (ball.mAbove >= WARNING_TICKS);
			}
			if (isTooHigh)
			{
				mIsOver = true;
				Event event;
				event.mType = Event::Type::OVER;
				outEvents.push_back(event);
			}
		}

		std::string Game::toText() const
		{
			char buffer[128];
			snprintf(buffer, sizeof(buffer), "%u %d %d %d %d %d %d %d %d", (unsigned int)mRandom, (int)std::lround(mAim), mHeld, mNext, mKicks, mPoints, mLargest, mRobotniks, mDrops);
			std::string text = buffer;
			for (const Ball& ball : mBalls)
			{
				snprintf(buffer, sizeof(buffer), " %d:%d:%d", ball.mKind, (int)std::lround(ball.mX * 10.0f), (int)std::lround(ball.mY * 10.0f));
				text += buffer;
			}
			return text;
		}

		bool Game::fromText(const std::string& text)
		{
			Game game;
			unsigned int seed = 0;
			int aim = 0, length = 0;
			if (sscanf(text.c_str(), "%u %d %d %d %d %d %d %d %d%n", &seed, &aim, &game.mHeld, &game.mNext, &game.mKicks, &game.mPoints, &game.mLargest, &game.mRobotniks, &game.mDrops, &length) != 9)
				return false;
			if (game.mHeld < 0 || game.mHeld >= NUM_DROPPED || game.mNext < 0 || game.mNext >= NUM_DROPPED || game.mKicks < 0 || game.mKicks > MAX_KICKS || game.mPoints < 0 || game.mLargest < 0 || game.mLargest >= NUM_KINDS)
				return false;
			const char* rest = text.c_str() + length;
			int kind = 0, x = 0, y = 0;
			while (sscanf(rest, " %d:%d:%d%n", &kind, &x, &y, &length) == 3)
			{
				rest += length;
				if (kind < 0 || kind >= NUM_KINDS || game.mBalls.size() >= MAX_BALLS)
					return false;
				Ball ball;
				ball.mKind = kind;
				ball.mX = clampTo((float)x * 0.1f, getRadius(kind), (float)TANK_WIDTH - getRadius(kind));
				ball.mY = clampTo((float)y * 0.1f, -100.0f, (float)TANK_HEIGHT - getRadius(kind));
				ball.mAge = GROWING_TICKS;
				ball.mHasLanded = true;
				game.mBalls.push_back(ball);
			}
			game.mRandom = (uint32_t)seed | 1;
			*this = game;
			setAim((float)aim);
			return true;
		}


		std::string Record::toText() const
		{
			char buffer[160];
			snprintf(buffer, sizeof(buffer), "%s\nbest=%d %d %d %d %u\n", FIRST_LINE, mBest, mLargest, mRobotniks, mGames, (unsigned int)mPaidOn);
			return std::string(buffer) + (mGame.empty() ? std::string() : ("game=" + mGame + "\n"));
		}

		bool Record::fromText(const std::string& text)
		{
			if (text.compare(0, std::string(FIRST_LINE).length(), FIRST_LINE) != 0)
				return false;
			size_t start = 0;
			while (start < text.length())
			{
				const size_t end = std::min(text.find('\n', start), text.length());
				const std::string line = text.substr(start, end - start);
				start = end + 1;
				unsigned int paidOn = 0;
				Record record;
				if (sscanf(line.c_str(), "best=%d %d %d %d %u", &record.mBest, &record.mLargest, &record.mRobotniks, &record.mGames, &paidOn) == 5)
				{
					mBest = std::max(record.mBest, 0);
					mLargest = std::max(-1, std::min(record.mLargest, NUM_KINDS - 1));
					mRobotniks = std::max(record.mRobotniks, 0);
					mGames = std::max(record.mGames, 0);
					mPaidOn = (uint32_t)paidOn;
				}
				else if (line.compare(0, 5, "game=") == 0)
					mGame = line.substr(5);
			}
			return true;
		}

		const Record& getRecord()
		{
			load();
			return gRecord;
		}

		bool onRobotnik()
		{
			load();
			++gRecord.mRobotniks;
			gRecord.mLargest = ROBOTNIK;
			const uint32_t today = getToday();
			const bool isPaid = (gRecord.mPaidOn != today);
			if (isPaid)
			{
				gRecord.mPaidOn = today;
				journal::addVouchers(1);
			}
			save();
			return isPaid;
		}

		bool onOver(const Game& game)
		{
			load();
			const bool isBest = (game.getPointsSoFar() > gRecord.mBest);
			gRecord.mBest = std::max(gRecord.mBest, game.getPointsSoFar());
			gRecord.mLargest = std::max(gRecord.mLargest, game.getLargest());
			++gRecord.mGames;
			gRecord.mGame.clear();
			save();
			return isBest;
		}

		void keepGame(const Game& game)
		{
			load();
			gRecord.mLargest = std::max(gRecord.mLargest, game.getLargest());
			gRecord.mGame = (game.isOver() || game.getDrops() == 0) ? std::string() : game.toText();
			save();
		}

		void setRunning(const Game* game)
		{
			gRunning = game;
		}

		void keepRunning()
		{
			if (nullptr != gRunning)
				keepGame(*gRunning);
		}
	}
}

#endif
