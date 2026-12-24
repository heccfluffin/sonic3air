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
			// A soft glass bell, struck once; or, with "mSweep", a pure tone that swoops up or down all the way
			struct Note
			{
				uint8 mKey = 0;				// As on a keyboard: 69 is the A with 440 Hz; 0 ends the list
				uint16 mStart = 0;			// In milliseconds
				uint16 mRing = 0;			// How long it takes to fade away
				int8 mSlide = 0;			// Starts this many keys away and quickly slides to its own
				uint8 mVolume = 0;			// In percent
				uint8 mGlass = 0;			// How bright it's struck, in percent
				int8 mSide = 0;				// -100 is left, 100 is right
				int8 mSweep = 0;			// How many keys it swoops up or down until its end
			};
			struct Recipe
			{
				uint8 mRoom = 0;			// How much of the reverb, in percent
				uint8 mEchoTime = 0;		// In milliseconds; 0 for no echo
				uint8 mEcho = 0;			// How loud each repeat still is, in percent
				Note mNotes[12];
			};

			// All in E major, so they fit together when they overlap
			const Recipe RECIPES[(int)Sound::_NUM] =
			{
				/* OPEN */		{ 26, 130, 36, { { 50, 0, 190, 0, 55, 0, 0, 38 }, { 88, 70, 240, 0, 50, 45, -50 }, { 92, 100, 240, 0, 50, 45, -25 }, { 95, 130, 260, 0, 55, 50, 0 },
									{ 97, 160, 260, 0, 55, 50, 25 }, { 100, 190, 420, 0, 65, 50, 50 } } },
				/* CLOSE */		{ 22, 120, 30, { { 100, 0, 180, 0, 50, 45, 50 }, { 95, 32, 200, 0, 50, 45, 25 }, { 92, 64, 200, 0, 50, 40, -10 }, { 88, 96, 300, 0, 60, 40, -40 },
									{ 83, 60, 210, 0, 55, 0, 0, -36 } } },
				/* TAP */		{ 10, 0, 0, { { 56, 0, 125, 0, 85, 0, 0, 34 }, { 100, 80, 110, 0, 22, 40, 0 } } },
				/* POWER_ON */	{ 34, 170, 38, { { 40, 0, 430, 0, 70, 0, 0, 48 }, { 76, 240, 240, 0, 40, 40, -70 }, { 80, 275, 240, 0, 42, 40, -45 }, { 83, 310, 240, 0, 45, 45, -20 }, { 88, 345, 260, 0, 48, 45, 5 },
									{ 92, 380, 260, 0, 50, 50, 30 }, { 95, 415, 280, 0, 52, 50, 55 }, { 100, 450, 700, 0, 60, 50, 0 }, { 88, 450, 700, 0, 45, 35, -50 }, { 92, 450, 700, 0, 40, 35, 50 } } },
				/* POWER_OFF */	{ 28, 150, 28, { { 95, 0, 200, 0, 50, 45, 45 }, { 92, 40, 200, 0, 50, 45, 20 }, { 88, 80, 240, 0, 55, 40, -10 }, { 88, 110, 430, 0, 65, 0, 0, -50 } } },
				/* REFUSED */	{ 12, 0, 0, { { 59, 0, 110, 0, 90, 45, 0 }, { 60, 0, 90, 0, 40, 20, 0 }, { 56, 110, 230, 0, 95, 45, 0, -7 }, { 57, 110, 180, 0, 40, 20, 0 } } },
				/* SEND */		{ 24, 110, 42, { { 60, 0, 150, 0, 60, 0, -50, 36 }, { 95, 95, 200, 0, 60, 50, 0 }, { 100, 130, 340, 0, 65, 55, 50 } } },
				/* TAKE_OFF */	{ 30, 140, 36, { { 45, 0, 620, 0, 65, 0, 0, 46 }, { 83, 150, 220, 0, 35, 40, -80 }, { 88, 210, 220, 0, 40, 45, -45 }, { 92, 270, 220, 0, 42, 45, -10 }, { 95, 330, 240, 0, 45, 50, 25 },
									{ 97, 390, 240, 0, 48, 50, 55 }, { 100, 450, 480, 0, 55, 50, 80 } } },
				/* MESSAGE */	{ 30, 170, 44, { { 90, 0, 220, 0, 65, 55, -50 }, { 95, 45, 240, 0, 65, 55, 0 }, { 102, 90, 460, 0, 65, 50, 50 }, { 83, 0, 380, 0, 45, 25, 0 } } },
				/* GIFT */		{ 36, 190, 42, { { 52, 0, 260, 0, 45, 0, 0, 36 }, { 76, 0, 240, 0, 45, 40, -80 }, { 80, 32, 240, 0, 45, 45, -60 }, { 83, 64, 240, 0, 48, 45, -40 }, { 88, 96, 240, 0, 50, 45, -20 }, { 92, 128, 260, 0, 50, 50, 0 },
									{ 95, 160, 260, 0, 52, 50, 20 }, { 97, 192, 260, 0, 52, 50, 40 }, { 100, 224, 280, 0, 55, 50, 60 }, { 104, 256, 700, 0, 55, 40, 0 }, { 95, 256, 800, 0, 50, 40, -60 }, { 88, 256, 800, 0, 50, 35, 60 } } },
				/* ARRIVED */	{ 28, 150, 40, { { 88, 0, 220, 0, 60, 50, -40 }, { 92, 45, 220, 0, 60, 50, 0 }, { 95, 90, 240, 0, 62, 50, 25 }, { 100, 135, 500, 0, 68, 50, 40 } } },
				/* FRIEND */	{ 34, 230, 46, { { 95, 0, 420, 0, 70, 45, -40 }, { 100, 50, 460, 0, 60, 45, 40 }, { 83, 0, 300, 0, 35, 20, 0 } } }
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
				float glass = (target < 0.12f) ? ((float)note.mGlass / 100.0f * 0.30f) : 0.0f;		// Would be too high for the sampling rate otherwise
				float slide = target * (std::pow(2.0f, (float)note.mSlide / 12.0f) - 1.0f);
				const bool sweeps = (note.mSweep != 0);
				const float sweep = std::pow(2.0f, (float)note.mSweep / 12.0f / (float)count);
				float pitch = target;
				float phase = 0.0f;
				float glassPhase = 0.0f;
				float shimmerPhase = 0.0f;
				for (int i = 0; i < count; ++i)
				{
					const float step = pitch + slide;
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
					pitch *= sweep;
					if (!sweeps)
						level *= fade;
					else if (i > count * 6 / 10)		// At its full volume first, then out softly
						level = (float)(count - i) / ((float)count * 0.4f);
					glass *= glassFade;
					slide *= slideFade;
				}
			}

			// Repeats that get quieter and change sides each time
			void addEcho(std::vector<float>* sides, int delay, float amount)
			{
				for (size_t i = (size_t)delay; i < sides[0].size(); ++i)
				{
					const float left = sides[0][i - (size_t)delay];
					const float right = sides[1][i - (size_t)delay];
					sides[0][i] += (right * 0.8f + left * 0.2f) * amount;
					sides[1][i] += (left * 0.8f + right * 0.2f) * amount;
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
				const int tail = frequency * (150 + recipe.mRoom * 10 + recipe.mEchoTime * 2) / 1000;
				length += tail;

				std::vector<float> sides[2] = { std::vector<float>((size_t)length, 0.0f), std::vector<float>((size_t)length, 0.0f) };
				for (const Note& note : recipe.mNotes)
				{
					if (note.mKey != 0)
						strike(sides, note, frequency);
				}
				if (recipe.mEchoTime != 0)
					addEcho(sides, (int)recipe.mEchoTime * frequency / 1000, (float)recipe.mEcho / 100.0f);
				addRoom(sides, (float)recipe.mRoom / 100.0f, frequency);

				// All of them about as loud, and no click where the room ends
				float peak = 0.01f;
				float loudest = 0.0001f;		// Of all the parts of 1/20 second
				const int part = frequency / 20;
				for (int side = 0; side < 2; ++side)
				{
					float sum = 0.0f;
					for (int i = 0; i < length; ++i)
					{
						const float value = sides[side][(size_t)i];
						peak = std::max(peak, std::fabs(value));
						sum += value * value;
						if ((i + 1) % part == 0)
						{
							loudest = std::max(loudest, sum / (float)part);
							sum = 0.0f;
						}
					}
				}
				const float volume = std::min(14000.0f / peak, 5000.0f / std::sqrt(loudest));
				std::vector<short> output[2] = { std::vector<short>((size_t)length), std::vector<short>((size_t)length) };
				for (int side = 0; side < 2; ++side)
				{
					for (int i = 0; i < length; ++i)
					{
						const float end = std::min((float)(length - i) * 2.0f / (float)tail, 1.0f);
						output[side][(size_t)i] = (short)(sides[side][(size_t)i] * volume * end);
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
