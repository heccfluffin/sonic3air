/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: see header
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSWawarioRoad.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/N3DSCircusArt.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSWawario.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "sonic3air/menu/N3DSSpyProps.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <cmath>


namespace n3ds
{
	namespace wawarioroad
	{
		namespace
		{
			using namespace pranktools;
			using circusboss::Piece;
			using gearsounds::Sound;
			namespace props = spygame::props;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			// In this zone, up to the moment when nobody moves anymore
			const int FLICKERS = 170;
			const int EYES = 210;
			const int QUIET = 330;
			const int DARK = 470;
			const int DARKEST = 800;
			const int ENGINE = 860;
			const int COMES = 960;
			const int NO_MATTER_WHAT = COMES + 300;		// Whether there's ground below them or not

			// And since then
			const int ARRIVES = 50;
			const int TALKS = ARRIVES + 14;
			const int WHEELIE = ARRIVES + 210;
			const int RIDES = WHEELIE + 46;
			const int FREEZE = 12;
			const int FLIES = 34;
			const int LANDING = 40;

			const float WHEELS = 13.0f;
			const float APART = 26.0f;

			struct Road
			{
				bool mIsOpen = false;
				std::string mPlace;
				int mTicks = 0;
				int mHeld = 0;				// Since nobody moves
				int mHit = 0;				// Since the bike was there
				float mSide = 1.0f;			// Where it comes from
				Vec2f mFrom;				// Where they stand
				Vec2f mBike;				// On the ground below the middle of it
				float mSpeed = 0.0f;
				float mWheel = 0.0f;
				float mAngle = 0.0f;
				bool mIsQuiet = false;
				std::string mLine;
				int mLineTicks = 0;
			};
			Road gRoad;
			int gLanding = 0;
			Vec2f gHome;
			uint64 gKeys[3] = {};

			Vec2f getCharacter()  { return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			Vec2i getCamera()     { return Vec2i((int)emu().readMemory16(0xffffee80), (int)(int16)emu().readMemory16(0xffffee84)); }
			float ease(float x)   { return x * x * (3.0f - 2.0f * x); }

			void place(const Vec2f& position)
			{
				emu().writeMemory16(0xffffb010, (uint16)roundToInt(position.x));
				emu().writeMemory16(0xffffb014, (uint16)roundToInt(position.y));
				emu().writeMemory32(0xffffb018, 0);
				emu().writeMemory16(0xffffb01c, 0);
			}

			void paint()
			{
				if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				static const Piece PIECES[2] = { Piece::BIKE, Piece::WHEEL };
				static const Vec2i ORIGINS[2] = { Vec2i(43, 43), Vec2i(14, 14) };
				for (int k = 0; k < 2; ++k)
				{
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_road_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					circusboss::paintPiece(sprite.accessBitmap(), PIECES[k]);
					sprite.mOffset = Vec2i(-ORIGINS[k].x, -ORIGINS[k].y);
					++item.mChangeCounter;
				}
			}

			template<size_t NUM> void shoutAny(const char* const (&texts)[NUM], int ticks)
			{
				gRoad.mLine = texts[std::min((size_t)(roll() * (float)NUM), NUM - 1)];
				gRoad.mLineTicks = ticks;
			}

			float getGround(float x, float around)
			{
				float ground = 0.0f;
				return findGround(roundToInt(x), roundToInt(around) - 48, 110, ground) ? ground : around;
			}

			bool isAlive()  { return emu().readMemory8(0xffffb005) < 0x06; }

			void hold()
			{
				Road& road = gRoad;
				road.mHeld = 1;
				road.mFrom = getCharacter();
				road.mSide = ((emu().readMemory8(0xffffb02a) & 0x01) == 0) ? 1.0f : -1.0f;		// Right where they're looking
				road.mBike = Vec2f(road.mFrom.x + road.mSide * 290.0f, road.mFrom.y + 19.0f);
				playSound(0xb3);
			}

			// Nothing but a hum where the music was
			void keepQuiet()
			{
				Road& road = gRoad;
				if (!road.mIsQuiet)
				{
					road.mIsQuiet = true;
					gearsounds::play(Sound::POWER_OFF);
				}
				AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
				musiclock::onStop(0);
			}

			void updateRide()
			{
				Road& road = gRoad;
				const int ticks = ++road.mHeld;
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				emu().writeMemory8(0xffffb02e, 0x81);
				const float feet = road.mFrom.y + 19.0f;
				static const char* const HELLOS[5] = { "LOST? LOOOST?!", "THERE YOU ARE! WAHAHA!", "THIS ROAD IS WAWA ROAD!", "WHO TURNED OFF THE LIGHT? ME!", "NICE PLACE! I PUT IT HERE!" };
				static const char* const TICKETS[5] = { "LAST BUS HOME! ONE WAY!", "NO HELMET? NO PROBLEM!", "NEED A LIFT? I HAVE A LIFT!", "I HAVE NO BRAKES! NEVER HAD!", "HOLD STILL! OH, YOU ARE! GOOD!" };
				static const char* const BYES[4] = { "WAWA EXPREEESS!!", "SPECIAL DELIVERYYY!!", "VROOM MEANS GOODBYE!!", "MIND THE WHEEEEL!!" };

				if (road.mHit == 0)
				{
					emu().writeMemory8(0xffffb020, 0x05);
					const uint8 flags = emu().readMemory8(0xffffb02a);
					emu().writeMemory8(0xffffb02a, (road.mSide > 0.0f) ? (flags & 0xfe) : (flags | 0x01));
					place(road.mFrom);
					if (ticks < ARRIVES)
					{
						// A bit too fast, and the last bit with the brakes he doesn't have
						const float to = road.mFrom.x + road.mSide * 118.0f;
						const float before = road.mBike.x;
						road.mBike.x += (to - road.mBike.x) * 0.12f;
						road.mWheel += std::fabs(road.mBike.x - before) / WHEELS;
						if (ticks == 4 || ticks == 30)
							playSound((ticks == 4) ? 0x4e : 0x36);
					}
					else if (ticks >= RIDES)
					{
						road.mSpeed = std::min(road.mSpeed + 1.1f, 15.0f);
						road.mBike.x -= road.mSide * road.mSpeed;
						road.mWheel += road.mSpeed / WHEELS;
						if (ticks == RIDES)
							playSound(0x4e);
						if ((road.mBike.x - road.mFrom.x) * road.mSide < 52.0f)
						{
							road.mHit = 1;
							playSound(0x5d);
							gearsounds::play(Sound::KICK);
							return;
						}
					}
					else if (ticks >= WHEELIE)
						road.mWheel += 0.5f;
					const float up = (ticks < WHEELIE) ? 0.0f : ease(saturate((float)(ticks - WHEELIE) / 20.0f));
					road.mAngle = up * 0.42f;
					if (ticks > ARRIVES && ticks < RIDES && ticks % ((ticks < WHEELIE) ? 48 : 12) == 0)
						playSound(0x43);			// He can't leave the throttle alone
					if (ticks == TALKS)
						shoutAny(HELLOS, 84);
					else if (ticks == TALKS + 98)
						shoutAny(TICKETS, 88);
					else if (ticks == WHEELIE + 10)
						shoutAny(BYES, 70);
				}
				else
				{
					++road.mHit;
					if (road.mHit <= FREEZE)
					{
						emu().writeMemory8(0xffffb020, 0x0e);
						place(road.mFrom);
					}
					else
					{
						// Off they go. He keeps going, too: no brakes
						const float share = saturate((float)(road.mHit - FREEZE) / (float)FLIES);
						emu().writeMemory8(0xffffb020, 0x02);
						place(road.mFrom + Vec2f(-road.mSide * 210.0f * share, -120.0f * std::sin(share * 1.9f)));
						road.mBike.x -= road.mSide * 9.0f;
						road.mWheel += 9.0f / WHEELS;
						road.mAngle = std::max(road.mAngle - 0.03f, 0.0f);
						if (road.mHit == FREEZE + 1)
							playSound(0x3c);
						if (road.mHit == FREEZE + FLIES - 8)
							gearsounds::play(Sound::PING);
					}
				}
				road.mBike.y += (getGround(road.mBike.x, feet) - road.mBike.y) * ((ticks < 3) ? 1.0f : 0.35f);
			}

			float getDarkness()
			{
				const Road& road = gRoad;
				const float in = saturate((float)(road.mTicks - DARK) / (float)(DARKEST - DARK));
				return ease(in);
			}

			// Something's watching. More and more of it
			void drawEyes(const Vec2i& camera, const Vec2f& character)
			{
				const Road& road = gRoad;
				if (road.mTicks < EYES || road.mHit > FREEZE)
					return;
				const int width = VideoOut::instance().getScreenWidth();
				const int count = (road.mTicks < DARK) ? 1 : std::min(2 + (road.mTicks - DARK) / 70, 7);
				for (int k = 0; k < count; ++k)
				{
					const int age = road.mTicks - EYES - k * 37, turn = age / 130;
					const int now = age % 130;
					if (age < 0 || now > 92 || (road.mTicks < DARK && turn > 0))
						continue;
					const int seed = k * 7919 + turn * 104729;
					const float x = (float)camera.x + 24.0f + (float)((seed >> 3) % std::max(width - 60, 1)), y = (float)camera.y + 26.0f + (float)((seed >> 7) % 130);
					if (std::fabs(x - character.x) < 62.0f && std::fabs(y - character.y) < 58.0f)
						continue;
					const bool isShut = (now > 40 && now < 45) || (now > 50 && now < 54);
					const float open = isShut ? 1.0f : std::min(std::min((float)now, (float)(92 - now)) / 2.0f, 7.0f);
					if (open < 1.0f)
						continue;
					const float look = clamp((character.x - x) * 0.05f, -1.0f, 1.0f);
					for (int side = 0; side < 2; ++side)
					{
						const float left = x + (float)side * 9.0f;
						drawBar(left - 1.0f, y - open, 9.0f, open * 2.0f, Color(0.10f, 0.0f, 0.16f), 0x9d02);
						drawBar(left, y - open + 1.0f, 7.0f, std::max(open * 2.0f - 2.0f, 1.0f), Color(1.0f, 1.0f, 0.86f), 0x9d03);
						if (!isShut)
							drawBar(left + 2.0f + look, y - std::min(open - 1.0f, 2.0f), 3.0f, std::min(open * 2.0f - 2.0f, 5.0f), Color(0.0f, 0.0f, 0.14f), 0x9d04);
					}
				}
			}

			void drawDarkness(const Vec2i& camera, const Vec2f& character)
			{
				const Road& road = gRoad;
				const float dark = getDarkness() * ((road.mHit > FREEZE) ? saturate(1.0f - (float)(road.mHit - FREEZE) / 20.0f) : 1.0f);
				const float width = (float)VideoOut::instance().getScreenWidth(), height = (float)VideoOut::instance().getScreenHeight();
				if (road.mTicks > FLICKERS && dark < 1.0f)
				{
					// The colors aren't right anymore
					const float odd = saturate((float)(road.mTicks - FLICKERS) / 200.0f) * (1.0f - dark);
					drawBar((float)camera.x, (float)camera.y, width, height, Color(0.20f, 0.0f, 0.34f, odd * (0.26f + 0.08f * std::sin((float)road.mTicks * 0.05f))), 0x9d00);
				}
				if (dark <= 0.01f)
					return;
				// In steps, as if somebody had drawn it. The light shrinks to a small circle around them
				const float shrink = 230.0f - 172.0f * dark + 2.0f * std::sin((float)road.mTicks * 0.09f);
				const float ROW = 6.0f;
				static const float RINGS[3] = { 1.0f, 0.86f, 0.72f };
				static const float SHADES[3] = { 0.62f, 0.55f, 0.42f };
				for (float y = 0.0f; y < height; y += ROW)
				{
					const float dy = (float)camera.y + y + ROW * 0.5f - character.y;
					for (int ring = 0; ring < 3; ++ring)
					{
						const float radius = shrink * RINGS[ring];
						const float half = (std::fabs(dy) < radius) ? std::floor(std::sqrt(radius * radius - dy * dy) / 2.0f) * 2.0f : 0.0f;
						const Color color(0.02f, 0.0f, 0.07f, SHADES[ring] * dark);
						const float middle = character.x - (float)camera.x;
						const float left = clamp(middle - half, 0.0f, width), right = clamp(middle + half, 0.0f, width);
						if (half == 0.0f)
							drawBar((float)camera.x, (float)camera.y + y, width, ROW, color, 0x9d00);
						else
						{
							if (left > 0.0f)
								drawBar((float)camera.x, (float)camera.y + y, left, ROW, color, 0x9d00);
							if (right < width)
								drawBar((float)camera.x + right, (float)camera.y + y, width - right, ROW, color, 0x9d00);
						}
					}
				}
			}

			void drawPiece(uint64 key, const Vec2f& position, const Vec2i& camera, uint16 queue, bool flip, float angle)
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(roundToInt(position.x) - camera.x, roundToInt(position.y) - camera.y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, Color::WHITE, angle, Vec2f(1.0f, 1.0f));
			}

			void drawBike(const Vec2i& camera)
			{
				// It was drawn for riding to the left, and it turns around its back wheel
				const Road& road = gRoad;
				const bool flip = (road.mSide < 0.0f);
				const float turn = flip ? -road.mAngle : road.mAngle;
				const float idle = (road.mHit == 0 && road.mSpeed == 0.0f) ? (float)((road.mTicks / 2) & 1) : 0.0f;
				const Vec2f back(road.mBike.x + road.mSide * APART, road.mBike.y - WHEELS);
				const auto getPlace = [&](float along, float up)
				{
					// "along" from the middle towards its front
					const float x = -road.mSide * (along + APART), y = -up;
					return back + Vec2f(x * std::cos(turn) - y * std::sin(turn), x * std::sin(turn) + y * std::cos(turn));
				};
				const float wheel = road.mWheel * (flip ? 1.0f : -1.0f);
				drawPiece(gKeys[1], getPlace(-APART, 0.0f), camera, 0x9e18, flip, wheel);
				drawPiece(gKeys[1], getPlace(APART, 0.0f), camera, 0x9e18, flip, wheel);
				const props::Prop pose = (road.mHit > 0 || (road.mLineTicks > 0 && ((road.mLineTicks / 8) % 4) != 3)) ? props::WAWARIO_RIDE3 : props::WAWARIO_RIDE0;
				drawPiece(wawarioprank::getPicture(pose), getPlace(-25.0f, 14.0f + idle), camera, 0x9e19, flip, turn);
				drawPiece(gKeys[0], getPlace(0.0f, idle), camera, 0x9e1a, flip, turn);

				// The light: first it's the only thing there is to see
				if (road.mHit == 0)
				{
					const Vec2f lamp = getPlace(30.0f, 18.0f);
					for (int k = 0; k < 26; ++k)
					{
						const float far = (float)k * 7.0f;
						const float spread = 5.0f + far * 0.24f;
						drawBar(lamp.x - road.mSide * far - ((road.mSide > 0.0f) ? 7.0f : 0.0f), lamp.y + far * 0.07f - spread * 0.5f - far * std::sin(road.mAngle), 7.0f, spread, Color(1.0f, 0.95f, 0.60f, 0.50f - (float)k * 0.018f), 0x9d06);
					}
					drawBar(lamp.x - 3.0f, lamp.y - 4.0f, 7.0f, 9.0f, Color(1.0f, 1.0f, 0.80f), 0x9e1b);
					drawBar(lamp.x - 5.0f, lamp.y - 2.0f, 11.0f, 5.0f, Color(1.0f, 1.0f, 0.80f), 0x9e1b);
				}
				// Smoke from behind, as soon as he means it
				if (road.mHeld > WHEELIE || road.mHeld < ARRIVES)
				{
					for (int k = 0; k < 5; ++k)
					{
						const int age = (road.mHeld + k * 5) % 25;
						const float size = 3.0f + (float)age * 0.35f;
						drawBar(back.x + road.mSide * (16.0f + (float)age * 1.5f) - size * 0.5f, back.y + 9.0f - (float)age * 0.6f - size * 0.5f, size, size, Color(0.72f, 0.66f, 0.80f, 0.6f - (float)age * 0.022f), 0x9e17);
					}
				}
			}
		}

		void open(const std::string& name)
		{
			gRoad = Road();
			gRoad.mIsOpen = true;
			gRoad.mPlace = name;
			gLanding = 0;
			paint();
			wawarioprank::getPicture(props::WAWARIO_RIDE0);
			wawarioprank::getPicture(props::WAWARIO_RIDE3);
		}

		void close()  { gRoad = Road(); }

		bool update()
		{
			Road& road = gRoad;
			if (!road.mIsOpen)
				return false;
			++road.mTicks;
			road.mLineTicks = std::max(road.mLineTicks - 1, 0);
			if (road.mTicks >= QUIET)
				keepQuiet();
			if (road.mTicks == EYES || road.mTicks == DARK + 120)
				gearsounds::play(Sound::SQUEAK_STEP);
			if (road.mTicks == ENGINE || road.mTicks == ENGINE + 50)
				playSound(0x43);					// Far away. Not for long
			if (road.mHeld == 0)
			{
				const bool isGood = isAlive() && isFree() && isOnGround() && emu().readMemory8(0xffffb005) == 0x02;
				if (road.mTicks >= COMES && isAlive() && (isGood || road.mTicks >= NO_MATTER_WHAT))
					hold();
				return true;
			}
			updateRide();
			return road.mHit < FREEZE + FLIES + 16;
		}

		void draw()
		{
			const Road& road = gRoad;
			if (!road.mIsOpen || road.mTicks == 0)
				return;
			const Vec2i camera = getCamera();
			const Vec2f character = getCharacter();
			drawDarkness(camera, (road.mHeld > 0) ? road.mFrom : character);
			drawEyes(camera, character);
			if (road.mHeld == 0)
				return;
			drawBike(camera);
			if (road.mHit > 0 && road.mHit <= FREEZE)
			{
				for (int k = 0; k < 16; ++k)
					drawBar((float)camera.x + (float)((k * 91 + road.mHit * 53) % 330), (float)camera.y + 6.0f + (float)((k * 37 + road.mHit * 11) % 216), 60.0f + (float)((k * 29) % 70), 1.0f, Color(1.0f, 1.0f, 0.8f, 0.6f), 0x9d10);
			}
			if (road.mHit > 0 && road.mHit < 34)
			{
				for (int k = 0; k < 8; ++k)
				{
					const float angle = (float)k * 0.785f + 0.3f, distance = 8.0f + (float)road.mHit * 2.0f, size = std::max(8.0f - (float)road.mHit * 0.2f, 1.0f);
					const float x = road.mFrom.x + std::cos(angle) * distance, y = road.mFrom.y + std::sin(angle) * distance;
					drawBar(x - size, y, size * 2.0f + 1.0f, 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
					drawBar(x, y - size, 1.0f, size * 2.0f + 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
				}
			}
			if (road.mHit > FREEZE)
				changeCharacter(Vec2f(1.0f, 1.0f) * (1.0f - 0.85f * saturate((float)(road.mHit - FREEZE) / (float)FLIES)), nullptr);
		}

		void render(Drawer& drawer, int width, int height)
		{
			const Road& road = gRoad;
			if (!road.mIsOpen || road.mTicks == 0)
				return;
			// It says where they are. At first
			std::string name = road.mPlace;
			static const char* const WRONG = "WAWA?!WAWA?!WAWA?!WAWA";
			const int broken = clamp((road.mTicks - FLICKERS) / 34, 0, (int)name.length());
			for (int k = 0; k < broken; ++k)
			{
				const size_t spot = (size_t)(k * 5 + 2) % name.length();
				if (name[spot] != ' ' && (road.mTicks / 9 + k) % 5 != 0)
					name[spot] = WRONG[spot % 22];
			}
			const char* text = (road.mTicks < EYES) ? "Wawario aims well. Look around, somebody will get you back." : (road.mTicks < QUIET) ? "Did something move over there?" :
				(road.mTicks < DARK) ? "...it got awfully quiet." : (road.mTicks < DARK + 170) ? "Is it getting dark?" : (road.mTicks < ENGINE) ? "It smells like garlic here." :
				(road.mHeld == 0) ? "What's that noise?" : (road.mHeld < WHEELIE) ? "You can't move!" : "OH NO.";
			const float in = saturate((float)road.mTicks / 20.0f) * ((road.mHit > 0) ? saturate(1.0f - (float)road.mHit / 14.0f) : 1.0f);
			const int y = height - roundToInt(in * 30.0f);
			if (in > 0.0f)
			{
				drawer.drawRect(Recti(0, y, width, 30), Color(0.20f, 0.05f, 0.32f, 0.88f));
				drawer.drawRect(Recti(0, y, width, 1), Color(0.98f, 0.82f, 0.12f));
				drawer.printText(global::mOxyfontRegular, Recti(10, y + 4, 0, 10), "KICKED TO " + name, 1, Color(1.0f, 0.88f, 0.30f));
				drawer.printText(global::mOxyfontTiny, Recti(10, y + 18, 0, 10), text, 1, Color::WHITE);
			}
			if (road.mLineTicks > 0)
			{
				const Vec2i camera = getCamera();
				const int shake = ((road.mLineTicks / 2) & 1) ? 1 : -1;
				const int side = global::mOxyfontRegular.getWidth(road.mLine) / 2 + 6;
				const int x = clamp(roundToInt(road.mBike.x) - camera.x, side, std::max(width - side, side));
				const int top = clamp(roundToInt(road.mBike.y) - camera.y - 124 + (height - VideoOut::instance().getScreenHeight()) / 2, 34, height - 60);
				const float alpha = saturate((float)road.mLineTicks / 10.0f);
				const Recti rect(x - 110 + shake, top, 220, 16);
				for (int k = 0; k < 4; ++k)
					drawer.printText(global::mOxyfontRegular, rect + Vec2i((k & 1) ? 1 : -1, (k & 2) ? 1 : -1), road.mLine, 5, Color(0.25f, 0.05f, 0.0f, alpha));
				drawer.printText(global::mOxyfontRegular, rect, road.mLine, 5, Color(1.0f, 0.85f, 0.25f, alpha));
			}
			if (road.mHit > FREEZE + FLIES - 4)
				drawer.drawRect(Recti(0, 0, width, height), Color(1.0f, 1.0f, 1.0f, saturate((float)(road.mHit - FREEZE - FLIES + 4) / 14.0f)));
		}

		void startLanding()
		{
			gLanding = 1;
			gHome = getCharacter();
		}

		bool updateLanding()
		{
			if (gLanding == 0)
				return false;
			const bool isThere = (++gLanding > LANDING);
			emu().writeMemory8(0xffffb02e, isThere ? 0x00 : 0x81);
			if (isThere)
			{
				// Exactly where they stood when it all began
				gLanding = 0;
				place(gHome);
				emu().writeMemory8(0xffffb020, 0x05);
				playSound(0x5f);
				return false;
			}
			ControlsIn::instance().removeInputFlags(0, 0x007f);
			const float left = 1.0f - (float)gLanding / (float)LANDING;
			emu().writeMemory8(0xffffb020, 0x02);
			place(gHome + Vec2f(left * 120.0f, -std::sin(left * 2.2f) * 92.0f));
			if (gLanding == 3)
				playSound(0x3c);
			return true;
		}

		void drawLanding()
		{
			if (gLanding > 0)
				changeCharacter(Vec2f(1.0f, 1.0f) * (0.2f + 0.8f * saturate((float)gLanding / (float)LANDING * 1.3f)), nullptr);
		}
	}
}

#endif
