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


namespace n3ds
{
	namespace gearsounds
	{
		namespace
		{
			struct Note
			{
				uint8 mKey = 0;				// As on a keyboard: 69 is the A with 440 Hz; 0 ends the list
				uint16 mStart = 0;			// In milliseconds
				uint16 mLength = 0;
				int8 mGlide = 0;			// How many keys it goes up or down on its way
			};
			const int MAX_NOTES = 6;

			const Note NOTES[(int)Sound::_NUM][MAX_NOTES] =
			{
				{ { 79, 0, 70, 0 }, { 84, 55, 70, 0 }, { 91, 110, 160, 0 } },									// OPEN
				{ { 91, 0, 60, 0 }, { 84, 50, 60, 0 }, { 79, 100, 120, 0 } },									// CLOSE
				{ { 96, 0, 45, 3 } },																		// TAP
				{ { 72, 0, 90, 12 }, { 84, 90, 70, 0 }, { 88, 150, 70, 0 }, { 91, 210, 70, 0 }, { 96, 270, 260, 0 } },	// POWER_ON
				{ { 91, 0, 80, 0 }, { 84, 70, 80, 0 }, { 79, 140, 220, -12 } },									// POWER_OFF
				{ { 64, 0, 70, 0 }, { 63, 95, 130, 0 } },														// REFUSED
				{ { 88, 0, 55, 0 }, { 95, 45, 110, 5 } },														// SEND
				{ { 76, 0, 70, 7 }, { 83, 65, 70, 5 }, { 88, 130, 240, 12 } },									// TAKE_OFF
				{ { 95, 0, 70, 0 }, { 100, 75, 70, 0 }, { 95, 150, 70, 0 }, { 103, 225, 220, 0 } },				// MESSAGE
				{ { 84, 0, 80, 0 }, { 88, 80, 80, 0 }, { 91, 160, 80, 0 }, { 96, 240, 80, 0 }, { 100, 320, 80, 0 }, { 103, 400, 300, 0 } },	// GIFT
				{ { 91, 0, 80, 0 }, { 96, 80, 80, 0 }, { 100, 160, 240, 0 } },									// ARRIVED
				{ { 98, 0, 60, 0 }, { 103, 90, 200, 0 } }														// FRIEND
			};

			AudioBuffer* gBuffers[(int)Sound::_NUM] = {};		// They stay: they might still be playing

			AudioBuffer* makeSound(const Note* notes)
			{
				const int frequency = std::max(FTX::Audio->getOutputFrequency(), 8000);
				const int ECHO = frequency * 70 / 1000;
				int length = 0;
				for (int k = 0; k < MAX_NOTES && notes[k].mKey != 0; ++k)
					length = std::max(length, (int)(notes[k].mStart + notes[k].mLength) * (frequency / 100) / 10);
				length += ECHO * 2;

				std::vector<float> samples((size_t)length, 0.0f);
				for (int k = 0; k < MAX_NOTES && notes[k].mKey != 0; ++k)
				{
					const Note& note = notes[k];
					const int start = (int)note.mStart * (frequency / 100) / 10;
					const int count = (int)note.mLength * (frequency / 100) / 10;
					const float base = 440.0f * std::pow(2.0f, ((float)note.mKey - 69.0f) / 12.0f) / (float)frequency;
					const float glide = std::pow(2.0f, (float)note.mGlide / 12.0f / (float)std::max(count, 1));
					float phase = 0.0f;
					float step = base;
					for (int i = 0; i < count; ++i)
					{
						// Between a sine and a square wave: like a small speaker
						phase += step;
						phase -= std::floor(phase);
						step *= glide;
						const float sine = std::sin(phase * 6.2831853f);
						const float wave = clamp(sine * 1.8f, -1.0f, 1.0f) * 0.6f + sine * 0.4f;
						const float attack = std::min((float)i / ((float)frequency * 0.002f), 1.0f);
						const float left = (float)(count - i) / (float)count;
						samples[(size_t)(start + i)] += wave * attack * left * std::sqrt(left) * 0.30f;
					}
				}

				// A short echo, on the other side each time
				std::vector<short> output[2] = { std::vector<short>((size_t)length), std::vector<short>((size_t)length) };
				for (int i = 0; i < length; ++i)
				{
					const float direct = samples[(size_t)i];
					const float first = (i >= ECHO) ? samples[(size_t)(i - ECHO)] : 0.0f;
					const float second = (i >= ECHO * 2) ? samples[(size_t)(i - ECHO * 2)] : 0.0f;
					output[0][(size_t)i] = (short)(clamp(direct + first * 0.25f + second * 0.03f, -1.0f, 1.0f) * 32000.0f);
					output[1][(size_t)i] = (short)(clamp(direct + first * 0.06f + second * 0.12f, -1.0f, 1.0f) * 32000.0f);
				}
				AudioBuffer* buffer = new AudioBuffer();
				buffer->clear(frequency, 2);
				short* data[2] = { output[0].data(), output[1].data() };
				buffer->addData(data, length, frequency, 2);
				buffer->setCompleted();
				return buffer;
			}
		}

		void play(Sound sound)
		{
			AudioBuffer*& buffer = gBuffers[(int)sound];
			if (nullptr == buffer)
				buffer = makeSound(NOTES[(int)sound]);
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
