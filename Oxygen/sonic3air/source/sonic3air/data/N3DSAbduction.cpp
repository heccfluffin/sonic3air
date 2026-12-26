/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: from the beaten act to the Escape Zone (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSAbduction.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"
#include "oxygen/application/Application.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"


namespace n3ds
{
	namespace abduction
	{
		namespace
		{
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			const uint32 RESULTS_MAPPINGS = 0x02f26a;
			const uint8 SFX_BEAM = 0x73;			// The transporter's
			const uint8 SFX_ALARM = 0x86;
			const uint8 SFX_INSIDE = 0x9b;
			const uint8 SFX_EXPLOSION = 0xb4;
			const uint8 SFX_AWAY = 0xb6;			// A spin dash, let go

			// In the act, in frames
			const int VISIT_FRAME = 45;
			const int BEAM_FRAME = 205;
			const int LIFT_FRAME = 232;
			const int WHITE_FRAME = ACT_FRAMES - 14;

			// Above the clouds, in seconds
			const float TIME_ARRIVED = 1.7f;		// The Death Egg is in the picture
			const float TIME_RISE = 1.3f;
			const float TIME_INSIDE = 3.4f;
			const float TIME_LEAVES = 3.8f;			// He does, not the player
			const float TIME_ALARM = 4.9f;
			const float TIME_TURN = 7.1f;
			const float TIME_AWAY = 7.7f;			// Into the distance
			const float TIME_BLACK = 9.2f;
			const float TIME_OVER = 9.7f;

			// From the title screen of Sonic & Knuckles
			const RomSprite DEATH_EGG = { { { ArtLoad::Type::KOSINSKI, 0x0d33e4, 0xd000 } }, 0, { { 0x0cb924, 0x4680, 0, 0, 0, 0x100 } }, 0, 0, 0x0055c8 };
			constexpr RomSprite explosion(uint8 frame)
			{
				return { { { ArtLoad::Type::NEMESIS, 0x0d73ce, 0xa000 } }, 0x0a8a3c, { { 0x083ffc, 0x8500, frame, 0, 0, 0x100 } } };
			}
			const int NUM_EXPLOSION_FRAMES = 6;

			// Doctor Robotnik turning around: six pictures of 64 x 64 pixels, a byte each. The game has a function to make such pictures
			// smaller and smaller, but nothing in it ever shows these
			const uint32 TURNING_ART = 0x3796ee;
			const uint32 TURNING_PALETTE = 0x0a8a3c;
			const int NUM_TURNING_FRAMES = 6;
			const int TURNING_SIZE = 64;

			const int BEAM_WIDTH = 64;
			const int BEAM_HEIGHT = 32;
			const int CLOUDS_WIDTH = 256;
			const int CLOUDS_HEIGHT = 96;
			const int SKY_WIDTH = 400;
			const int SKY_HEIGHT = 240;

			struct Picture
			{
				DrawerTexture mTexture;
				Vec2i mSize;
				Vec2i mOrigin;

				void set(const Bitmap& bitmap, const Vec2i& origin)
				{
					mTexture.accessBitmap() = bitmap;
					finish(origin);
				}
				void finish(const Vec2i& origin)
				{
					mTexture.bitmapUpdated();
					mSize = mTexture.accessBitmap().getSize();
					mOrigin = origin;
				}
				void draw(Drawer& drawer, float x, float y, float scale = 1.0f, const Color& color = Color::WHITE)
				{
					if (mSize.x > 1)
						drawer.drawRect(Rectf(std::round(x - (float)mOrigin.x * scale), std::round(y - (float)mOrigin.y * scale), (float)mSize.x * scale, (float)mSize.y * scale), mTexture, color);
				}
			};

			struct Traveler
			{
				gear::Actor mActor;
				std::unique_ptr<Picture> mFrames[4];		// Rolling up
			};

			struct Scene
			{
				Picture mSky;
				Picture mClouds;
				Picture mBeam;
				Picture mDeathEgg;
				Picture mExplosions[NUM_EXPLOSION_FRAMES];
				Picture mRobotnik[2];
				Picture mTurning[NUM_TURNING_FRAMES];
				Traveler mTravelers[2];
				int mNumTravelers = 1;
				int mPrepared = 0;
			};

			struct Speech
			{
				const char* mText = nullptr;
				int mFrames = 0;
				int mAge = 0;
			};

			bool gRunning = false;
			int gFrames = 0;
			bool gLifting = false;
			bool gLifted[2] = {};
			float gLiftX[2] = {};
			float gLiftY[2] = {};
			float gBeamX = 0.0f;
			robotnikraid::Visitor gVisitor;
			Speech gSpeech;
			std::unique_ptr<Scene> gScene;			// Only while it's needed
			float gTime = -1.0f;					// In the scene
			float gLastTime = 0.0f;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			float smoothen(float share)
			{
				share = saturate(share);
				return share * share * (3.0f - 2.0f * share);
			}

			float noise(int k)			// From 0 to 1, always the same
			{
				uint32 value = (uint32)k * 2654435761u;
				value ^= value >> 15;
				value *= 0x85ebca6bu;
				value ^= value >> 13;
				return (float)(value & 0xffff) / 65536.0f;
			}

			void say(const char* text, int frames)
			{
				gSpeech.mText = text;
				gSpeech.mFrames = frames;
				gSpeech.mAge = 0;
			}

			// ----- Pictures -----

			uint32 toPixel(int red, int green, int blue)
			{
				return 0xff000000 | ((uint32)blue << 16) | ((uint32)green << 8) | (uint32)red;
			}

			void paintSky(Bitmap& bitmap)
			{
				// A handful of colors with a pattern in between, like the console would
				static const uint8 COLORS[9][3] = { { 8, 4, 20 }, { 20, 6, 34 }, { 36, 8, 46 }, { 58, 12, 54 }, { 86, 18, 56 }, { 118, 28, 52 }, { 154, 44, 44 }, { 192, 70, 38 }, { 226, 108, 42 } };
				static const uint8 PATTERN[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
				bitmap.create(SKY_WIDTH, SKY_HEIGHT);
				for (int y = 0; y < SKY_HEIGHT; ++y)
				{
					const float height = std::pow((float)y / (float)(SKY_HEIGHT - 20), 1.5f) * 8.0f;
					for (int x = 0; x < SKY_WIDTH; ++x)
					{
						const float value = height + ((float)PATTERN[y & 3][x & 3] - 7.5f) / 15.0f * 0.9f;
						const uint8* color = COLORS[clamp(roundToInt(value), 0, 8)];
						bitmap.setPixel(x, y, toPixel(color[0], color[1], color[2]));
					}
				}
				for (int k = 0; k < 90; ++k)
				{
					const int x = (int)(noise(k * 3) * (float)SKY_WIDTH);
					const int y = (int)(noise(k * 3 + 1) * noise(k * 3 + 2) * 170.0f);
					const int light = 120 + (int)(noise(k * 7 + 5) * 135.0f);
					bitmap.setPixel(x, y, toPixel(light, light * 7 / 8, light));
				}
			}

			void paintClouds(Bitmap& bitmap)
			{
				// Lots of puffs, those further down in front. Bright along their upper edges, and flat below; the picture goes on where it ended
				bitmap.create(CLOUDS_WIDTH, CLOUDS_HEIGHT, 0);
				static const uint32 COLORS[7] = { toPixel(255, 226, 190), toPixel(250, 182, 150), toPixel(232, 138, 128), toPixel(200, 102, 116), toPixel(164, 76, 106), toPixel(126, 56, 94), toPixel(92, 40, 80) };
				const int NUM = 120;
				for (int k = 0; k < NUM; ++k)
				{
					const float depth = (float)k / (float)NUM;
					const float centerX = noise(k * 5 + 2) * (float)CLOUDS_WIDTH;
					const float angle = centerX / (float)CLOUDS_WIDTH * 6.2832f;
					const float hill = std::sin(angle * 2.0f + depth * 3.0f) * 9.0f + std::sin(angle * 5.0f + 1.0f) * 4.0f;
					const float radius = 6.0f + noise(k * 5 + 1) * 13.0f;
					const float centerY = 34.0f + hill * (1.0f - depth * 0.6f) + depth * 60.0f + noise(k * 5 + 3) * 5.0f;
					for (int column = (int)(-radius); column <= (int)radius; ++column)
					{
						const float share = (float)column / radius;
						const float top = centerY - radius * std::sqrt(std::max(1.0f - share * share, 0.0f));
						for (int y = std::max((int)top, 0); y < CLOUDS_HEIGHT; ++y)
						{
							// How far below its edge, a bit further on the side away from the light
							const int x = ((int)centerX + column + CLOUDS_WIDTH) % CLOUDS_WIDTH;
							const float below = ((float)y - top) / 9.0f + share * 0.35f + (((x + y) & 1) ? 0.22f : -0.22f);
							const float shade = std::min(below, 2.4f) + depth * 3.6f;
							bitmap.setPixel(x, y, COLORS[clamp((int)shade, 0, 6)]);
						}
					}
				}
				for (int x = 0; x < CLOUDS_WIDTH; ++x)
				{
					for (int y = CLOUDS_HEIGHT - 3; y < CLOUDS_HEIGHT; ++y)
						bitmap.setPixel(x, y, COLORS[6]);
				}
			}

			void paintBeam(Bitmap& bitmap)
			{
				// Brightest in the middle and nothing at all at the sides, with a ring of light around it: its near half hangs down, its far
				// half is fainter. Above and below, it fits to itself
				bitmap.create(BEAM_WIDTH, BEAM_HEIGHT, 0);
				for (int y = 0; y < BEAM_HEIGHT; ++y)
				{
					for (int x = 0; x < BEAM_WIDTH; ++x)
					{
						const float side = ((float)x + 0.5f) / (float)BEAM_WIDTH * 2.0f - 1.0f;
						const float body = std::pow(std::max(1.0f - side * side, 0.0f), 1.6f);
						const float across = side / 0.86f;
						float ring = 0.0f;
						if (std::fabs(across) < 1.0f)
						{
							const float curve = std::sqrt(1.0f - across * across) * 6.0f;
							for (int half = 0; half < 2; ++half)
							{
								float distance = std::fabs((float)y - ((float)BEAM_HEIGHT * 0.5f + ((half == 0) ? curve : -curve)));
								distance = std::min(distance, (float)BEAM_HEIGHT - distance);
								ring += std::max(1.0f - distance / ((half == 0) ? 3.2f : 2.2f), 0.0f) * ((half == 0) ? 0.42f : 0.2f);
							}
						}
						const float strength = saturate(body * 0.62f + ring);
						const float white = saturate(body * body * 0.75f + ring);
						bitmap.setPixel(x, y, ((uint32)roundToInt(strength * 255.0f) << 24) | (toPixel(160 + roundToInt(95.0f * white), 140 + roundToInt(115.0f * white), 255) & 0xffffff));
					}
				}
			}

			void drawRomSprite(Picture& picture, const RomSprite& sprite)
			{
				Vec2i origin;
				if (!romsprites::draw(sprite, false, picture.mTexture.accessBitmap(), &origin))
				{
					RMX_LOG_INFO("Abduction: a picture could not be drawn from the ROM");
					picture.mTexture.accessBitmap().create(1, 1, 0);
				}
				picture.finish(origin);
			}

			void paintTurning(Bitmap& bitmap, int frame)
			{
				bitmap.create(TURNING_SIZE, TURNING_SIZE, 0);
				const uint32 address = TURNING_ART + (uint32)(frame * TURNING_SIZE * TURNING_SIZE);
				for (int k = 0; k < TURNING_SIZE * TURNING_SIZE; ++k)
				{
					const uint8 index = emu().readMemory8(address + (uint32)k) & 0x0f;
					if (index == 0)
						continue;
					const uint16 color = emu().readMemory16(TURNING_PALETTE + index * 2);
					bitmap.setPixel(k % TURNING_SIZE, k / TURNING_SIZE, toPixel((color & 0x0e) * 18, ((color >> 4) & 0x0e) * 18, ((color >> 8) & 0x0e) * 18));
				}
			}

			// One thing each time, while the act is still there; false once it's all done
			bool prepareNext()
			{
				if (!gScene)
				{
					gScene.reset(new Scene());
					const uint8 characters = (uint8)emu().readMemory16(0xffffff08);		// global.characters
					const gear::Character first = (characters == 2) ? gear::Character::TAILS : (characters >= 3) ? gear::Character::KNUCKLES : gear::Character::SONIC;
					gScene->mTravelers[0].mActor.set(first, true, (extrachars::getPlaying() >= 0) ? extrachars::getLastKey() : std::string());
					gScene->mNumTravelers = (characters == 0 || characters == 4) ? 2 : 1;
					if (gScene->mNumTravelers == 2)
						gScene->mTravelers[1].mActor.set(gear::Character::TAILS, true);
					return true;
				}
				Scene& scene = *gScene;
				const int step = scene.mPrepared;
				if (step == 0)
				{
					paintBeam(scene.mBeam.mTexture.accessBitmap());
					scene.mBeam.finish(Vec2i());
					paintSky(scene.mSky.mTexture.accessBitmap());
					scene.mSky.finish(Vec2i());
				}
				else if (step == 1)
				{
					paintClouds(scene.mClouds.mTexture.accessBitmap());
					scene.mClouds.finish(Vec2i());
				}
				else if (step == 2)
				{
					drawRomSprite(scene.mDeathEgg, DEATH_EGG);
				}
				else if (step < 3 + NUM_EXPLOSION_FRAMES)
				{
					drawRomSprite(scene.mExplosions[step - 3], explosion((uint8)(step - 3)));
				}
				else if (step >= 5 + NUM_EXPLOSION_FRAMES && step < 5 + NUM_EXPLOSION_FRAMES + NUM_TURNING_FRAMES)
				{
					Picture& picture = scene.mTurning[step - 5 - NUM_EXPLOSION_FRAMES];
					paintTurning(picture.mTexture.accessBitmap(), step - 5 - NUM_EXPLOSION_FRAMES);
					picture.finish(Vec2i(28, 45));
				}
				else if (step < 5 + NUM_EXPLOSION_FRAMES)
				{
					Picture& picture = scene.mRobotnik[step - 3 - NUM_EXPLOSION_FRAMES];
					Vec2i origin;
					if (!robotnikraid::paintRobotnik(step - 3 - NUM_EXPLOSION_FRAMES, false, picture.mTexture.accessBitmap(), origin))
						picture.mTexture.accessBitmap().create(1, 1, 0);
					picture.finish(origin);
				}
				else
				{
					for (int k = 0; k < scene.mNumTravelers; ++k)
					{
						Traveler& traveler = scene.mTravelers[k];
						if (traveler.mFrames[0])
							continue;
						if (traveler.mActor.prepare())
							return true;
						for (int frame = 0; frame < 4; ++frame)
						{
							traveler.mFrames[frame].reset(new Picture());
							const gear::SpriteFrame* source = traveler.mActor.getFrame(gear::getMoves(traveler.mActor.getCharacter()).mRoll[frame]);
							if (nullptr != source)
								traveler.mFrames[frame]->set(source->mBitmap, source->mOrigin);
						}
						traveler.mActor.release();
						return true;
					}
					return false;
				}
				++scene.mPrepared;
				return true;
			}

			// ----- In the act -----

			void holdCamera()
			{
				// So they leave the picture at the top
				const uint16 top = emu().readMemory16(0xffffee84);
				emu().writeMemory16(0xffffee10, top);		// move_area.top, target and current
				emu().writeMemory16(0xffffee18, top);
			}

			void liftResults(int time)
			{
				// Everything that says how well it went gets pulled up as well, one thing after the other
				int number = 0;
				for (uint32 address = 0xffffb0de; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					if (emu().readMemory32(address + 0x0c) != RESULTS_MAPPINGS)
						continue;
					const int speed = (time - (number * 5) % 23) / 5;
					++number;
					const int y = (int16)emu().readMemory16(address + 0x14);
					if (speed > 0 && y > 0x40)
						emu().writeMemory16(address + 0x14, (uint16)std::max(y - std::min(speed, 9), 0x40));		// The screen begins at 0x80
				}
			}

			void lift(int index, int time)
			{
				const uint32 address = 0xffffb000 + index * 0x4a;
				EmulatorInterface& emulatorInterface = emu();
				if (time < 0 || emulatorInterface.readMemory32(address) == 0 || emulatorInterface.readMemory8(address + 5) != 0x02)
					return;
				if (!gLifted[index])
				{
					gLifted[index] = true;
					gLiftX[index] = (float)emulatorInterface.readMemory16(address + 0x10);
					gLiftY[index] = (float)emulatorInterface.readMemory16(address + 0x14);
				}
				// Slowly at first, and into the middle of the beam
				const float up = 0.034f * (float)(time * time);
				gLiftX[index] += clamp(gBeamX - gLiftX[index], -2.0f, 2.0f);
				const float y = std::max(gLiftY[index] - up, (float)emulatorInterface.readMemory16(0xffffee84) - 90.0f);
				emulatorInterface.writeMemory16(address + 0x10, (uint16)roundToInt(gLiftX[index] + std::sin((float)time * 0.15f) * 2.0f));
				emulatorInterface.writeMemory16(address + 0x14, (uint16)std::max(roundToInt(y), 0));
				emulatorInterface.writeMemory16(address + 0x18, 0);
				emulatorInterface.writeMemory16(address + 0x1a, 0);
				emulatorInterface.writeMemory16(address + 0x1c, 0);
				emulatorInterface.writeMemory8(address + 0x20, 0x0f);		// Tumbling
				emulatorInterface.writeMemory8(address + 0x2a, (emulatorInterface.readMemory8(address + 0x2a) | 0x02) & ~0x2c);
				emulatorInterface.writeMemory8(address + 0x34, 0);
			}

			void drawBeam(Drawer& drawer, float x, float top, float bottom, float halfWidth, float alpha, float time)
			{
				if (halfWidth < 1.0f || alpha <= 0.0f || bottom <= top || !gScene || gScene->mBeam.mSize.x == 0)
					return;
				x = std::round(x);
				halfWidth = std::round(halfWidth);
				top = std::round(top);
				bottom = std::round(bottom);
				// The same piece over and over, on its way up; cut off at both ends
				const float period = (float)BEAM_HEIGHT;
				for (float y = bottom - std::round(std::fmod(time * 80.0f, period)); y > top - period; y -= period)
				{
					const float from = std::max(y, top);
					const float to = std::min(y + period, bottom);
					if (to > from)
						drawer.drawRect(Rectf(x - halfWidth, from, halfWidth * 2.0f, to - from), gScene->mBeam.mTexture, Vec2f(0.0f, (from - y) / period), Vec2f(1.0f, (to - y) / period), Color(1.0f, 1.0f, 1.0f, alpha));
				}
				// Sparks, faster than the rest and swinging from side to side
				for (int k = 0; k < 12; ++k)
				{
					const float way = bottom - top;
					const float share = std::fmod(noise(k * 13 + 1) + time * (0.5f + noise(k * 13 + 2) * 0.6f), 1.0f);
					const float side = std::sin(time * (2.0f + noise(k * 13 + 3) * 3.0f) + (float)k * 1.7f) * 0.62f;
					const float size = (k % 3 == 0) ? 2.0f : 1.0f;
					drawer.drawRect(Rectf(std::round(x + side * halfWidth), std::round(bottom - share * way), size, size), Color(1.0f, 1.0f, 1.0f, alpha * std::sin(share * 3.1416f)));
				}
			}

			void drawSpeech(Drawer& drawer, int width, int mouthX, int bottom, const char* text, int numLetters, float alpha)
			{
				Font& font = global::mOxyfontTiny;
				const int boxWidth = font.getWidth(text) + 14;
				const Recti box(clamp(mouthX - boxWidth / 2, 4, std::max(width - boxWidth - 4, 4)), bottom - 22, boxWidth, 17);
				const Color edge(1.0f, 0.82f, 0.2f, alpha);
				const Color inside(0.10f, 0.05f, 0.16f, alpha * 0.92f);
				drawer.drawRect(Recti(box.x + 1, box.y, box.width - 2, box.height), edge);
				drawer.drawRect(Recti(box.x, box.y + 1, box.width, box.height - 2), edge);
				drawer.drawRect(Recti(box.x + 1, box.y + 1, box.width - 2, box.height - 2), inside);
				const int tail = clamp(mouthX, box.x + 8, box.x + box.width - 8);
				for (int k = 0; k < 5; ++k)
				{
					drawer.drawRect(Recti(tail - 5 + k, box.y + box.height - 1 + k, 11 - k * 2, 1), edge);
					if (k < 4)
						drawer.drawRect(Recti(tail - 4 + k, box.y + box.height - 1 + k, 9 - k * 2, 1), inside);
				}
				drawer.printText(font, Recti(box.x, box.y + 1, box.width, box.height - 2), std::string(text).substr(0, (size_t)std::max(numLetters, 0)), 5, Color(1.0f, 0.95f, 0.85f, alpha));
			}

			bool passed(float moment)
			{
				return gLastTime < moment && gTime >= moment;
			}
		}


		void start()
		{
			gRunning = true;
			gFrames = 0;
			gLifting = false;
			gLifted[0] = gLifted[1] = false;
			gVisitor = robotnikraid::Visitor();
			gVisitor.mLaughAfter = BEAM_FRAME - VISIT_FRAME;
			gSpeech = Speech();
			gScene.reset();
			gTime = -1.0f;
		}

		void stop()
		{
			gRunning = false;
			gScene.reset();
		}

		bool isRunning()  { return gRunning; }

		void update()
		{
			if (!gRunning)
				return;
			++gFrames;
			if (gFrames > 20)
				prepareNext();
			if (gSpeech.mFrames > 0)
			{
				--gSpeech.mFrames;
				++gSpeech.mAge;
			}
			if (gFrames >= VISIT_FRAME)
			{
				// Beside the beam, and on his way up as well
				const int cameraX = emu().readMemory16(0xffffee80);
				const int cameraY = emu().readMemory16(0xffffee84);
				const float characterX = gLifting ? gBeamX : (float)emu().readMemory16(0xffffb010);
				const float side = (characterX - (float)cameraX > 130.0f) ? -84.0f : 84.0f;
				const Vec2f target(characterX + side, std::max((float)emu().readMemory16(0xffffb014) - 44.0f, (float)cameraY + 84.0f));
				gVisitor.update(1.0f, &target);
			}
			if (gFrames == VISIT_FRAME + 45)
				say("You beat my DOOM?! IMPOSSIBLE!", 100);
			else if (gFrames == BEAM_FRAME - 10)
				say("Then come and see my DEATH EGG!", 130);
			if (gFrames == BEAM_FRAME)
			{
				gBeamX = (float)emu().readMemory16(0xffffb010);
				playSound(SFX_BEAM);
				RMX_LOG_INFO("Doom: the Death Egg's beam");
			}
			if (gFrames >= BEAM_FRAME)
				liftResults(gFrames - BEAM_FRAME);
			if (gFrames >= LIFT_FRAME)
			{
				if (!gLifting)
				{
					gLifting = true;
					holdCamera();
				}
				lift(0, gFrames - LIFT_FRAME);
				if (emu().readMemory16(0xffffff08) == 0)		// Sonic & Tails: he won't be left behind
					lift(1, gFrames - LIFT_FRAME - 10);
			}
		}

		void draw()
		{
			if (gRunning && gFrames >= VISIT_FRAME)
				gVisitor.draw();
		}

		void renderAct(Drawer& drawer, int width, int height, int pictureTop)
		{
			if (!gRunning || gTime >= 0.0f)
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = emu().readMemory16(0xffffee84);
			if (gFrames >= BEAM_FRAME)
			{
				// It comes down, and gets wider
				const float time = (float)(gFrames - BEAM_FRAME);
				const float bottom = (float)height * smoothen(time / 14.0f);
				const float wide = 8.0f + 26.0f * smoothen((time - 10.0f) / 18.0f) + std::sin(time * 0.35f) * 1.5f;
				drawBeam(drawer, gBeamX - (float)cameraX, 0.0f, bottom, wide, 0.9f, time / 60.0f);
			}
			if (gSpeech.mFrames > 0 && nullptr != gSpeech.mText)
			{
				const int mouthY = roundToInt(gVisitor.mY) - cameraY + pictureTop - 32;
				drawSpeech(drawer, width, roundToInt(gVisitor.mX) - cameraX, clamp(mouthY, 46, height - 40), gSpeech.mText, gSpeech.mAge + 1, saturate((float)gSpeech.mFrames / 10.0f) * saturate((float)gSpeech.mAge / 6.0f));
			}
			if (gFrames >= WHITE_FRAME)
				drawer.drawRect(Recti(0, 0, width, height), Color(1.0f, 1.0f, 1.0f, saturate((float)(gFrames - WHITE_FRAME) / 13.0f)));
		}

		bool renderScene(Drawer& drawer, int width, int height)
		{
			if (!gRunning)
				return false;
			if (gTime < 0.0f)
			{
				while (prepareNext()) {}		// Usually, it's all there already
				gTime = 0.0f;
				gLastTime = -1.0f;
				Application::instance().getSimulation().setSpeed(0.0f);
			}
			else
			{
				gLastTime = gTime;
				gTime += std::min(FTX::getTimeDifference(), 0.05f);
			}
			const InputManager::ControllerScheme& controller = InputManager::instance().getController(0);
			if (gTime > 0.6f && gTime < TIME_BLACK && (controller.A.justPressed() || controller.Start.justPressed()))
				gTime = gLastTime = TIME_BLACK;
			if (gTime >= TIME_OVER)
			{
				drawer.drawRect(Recti(0, 0, width, height), Color::BLACK);
				stop();
				return false;
			}

			Scene& scene = *gScene;
			const float centerX = (float)width * 0.5f;
			const float alarm = (gTime >= TIME_ALARM) ? (0.5f - 0.5f * std::cos((gTime - TIME_ALARM) * 6.2832f)) : 0.0f;

			// Up through the clouds; then the Death Egg comes into the picture, hanging there
			const float arrival = smoothen(gTime / TIME_ARRIVED);
			const float shaking = (gTime >= TIME_ALARM) ? (((int)(gTime * 30.0f) & 1) ? 1.0f : -1.0f) : 0.0f;
			const float eggX = centerX + shaking;
			const float eggY = -90.0f + arrival * 172.0f + std::sin(gTime * 1.3f) * 3.0f;
			const float hatchY = eggY + 58.0f;

			drawer.drawRect(Rectf(0.0f, 0.0f, (float)width, (float)height), scene.mSky.mTexture);
			const auto drawClouds = [&](float y, float scroll, float shade)
			{
				const Color color(shade, shade * (0.86f + shade * 0.14f), shade);
				float x = -std::fmod(scroll, (float)CLOUDS_WIDTH);
				for (; x < (float)width; x += (float)CLOUDS_WIDTH)
					drawer.drawRect(Rectf(std::floor(x), std::round(y), (float)CLOUDS_WIDTH, (float)CLOUDS_HEIGHT), scene.mClouds.mTexture, color);
				const float bottom = std::round(y) + (float)CLOUDS_HEIGHT;
				if (bottom < (float)height)
					drawer.drawRect(Rectf(0.0f, bottom, (float)width, (float)height - bottom), Color(color.r * 92.0f / 255.0f, color.g * 40.0f / 255.0f, color.b * 80.0f / 255.0f));
			};
			const float under = 1.0f - arrival;
			drawClouds(172.0f - under * 210.0f, 40.0f + gTime * 7.0f, 0.62f);

			// The beam, out of the hatch at its lower end
			const float beam = smoothen((TIME_INSIDE + 0.35f - gTime) / 0.3f);
			drawBeam(drawer, eggX, std::max(hatchY, 0.0f), (float)height, 24.0f * beam, beam, gTime);

			// Up they go, getting smaller
			for (int k = scene.mNumTravelers - 1; k >= 0; --k)
			{
				const float start = TIME_RISE + (float)k * 0.22f;
				const float share = (gTime - start) / (TIME_INSIDE - TIME_RISE - 0.22f);
				if (share <= 0.0f || share >= 1.0f)
					continue;
				Picture* picture = scene.mTravelers[k].mFrames[(int)(gTime * 13.0f) & 3].get();
				const float y = (float)height + 20.0f + (hatchY + 4.0f - (float)height - 20.0f) * (share * (0.6f + 0.4f * share));
				if (nullptr != picture)
					picture->draw(drawer, eggX + std::sin(gTime * 5.0f + (float)k) * 4.0f * (1.0f - share), y, 1.0f - 0.62f * share);
			}

			// He got out just in time. On purpose
			const auto drawRobotnik = [&](float x, float y, float scale)
			{
				if (gTime >= TIME_TURN)
				{
					// Had his fun: he turns around, and off he goes, smaller and smaller. In the end he's a star among the others
					const int frame = std::min((int)((gTime - TIME_TURN) / (TIME_AWAY - TIME_TURN) * (float)NUM_TURNING_FRAMES), NUM_TURNING_FRAMES - 1);
					const float away = saturate((gTime - TIME_AWAY) / 1.15f);
					const float size = 8.0f / (8.0f + std::round(away * away * 110.0f));
					x += (1.0f - size) * 30.0f + away * 14.0f;
					y -= (1.0f - size) * 74.0f + away * 14.0f;
					if (away < 1.0f)
					{
						scene.mTurning[frame].draw(drawer, x, y, size);
						return;
					}
					const float gleam = std::sin(saturate((gTime - TIME_AWAY - 1.15f) / 0.35f) * 3.1416f);
					const float length = std::round(gleam * 7.0f);
					drawer.drawRect(Rectf(std::round(x) - length, std::round(y), length * 2.0f + 1.0f, 1.0f), Color(1.0f, 1.0f, 1.0f, gleam));
					drawer.drawRect(Rectf(std::round(x), std::round(y) - length, 1.0f, length * 2.0f + 1.0f), Color(1.0f, 1.0f, 1.0f, gleam));
					return;
				}
				const bool laughing = std::fmod(gTime, 1.4f) < 1.1f;
				const float hop = laughing ? std::fabs(std::sin(gTime * 14.0f)) * 3.0f : 0.0f;
				scene.mRobotnik[laughing ? ((int)(gTime * 11.0f) & 1) : 0].draw(drawer, x, y - hop, scale);
			};
			const float leaving = smoothen((gTime - TIME_LEAVES) / 1.1f);
			const float robotnikX = centerX + 40.0f + leaving * 78.0f;
			const float robotnikY = eggY + 30.0f + leaving * 24.0f + std::sin(gTime * 3.6f) * 3.0f;
			if (gTime >= TIME_LEAVES && leaving < 0.45f)
				drawRobotnik(robotnikX, robotnikY, 1.0f);		// From behind it

			scene.mDeathEgg.draw(drawer, eggX, eggY, 1.0f, Color(1.0f, 1.0f - alarm * 0.55f, 1.0f - alarm * 0.6f));

			// Explosions here and there, more and more of them
			if (gTime >= TIME_ALARM)
			{
				const float LENGTH = 0.42f;
				for (int k = 0; k < 26; ++k)
				{
					const float start = TIME_ALARM + 0.15f + std::pow((float)k / 26.0f, 0.7f) * (TIME_OVER - TIME_ALARM);
					const float age = gTime - start;
					if (age < 0.0f || age >= LENGTH)
						continue;
					const float angle = noise(k * 11 + 3) * 6.2832f;
					const float distance = std::sqrt(noise(k * 11 + 4)) * 56.0f;
					scene.mExplosions[std::min((int)(age / LENGTH * (float)NUM_EXPLOSION_FRAMES), NUM_EXPLOSION_FRAMES - 1)].draw(drawer, eggX + std::cos(angle) * distance, eggY + std::sin(angle) * distance);
				}
			}

			drawClouds(190.0f - under * 260.0f, 110.0f + gTime * 16.0f, 0.82f);
			drawClouds(212.0f - under * 330.0f, 200.0f + gTime * 34.0f, 1.0f);
			if (leaving >= 0.45f)
				drawRobotnik(robotnikX, robotnikY, 1.0f);
			if (alarm > 0.0f)
				drawer.drawRect(Recti(0, 0, width, height), Color(1.0f, 0.05f, 0.0f, alarm * 0.16f));

			// What he has to say
			const auto speak = [&](float from, float until, const char* text)
			{
				if (gTime >= from && gTime < until)
					drawSpeech(drawer, width, roundToInt(robotnikX), roundToInt(robotnikY) - 32, text, (int)((gTime - from) * 40.0f) + 1, saturate((until - gTime) * 6.0f) * saturate((gTime - from) * 10.0f));
			};
			speak(TIME_LEAVES + 0.45f, TIME_ALARM + 0.5f, "Make yourself AT HOME!");
			speak(TIME_ALARM + 0.55f, TIME_TURN + 0.1f, "Oops! SELF-DESTRUCT in 60 seconds! HOHOHO!");

			// Sounds
			if (passed(TIME_RISE))
				playSound(SFX_BEAM);
			if (passed(TIME_INSIDE))
				playSound(SFX_INSIDE);
			if (passed(TIME_AWAY))
				playSound(SFX_AWAY);
			for (float moment = TIME_ALARM; moment < TIME_BLACK; moment += 1.0f)
			{
				if (passed(moment))
					playSound(SFX_ALARM);
				if (passed(moment + 0.55f))
					playSound(SFX_EXPLOSION);
			}

			// In from the white, a light as they're inside, and out into the black
			const float white = std::max(saturate(1.0f - gTime / 0.5f), saturate(1.0f - std::fabs(gTime - TIME_INSIDE) / 0.18f) * 0.45f);
			if (white > 0.0f)
				drawer.drawRect(Recti(0, 0, width, height), Color(1.0f, 1.0f, 1.0f, white));
			const float black = saturate((gTime - TIME_BLACK) / (TIME_OVER - TIME_BLACK - 0.05f));
			if (black > 0.0f)
				drawer.drawRect(Recti(0, 0, width, height), Color(0.0f, 0.0f, 0.0f, black));
			return true;
		}
	}
}

#endif
