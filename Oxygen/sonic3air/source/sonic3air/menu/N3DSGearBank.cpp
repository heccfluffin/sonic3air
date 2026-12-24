/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the page of the Ring Bank in the Sonic Gear (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearBank.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/data/N3DSPranks.h"


namespace n3ds
{
	namespace gear
	{
		namespace
		{
			using ringbank::Prize;
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			// On foot, as he watches the Death Egg boss: two frames calm, two with his mustache flaring
			constexpr RomSprite robotnik(uint8 frame)
			{
				return { { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x76, 0 } }, 0x069e80, { { 0x06847c, 0x8466, frame, 0, 0, 0x200 } } };
			}
			const RomSprite ROBOTNIK[4] = { robotnik(0), robotnik(1), robotnik(2), robotnik(3) };

			// The rings in the tank
			const int COLUMNS = 7;
			const int ROWS = 14;
			const int MAX_RINGS = COLUMNS * ROWS;
			const float FALL = 9.0f;		// The last few are still falling
			const int BURST_TICKS = 30;

			// Y yellow, y dark yellow, W the shine, K outline
			const char* const SMALL_RING[11] =
			{
				"...KKKKK...",
				".KKYYYYYKK.",
				".KYWWYYYyK.",
				"KYWYKKKYYyK",
				"KYYK...KYyK",
				"KYYK...KYyK",
				"KYYK...KYyK",
				"KYYYKKKYyyK",
				".KYYYYYyyK.",
				".KKyyyyyKK.",
				"...KKKKK..."
			};

			void drawSmallRing(Canvas& canvas, int x0, int y0, const Recti& clip)
			{
				for (int y = 0; y < 11; ++y)
				{
					for (int x = 0; x < 11; ++x)
					{
						const char letter = SMALL_RING[y][x];
						if (letter == '.' || !clip.contains(Vec2i(x0 + x, y0 + y)))
							continue;
						canvas.access(x0 + x, y0 + y) = (letter == 'K') ? rgb(0x603808) : (letter == 'W') ? rgb(0xffffe0) : (letter == 'Y') ? rgb(0xffd828) : rgb(0xe89818);
					}
				}
			}
		}


		void BankMachine::open(uint32 neon)
		{
			makeRoom(neon);
			mLine = chooseLine();
			mSpoken = 0;
			mLevel = 0.0f;
			mKicks = 0;
			mShaking = 0;
			mSinceBurst = 1000;
			mHasPrize = false;
			mSparks.clear();
		}

		void BankMachine::release()
		{
			for (Bitmap& bitmap : mRobotnik)
				bitmap = Bitmap();
			mPrepared = 0;
			mHasRobotnik = true;
			mSparks = std::vector<Spark>();
			mRoom = std::vector<uint32>();
		}

		bool BankMachine::prepare()
		{
			if (mPrepared >= NUM_FACES || !mHasRobotnik)
				return false;
			mHasRobotnik = romsprites::draw(ROBOTNIK[mPrepared], false, mRobotnik[mPrepared], &mOrigins[mPrepared]);
			if (!mHasRobotnik)
				RMX_LOG_INFO("Ring Bank: Robotnik could not be drawn from the ROM");
			++mPrepared;
			return true;
		}

		float BankMachine::getGoal() const
		{
			uint64_t rings = 0;
			uint64_t size = 1;
			ringbank::get().getLevel(ringbank::getOwnRings(), rings, size);
			if (rings == 0)
				return 0.0f;
			return std::max(std::floor((float)rings * (float)MAX_RINGS / (float)size), 1.0f) + FALL;
		}

		void BankMachine::step()
		{
			++mTick;
			const std::string line = chooseLine();
			if (line != mLine)
			{
				mLine = line;
				mSpoken = 0;
			}
			mSpoken = std::min(mSpoken + 2, mLine.length());
			mShaking = std::max(mShaking - 1, 0);
			mSinceBurst = std::min(mSinceBurst + 1, 1000);
			const float goal = getGoal();
			if (mSinceBurst > BURST_TICKS && !mHasPrize)		// It stays empty until the prize is taken
				mLevel = (mLevel < goal) ? std::min(mLevel + std::max((goal - mLevel) * 0.05f, 1.0f), goal) : goal;
			else
				mLevel = std::max(mLevel - 12.0f, 0.0f);
			for (Spark& spark : mSparks)
			{
				spark.mPosition += spark.mSpeed;
				spark.mSpeed.y += 1.5f;
			}
			if (mSinceBurst > BURST_TICKS)
				mSparks.clear();
		}

		bool BankMachine::kick()
		{
			if (mHasPrize || !ringbank::isFull())
				return false;
			mShaking = 7;
			if (++mKicks < KICKS)
				return false;
			mKicks = 0;
			if (!ringbank::take(mPrize))
				return false;
			mHasPrize = true;
			mShaking = 14;
			mSinceBurst = 0;
			mSparks.clear();
			for (int k = 0; k < 14; ++k)
			{
				Spark spark;
				spark.mSpeed = Vec2f((float)((k * 37) % 15 - 7), -9.0f - (float)((k * 53) % 7));
				mSparks.push_back(spark);
			}
			return true;
		}

		void BankMachine::closePrize()
		{
			mHasPrize = false;
		}

		std::string BankMachine::chooseLine() const
		{
			if (mHasPrize)
			{
				static const char* const LINES[4] = { "You broke it! Again! Do you know what a valve costs?", "My rings! My beautiful rings! And that was MINE!", "THIEF! That was for my birthday!", "Fine, take it. I'll just fill it up again. With YOUR rings!" };
				return LINES[ringbank::get().getNumTaken() % 4];
			}
			if (mKicks == 1)
				return "OW! Hands off! And feet off, too!";
			if (mKicks >= 2)
				return "NOT THE VALVE! It can't take another one!";
			uint64_t rings = 0;
			uint64_t size = 1;
			ringbank::get().getLevel(ringbank::getOwnRings(), rings, size);
			if (rings >= size)
				return "It's FULL! Nobody kick it now, it's very sensitive!";
			if (rings * 10 >= size * 8)
				return "Nearly full! That noise? It's supposed to do that.";
			if (rings * 10 >= size * 4)
				return "More! Each ring you find is safe with me. Hohoho!";
			if (ringbank::get().getNumTaken() == 0)
				return "Welcome to my Ring Bank! I only borrow your rings.";
			static const char* const LINES[3] = { "Good as new! This time it won't break. Promise!", "I made the tank bigger. For no special reason.", "Your rings are borrowed for science. MY science!" };
			return LINES[ringbank::get().getNumTaken() % 3];
		}

		uint64 BankMachine::getTankHash() const
		{
			const bool moving = (mShaking > 0 || !mSparks.empty() || mKicks > 0);
			return (uint64)(mLevel * 8.0f) * 1000 + (uint64)mKicks * 10 + ((ringbank::isFull() && !mHasPrize) ? (uint64)((mTick / 5) % 2 + 1) : 0) + (moving ? (uint64)(mTick % 1000) * 1000000 : 0);
		}

		void BankMachine::makeRoom(uint32 neon)
		{
			// The vault: steel plates, the big round door right behind Robotnik, two spotlights, and a striped floor
			const int width = Canvas::WIDTH;
			mRoom.assign(width * ROOM_HEIGHT, 0);
			const uint32 outline = rgb(0x0a0c14);
			const int floorY = ROOM_HEIGHT - 17;
			const float doorX = 147.0f;
			const float doorY = 72.0f;
			for (int y = 0; y < ROOM_HEIGHT; ++y)
			{
				for (int x = 0; x < width; ++x)
				{
					uint32 color;
					if (y < floorY)
					{
						// Plates of 40 x 34 pixels, with an edge of light at the top left and a rivet in each corner
						const int row = y / 34;
						const int px = (x + (row & 1) * 20) % 40;
						const int py = y % 34;
						color = mix(rgb(0x2c3346), rgb(0x141824), py * 200 / 34);
						if (px == 0 || py == 0)
							color = outline;
						else if (px == 1 || py == 1)
							color = rgb(0x4a5570);
						else if ((px == 4 || px == 5 || px == 35 || px == 36) && (py == 4 || py == 5 || py == 29 || py == 30))
							color = (px == 4 || px == 35) && (py == 4 || py == 29) ? rgb(0x8490b0) : rgb(0x0e111a);
						// Two cones of light from the ceiling
						for (const float lampX : { 53.0f, doorX })
						{
							const float off = std::fabs((float)x - lampX) / (12.0f + (float)y * 0.42f);
							if (off < 1.0f)
								color = mix(color, neon, (int)((1.0f - off * off) * (70.0f - (float)y * 0.25f)));
						}
					}
					else
					{
						const int depth = y - floorY;
						const bool stripe = ((x + depth) / 8) % 2 == 0;
						color = (depth == 0) ? rgb(0x8890a4) : (depth == 1) ? outline : (depth < 7) ? (stripe ? rgb(0xe0a818) : rgb(0x18181c)) : (depth == 7) ? outline : mix(rgb(0x3a4256), rgb(0x10131c), (depth - 8) * 28);
					}

					// The door, with a thick frame and bolts all around
					const float dx = (float)x + 0.5f - doorX;
					const float dy = (float)y + 0.5f - doorY;
					const float distance = std::sqrt(dx * dx + dy * dy);
					if (distance < 47.0f && y < floorY)
					{
						const float light = saturate(0.55f - (dx + dy) / 130.0f);
						const uint32 steel = mix(rgb(0x434c64), rgb(0xc8d0e0), (int)(light * 256.0f));
						const uint32 dark = mix(rgb(0x1c2130), rgb(0x68728c), (int)(light * 256.0f));
						if (distance > 45.6f || (distance > 38.0f && distance < 39.6f) || (distance > 24.0f && distance < 25.2f))
							color = outline;
						else if (distance > 39.0f)
						{
							const float steps = (std::atan2(dy, dx) + 3.1415927f) / 6.2831853f * 16.0f;
							const float off = (steps - std::floor(steps) - 0.5f) * 6.2831853f / 16.0f * 42.6f;
							const float bolt = std::sqrt(off * off + (distance - 42.6f) * (distance - 42.6f));
							color = (bolt < 1.6f) ? mix(neon, rgb(0xffffff), 70) : (bolt < 2.6f) ? outline : steel;
						}
						else if (distance > 25.0f)
							color = mix(dark, steel, (std::sin(distance * 2.1f) > 0.0f) ? 70 : 30);
						else
							color = mix(dark, steel, 130);
					}
					if (y % 2 == 1)
						color = mix(color, rgb(0x000000), 28);
					mRoom[x + y * width] = color;
				}
			}
		}

		void BankMachine::drawRoom(Canvas& canvas, const Recti& rect) const
		{
			if (mRoom.empty())
				return;
			const int top = std::max(rect.y, ROOM_Y + 0);
			const int bottom = std::min(rect.y + rect.height, ROOM_Y + ROOM_HEIGHT);
			for (int y = top; y < bottom; ++y)
				memcpy(&canvas.access(rect.x, y), &mRoom[rect.x + (y - ROOM_Y) * Canvas::WIDTH], (size_t)rect.width * 4);
		}

		void BankMachine::drawTank(Canvas& canvas, const Recti& rect, uint32 neon)
		{
			const int shake = (mShaking == 0) ? 0 : ((mTick & 1) ? 1 : -1) * std::min(1 + mShaking / 3, 3);
			const bool full = ringbank::isFull() && !mHasPrize && mSinceBurst > BURST_TICKS;
			canvas.setClip(rect);
			const uint32 metal = rgb(0x8890a4);
			const uint32 light = rgb(0xd0d8e8);
			const uint32 dark = rgb(0x3a4052);
			const uint32 outline = rgb(0x10121c);

			// Where the pipe comes in, behind the lid
			const int middleX = rect.x + rect.width / 2;
			canvas.fill(Recti(middleX - 8, rect.y, rect.width / 2 + 8, 13), outline);
			canvas.fill(Recti(middleX - 7, rect.y + 1, rect.width / 2 + 7, 11), metal);
			canvas.fill(Recti(middleX - 7, rect.y + 2, rect.width / 2 + 7, 2), light);
			canvas.fill(Recti(middleX - 7, rect.y + 9, rect.width / 2 + 7, 3), dark);
			canvas.fill(Recti(middleX - 8, rect.y + 12, 16, 12), outline);
			canvas.fill(Recti(middleX - 7, rect.y + 11, 14, 12), metal);
			canvas.fill(Recti(middleX - 7, rect.y + 11, 3, 12), light);

			// The glass, in the middle of a base and a lid
			const Recti glass(rect.x + 5 + shake, rect.y + 26, rect.width - 10, rect.height - 50);
			canvas.fill(glass, outline);
			for (int y = 1; y < glass.height - 1; ++y)
				canvas.fill(Recti(glass.x + 1, glass.y + y, glass.width - 2, 1), mix(mix(rgb(0x04080e), neon, 30 + y * 60 / glass.height), rgb(0x000000), (y & 1) ? 60 : 0));

			const Recti inside(glass.x + 1, glass.y + 1, glass.width - 2, glass.height - 2);
			const float stepX = (float)(inside.width - 12) / (float)(COLUMNS - 1);
			const float stepY = (float)(inside.height - 13) / (float)(ROWS - 1);
			for (int k = 0; k < MAX_RINGS && (float)k < mLevel; ++k)
			{
				const int row = k / COLUMNS;
				const int column = (k * 3) % COLUMNS;		// Not neatly from the left to the right
				const float x = (float)inside.x + (float)column * stepX + ((row & 1) ? stepX * 0.25f : -stepX * 0.12f);
				float y = (float)(inside.y + inside.height - 11) - (float)row * stepY - (float)((k * 5) % 3);
				const float falling = saturate(1.0f - (mLevel - (float)k) / FALL);
				if (falling > 0.0f)
					y += ((float)(inside.y - 10) - y) * falling;
				drawSmallRing(canvas, roundToInt(x), roundToInt(y), inside);
			}

			// The shine on it, and what the kicks did
			for (int y = 3; y < inside.height - 3; ++y)
			{
				for (int x = 0; x < 5; ++x)
					canvas.blend(inside.x + 4 + x, inside.y + y, rgb(0xffffff), 46);
				canvas.blend(inside.x + inside.width - 4, inside.y + y, rgb(0xffffff), 60);
			}
			if (mKicks > 0 || mHasPrize)
			{
				static const int CRACKS[2][5][2] = { { { 0, 58 }, { 13, 50 }, { 20, 60 }, { 33, 52 }, { 40, 57 } }, { { 13, 50 }, { 17, 34 }, { 30, 30 }, { 33, 14 }, { 44, 8 } } };
				for (int crack = 0; crack < ((mKicks == 1) ? 1 : 2); ++crack)
				{
					for (int k = 0; k < 4; ++k)
						canvas.drawLine(Vec2f((float)(inside.x + CRACKS[crack][k][0]), (float)(inside.y + CRACKS[crack][k][1])), Vec2f((float)(inside.x + CRACKS[crack][k + 1][0]), (float)(inside.y + CRACKS[crack][k + 1][1])), 0.7f, rgb(0xffffff));
				}
			}

			// The base with its feet and bolts, and a gauge
			const Recti base(rect.x + shake, rect.y + rect.height - 26, rect.width, 22);
			canvas.fill(Recti(base.x + 8, base.y + 18, 12, 8), outline);
			canvas.fill(Recti(base.x + base.width - 20, base.y + 18, 12, 8), outline);
			canvas.fill(base, outline);
			canvas.fill(Recti(base.x + 1, base.y + 1, base.width - 2, base.height - 2), metal);
			canvas.fill(Recti(base.x + 1, base.y + 1, base.width - 2, 2), light);
			canvas.fill(Recti(base.x + 1, base.y + base.height - 5, base.width - 2, 4), dark);
			for (int k = 0; k < 2; ++k)
				canvas.drawDisc((float)(base.x + 7 + k * (base.width - 15)), (float)(base.y + 9), 2.2f, dark);
			const Recti gauge(base.x + 15, base.y + 6, base.width - 30, 8);
			canvas.fill(gauge, outline);
			for (int x = 1; x < gauge.width - 1; ++x)
			{
				// Black and yellow stripes for the danger zone
				for (int y = 1; y < gauge.height - 1; ++y)
				{
					const float share = (float)x / (float)gauge.width;
					const bool lit = (share < (mLevel - FALL) / (float)MAX_RINGS);
					const uint32 color = (share > 0.8f) ? rgb(0xff4030) : (share > 0.5f) ? rgb(0xffc020) : rgb(0x40e070);
					if (x % 4 != 0)
						canvas.access(gauge.x + x, gauge.y + y) = lit ? color : mix(rgb(0x000000), color, 60);
				}
			}

			// The lid: it hops with the pressure, and flies away in the end
			int lift = (mShaking > 0) ? (mShaking & 3) : (full && (mTick / 5) % 2 == 0) ? 1 : 0;
			if (mSinceBurst <= BURST_TICKS)
				lift = (mSinceBurst < 12) ? (mSinceBurst * 14) : (BURST_TICKS - mSinceBurst) * 8;
			const Recti lid(rect.x + 1 + shake, rect.y + 16 - lift, rect.width - 2, 12);
			canvas.fill(Recti(lid.x + lid.width / 2 - 7, lid.y - 6, 14, 7), outline);
			canvas.fill(Recti(lid.x + lid.width / 2 - 6, lid.y - 5, 12, 6), (full && (mTick / 5) % 2 == 0) ? rgb(0xff4030) : rgb(0x802018));		// The warning light
			canvas.fill(lid, outline);
			canvas.fill(Recti(lid.x + 1, lid.y + 1, lid.width - 2, lid.height - 2), metal);
			canvas.fill(Recti(lid.x + 1, lid.y + 1, lid.width - 2, 2), light);
			canvas.fill(Recti(lid.x + 1, lid.y + lid.height - 4, lid.width - 2, 3), dark);

			// Steam where it isn't tight any more
			if (mKicks > 0)
			{
				for (int k = 0; k < mKicks * 4; ++k)
				{
					const int age = (mTick + k * 5) % 8;
					const float side = (k & 1) ? 1.0f : -1.0f;
					canvas.drawDisc((float)(rect.x + rect.width / 2) + side * (float)(rect.width / 2 - 12 + age * 2), (float)(rect.y + 24 - age * 2), 1.5f + (float)age * 0.5f, rgb(0xffffff), 190 - age * 22);
				}
			}
			for (const Spark& spark : mSparks)
				drawSmallRing(canvas, rect.x + rect.width / 2 - 5 + roundToInt(spark.mPosition.x), rect.y + 20 + roundToInt(spark.mPosition.y), rect);
			if (mSinceBurst < 5)
				canvas.drawDisc((float)(rect.x + rect.width / 2), (float)(rect.y + 34), 12.0f + (float)mSinceBurst * 7.0f, rgb(0xffffff), 220 - mSinceBurst * 45);
			canvas.resetClip();
		}

		void BankMachine::drawRobotnik(Canvas& canvas, const Recti& rect, uint32 neon)
		{
			// He stands in front of his vault, on a little podium so he looks taller
			canvas.setClip(rect);
			const float centerX = (float)rect.x + (float)rect.width * 0.54f;
			const int bottom = rect.y + rect.height;
			const int floorY = bottom - 28;

			// The door's wheel turns back and forth, as if he couldn't stop checking that it's locked
			const Vec2f hub(147.5f, (float)(ROOM_Y + 72));
			const float turn = std::sin((float)mTick * 0.035f) * 3.2f;
			for (int layer = 0; layer < 2; ++layer)
			{
				for (int k = 0; k < 5; ++k)
				{
					const float angle = turn + (float)k * 6.2831853f / 5.0f;
					const Vec2f tip(hub.x + std::cos(angle) * 30.0f, hub.y + std::sin(angle) * 30.0f);
					canvas.drawLine(hub, tip, (layer == 0) ? 2.9f : 1.7f, (layer == 0) ? rgb(0x0a0c14) : rgb(0xb88820));
					canvas.drawDisc(tip.x, tip.y, (layer == 0) ? 4.6f : 3.4f, (layer == 0) ? rgb(0x0a0c14) : rgb(0xffd860));
				}
			}
			canvas.drawDisc(centerX, (float)(floorY - 30), 34.0f, neon, 50);		// His pants are nearly black

			// The pipe along the ceiling brings the rings to the tank, as long as there's some room left in it
			const Recti pipe(rect.x, rect.y, rect.width, 13);
			canvas.fill(pipe, rgb(0x0a0c14));
			canvas.fill(Recti(pipe.x, pipe.y + 1, pipe.width, pipe.height - 2), mix(rgb(0x04080e), neon, 50));
			const bool flowing = !ringbank::isFull() && !mHasPrize && mSinceBurst > BURST_TICKS;
			if (flowing)
			{
				for (int k = 0; k < 4; ++k)
				{
					const int x = pipe.x + pipe.width - ((mTick * 2 + k * 27) % 108);
					drawSmallRing(canvas, x, pipe.y + 1, Recti(pipe.x, pipe.y + 1, pipe.width, pipe.height - 2));
				}
			}
			canvas.fill(Recti(pipe.x, pipe.y + 2, pipe.width, 1), mix(rgb(0x000000), rgb(0xffffff), 120));
			for (int x = pipe.x + 6; x < pipe.x + pipe.width; x += 30)
			{
				canvas.fill(Recti(x, pipe.y - 1, 6, pipe.height + 2), rgb(0x0a0c14));
				canvas.fill(Recti(x + 1, pipe.y, 4, pipe.height), rgb(0x8890a4));
				canvas.fill(Recti(x + 1, pipe.y, 1, pipe.height), rgb(0xd0d8e8));
			}
			const auto drawStep = [&canvas, centerX](int width, int y, int height)
			{
				const int x = roundToInt(centerX) - width / 2;
				canvas.fill(Recti(x - 1, y - 1, width + 2, height + 2), rgb(0x10121c));
				canvas.fill(Recti(x, y, width, height), rgb(0x687088));
				canvas.fill(Recti(x, y, width, 2), rgb(0xc4cad8));
				canvas.fill(Recti(x, y + 2, width, 2), rgb(0x9aa2b6));
			};
			drawStep(66, bottom - 15, 13);
			drawStep(48, floorY, 13);
			for (int k = 0; k < 11; ++k)		// Warning stripes, as on his Egg Mobile
			{
				for (int y = 0; y < 5; ++y)
					canvas.fill(Recti(roundToInt(centerX) - 30 + k * 6 - y, bottom - 9 + y, 3, 1), rgb(0xf0b818));
			}

			// Calm, or mad: always lined up by the frames' origins, so his feet stay where they are
			const bool upset = (mHasPrize || mKicks > 0 || mShaking > 0);
			const bool speaking = (mSpoken < mLine.length());		// He only moves his mouth while there's something to say
			const int face = upset ? (2 + (mShaking > 0 ? mTick : mTick / 2) % 2) : speaking ? ((mTick / 3) % 2) : 0;
			if (mHasRobotnik && face < mPrepared && !mRobotnik[face].empty())
			{
				const Bitmap& bitmap = mRobotnik[face];
				const int shaking = (mShaking > 0) ? (((mTick & 1) != 0) ? 1 : -1) : 0;
				const int x0 = roundToInt(centerX) - mRobotnik[0].getWidth() / 2 + mOrigins[0].x - mOrigins[face].x + shaking;
				const int y0 = floorY - mRobotnik[0].getHeight() + mOrigins[0].y - mOrigins[face].y;
				for (int y = 0; y < bitmap.getHeight(); ++y)
				{
					for (int x = 0; x < bitmap.getWidth(); ++x)
					{
						const uint32 pixel = bitmap.getPixel(x, y);
						canvas.blend(x0 + x, y0 + y, pixel, (int)(pixel >> 24));
					}
				}
			}
			canvas.resetClip();
		}

		void BankMachine::drawCase(Canvas& canvas, const Recti& rect, const Prize& prize, uint32 neon)
		{
			// Rays turn slowly behind the prize, which floats a bit
			const float centerX = (float)rect.x + (float)rect.width * 0.5f;
			const float centerY = (float)rect.y + (float)rect.height * 0.5f;
			const float turn = (float)mTick * (mHasPrize ? 0.05f : 0.015f);
			const uint32 dark = mix(rgb(0x04060c), neon, 26);
			const int glow = mHasPrize ? 190 : 100;
			for (int y = 0; y < rect.height; ++y)
			{
				for (int x = 0; x < rect.width; ++x)
				{
					const float dx = (float)(rect.x + x) - centerX;
					const float dy = (float)(rect.y + y) - centerY;
					const float steps = (std::atan2(dy, dx) + turn) / 6.2831853f * 10.0f;
					const float ray = steps - std::floor(steps);
					const float distance = (dx * dx + dy * dy * 2.0f) / 2600.0f;
					canvas.access(rect.x + x, rect.y + y) = mix(dark, neon, (int)(saturate(1.0f - distance) * (float)glow * ((ray < 0.5f) ? 1.0f : 0.45f)));
				}
			}
			canvas.setClip(rect);
			drawPicture(canvas, prize, (int)centerX, (int)centerY + roundToInt(std::sin((float)mTick * 0.13f) * 2.0f));
			for (int k = 0; k < 9; ++k)		// The shine of the glass wanders over it now and then
			{
				const int x = rect.x + (mTick * 5) % 400 + k;
				canvas.drawLine(Vec2f((float)(x + 10), (float)rect.y), Vec2f((float)(x - 10), (float)(rect.y + rect.height)), 0.5f, rgb(0xffffff), 34);
			}
			const uint32 frame = mix(neon, rgb(0xffffff), 60);
			canvas.fill(Recti(rect.x, rect.y, rect.width, 1), frame);
			canvas.fill(Recti(rect.x, rect.y + rect.height - 1, rect.width, 1), frame);
			canvas.fill(Recti(rect.x, rect.y, 1, rect.height), frame);
			canvas.fill(Recti(rect.x + rect.width - 1, rect.y, 1, rect.height), frame);
			canvas.resetClip();
		}

		std::string BankMachine::getName(const Prize& prize)
		{
			switch (prize.mKind)
			{
				case Prize::Kind::THEME:	return getTheme(prize.mValue).mName;
				case Prize::Kind::PRANK:	return pranks::getName((uint8)prize.mValue);
				case Prize::Kind::BOX:		return "Bonus box";
				default:					return std::to_string(prize.mValue) + ((prize.mValue == 1) ? " voucher" : " vouchers");
			}
		}

		std::string BankMachine::getDescription(const Prize& prize)
		{
			switch (prize.mKind)
			{
				case Prize::Kind::THEME:	return "Gear theme";
				case Prize::Kind::PRANK:	return "New prank";
				case Prize::Kind::BOX:		return "In the Journal";
				default:					return "For the shop";
			}
		}

		void BankMachine::drawPicture(Canvas& canvas, const Prize& prize, int centerX, int centerY)
		{
			if (prize.mKind == Prize::Kind::THEME)
			{
				const Theme& theme = getTheme(prize.mValue);
				const uint32 neons[3] = { theme.mFriends, theme.mRace, theme.mLog };
				for (int k = 0; k < 3; ++k)
					canvas.drawHexagon((float)(centerX - 18 + k * 18), (float)(centerY + ((k == 1) ? 5 : -5)), 11.0f, neons[k], 256, true);
				return;
			}
			const Icon icon = (prize.mKind == Prize::Kind::PRANK) ? (Icon)((int)Icon::PRANK_BOX + prize.mValue) : (prize.mKind == Prize::Kind::BOX) ? Icon::PRANK_BOX : Icon::VOUCHER;
			canvas.drawIcon(icon, centerX - Canvas::ICON_SIZE, centerY - Canvas::ICON_SIZE, 256, 2);
		}
	}
}

#endif
