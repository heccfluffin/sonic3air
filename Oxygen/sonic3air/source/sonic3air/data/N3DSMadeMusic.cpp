/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the zone made of music can be played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeMusic.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/application/Application.h"
#include "oxygen/platform/3ds/N3DSTuneZone.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/SpriteManager.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>
#include <atomic>


namespace n3ds
{
	namespace mademusic
	{
		namespace
		{
			using madeact::Act;

			// How a tone sounds: its overtones, how fast it fades, and how it begins
			enum class Timbre : uint8 { PIANO, COMB, BELL, HARP, HORN, ORGAN, CELLO, DRUM, TICK };
			struct Tone
			{
				Timbre mTimbre;
				uint8 mKey;					// As in MIDI
				uint16 mStart, mLength;		// In milliseconds
				uint8 mVolume;				// Of 100
			};
			const int MAX_TONES = 12;
			struct Recipe
			{
				Tone mTones[MAX_TONES];
			};

			// First the seven keys of the ground, in tune with the song of the act no matter which of them gets hit when. Then the instruments
			enum Sound { KEYS = 0, HORN_LOW = 7, HORNS, BELLS, TINY_BELLS, STRUM, THUMP, TOOT, SOLO, _NUM_SOUNDS };
			enum BoxSound { PIPES_LOW = 7, PIPES, GEARS, TICK_TOCK, BOWED, KETTLE, WALTZ_BIT, BOX_SOLO };

			const Recipe GARDEN[_NUM_SOUNDS] =
			{
				{ { { Timbre::PIANO, 67, 0, 620, 90 } } }, { { { Timbre::PIANO, 69, 0, 600, 90 } } }, { { { Timbre::PIANO, 71, 0, 580, 90 } } }, { { { Timbre::PIANO, 74, 0, 560, 90 } } },
				{ { { Timbre::PIANO, 76, 0, 540, 90 } } }, { { { Timbre::PIANO, 79, 0, 520, 90 } } }, { { { Timbre::PIANO, 81, 0, 500, 90 } } },
				{ { { Timbre::HORN, 55, 0, 180, 80 }, { Timbre::HORN, 62, 170, 420, 90 } } },
				{ { { Timbre::HORN, 74, 0, 90, 60 }, { Timbre::HORN, 79, 110, 220, 70 } } },
				{ { { Timbre::BELL, 83, 0, 700, 60 }, { Timbre::BELL, 79, 90, 700, 60 }, { Timbre::BELL, 86, 180, 800, 60 } } },
				{ { { Timbre::BELL, 95, 0, 350, 40 }, { Timbre::BELL, 98, 60, 350, 40 }, { Timbre::BELL, 93, 130, 350, 35 }, { Timbre::BELL, 100, 200, 450, 40 } } },
				{ { { Timbre::HARP, 67, 0, 600, 50 }, { Timbre::HARP, 71, 45, 600, 50 }, { Timbre::HARP, 74, 90, 600, 52 }, { Timbre::HARP, 76, 135, 600, 54 }, { Timbre::HARP, 79, 180, 600, 56 }, { Timbre::HARP, 83, 225, 600, 58 }, { Timbre::HARP, 86, 270, 700, 62 } } },
				{ { { Timbre::DRUM, 48, 0, 260, 95 }, { Timbre::DRUM, 55, 120, 200, 60 } } },
				{ { { Timbre::HORN, 79, 0, 100, 55 } } },
				{ { { Timbre::HORN, 74, 0, 110, 60 }, { Timbre::HORN, 79, 130, 110, 60 }, { Timbre::HORN, 83, 260, 230, 65 }, { Timbre::HORN, 81, 520, 110, 60 }, { Timbre::HORN, 79, 650, 110, 60 }, { Timbre::HORN, 81, 780, 110, 60 }, { Timbre::HORN, 86, 910, 520, 70 } } }
			};
			const Recipe BOX[_NUM_SOUNDS] =
			{
				{ { { Timbre::COMB, 76, 0, 700, 90 } } }, { { { Timbre::COMB, 79, 0, 680, 90 } } }, { { { Timbre::COMB, 81, 0, 660, 90 } } }, { { { Timbre::COMB, 83, 0, 640, 90 } } },
				{ { { Timbre::COMB, 86, 0, 620, 90 } } }, { { { Timbre::COMB, 88, 0, 600, 90 } } }, { { { Timbre::COMB, 91, 0, 580, 90 } } },
				{ { { Timbre::ORGAN, 52, 0, 700, 50 }, { Timbre::ORGAN, 59, 60, 640, 45 }, { Timbre::ORGAN, 67, 120, 580, 45 } } },
				{ { { Timbre::ORGAN, 71, 0, 160, 50 }, { Timbre::ORGAN, 76, 150, 400, 50 } } },
				{ { { Timbre::TICK, 84, 0, 60, 60 }, { Timbre::TICK, 80, 90, 60, 60 }, { Timbre::TICK, 84, 180, 60, 60 }, { Timbre::TICK, 80, 270, 60, 60 } } },
				{ { { Timbre::TICK, 88, 0, 90, 90 }, { Timbre::TICK, 81, 366, 90, 90 }, { Timbre::TICK, 88, 732, 90, 70 }, { Timbre::TICK, 81, 1098, 90, 50 } } },
				{ { { Timbre::CELLO, 47, 0, 260, 70 }, { Timbre::CELLO, 52, 250, 640, 80 } } },
				{ { { Timbre::DRUM, 40, 0, 420, 100 }, { Timbre::DRUM, 40, 200, 420, 75 } } },
				{ { { Timbre::COMB, 71, 0, 400, 50 }, { Timbre::COMB, 76, 180, 400, 50 }, { Timbre::COMB, 79, 360, 600, 50 } } },
				{ { { Timbre::COMB, 83, 0, 500, 60 }, { Timbre::COMB, 88, 366, 400, 60 }, { Timbre::COMB, 87, 549, 400, 60 }, { Timbre::COMB, 88, 732, 500, 60 }, { Timbre::COMB, 91, 1098, 500, 60 }, { Timbre::COMB, 90, 1464, 400, 60 }, { Timbre::COMB, 88, 1647, 800, 65 } } }
			};

			// Two sets of them, made in the background when they're needed for the first time, and kept: they might still be playing
			std::atomic<AudioBuffer*> gBuffers[2][_NUM_SOUNDS];
			bool gStarted[2] = { false, false };

			float getWave(Timbre timbre, float phase, float time, float key, uint32& noise)
			{
				const float TURN = 6.2831853f;
				const auto wave = [&](float times)  { return std::sin(TURN * std::fmod(phase * times, 1.0f)); };
				switch (timbre)
				{
					case Timbre::PIANO:
						return wave(1.0f) * std::exp(-time * 5.0f) + wave(2.0f) * 0.45f * std::exp(-time * 8.0f) + wave(3.0f) * 0.22f * std::exp(-time * 11.0f) + wave(4.0f) * 0.14f * std::exp(-time * 16.0f) + wave(7.0f) * 0.12f * std::exp(-time * 60.0f);
					case Timbre::COMB:
						return wave(1.0f) * std::exp(-time * 5.5f) + wave(2.76f) * 0.28f * std::exp(-time * 13.0f) + wave(5.4f) * 0.20f * std::exp(-time * 38.0f);
					case Timbre::BELL:
						return wave(1.0f) * std::exp(-time * 5.0f) + wave(0.5f) * 0.25f * std::exp(-time * 4.0f) + wave(2.4f) * 0.30f * std::exp(-time * 10.0f);
					case Timbre::HARP:
						return wave(1.0f) * std::exp(-time * 6.0f) + wave(2.0f) * 0.35f * std::exp(-time * 10.0f) + wave(3.0f) * 0.10f * std::exp(-time * 20.0f);
					case Timbre::HORN:
					{
						// Gets brighter as it opens
						const float open = std::min(time * 14.0f, 1.0f);
						return (wave(1.0f) + wave(2.0f) * 0.7f * open + wave(3.0f) * 0.5f * open + wave(4.0f) * 0.28f * open * open + wave(5.0f) * 0.15f * open * open) * 0.6f;
					}
					case Timbre::ORGAN:
						return (wave(1.0f) + wave(2.0f) * 0.55f + wave(4.0f) * 0.30f + wave(6.0f) * 0.10f) * 0.65f;
					case Timbre::CELLO:
						return (wave(1.0f) + wave(2.0f) * 0.60f + wave(3.0f) * 0.42f + wave(4.0f) * 0.25f + wave(5.0f) * 0.18f) * 0.6f;
					case Timbre::DRUM:
					{
						noise = noise * 1664525u + 1013904223u;
						const float hiss = (float)(noise >> 16) / 32768.0f - 1.0f;
						return wave(1.0f) * std::exp(-time * 9.0f) + wave(1.59f) * 0.4f * std::exp(-time * 16.0f) + hiss * 0.18f * std::exp(-time * 70.0f);
					}
					case Timbre::TICK:
						return wave(1.0f) * std::exp(-time * 70.0f) + wave(2.7f) * 0.5f * std::exp(-time * 110.0f);
				}
				return key * 0.0f;
			}

			AudioBuffer* makeSound(const Recipe& recipe)
			{
				// None of them is high enough to need the full rate
				int frequency = std::max(FTX::Audio->getOutputFrequency(), 8000);
				if (frequency > 30000)
					frequency /= 2;
				int length = 0;
				for (const Tone& tone : recipe.mTones)
					length = std::max(length, (int)(tone.mStart + tone.mLength) * frequency / 1000);
				std::vector<float> mix((size_t)length + 1, 0.0f);
				uint32 noise = 0x6d757369u;
				for (const Tone& tone : recipe.mTones)
				{
					if (tone.mKey == 0)
						continue;
					const int from = (int)tone.mStart * frequency / 1000;
					const int count = (int)tone.mLength * frequency / 1000;
					const float pitch = 440.0f * std::pow(2.0f, ((float)tone.mKey - 69.0f) / 12.0f);
					const bool isSlow = (tone.mTimbre == Timbre::HORN || tone.mTimbre == Timbre::ORGAN || tone.mTimbre == Timbre::CELLO);
					const float attack = (tone.mTimbre == Timbre::CELLO) ? 0.06f : isSlow ? 0.018f : 0.002f;
					const float release = isSlow ? 0.05f : 0.03f;
					float phase = 0.0f;
					for (int k = 0; k < count; ++k)
					{
						const float time = (float)k / (float)frequency;
						const float left = (float)(count - k) / (float)frequency;
						float bend = 1.0f;
						if (tone.mTimbre == Timbre::DRUM)
							bend = 1.0f + 0.7f * std::exp(-time * 35.0f);
						else if (isSlow && time > 0.14f)
							bend = 1.0f + 0.006f * std::sin(time * 34.0f);
						phase += pitch * bend / (float)frequency;
						if (phase > 1000.0f)
							phase -= 1000.0f;
						const float shape = std::min(time / attack, 1.0f) * std::min(left / release, 1.0f);
						mix[(size_t)(from + k)] += getWave(tone.mTimbre, phase, time, (float)tone.mKey, noise) * shape * (float)tone.mVolume / 100.0f;
					}
				}
				std::vector<short> output(mix.size());
				for (size_t k = 0; k < mix.size(); ++k)
					output[k] = (short)(std::tanh(mix[k] * 0.8f) * 22000.0f);
				AudioBuffer* buffer = new AudioBuffer();
				buffer->clear(frequency, 2);
				short* data[2] = { output.data(), output.data() };
				buffer->addData(data, (int)output.size(), frequency, 2);
				buffer->setCompleted();
				return buffer;
			}

			void threadFunc(void* parameter)
			{
				const size_t set = (size_t)parameter;
				const u64 start = osGetTime();
				for (int k = 0; k < _NUM_SOUNDS; ++k)
					gBuffers[set][k].store(makeSound((set == 0) ? GARDEN[k] : BOX[k]));
				RMX_LOG_INFO("Act Machine: tuned the instruments in " << (uint32)(osGetTime() - start) << " ms");
			}

			// ----- Notes in the air -----

			struct Flying
			{
				float mX = 0.0f, mY = 0.0f;
				int mAge = 0;
				int mDelay = 0;
				int mKind = 0;
			};
			const int LIFE = 56;
			const int NUM_NOTES = 4;
			std::vector<Flying> gFlying;
			uint64 gNoteKeys[NUM_NOTES] = {};

			void paintNotes(bool isBox)
			{
				static const char* const SHAPES[2][11] =
				{
					{ ".....oo....", ".....owo...", ".....owwo..", ".....owowo.", ".....owoowo", ".....owo.o.", "..oooowo...", ".owwwwwo...", "owwwwwwo...", ".owwwwo....", "..oooo....." },
					{ "..ooooooooo", "..owwwwwwwo", "..owwwwwwwo", "..owooooowo", "..owo...owo", "..owo...owo", "oowwo.oowwo", "owwwoowwwwo", "owwwoowwwwo", ".ooo..oooo.", "..........." }
				};
				static const uint32 COLORS[2][2] = { { 0xff5ce8ffu, 0xffffffffu }, { 0xffb4f4ffu, 0xffb478ffu } };
				for (int k = 0; k < NUM_NOTES; ++k)
				{
					gNoteKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_mademusic_note_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gNoteKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					Bitmap& bitmap = sprite.accessBitmap();
					bitmap.create(11, 11, 0);
					for (int y = 0; y < 11; ++y)
					{
						for (int x = 0; x < 11; ++x)
						{
							const char pixel = SHAPES[k / 2][y][x];
							if (pixel != '.')
								*bitmap.getPixelPointer(x, y) = (pixel == 'o') ? 0xff401828u : COLORS[isBox ? 1 : 0][k & 1];
						}
					}
					sprite.mOffset = Vec2i(-5, -11);
					++item.mChangeCounter;
				}
			}

			void addNote(float x, float y, int delay)
			{
				if (gFlying.size() >= 24)
					return;
				Flying flying;
				flying.mX = x;
				flying.mY = y;
				flying.mDelay = delay;
				flying.mKind = (int)((gFlying.size() * 7 + (size_t)std::max(x, 0.0f) / 9) % NUM_NOTES);
				gFlying.push_back(flying);
			}

			// ----- The instruments -----

			struct Player
			{
				float mAngle = 0.0f, mSpeed = 0.0f;
				int mRest = 0;				// Until it can be heard again
				int mWaited = 0;			// Somebody stands next to it
			};
			std::vector<Player> gPlayers;
			bool gIsBox = false;
			bool gIsActive = false;
			bool gWasInAir = false;
			int gFallSpeed = 0;
			int gLastKey = -1;
			int gScale = 0;					// How many keys in a row, from the lowest one on
			int gFrames = 0;

			inline EmulatorInterface& emu()  { return Application::instance().getSimulation().getCodeExec().getEmulatorInterface(); }

			void play(int sound, float volume)
			{
				AudioBuffer* buffer = gBuffers[gIsBox ? 1 : 0][sound].load();
				if (nullptr == buffer)
					return;
				rmx::AudioManager::PlaybackOptions options;
				options.mAudioBuffer = buffer;
				options.mVolume = volume;
				options.mAudioMixerId = (int)AudioOutBase::AudioMixerId::INGAME_SOUND;
				AudioReference reference;
				FTX::Audio->addSound(options, reference);
			}

			// What an instrument plays when somebody runs past it, or -1 for those that only rustle a bit
			int getSound(int kind)
			{
				static const int8 GARDEN_SOUNDS[snowzone::NUM_DECORS] = { HORN_LOW, HORNS, BELLS, TINY_BELLS, -1, STRUM, THUMP, -1, TOOT };
				static const int8 BOX_SOUNDS[snowzone::NUM_DECORS] = { PIPES_LOW, PIPES, GEARS, -1, -1, TICK_TOCK, BOWED, KETTLE, WALTZ_BIT };
				return gIsBox ? BOX_SOUNDS[kind] : GARDEN_SOUNDS[kind];
			}
			inline bool isRare(int kind)  { return kind == 8; }

			// How far it swings. What's heavy hardly moves
			float getSwing(int kind)
			{
				static const float GARDEN_SWING[snowzone::NUM_DECORS] = { 0.020f, 0.032f, 0.018f, 0.040f, 0.014f, 0.010f, 0.012f, 0.022f, 0.0f };
				static const float BOX_SWING[snowzone::NUM_DECORS] = { 0.004f, 0.006f, 0.0f, 0.020f, 0.016f, 0.026f, 0.014f, 0.008f, 0.010f };
				return gIsBox ? BOX_SWING[kind] : GARDEN_SWING[kind];
			}
		}

		void clear()
		{
			gIsActive = false;
			gFlying.clear();
			gPlayers.clear();
		}

		void prepare(const Act& act)
		{
			clear();
			if (!snowzone::isTune(act.mSnow) || act.mLoopWidth != 0)
				return;
			gIsActive = true;
			gIsBox = (act.mSnow == Act::Snow::BOX);
			gPlayers.resize(act.mDecors.size());
			gWasInAir = false;
			gLastKey = -1;
			gScale = 0;
			paintNotes(gIsBox);
			const int set = gIsBox ? 1 : 0;
			if (!gStarted[set])
			{
				gStarted[set] = true;
				s32 priority = 0x30;
				svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
				priority = std::min(priority + 2, (s32)0x3f);
				Thread thread = threadCreate(threadFunc, (void*)(size_t)set, 0x10000, priority, 1, true);
				if (nullptr == thread)
					thread = threadCreate(threadFunc, (void*)(size_t)set, 0x10000, priority, -2, true);
				if (nullptr == thread)
					threadFunc((void*)(size_t)set);
			}
		}

		void playKey(int key, float volume, float x, float y)
		{
			play(KEYS + key, volume);
			if (x >= 0.0f)
				addNote(x, y, 0);
		}
		void playCrash(float x, float y)
		{
			play(gIsBox ? (int)PIPES : (int)BELLS, 0.5f);
			for (int k = 0; k < 4; ++k)
				addNote(x + (float)(k * 18 - 27), y - (float)((k * 7) % 12), k * 3);
		}
		void playThump(float volume)	{ play(gIsBox ? (int)KETTLE : (int)THUMP, volume); }
		void playToot()					{ play(gIsBox ? (int)PIPES_LOW : (int)TOOT, 0.35f); }

		void update(const Act& act)
		{
			if (!gIsActive || gPlayers.size() != act.mDecors.size())
				return;
			EmulatorInterface& emulatorInterface = emu();
			if ((int8)emulatorInterface.readMemory8(0xfffff711) <= 0 || emulatorInterface.readMemory8(0xfffff63a) != 0)
				return;
			++gFrames;
			for (size_t k = 0; k < gFlying.size(); )
			{
				Flying& flying = gFlying[k];
				if (flying.mDelay > 0)
				{
					--flying.mDelay;
				}
				else if (++flying.mAge >= LIFE)
				{
					gFlying.erase(gFlying.begin() + k);
					continue;
				}
				++k;
			}

			const int x = (int16)emulatorInterface.readMemory16(0xffffb010);
			const int y = (int16)emulatorInterface.readMemory16(0xffffb014);
			const int speedX = (int16)emulatorInterface.readMemory16(0xffffb018);
			const int speedY = (int16)emulatorInterface.readMemory16(0xffffb01a);
			const uint8 status = emulatorInterface.readMemory8(0xffffb02a);
			const bool isAlive = (emulatorInterface.readMemory8(0xffffb005) < 6);

			// The ground is a keyboard
			const bool isInAir = (status & 0x02) != 0;
			if (isAlive && gWasInAir && !isInAir && gFallSpeed > 0x180)
			{
				const float volume = clamp(0.22f + (float)gFallSpeed / 9000.0f, 0.25f, 0.5f);
				if ((status & 0x08) != 0)
				{
					// On top of something, and that's a drum most of the time
					play(gIsBox ? (int)KETTLE : (int)THUMP, volume);
				}
				else
				{
					const int key = tunezone::getKey(std::max(x, 0));
					play(KEYS + key, volume);
					// All seven of them, one after the other: whoever can do that has earned a little concert
					gScale = (key == 0) ? 1 : (gScale > 0 && key == gLastKey + 1) ? (gScale + 1) : (gScale > 0 && key == gLastKey) ? gScale : 0;
					gLastKey = key;
					if (gScale == 7)
					{
						gScale = 0;
						play(gIsBox ? (int)BOX_SOLO : (int)SOLO, 0.6f);
						for (int i = 0; i < 18; ++i)
							addNote((float)(x - 80 + (i * 53) % 160), (float)(y - 10 - (i * 29) % 70), i * 4);
						emulatorInterface.writeMemory16(0xfffffe20, (uint16)std::min(emulatorInterface.readMemory16(0xfffffe20) + 50, 999));
						emulatorInterface.writeMemory8(0xfffffe1d, emulatorInterface.readMemory8(0xfffffe1d) | 0x80);
						AudioOut::instance().playAudioDirect(0xb3, AudioOut::SoundRegType::SOUND);
						RMX_LOG_INFO("Act Machine: a perfect scale");
					}
				}
				addNote((float)x + (float)((gFrames & 1) ? 6 : -6), (float)(y + 4), 0);
			}
			gWasInAir = isInAir;
			gFallSpeed = isInAir ? speedY : 0;

			// Whoever runs past the instruments sets them in motion
			for (size_t k = 0; k < act.mDecors.size(); ++k)
			{
				const madeact::Decor& decor = act.mDecors[k];
				if (decor.mX > x + 600)
					break;
				if (decor.mX < x - 600)
					continue;
				Player& player = gPlayers[k];
				player.mSpeed += -player.mAngle * 0.030f - player.mSpeed * 0.055f;
				player.mAngle += player.mSpeed;
				if (player.mRest > 0)
					--player.mRest;
				const int kind = decor.mKind;
				const bool isNear = isAlive && std::abs(decor.mX - x) < 18 && y > decor.mY - 90 && y < decor.mY + 8;
				const int sound = getSound(kind);
				if (isNear && std::abs(speedX) > 0x100 && player.mRest == 0)
				{
					player.mSpeed += getSwing(kind) * ((speedX > 0) ? 1.0f : -1.0f) * clamp((float)std::abs(speedX) / 1536.0f, 0.5f, 1.4f);
					player.mRest = (sound >= 0) ? 100 : 40;
					player.mWaited = 0;
					if (sound >= 0)
					{
						play(sound, 0.34f);
						for (int i = 0; i < 2; ++i)
							addNote((float)(decor.mX - 10 + i * 20), (float)(decor.mY - 44 - i * 8), i * 8);
					}
				}
				else if (isRare(kind) && isAlive && std::abs(decor.mX - x) < 56 && std::abs(y - decor.mY) < 60 && speedX == 0 && !isInAir)
				{
					// For those who take the time to listen
					if (++player.mWaited == 90)
					{
						play(gIsBox ? (int)BOX_SOLO : (int)SOLO, 0.5f);
						player.mRest = 200;
						for (int i = 0; i < 7; ++i)
							addNote((float)(decor.mX - 8 + (i * 13) % 24), (float)(decor.mY - 26 - (i % 3) * 6), i * (gIsBox ? 15 : 9));
					}
				}
				else if (isRare(kind))
				{
					player.mWaited = 0;
				}
			}
		}

		Pose getPose(size_t decor)
		{
			Pose pose;
			if (!gIsActive || decor >= gPlayers.size())
				return pose;
			const Player& player = gPlayers[decor];
			pose.mAngle = player.mAngle;
			if (player.mWaited >= 90 && player.mWaited < 210)
			{
				// Playing with all its heart
				const float beat = std::fabs(std::sin((float)(player.mWaited - 90) * 0.17f));
				pose.mScale = Vec2f(1.0f + beat * 0.06f, 1.0f + (1.0f - beat) * 0.08f);
			}
			return pose;
		}

		void draw(int cameraX, int cameraY)
		{
			if (!gIsActive)
				return;
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			for (const Flying& flying : gFlying)
			{
				if (flying.mDelay > 0)
					continue;
				const float age = (float)flying.mAge;
				const Vec2i place(roundToInt(flying.mX + std::sin(age * 0.13f + flying.mX) * 5.0f) - cameraX, roundToInt(flying.mY - age * 0.75f) - cameraY);
				if (place.x < -20 || place.x > 440 || place.y < -10 || place.y > 260)
					continue;
				spriteManager.drawCustomSprite(gNoteKeys[flying.mKind], place, 0, 0x40, 0xa000, Color(1.0f, 1.0f, 1.0f, saturate((float)(LIFE - flying.mAge) / 18.0f)));
			}
		}
	}
}

#endif
