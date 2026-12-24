/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Sonic Gear's sounds (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/audio/AudioOut.h"

#include <3ds.h>
#include <atomic>


namespace n3ds
{
	namespace gearsounds
	{
		namespace
		{
			// A soft glass bell, struck once
			struct Note
			{
				uint8 mKey = 0;				// As on a keyboard: 69 is the A with 440 Hz; 0 ends the list
				uint16 mStart = 0;			// In milliseconds
				uint16 mRing = 0;			// How long it takes to fade away
				int8 mSlide = 0;			// Starts this many keys away and quickly slides to its own
				uint8 mVolume = 0;			// In percent
				uint8 mGlass = 0;			// How bright it's struck, in percent
				int8 mSide = 0;				// -100 is left, 100 is right
			};
			struct Recipe
			{
				uint8 mRoom = 0;			// How much of the reverb, in percent
				Note mNotes[8];
			};

			// All of them from the same five notes, so they fit together when they overlap
			const Recipe RECIPES[(int)Sound::_NUM] =
			{
				/* OPEN */		{ 34, { { 64, 0, 420, 0, 45, 20, 0 }, { 76, 0, 260, -5, 70, 50, -40 }, { 83, 70, 300, 0, 75, 55, 10 }, { 88, 140, 480, 0, 80, 60, 45 } } },
				/* CLOSE */		{ 28, { { 88, 0, 200, 0, 65, 45, 40 }, { 83, 65, 220, 0, 65, 40, 0 }, { 76, 130, 360, 0, 70, 35, -40 } } },
				/* TAP */		{ 16, { { 88, 0, 90, 7, 75, 45, 0 }, { 76, 0, 60, 0, 40, 20, 0 } } },
				/* POWER_ON */	{ 42, { { 52, 0, 900, -12, 60, 25, 0 }, { 64, 40, 300, 0, 55, 40, -60 }, { 71, 120, 320, 0, 60, 45, -25 }, { 76, 200, 340, 0, 65, 50, 0 },
									{ 83, 280, 380, 0, 70, 55, 25 }, { 88, 360, 800, 0, 75, 65, 60 }, { 92, 360, 800, 0, 45, 50, -60 } } },
				/* POWER_OFF */	{ 36, { { 88, 0, 260, 0, 60, 45, 40 }, { 80, 80, 280, 0, 60, 40, 10 }, { 76, 160, 300, 0, 60, 35, -20 }, { 64, 260, 620, 7, 75, 25, 0 } } },
				/* REFUSED */	{ 18, { { 59, 0, 130, 0, 90, 40, 0 }, { 60, 0, 110, 0, 40, 20, 0 }, { 55, 120, 240, 0, 95, 40, 0 }, { 56, 120, 200, 0, 40, 20, 0 } } },
				/* SEND */		{ 30, { { 83, 0, 140, 0, 70, 50, -50 }, { 90, 70, 380, -4, 80, 60, 50 } } },
				/* TAKE_OFF */	{ 40, { { 64, 0, 260, -7, 65, 35, -80 }, { 71, 90, 260, -5, 65, 40, -40 }, { 76, 180, 260, -5, 70, 45, 0 }, { 83, 270, 300, -5, 70, 55, 40 }, { 88, 360, 640, -7, 75, 60, 80 } } },
				/* MESSAGE */	{ 38, { { 90, 0, 220, 0, 75, 60, -45 }, { 83, 100, 220, 0, 70, 50, 0 }, { 95, 210, 620, 0, 80, 65, 45 }, { 83, 210, 520, 0, 40, 30, -20 } } },
				/* GIFT */		{ 44, { { 64, 0, 700, 0, 55, 25, 0 }, { 76, 0, 260, 0, 65, 50, -60 }, { 80, 85, 260, 0, 65, 50, -30 }, { 83, 170, 280, 0, 70, 55, 0 },
									{ 88, 255, 320, 0, 75, 60, 30 }, { 92, 380, 900, 0, 70, 65, 60 }, { 95, 380, 900, 0, 60, 60, -60 } } },
				/* ARRIVED */	{ 38, { { 76, 0, 240, 0, 70, 50, -30 }, { 83, 90, 260, 0, 70, 55, 10 }, { 92, 180, 640, 0, 80, 60, 40 } } },
				/* FRIEND */	{ 42, { { 95, 0, 300, 0, 70, 60, -50 }, { 88, 130, 700, 0, 70, 50, 50 }, { 100, 130, 500, 0, 30, 40, 0 } } }
			};

			std::atomic<AudioBuffer*> gBuffers[(int)Sound::_NUM] = {};		// They stay: they might still be playing
			bool gStarted = false;
			int gWaiting = -1;				// Asked for before it was made
			float gWaitingTime = 0.0f;

			// std::sin would take too long for that many samples; "phase" goes from 0 to 1 for a whole wave
			float fastSine(float phase)
			{
				static float table[1025];
				if (table[256] == 0.0f)
				{
					for (int i = 0; i <= 1024; ++i)
						table[i] = std::sin((float)i * 6.2831853f / 1024.0f);
				}
				const float position = (phase + 8.0f) * 1024.0f;		// Never negative that way
				const int index = (int)position;
				const float part = position - (float)index;
				return table[index & 1023] * (1.0f - part) + table[(index & 1023) + 1] * part;
			}

			void strike(std::vector<float>* sides, const Note& note, int frequency)
			{
				const int start = (int)note.mStart * frequency / 1000;
				const int count = (int)note.mRing * frequency / 1000;
				const float target = 440.0f * std::pow(2.0f, ((float)note.mKey - 69.0f) / 12.0f) / (float)frequency;
				const float volume = (float)note.mVolume / 100.0f;
				const float right = (float)(note.mSide + 100) / 200.0f;
				const float volumes[2] = { std::sqrt(1.0f - right * 0.8f - 0.1f) * volume, std::sqrt(right * 0.8f + 0.1f) * volume };

				// Everything fades by the same share with each sample; the glass a lot quicker than the tone
				const float fade = std::pow(0.004f, 1.0f / (float)count);
				const float glassFade = std::pow(0.02f, 1.0f / ((float)count * 0.4f));
				const float slideFade = std::pow(0.01f, 1.0f / ((float)frequency * 0.045f));
				const int attack = frequency * 3 / 1000;
				const int release = frequency * 10 / 1000;

				float level = 1.0f;
				float glass = (float)note.mGlass / 100.0f * 0.30f;
				float slide = target * (std::pow(2.0f, (float)note.mSlide / 12.0f) - 1.0f);
				float phase = 0.0f;
				float glassPhase = 0.0f;
				float shimmerPhase = 0.0f;
				for (int i = 0; i < count; ++i)
				{
					const float step = target + slide;
					phase += step;
					phase -= (float)(int)phase;
					glassPhase += step * 3.0f;
					glassPhase -= (float)(int)glassPhase;
					shimmerPhase += step * 1.004f;		// A second one, slightly out of tune: makes it shimmer
					shimmerPhase -= (float)(int)shimmerPhase;

					const float bell = fastSine(phase + fastSine(glassPhase) * glass);
					const float shimmer = fastSine(shimmerPhase);
					const float edge = std::min(std::min((float)i / (float)attack, (float)(count - i) / (float)release), 1.0f);
					const float now = level * edge;
					sides[0][(size_t)(start + i)] += (bell * 0.8f + shimmer * 0.2f) * now * volumes[0];
					sides[1][(size_t)(start + i)] += (bell * 0.8f - shimmer * 0.2f) * now * volumes[1];
					level *= fade;
					glass *= glassFade;
					slide *= slideFade;
				}
			}

			// A small, shiny room: echoes that feed each other (four combs), smeared by two all-passes; it loses the highs first
			void addRoom(std::vector<float>* sides, float amount, int frequency)
			{
				static const float COMBS[4] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f };
				static const float PASSES[2] = { 0.0050f, 0.0017f };
				const int length = (int)sides[0].size();
				const std::vector<float> dry[2] = { sides[0], sides[1] };
				for (int side = 0; side < 2; ++side)
				{
					const float spread = (side == 0) ? 1.0f : 1.031f;
					std::vector<float> room((size_t)length, 0.0f);
					for (float seconds : COMBS)
					{
						const int size = (int)(seconds * spread * (float)frequency);
						std::vector<float> line((size_t)size, 0.0f);
						int position = 0;
						float soft = 0.0f;
						for (int i = 0; i < length; ++i)
						{
							const float input = dry[side][(size_t)i] * 0.7f + dry[1 - side][(size_t)i] * 0.3f;
							const float output = line[(size_t)position];
							soft += (output - soft) * 0.70f;
							line[(size_t)position] = input + soft * 0.72f;
							room[(size_t)i] += output;
							if (++position == size)
								position = 0;
						}
					}
					for (float seconds : PASSES)
					{
						const int size = (int)(seconds * spread * (float)frequency);
						std::vector<float> line((size_t)size, 0.0f);
						int position = 0;
						for (int i = 0; i < length; ++i)
						{
							const float delayed = line[(size_t)position];
							const float input = room[(size_t)i] + delayed * 0.5f;
							line[(size_t)position] = input;
							room[(size_t)i] = delayed - input * 0.5f;
							if (++position == size)
								position = 0;
						}
					}
					for (int i = 0; i < length; ++i)
						sides[side][(size_t)i] = dry[side][(size_t)i] + room[(size_t)i] * amount * 0.5f;
				}
			}

			AudioBuffer* makeSound(const Recipe& recipe)
			{
				// Nothing in there is high enough to need the full rate
				int frequency = std::max(FTX::Audio->getOutputFrequency(), 8000);
				if (frequency > 40000)
					frequency /= 2;

				int length = 0;
				for (const Note& note : recipe.mNotes)
				{
					if (note.mKey != 0)
						length = std::max(length, (int)(note.mStart + note.mRing) * frequency / 1000);
				}
				const int tail = frequency * (200 + recipe.mRoom * 10) / 1000;
				length += tail;

				std::vector<float> sides[2] = { std::vector<float>((size_t)length, 0.0f), std::vector<float>((size_t)length, 0.0f) };
				for (const Note& note : recipe.mNotes)
				{
					if (note.mKey != 0)
						strike(sides, note, frequency);
				}
				addRoom(sides, (float)recipe.mRoom / 100.0f, frequency);

				// All of them about as loud, and no click where the room ends
				float peak = 0.01f;
				for (int side = 0; side < 2; ++side)
				{
					for (float value : sides[side])
						peak = std::max(peak, std::fabs(value));
				}
				std::vector<short> output[2] = { std::vector<short>((size_t)length), std::vector<short>((size_t)length) };
				for (int side = 0; side < 2; ++side)
				{
					for (int i = 0; i < length; ++i)
					{
						const float end = std::min((float)(length - i) * 2.0f / (float)tail, 1.0f);
						output[side][(size_t)i] = (short)(sides[side][(size_t)i] / peak * end * 14000.0f);
					}
				}
				AudioBuffer* buffer = new AudioBuffer();
				buffer->clear(frequency, 2);
				short* data[2] = { output[0].data(), output[1].data() };
				buffer->addData(data, length, frequency, 2);
				buffer->setCompleted();
				return buffer;
			}

			void threadFunc(void*)
			{
				const u64 start = osGetTime();
				size_t memory = 0;
				for (int k = 0; k < (int)Sound::_NUM; ++k)
				{
					AudioBuffer* buffer = makeSound(RECIPES[k]);
					memory += buffer->getMemoryUsage();
					gBuffers[k].store(buffer);
				}
				RMX_LOG_INFO("Gear: made its sounds in " << (uint32)(osGetTime() - start) << " ms, " << (uint32)(memory / 1024) << " KB");
			}
		}

		void update(float timeElapsed)
		{
			if (!gStarted)
			{
				// It takes a moment, so not while the game waits for it
				gStarted = true;
				s32 priority = 0x30;
				svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
				priority = std::min(priority + 2, (s32)0x3f);
				Thread thread = threadCreate(threadFunc, nullptr, 0x8000, priority, 1, true);
				if (nullptr == thread)
					thread = threadCreate(threadFunc, nullptr, 0x8000, priority, -2, true);
				if (nullptr == thread)
					threadFunc(nullptr);
			}

			if (gWaiting >= 0)
			{
				gWaitingTime += timeElapsed;
				if (nullptr != gBuffers[gWaiting].load())
					play((Sound)gWaiting);
				else if (gWaitingTime > 0.3f)
					gWaiting = -1;		// Too late to still fit
			}
		}

		void play(Sound sound)
		{
			AudioBuffer* buffer = gBuffers[(int)sound].load();
			if (nullptr == buffer)
			{
				gWaiting = (int)sound;
				gWaitingTime = 0.0f;
				return;
			}
			gWaiting = -1;

			rmx::AudioManager::PlaybackOptions options;
			options.mAudioBuffer = buffer;
			options.mVolume = 0.7f;
			options.mAudioMixerId = (int)AudioOutBase::AudioMixerId::MENU_SOUND;
			AudioReference reference;
			FTX::Audio->addSound(options, reference);
		}
	}
}

#endif
