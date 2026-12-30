/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Secret Goal, where it can be and what it brings (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSGoalHunt.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSQuiz.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"

#include <algorithm>
#include <cmath>
#include <vector>


namespace n3ds
{
	namespace goalhunt
	{
		namespace
		{
			// Ground with room for a big ring, away from the usual way where possible. Found with a search through the acts for what can be
			// reached by running, jumping, falling and with springs, without the walls that only Knuckles breaks
			const Spot SPOTS_0_0[] = { { 5848, 1152, 3 }, { 6480, 1072, 3 }, { 7112, 1264, 3 }, { 7600, 656, 3 }, { 8040, 1168, 3 }, { 8520, 608, 3 }, { 8728, 1280, 3 }, { 9320, 1328, 3 }, { 9920, 880, 3 } };		// Angel Island 1
			const Spot SPOTS_1_0[] = { { 296, 1024, 3 }, { 1512, 1472, 3 }, { 2584, 256, 3 }, { 2735, 1792, 3 }, { 3512, 1024, 3 }, { 4088, 1984, 3 }, { 4144, 256, 3 }, { 5040, 512, 3 }, { 5184, 1536, 3 }, { 5344, 2176, 3 }, { 6376, 1792, 3 }, { 7128, 920, 3 }, { 7320, 2304, 3 }, { 9136, 2176, 3 } };		// Hydrocity 1
			const Spot SPOTS_2_0[] = { { 1840, 1744, 3 }, { 2192, 3536, 3 }, { 2839, 2384, 3 }, { 3560, 624, 3 }, { 3776, 3328, 3 }, { 4116, 2896, 3 }, { 4980, 2704, 3 }, { 5440, 640, 3 }, { 5632, 1936, 3 }, { 5632, 3984, 3 }, { 6272, 2192, 3 }, { 7040, 3920, 3 }, { 7168, 2448, 3 }, { 7400, 912, 3 } };		// Marble Garden 1
			const Spot SPOTS_2_1[] = { { 608, 784, 3 }, { 1528, 208, 3 }, { 2112, 1280, 3 }, { 2496, 2528, 3 }, { 2800, 400, 3 }, { 2976, 976, 3 }, { 3440, 1488, 3 }, { 3784, 288, 3 }, { 3864, 2512, 3 }, { 4256, 1360, 3 }, { 4760, 208, 3 }, { 5080, 1680, 3 }, { 5440, 2432, 3 }, { 5616, 400, 3 } };		// Marble Garden 2
			const Spot SPOTS_3_0[] = { { 304, 3008, 3 }, { 1384, 1696, 3 }, { 1444, 2688, 3 }, { 2448, 2496, 3 }, { 2784, 1472, 3 }, { 3108, 2304, 3 }, { 3264, 384, 3 }, { 3520, 800, 3 }, { 4680, 1248, 3 }, { 4824, 2304, 3 }, { 5904, 576, 3 }, { 6024, 1344, 3 }, { 6436, 2048, 3 }, { 6544, 2880, 3 } };		// Carnival Night 1
			const Spot SPOTS_3_1[] = { { 3112, 2112, 3 }, { 3864, 704, 3 }, { 3876, 1920, 3 }, { 4828, 2816, 3 }, { 5952, 2960, 3 }, { 6064, 1312, 3 }, { 7040, 2624, 3 }, { 7464, 1504, 3 }, { 8272, 2720, 3 }, { 8856, 704, 3 }, { 9776, 1600, 3 }, { 9848, 2496, 3 }, { 10856, 320, 3 }, { 11432, 1856, 3 } };		// Carnival Night 2
			const Spot SPOTS_4_0[] = { { 976, 1792, 3 }, { 1080, 2688, 3 }, { 1128, 1376, 3 }, { 1704, 1792, 3 }, { 1760, 2240, 3 }, { 2152, 2688, 3 }, { 2512, 1760, 3 }, { 2712, 512, 3 }, { 2840, 2240, 3 }, { 3320, 1536, 3 }, { 3520, 2688, 3 }, { 3672, 2048, 3 }, { 3928, 512, 3 }, { 4800, 896, 3 } };		// Flying Battery 1
			const Spot SPOTS_5_1[] = { { 2096, 2432, 3 }, { 3080, 1152, 3 }, { 5184, 2928, 3 }, { 5224, 896, 3 }, { 6584, 2688, 3 }, { 7376, 880, 3 }, { 7944, 2688, 3 }, { 8224, 1024, 3 }, { 9216, 2688, 3 }, { 10024, 480, 3 }, { 10472, 2688, 3 }, { 11952, 1536, 3 }, { 12144, 384, 3 }, { 12736, 2928, 3 } };		// IceCap 2
			const Spot SPOTS_6_0[] = { { 2912, 896, 3 }, { 2968, 320, 3 }, { 3464, 896, 3 }, { 3712, 480, 3 }, { 4496, 224, 3 }, { 4592, 1056, 3 }, { 4672, 2304, 3 }, { 5304, 256, 3 }, { 5784, 1280, 3 }, { 5856, 256, 3 }, { 6400, 192, 3 }, { 6944, 2048, 3 }, { 6992, 1024, 3 } };		// Launch Base 1
			const Spot SPOTS_6_1[] = { { 1728, 1792, 3 }, { 2496, 1600, 3 }, { 2784, 896, 3 }, { 3392, 1600, 3 }, { 3400, 1152, 3 }, { 3560, 384, 3 }, { 4056, 2048, 3 }, { 4072, 864, 3 }, { 4144, 1408, 3 }, { 4664, 1024, 3 }, { 4704, 576, 3 }, { 4904, 1792, 3 }, { 5192, 1152, 3 }, { 5824, 480, 3 } };		// Launch Base 2
			const Spot SPOTS_7_0[] = { { 896, 2560, 3 }, { 2080, 1216, 3 }, { 2456, 2368, 3 }, { 3168, 1472, 3 }, { 3960, 2688, 3 }, { 4152, 1024, 3 }, { 4208, 1856, 3 }, { 4944, 896, 3 }, { 5184, 1664, 3 }, { 5256, 2560, 3 }, { 6000, 640, 3 }, { 6160, 1600, 3 }, { 7128, 1664, 3 }, { 7352, 896, 3 } };		// Mushroom Hill 1
			const Spot SPOTS_7_1[] = { { 920, 1408, 3 }, { 1632, 1344, 3 }, { 2320, 1344, 3 }, { 2784, 2080, 2 }, { 2888, 1288, 3 }, { 3584, 2432, 3 }, { 3640, 1032, 3 }, { 3824, 1664, 3 }, { 4160, 1024, 3 }, { 4840, 1472, 3 }, { 4864, 1024, 3 }, { 5320, 2496, 3 }, { 5600, 1472, 3 }, { 5784, 1872, 3 } };		// Mushroom Hill 2
			const Spot SPOTS_8_0[] = { { 832, 2448, 3 }, { 1512, 1600, 3 }, { 1664, 2336, 3 }, { 2144, 3008, 3 }, { 2568, 1024, 3 }, { 2752, 2016, 3 }, { 3664, 2496, 3 }, { 3976, 1496, 3 }, { 4304, 824, 3 }, { 4664, 2640, 3 }, { 4808, 1728, 3 }, { 5200, 960, 3 }, { 5624, 1760, 3 }, { 5816, 2528, 3 } };		// Sandopolis 1
			const Spot SPOTS_9_0[] = { { 2576, 1760, 3 }, { 2688, 2368, 3 }, { 2968, 1152, 3 }, { 3560, 576, 3 }, { 3976, 2496, 3 }, { 4376, 448, 3 }, { 4416, 1792, 3 }, { 4576, 1112, 3 }, { 5824, 1664, 3 } };		// Lava Reef 1
			const Spot SPOTS_9_1[] = { { 3492, 384, 3 }, { 4328, 1600, 3 }, { 4496, 640, 3 }, { 5416, 2432, 3 }, { 5600, 1088, 3 }, { 6368, 1856, 3 }, { 6392, 2560, 3 }, { 7296, 1472, 3 }, { 7460, 512, 3 }, { 7584, 2752, 3 }, { 8704, 768, 3 }, { 9072, 1600, 3 }, { 9792, 1664, 3 }, { 11016, 1216, 3 } };		// Lava Reef 2
			const Spot SPOTS_11_0[] = { { 1168, 2688, 3 }, { 1464, 2272, 3 }, { 1592, 1728, 3 }, { 2064, 2688, 3 }, { 2208, 1760, 3 }, { 2824, 2176, 3 }, { 3232, 1504, 3 }, { 3584, 2496, 3 }, { 3760, 2016, 3 }, { 4632, 2304, 3 }, { 4728, 1280, 3 }, { 4976, 3072, 3 } };		// Death Egg 1

			const Act ACTS[] =
			{
				{ 0x00, 0, 0x2700, SPOTS_0_0, (int)(sizeof(SPOTS_0_0) / sizeof(Spot)) },
				{ 0x01, 0, 0x2400, SPOTS_1_0, (int)(sizeof(SPOTS_1_0) / sizeof(Spot)) },
				{ 0x02, 0, 0x1e00, SPOTS_2_0, (int)(sizeof(SPOTS_2_0) / sizeof(Spot)) },
				{ 0x02, 1, 0x1680, SPOTS_2_1, (int)(sizeof(SPOTS_2_1) / sizeof(Spot)) },
				{ 0x03, 0, 0x1a00, SPOTS_3_0, (int)(sizeof(SPOTS_3_0) / sizeof(Spot)) },
				{ 0x03, 1, 0x2d00, SPOTS_3_1, (int)(sizeof(SPOTS_3_1) / sizeof(Spot)) },
				{ 0x04, 0, 0x1300, SPOTS_4_0, (int)(sizeof(SPOTS_4_0) / sizeof(Spot)) },
				{ 0x05, 1, 0x3240, SPOTS_5_1, (int)(sizeof(SPOTS_5_1) / sizeof(Spot)) },
				{ 0x06, 0, 0x1c00, SPOTS_6_0, (int)(sizeof(SPOTS_6_0) / sizeof(Spot)) },
				{ 0x06, 1, 0x1700, SPOTS_6_1, (int)(sizeof(SPOTS_6_1) / sizeof(Spot)) },
				{ 0x07, 0, 0x1d00, SPOTS_7_0, (int)(sizeof(SPOTS_7_0) / sizeof(Spot)) },
				{ 0x07, 1, 0x1700, SPOTS_7_1, (int)(sizeof(SPOTS_7_1) / sizeof(Spot)) },
				{ 0x08, 0, 0x1700, SPOTS_8_0, (int)(sizeof(SPOTS_8_0) / sizeof(Spot)) },
				{ 0x09, 0, 0x1900, SPOTS_9_0, (int)(sizeof(SPOTS_9_0) / sizeof(Spot)) },
				{ 0x09, 1, 0x2d30, SPOTS_9_1, (int)(sizeof(SPOTS_9_1) / sizeof(Spot)) },
				{ 0x0b, 0, 0x1400, SPOTS_11_0, (int)(sizeof(SPOTS_11_0) / sizeof(Spot)) }
			};
			const int NUM_ACTS = (int)(sizeof(ACTS) / sizeof(ACTS[0]));

			uint32_t mix(uint32_t value)
			{
				value ^= value >> 16;
				value *= 0x7feb352dul;
				value ^= value >> 15;
				value *= 0x846ca68bul;
				value ^= value >> 16;
				return value;
			}

			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_secretgoal.txt";
			Record gRecord;
			bool gLoaded = false;

			void save()
			{
				const std::string text = gRecord.toText();
				filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()));
			}
		}

		int getNumActs()  { return NUM_ACTS; }

		const Act& getAct(int index)
		{
			return ACTS[(index >= 0 && index < NUM_ACTS) ? index : 0];
		}

		Plan makePlan(uint32_t random)
		{
			Plan plan;
			plan.mSeed = mix(random ^ 0x5ec4e7) | 1;
			uint32_t state = plan.mSeed;
			for (int k = 0; k < NUM_ROUNDS; ++k)
			{
				bool isNew = false;
				while (!isNew)
				{
					state = mix(state + 0x9e3779b9ul);
					plan.mActs[k] = (int)(state % (uint32_t)NUM_ACTS);
					isNew = true;
					for (int i = 0; i < k; ++i)
						isNew = isNew && (ACTS[plan.mActs[i]].mZone != ACTS[plan.mActs[k]].mZone);
				}
			}
			return plan;
		}

		int getPart(uint32_t planSeed, int round)
		{
			static const uint8_t ORDERS[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
			return ORDERS[mix(planSeed ^ 0x3a7d15ul) % 6][(round >= 0) ? (round % 3) : 0];
		}

		const Spot& getSpot(int actIndex, uint32_t seed, int moves, uint8_t who, int part)
		{
			const Act& act = getAct(actIndex);
			int order[32];
			int count = 0;
			for (int k = 0; k < act.mNumSpots && count < 32; ++k)
			{
				if ((act.mSpots[k].mWho & who) == who)
					order[count++] = k;
			}
			if (count == 0)
				return act.mSpots[0];
			uint32_t state = mix(seed + (uint32_t)actIndex * 0x1000193ul);
			for (int k = count - 1; k > 0; --k)
			{
				state = mix(state + 0x9e3779b9ul);
				std::swap(order[k], order[state % (uint32_t)(k + 1)]);
			}
			for (int k = 0; k < count && part >= 0; ++k)
			{
				// They're sorted from left to right
				if (order[k] * 3 / act.mNumSpots == part)
				{
					std::swap(order[0], order[k]);
					break;
				}
			}
			return act.mSpots[order[moves % count]];
		}

		Heat getHeat(float distance)
		{
			return (distance < 260.0f) ? Heat::BURNING : (distance < 700.0f) ? Heat::HOT : (distance < 1500.0f) ? Heat::WARM : (distance < 3000.0f) ? Heat::COLD : Heat::FREEZING;
		}

		float getWarmth(float distance)
		{
			// Every time it's half as far, it's that much warmer
			const float warmth = 1.0f - std::log(std::max(distance, 1.0f) / 80.0f) / std::log(5000.0f / 80.0f);
			return std::min(std::max(warmth, 0.0f), 1.0f);
		}

		int getBeepPause(float distance)
		{
			if (distance >= 1500.0f)
				return 0;
			return 12 + (int)(std::max(distance - 100.0f, 0.0f) * 0.075f);
		}

		int getPhotoBlock(int clue)
		{
			static const int BLOCKS[NUM_CLUES] = { 26, 16, 8, 4, 1 };
			return BLOCKS[std::min(std::max(clue, 0), NUM_CLUES - 1)];
		}

		int getStars(int frames)
		{
			return (frames <= 60 * 60) ? 3 : (frames <= 120 * 60) ? 2 : 1;
		}

		uint32_t getRings(int stars)
		{
			return (uint32_t)(std::min(std::max(stars, 0), 3) * 20);
		}


		std::string Record::toText() const
		{
			std::string text = "1";
			for (const uint32_t value : { mFound, mHunts, mBest, mMostStars, mTogether, mDate, mPaid })
				text += " " + std::to_string(value);
			return text + "\n";
		}

		void Record::fromText(const std::string& text)
		{
			*this = Record();
			uint32_t values[8] = { 0 };
			int count = 0;
			for (size_t k = 0; k < text.length() && count < 8; ++count)
			{
				while (k < text.length() && (text[k] < '0' || text[k] > '9'))
					++k;
				if (k >= text.length())
					break;
				uint64_t value = 0;
				for (; k < text.length() && text[k] >= '0' && text[k] <= '9'; ++k)
					value = std::min<uint64_t>(value * 10 + (uint64_t)(text[k] - '0'), 0xffffffffull);
				values[count] = (uint32_t)value;
			}
			if (count < 8 || values[0] != 1)		// Damaged, or from another version
				return;
			mFound = values[1];
			mHunts = values[2];
			mBest = values[3];
			mMostStars = std::min<uint32_t>(values[4], NUM_ROUNDS * 3);
			mTogether = values[5];
			mDate = values[6];
			mPaid = values[7];
		}

		bool Record::onHunt(uint32_t date, int found, int stars, uint32_t frames)
		{
			mFound += (uint32_t)found;
			mMostStars = std::max(mMostStars, (uint32_t)stars);
			if (found >= NUM_ROUNDS)
			{
				++mHunts;
				if (mBest == 0 || frames < mBest)
					mBest = frames;
			}
			if (found == 0)
				return false;
			if (mDate != date)
			{
				mDate = date;
				mPaid = 0;
			}
			if (mPaid >= PAID_HUNTS)
				return false;
			++mPaid;
			return true;
		}

		const Record& getRecord()
		{
			if (!gLoaded)
			{
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr != file)
				{
					char buffer[256];
					const size_t size = fread(buffer, 1, sizeof(buffer), file);
					fclose(file);
					gRecord.fromText(std::string(buffer, size));
				}
			}
			return gRecord;
		}

		uint32_t onHunt(int found, int stars, uint32_t frames, uint32_t rings)
		{
			getRecord();
			const bool isPaid = gRecord.onHunt(quiz::getToday(), found, stars, frames);
			save();
			if (!isPaid || rings == 0)
				return 0;
			ringbank::payBonus(rings);
			return rings;
		}

		void onFoundTogether()
		{
			getRecord();
			++gRecord.mTogether;
			save();
		}
	}
}

#endif
