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

#include <rmxext_oggvorbis.h>
#include <3ds.h>
#include <atomic>
#include "dialing_ogg.h"		// Embedded by the build (build/_3ds/music/dialing.ogg)


namespace n3ds
{
	namespace gearsounds
	{
		namespace
		{
			// A round little chime, close to a pure tone, that keeps its level for a while and then stops quickly; or, with "mSweep", a tone
			// that swoops up or down all the way. They come out a bit like from an old handheld, with only a touch of its shine on top.
			struct Note
			{
				uint8 mKey = 0;				// As on a keyboard: 69 is the A with 440 Hz; 0 ends the list
				uint16 mStart = 0;			// In milliseconds
				uint16 mRing = 0;			// How long it takes to fade away
				int8 mSlide = 0;			// Starts this many keys away and quickly slides to its own
				uint8 mVolume = 0;			// In percent
				uint8 mGlass = 0;			// How much overtones it has, in percent
				int8 mSide = 0;				// -100 is left, 100 is right
				int8 mSweep = 0;			// How many keys it swoops up or down until its end
			};
			struct Recipe
			{
				uint8 mRoom = 0;			// How much of the reverb, in percent
				uint8 mEchoTime = 0;		// In milliseconds * 2; 0 for no echo
				uint8 mEcho = 0;			// How loud each repeat still is, in percent
				Note mNotes[12];
			};

			// All in E major, so they fit together when they overlap. In the middle mostly: higher up, the 3DS's small speakers get
			// sharp, and lower down they hardly play anything
			const Recipe RECIPES[(int)Sound::_NUM] =
			{
				/* OPEN      */	{ 14, 120, 20, { { 40, 0, 240, 0, 62, 0, 0, 46 }, { 76, 95, 170, 0, 40, 45, -70 }, { 80, 115, 170, 0, 40, 45, -46 }, { 83, 135, 170, 0, 40, 45, -23 }, { 85, 155, 170, 0, 40, 45, 0 }, { 88, 175, 170, 0, 40, 45, 23 },
									{ 92, 195, 170, 0, 40, 45, 46 }, { 95, 215, 170, 0, 40, 45, 70 }, { 88, 235, 300, 0, 52, 50, 0 }, { 76, 235, 300, 0, 40, 40, 0 } } },
				/* CLOSE     */	{ 12, 110, 16, { { 92, 0, 150, 0, 44, 45, -70 }, { 88, 22, 150, 0, 44, 45, -35 }, { 83, 44, 150, 0, 44, 45, 0 }, { 80, 66, 150, 0, 44, 45, 35 }, { 76, 88, 150, 0, 44, 45, 70 }, { 84, 50, 230, 0, 62, 0, 0, -46 } } },
				/* TAP       */	{ 0, 0, 0, { { 38, 0, 240, 0, 95, 0, 0, 50 } } },
				/* POWER_ON  */	{ 16, 125, 22, { { 33, 0, 430, 0, 75, 0, 0, 57 }, { 76, 250, 190, 0, 38, 45, -70 }, { 80, 278, 190, 0, 38, 45, -46 }, { 83, 306, 190, 0, 38, 45, -23 }, { 88, 334, 190, 0, 38, 45, 0 }, { 92, 362, 190, 0, 38, 45, 23 },
									{ 95, 390, 190, 0, 38, 45, 46 }, { 100, 418, 190, 0, 38, 45, 70 }, { 76, 446, 420, 0, 48, 50, -40 }, { 76, 446, 420, 0, 48, 55, 40 }, { 83, 446, 420, 0, 36, 40, 0 } } },
				/* POWER_OFF */	{ 12, 115, 14, { { 83, 0, 170, 0, 44, 45, -70 }, { 80, 40, 170, 0, 44, 45, 0 }, { 76, 80, 170, 0, 44, 45, 70 }, { 86, 100, 400, 0, 80, 0, 0, -55 } } },
				/* REFUSED   */	{ 5, 0, 0, { { 64, 0, 95, 0, 90, 90, 0 }, { 65, 0, 95, 0, 55, 60, 0 }, { 64, 120, 200, 0, 95, 90, 0, -4 }, { 65, 120, 200, 0, 55, 60, 0, -4 } } },
				/* SEND      */	{ 14, 115, 22, { { 45, 0, 190, 0, 70, 0, -40, 46 }, { 83, 115, 200, 0, 46, 45, -60 }, { 88, 133, 200, 0, 46, 45, -30 }, { 92, 151, 200, 0, 46, 45, 0 }, { 95, 169, 200, 0, 46, 45, 30 }, { 100, 187, 200, 0, 46, 45, 60 } } },
				/* TAKE_OFF  */	{ 16, 120, 20, { { 38, 0, 620, 0, 78, 0, 0, 52 }, { 76, 150, 190, 0, 38, 45, -80 }, { 80, 202, 190, 0, 38, 45, -57 }, { 83, 254, 190, 0, 38, 45, -34 }, { 85, 306, 190, 0, 38, 45, -11 }, { 88, 358, 190, 0, 38, 45, 11 },
									{ 92, 410, 190, 0, 38, 45, 34 }, { 95, 462, 190, 0, 38, 45, 57 }, { 100, 514, 190, 0, 38, 45, 80 } } },
				/* MESSAGE   */	{ 14, 125, 24, { { 83, 0, 230, 0, 60, 80, -30 }, { 78, 60, 230, 0, 56, 70, 20 }, { 83, 120, 330, 0, 62, 75, 0 }, { 71, 0, 300, 0, 40, 50, 0 } } },
				/* GIFT      */	{ 16, 130, 24, { { 76, 0, 190, 0, 40, 55, -80 }, { 80, 26, 190, 0, 40, 55, -60 }, { 83, 52, 190, 0, 40, 55, -40 }, { 76, 78, 190, 0, 40, 55, -20 }, { 80, 104, 190, 0, 40, 55, 0 }, { 83, 130, 190, 0, 40, 55, 20 },
									{ 88, 156, 190, 0, 40, 55, 40 }, { 92, 182, 190, 0, 40, 55, 60 }, { 95, 208, 190, 0, 40, 55, 80 }, { 88, 234, 430, 0, 44, 50, 0 }, { 76, 234, 430, 0, 48, 65, -40 }, { 76, 234, 430, 0, 44, 60, 40 } } },
				/* ARRIVED   */	{ 14, 125, 22, { { 80, 0, 190, 0, 54, 55, -50 }, { 83, 36, 190, 0, 54, 55, -16 }, { 88, 72, 190, 0, 54, 55, 16 }, { 92, 108, 190, 0, 54, 55, 50 }, { 88, 144, 330, 0, 58, 60, 0 }, { 76, 144, 330, 0, 42, 50, 0 } } },
				/* FRIEND    */	{ 14, 130, 26, { { 76, 0, 170, 0, 58, 75, -30 }, { 83, 70, 170, 0, 56, 70, 30 }, { 76, 140, 170, 0, 52, 70, -30 }, { 88, 210, 330, 0, 60, 70, 0 }, { 76, 0, 300, 0, 36, 50, 0 } } },
				/* PAGE      */	{ 8, 0, 0, { { 52, 0, 110, 0, 55, 0, 0, 36 }, { 76, 60, 130, 0, 50, 60, -20 }, { 83, 85, 190, 0, 54, 65, 20 } } },
				/* COUNT     */	{ 8, 0, 0, { { 76, 0, 260, 0, 85, 85, 0 }, { 76, 0, 220, 0, 40, 60, 0 } } },
				/* GO        */	{ 12, 115, 16, { { 76, 0, 560, 0, 75, 85, 0 }, { 83, 0, 560, 0, 48, 70, -50 }, { 83, 0, 560, 0, 42, 60, 50 }, { 88, 0, 480, 0, 32, 50, 0 } } },
				/* WIN       */	{ 14, 130, 18, { { 76, 0, 130, 0, 58, 70, -40 }, { 80, 95, 130, 0, 58, 70, -10 }, { 83, 190, 130, 0, 60, 70, 20 }, { 76, 285, 190, 0, 64, 75, 40 }, { 83, 430, 120, 0, 54, 70, 0 }, { 76, 525, 560, 0, 64, 75, 0 },
									{ 80, 525, 560, 0, 44, 60, -60 }, { 83, 525, 560, 0, 44, 60, 60 }, { 83, 540, 260, 0, 26, 40, -70 }, { 88, 570, 260, 0, 26, 40, -23 }, { 92, 600, 260, 0, 26, 40, 23 }, { 95, 630, 260, 0, 26, 40, 70 } } },
				/* LOSE      */	{ 12, 0, 0, { { 71, 0, 190, 0, 66, 75, -20 }, { 70, 190, 190, 0, 66, 75, 0 }, { 69, 380, 190, 0, 66, 75, 20 }, { 68, 570, 620, 0, 72, 80, 0, -3 }, { 56, 570, 620, 0, 46, 60, 0, -3 } } },
				/* SQUEAK    */	{ 5, 0, 0, { { 80, 0, 110, 0, 100, 90, 0, 14 }, { 94, 100, 150, 0, 100, 90, 0, -14 } } },
				/* SQUEAK_ST */	{ 0, 0, 0, { { 82, 0, 55, 0, 95, 90, 0, 10 }, { 92, 50, 60, 0, 95, 90, 0, -8 } } },
				/* AIM       */	{ 10, 0, 0, { { 45, 0, 700, 0, 95, 60, 0, 24 }, { 46, 0, 700, 0, 60, 40, 0, 24 } } },
				/* PRANK     */	{ 8, 0, 0, { { 45, 0, 150, 0, 85, 40, 0, 14 }, { 59, 140, 120, 0, 80, 40, -20, -9 }, { 50, 250, 120, 0, 70, 40, 20, 9 }, { 59, 360, 130, 0, 56, 40, -10, -7 }, { 52, 480, 160, 0, 42, 40, 0, 6 } } },
				/* KICK      */	{ 14, 0, 0, { { 38, 0, 150, 0, 95, 30, 0, -10 }, { 70, 0, 260, 0, 60, 100, -20 }, { 76, 4, 200, 0, 46, 100, 20 }, { 81, 90, 140, 0, 30, 90, -40 }, { 81, 170, 110, 0, 20, 90, 40 } } },
				/* PING      */	{ 20, 125, 30, { { 71, 0, 420, 0, 46, 30, 0 }, { 83, 0, 260, 0, 18, 40, 0 } } },
				/* BLIP      */	{ 4, 0, 0, { { 80, 0, 85, 0, 56, 50, 0, 5 } } },
				/* CATCH     */	{ 14, 125, 22, { { 40, 0, 200, 0, 80, 0, 0, 43 }, { 76, 190, 110, 0, 58, 65, -40 }, { 83, 280, 110, 0, 58, 65, 0 }, { 88, 370, 110, 0, 58, 65, 40 }, { 80, 460, 480, 0, 48, 65, -50 }, { 83, 460, 480, 0, 48, 65, 50 }, { 76, 460, 480, 0, 58, 70, 0 },
									{ 92, 480, 220, 0, 26, 40, -60 }, { 95, 520, 220, 0, 26, 40, 0 }, { 100, 560, 220, 0, 24, 40, 60 } } },
				/* BUY       */	{ 12, 0, 0, { { 50, 0, 90, 0, 80, 20, 0, 12 }, { 83, 70, 130, 0, 58, 90, -30 }, { 88, 130, 420, 0, 62, 95, 20 }, { 95, 134, 300, 0, 28, 80, 50 } } },
				/* RINGING   */	{ 10, 0, 0, { { 69, 0, 640, 0, 46, 20, -20 }, { 71, 0, 640, 0, 46, 20, 20 } } },
				/* PHONE     */	{ 4, 0, 0, { { 52, 0, 60, 0, 90, 60, 0, -12 }, { 76, 45, 45, 0, 40, 90, 0, -8 } } },
				/* CAMERA    */	{ 6, 0, 0, { { 88, 0, 40, 0, 80, 100, -10, -14 }, { 64, 25, 55, 0, 90, 90, 0, -12 }, { 84, 85, 45, 0, 70, 100, 10, -10 }, { 95, 120, 420, 0, 14, 30, 0, 12 } } },
				/* BUZZ      */	{ 4, 0, 0, { { 52, 0, 420, 0, 40, 100, -30, 2 }, { 53, 0, 420, 0, 40, 100, 30, -2 }, { 64, 40, 340, 0, 16, 100, 0, 3 }, { 57, 90, 260, 0, 18, 100, 10, -3 } } },
				/* HONK      */	{ 8, 0, 0, { { 62, 0, 120, 0, 90, 100, -10, 4 }, { 63, 0, 120, 0, 60, 100, 10, 4 }, { 57, 125, 230, 0, 95, 100, -10, -5 }, { 58, 125, 230, 0, 65, 100, 10, -5 }, { 62, 430, 120, 0, 90, 100, -10, 4 }, { 63, 430, 120, 0, 60, 100, 10, 4 }, { 55, 555, 340, 0, 95, 100, -10, -7 }, { 56, 555, 340, 0, 65, 100, 10, -7 } } },
				/* DIALING   */	{ 0, 0, 0, {} }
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
				const float position = (phase + 1.0f) * 1024.0f;		// Never negative that way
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
				const float right = 0.5f + (float)note.mSide / 400.0f;		// Never far from the middle
				const float volumes[2] = { std::sqrt(1.0f - right * 0.8f - 0.1f) * volume, std::sqrt(right * 0.8f + 0.1f) * volume };

				const bool sweeps = (note.mSweep != 0);
				const int hold = count * (sweeps ? 75 : 45) / 100;		// At its full volume first
				const float fade = std::pow(0.012f, 1.0f / (float)(count - hold));
				const float slideFade = std::pow(0.01f, 1.0f / ((float)frequency * 0.045f));
				const int attack = frequency * 6 / 1000;
				const int release = frequency * 20 / 1000;

				// Overtones as in a chime. They take turns in being loud, and that's what makes it glitter. None that's too high for the sampling rate
				static const float TIMES[4] = { 2.0f, 3.0f, 4.0f, 6.0f };
				static const float SHARES[4] = { 0.34f, 0.16f, 0.05f, 0.03f };
				float shares[4];
				for (int k = 0; k < 4; ++k)
					shares[k] = (target * TIMES[k] < 0.40f) ? (SHARES[k] * (float)note.mGlass / 100.0f) : 0.0f;

				float level = 1.0f;
				float slide = target * (std::pow(2.0f, (float)note.mSlide / 12.0f) - 1.0f);
				const float sweep = std::pow(2.0f, (float)note.mSweep / 12.0f / (float)(count * 9 / 10));
				float pitch = target;
				float phase = 0.0f;
				float shimmerPhase = 0.0f;
				float turn = 0.0f;
				const float turnStep = 4.5f / (float)frequency;
				float turns[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				for (int i = 0; i < count; ++i)
				{
					const float step = pitch + slide;
					phase += step;
					phase -= (float)(int)phase;
					shimmerPhase += step * 1.003f;		// A second one, slightly out of tune
					shimmerPhase -= (float)(int)shimmerPhase;
					if (i % 32 == 0)
					{
						for (int k = 0; k < 4; ++k)
							turns[k] = shares[k] * (0.55f + 0.45f * fastSine(turn + (float)k * 0.31f));
					}
					turn += turnStep;
					turn -= (float)(int)turn;

					float tone = fastSine(phase);
					float shimmer = 0.0f;
					if (!sweeps || note.mGlass != 0)
					{
						for (int k = 0; k < 4; ++k)
						{
							if (shares[k] > 0.0f)
								tone += fastSine(phase * TIMES[k]) * turns[k];
						}
						shimmer = fastSine(shimmerPhase) * 0.12f;
					}
					float edge = std::min(std::min((float)i / (float)attack, (float)(count - i) / (float)release), 1.0f);
					edge = edge * edge * (3.0f - 2.0f * edge);		// No corners, they click
					const float now = level * edge * 0.8f;
					sides[0][(size_t)(start + i)] += (tone + shimmer) * now * volumes[0];
					sides[1][(size_t)(start + i)] += (tone - shimmer) * now * volumes[1];
					if (i > count / 10)
						pitch *= sweep;
					if (i >= hold)
						level *= fade;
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
							soft += (output - soft) * 0.45f;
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

			const float GRIT = 0.15f;

			// Takes off the top, gently: half as loud from about 5.5 kHz on, and less and less above that
			void soften(std::vector<float>& side, int frequency)
			{
				const float part = 1.0f - std::exp(-6.2831853f * 5500.0f / (float)frequency);
				float first = 0.0f;
				float second = 0.0f;
				for (float& value : side)
				{
					first += (value - first) * part;
					second += (first - second) * part;
					value = second;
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
				const int tail = frequency * (((recipe.mRoom != 0) ? 150 : 20) + recipe.mRoom * 9 + recipe.mEchoTime * 4) / 1000;
				length += tail;

				std::vector<float> sides[2] = { std::vector<float>((size_t)length, 0.0f), std::vector<float>((size_t)length, 0.0f) };
				for (const Note& note : recipe.mNotes)
				{
					if (note.mKey != 0)
						strike(sides, note, frequency);
				}
				if (recipe.mEchoTime != 0)
					addEcho(sides, (int)recipe.mEchoTime * 2 * frequency / 1000, (float)recipe.mEcho / 100.0f);
				if (recipe.mRoom != 0)
					addRoom(sides, (float)recipe.mRoom / 100.0f, frequency);

				soften(sides[0], frequency);
				soften(sides[1], frequency);

				// All of them about as loud to the ear, which hardly notices the low parts, and no click where the room ends
				const float earPart = 1.0f - std::exp(-6.2831853f * 600.0f / (float)frequency);
				float peak = 0.01f;
				float loudest = 0.0001f;		// Of all the parts of 1/20 second
				const int part = frequency / 20;
				for (int side = 0; side < 2; ++side)
				{
					float sum = 0.0f;
					float low = 0.0f;
					for (int i = 0; i < length; ++i)
					{
						const float value = sides[side][(size_t)i];
						peak = std::max(peak, std::fabs(value));
						low += (value - low) * earPart;
						sum += (value - low) * (value - low);
						if ((i + 1) % part == 0)
						{
							loudest = std::max(loudest, sum / (float)part);
							sum = 0.0f;
						}
					}
				}
				const float volume = std::min(0.85f / peak, 0.20f / std::sqrt(loudest));
				const int held = std::max((frequency + 8000) / 16000, 1);		// Makes it 16 kHz
				const float loudness = 24000.0f;
				std::vector<short> output[2] = { std::vector<short>((size_t)length), std::vector<short>((size_t)length) };
				for (int side = 0; side < 2; ++side)
				{
					float before = 0.0f;
					float now = 0.0f;
					for (int i = 0; i < length; ++i)
					{
						const float end = std::min((float)(length - i) * 2.0f / (float)tail, 1.0f);
						// A bit of grit, like from an old handheld: each sample is held for a moment (less than half of that gets smoothed), and
						//  loud peaks get rounded off. Don't round them to fewer bits as well: that's a hiss that stays while the sound
						//  fades, like wind.
						const int part = i % held;
						if (part == 0)
						{
							before = now;
							now = std::tanh(sides[side][(size_t)i] * volume) * loudness;
						}
						const float smooth = before + (now - before) * ((float)(part + 1) / (float)held);
						output[side][(size_t)i] = (short)((now * GRIT + smooth * (1.0f - GRIT)) * end);
					}
				}
				AudioBuffer* buffer = new AudioBuffer();
				buffer->clear(frequency, 2);
				short* data[2] = { output[0].data(), output[1].data() };
				buffer->addData(data, length, frequency, 2);
				buffer->setCompleted();
				return buffer;
			}

			AudioBuffer* loadDialing()
			{
				MemInputStream stream(dialing_ogg, dialing_ogg_size);
				AudioBuffer* buffer = new AudioBuffer();
				OggLoader loader;
				if (loader.startVorbisStreaming(buffer, &stream))
				{
					// The last tone ends after 2.1 seconds, and then there's only silence
					while (buffer->getLengthInSec() < 2.2f && loader.updateStreaming()) {}
				}
				buffer->setCompleted();
				return buffer;
			}

			void threadFunc(void*)
			{
				const u64 start = osGetTime();
				size_t memory = 0;
				for (int k = 0; k < (int)Sound::_NUM; ++k)
				{
					AudioBuffer* buffer = (k == (int)Sound::DIALING) ? loadDialing() : makeSound(RECIPES[k]);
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
				Thread thread = threadCreate(threadFunc, nullptr, 0x10000, priority, 1, true);
				if (nullptr == thread)
					thread = threadCreate(threadFunc, nullptr, 0x10000, priority, -2, true);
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
			options.mVolume = 1.0f;
			options.mAudioMixerId = (int)AudioOutBase::AudioMixerId::MENU_SOUND;
			AudioReference reference;
			FTX::Audio->addSound(options, reference);
			AudioOut::instance().dipMusic((sound == Sound::DIALING) ? 2.0f : clamp(buffer->getLengthInSec() - 0.55f, 0.18f, 1.0f));		// Not for its echo as well
		}
	}
}

#endif
