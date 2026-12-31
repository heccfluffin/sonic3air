#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyStage.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSWawaRaps.h"


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			const uint32 GOLD = 0xffcc33;
			const uint32 LIGHTS[6] = { 0xff4060, 0xffc030, 0x40e070, 0x40b0ff, 0xb060ff, 0xff70d0 };
			const int FLOOR = 172;
			const int WAWARIO_X = 128;

			Color withAlpha(uint32 rgb, float alpha)
			{
				return Color((float)((rgb >> 16) & 0xff) / 255.0f, (float)((rgb >> 8) & 0xff) / 255.0f, (float)(rgb & 0xff) / 255.0f, alpha);
			}
		}

		void Stage::start(int track, const Victim& victim)
		{
			mTrack = track;
			mVictim = victim;
			std::transform(mVictim.mName.begin(), mVictim.mName.end(), mVictim.mName.begin(), [](char ch) { return (char)toupper(ch); });
			mTime = 0.0f;
			mSong = -1.0f;
			mBooedTime = -1.0f;
			mVerdictTime = -1.0f;
			mDecidedTime = -1.0f;
			mCheers = mBoos = 0;
			mTomatoes.clear();
		}

		void Stage::judge(int cheers, int boos, bool isDecided)
		{
			mVerdictTime = std::max(mVerdictTime, 0.0f);
			if (isDecided && mDecidedTime < 0.0f)
				mDecidedTime = 0.0f;
			for (; mBoos < boos; ++mBoos)
				throwTomato();
			mCheers = cheers;
		}

		void Stage::startSong()
		{
			if (mSong < 0.0f)
				mSong = 0.0f;
		}

		void Stage::update(float timeElapsed)
		{
			mTime += timeElapsed;
			if (mVerdictTime >= 0.0f)
				mVerdictTime += timeElapsed;
			if (mDecidedTime >= 0.0f)
				mDecidedTime += timeElapsed;
			if (mBooedTime >= 0.0f)
				mBooedTime += timeElapsed;
			else if (mSong >= 0.0f)
				mSong += timeElapsed;
			for (Tomato& tomato : mTomatoes)
				tomato.mTime += timeElapsed;
			mTomatoes.erase(std::remove_if(mTomatoes.begin(), mTomatoes.end(), [](const Tomato& tomato) { return tomato.mTime > 2.6f; }), mTomatoes.end());
		}

		void Stage::boo()
		{
			if (mBooedTime < 0.0f)
				mBooedTime = 0.0f;
		}

		void Stage::throwTomato()
		{
			if (mTomatoes.size() >= 12)
				mTomatoes.erase(mTomatoes.begin());
			mDice = mDice * 1103515245u + 12345u;
			Tomato tomato;
			tomato.mFromX = 90.0f + (float)((mDice >> 16) % 220);
			tomato.mX = (float)WAWARIO_X - 26.0f + (float)((mDice >> 20) % 53);
			tomato.mY = (float)FLOOR - 20.0f - (float)((mDice >> 11) % 40);
			mTomatoes.push_back(tomato);
		}

		bool Stage::isPlaying() const
		{
			return mTrack >= 0 && mSong >= 0.0f && mBooedTime < 0.0f && mSong * 60.0f < (float)wawaraps::getTrack(mTrack).mTicks;
		}

		int Stage::getBeats() const
		{
			return isPlaying() ? (int)(mSong * 60.0f / (float)wawaraps::getTrack(mTrack).mBeat) : 0;
		}

		namespace
		{
			enum Dance : uint8 { DISCO, ROBOT, BUTT, KICK, EGYPT, HEAD, SPIN, RUN, JUMP, STIR, SWING, SHOW };

			// Three for each track: at the start, in the middle, and at the end
			const Dance DANCES[wawaraps::NUM_TRACKS][3] =
			{
				{ BUTT, SHOW, SWING }, { SWING, HEAD, DISCO }, { KICK, RUN, JUMP }, { ROBOT, HEAD, BUTT }, { BUTT, KICK, SHOW }, { ROBOT, HEAD, ROBOT }, { STIR, SPIN, JUMP },
				{ EGYPT, SWING, RUN }, { JUMP, STIR, SHOW }, { SWING, BUTT, EGYPT }, { JUMP, BUTT, KICK }, { SHOW, EGYPT, STIR }, { RUN, SHOW, RUN }, { STIR, RUN, BUTT },
				{ SWING, JUMP, SPIN }, { SPIN, JUMP, HEAD }, { BUTT, STIR, KICK }, { DISCO, HEAD, SHOW }, { ROBOT, HEAD, JUMP }, { RUN, STIR, KICK }, { STIR, HEAD, BUTT }
			};

			void dance(Dance dance, float beats, props::Prop& picture, float& x, float& y, bool& flip)
			{
				const int halves = (int)(beats * 2.0f);
				const int quarters = (int)(beats * 4.0f);
				const float part = beats - std::floor(beats);
				const float hop = std::fabs(std::sin(beats * 6.28319f));		// Twice a beat
				switch (dance)
				{
					case DISCO:
						picture = ((halves / 2) & 1) ? props::WAWARIO_DISCO1 : props::WAWARIO_DISCO0;
						flip = ((halves / 4) & 1) != 0;
						y -= hop * 2.0f;
						break;
					case ROBOT:
						// No smooth moves at all
						picture = ((halves / 2) & 1) ? props::WAWARIO_ROBOT1 : props::WAWARIO_ROBOT0;
						x += (float)(((halves / 2) & 3) - 1) * 6.0f + ((part < 0.12f) ? 2.0f : 0.0f);
						break;
					case STIR:
						// The biggest pot of the eighties
					{
						// His weight is on one hip, and he stirs off to the other side, with both fists at the height of his chest.
						// After two rounds (four beats) he sways over to the other hip. The last nine pictures are for that: five after the middle, four before it
						static const float STEPS[25] = { 9.0f, 9.0f, 9.0f, 10.0f, 11.0f, 12.0f, 12.0f, 13.0f, 13.0f, 13.0f, 12.0f, 12.0f, 11.0f, 10.0f, 9.0f, 9.0f, 0.0f, 2.0f, 5.0f, 7.0f, 10.0f, 10.0f, 7.0f, 5.0f, 2.0f };
						const int eighth = (int)(beats * 8.0f) & 31;
						const int step = (eighth < 5) ? (16 + eighth) : (eighth >= 28) ? (eighth - 7) : (eighth & 15);
						picture = (props::Prop)(props::WAWARIO_CAB0 + step);
						flip = ((int)(beats / 4.0f) & 1) != 0;
						x += flip ? -STEPS[step] : STEPS[step];
						break;
					}
					case SWING:
						// Kick, step, kick, step
						picture = (halves & 1) ? props::WAWARIO_SWING1 : (halves & 2) ? props::WAWARIO_SWING2 : props::WAWARIO_SWING0;
						x += ((halves & 1) ? 0.0f : (halves & 2) ? 5.0f : -5.0f);
						y -= (halves & 1) ? 0.0f : 3.0f;
						break;
					case BUTT:
						picture = (halves & 1) ? props::WAWARIO_BUTT1 : props::WAWARIO_BUTT0;
						x += (halves & 1) ? 6.0f : -6.0f;
						break;
					case KICK:
						picture = (halves & 1) ? props::WAWARIO_KICK1 : props::WAWARIO_KICK0;
						y -= hop * 5.0f;
						break;
					case EGYPT:
					{
						// Four steps there, and four steps back
						const float way = std::fmod(beats, 4.0f);
						flip = (way >= 2.0f);
						picture = (halves & 1) ? props::WAWARIO_EGYPT1 : props::WAWARIO_EGYPT0;
						x += (flip ? (4.0f - way) : way) * 19.0f - 12.0f;
						break;
					}
					case HEAD:
						// Good that there's a cap
						picture = (quarters & 1) ? props::WAWARIO_HEAD1 : (quarters & 2) ? props::WAWARIO_HEAD2 : props::WAWARIO_HEAD0;
						flip = ((quarters & 3) == 3);
						x += std::sin(beats * 1.5708f) * 8.0f;
						break;
					case SPIN:
						picture = (props::Prop)(props::WAWARIO_SPIN0 + (quarters & 3));
						x += std::sin(beats * 1.5708f) * 12.0f;
						break;
					case RUN:
					{
						static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
						picture = STEPS[quarters & 3];
						x -= std::sin(beats * 0.7854f) * 16.0f;
						y -= (quarters & 1) ? 3.0f : 0.0f;
						break;
					}
					case SHOW:
					{
						// A kick line all on his own, four beats: kick, kick to the other side, a kick to the back, and a step. Both arms
						// swing along like a pendulum: down in front of him, and up to the side of the leg
						static const uint8 KICKS[4][8] = { { 0, 1, 2, 4, 3, 5, 6, 7 }, { 0, 1, 2, 4, 3, 5, 6, 7 }, { 8, 9, 10, 11, 11, 12, 13, 7 }, { 7, 14, 15, 16, 16, 15, 14, 7 } };
						static const uint8 HOPS[4][8] = { { 0, 2, 7, 10, 8, 4, 1, 0 }, { 0, 2, 7, 10, 8, 4, 1, 0 }, { 0, 2, 6, 8, 7, 3, 1, 0 }, { 0, 3, 4, 2, 0, 2, 1, 0 } };
						const int beat = (int)beats & 3, eighth = (int)(beats * 8.0f) & 7;
						picture = (props::Prop)(props::WAWARIO_LINE0 + KICKS[beat][eighth]);
						y -= (float)HOPS[beat][eighth];
						flip = (beat & 1) == 0;
						break;
					}
					default:
						picture = (part < 0.6f) ? props::WAWARIO_JUMP : props::WAWARIO_STOMP;
						y -= (part < 0.75f) ? (std::sin(part / 0.75f * 3.14159f) * 22.0f) : 0.0f;
						flip = ((halves / 2) & 1) != 0;
						break;
				}
			}
		}

		void Stage::renderWawario(Art& art, float alpha)
		{
			// He dances on the beat, and shouts whatever's worth it
			Drawer& drawer = EngineMain::instance().getDrawer();
			const wawaraps::Track& track = wawaraps::getTrack(mTrack);
			const float beats = isPlaying() ? (mSong * 60.0f / (float)track.mBeat) : 0.0f;
			const int beat = (int)beats;
			const float part = beats - (float)beat;
			float x = (float)WAWARIO_X;
			float y = (float)FLOOR;
			bool flip = false;
			props::Prop picture = props::WAWARIO_LAUGH0;
			const float droppedFor = isBooed() ? mBooedTime : std::max(mSong - (float)track.mTicks / 60.0f, 0.0f);
			bool isRapping = false;
			bool isMouthOpen = false;
			if (isPlaying())
			{
				// Is there something to say? If not, he puts the microphone back, and dances
				const int bar = beat / 4;
				const int ticks = (int)(mSong * 60.0f);
				isRapping = (bar != 0 && bar != 5 && bar < 10);
				for (const wawaraps::Line& line : track.mLines)
				{
					for (int k = line.mFirst; k < line.mFirst + line.mCount; ++k)
					{
						const int since = ticks - (int)track.mSyllables[k].mTicks;
						isRapping = isRapping || (since > -22 && since < 26);
						isMouthOpen = isMouthOpen || (since >= 0 && since < 7);
					}
				}
			}
			if (isBooed())
			{
				picture = ((int)(mBooedTime * 10.0f) & 1) ? props::WAWARIO_SHOUT0 : props::WAWARIO_SHOUT1;
				x += ((int)(mBooedTime * 30.0f) & 1) ? 1.0f : -1.0f;
			}
			else if (mSong < 0.0f)
			{
				// Out of the way!
				const float in = clamp(mTime * 2.6f, 0.0f, 1.0f);
				x = -40.0f + (x + 40.0f) * in;
				picture = (in < 1.0f) ? (props::Prop)(props::WAWARIO_RUN0 + (int)(mTime * 16.0f) % 3) : ((int)(mTime * 9.0f) & 1) ? props::WAWARIO_SHOUT0 : props::WAWARIO_SHOUT1;
			}
			else if (mDecidedTime >= 0.0f && mBoos >= mCheers)
				picture = ((int)(mTime * 10.0f) & 1) ? props::WAWARIO_SHOUT0 : props::WAWARIO_SHOUT1;
			else if (!isPlaying())
			{
				// Mic drop, arms crossed... but he can't stand still for long. If they love it, even less
				if (mDecidedTime >= 0.0f)
					dance(DANCES[mTrack % wawaraps::NUM_TRACKS][1], mDecidedTime * 3.0f, picture, x, y, flip);
				else if (droppedFor < 2.4f)
					picture = (droppedFor < 0.9f) ? props::WAWARIO_DROP : props::WAWARIO_CROSS;
				else
					dance(DANCES[mTrack % wawaraps::NUM_TRACKS][0], (droppedFor - 2.4f) * 2.0f, picture, x, y, flip);
			}
			else if (isRapping)
			{
				// The arm's on the beat, and the mouth is on the syllables
				static const props::Prop ARMS[4][2] = { { props::WAWARIO_RAP0, props::WAWARIO_RAP1 }, { props::WAWARIO_RAP2, props::WAWARIO_RAP3 }, { props::WAWARIO_RAP4, props::WAWARIO_RAP5 }, { props::WAWARIO_RAP7, props::WAWARIO_RAP6 } };
				const int arm = (beat / 2 + mTrack + (beat / 16)) & 3;
				picture = (props::Prop)(ARMS[arm][(part < 0.55f) ? 1 : 0] + (isMouthOpen ? (props::WAWARIO_RAP0_OPEN - props::WAWARIO_RAP0) : 0));
				x += std::sin(beats * 0.7854f) * 7.0f;
				y -= std::fabs(std::sin(part * 3.14159f)) * 2.0f;
			}
			else
				dance(DANCES[mTrack % wawaraps::NUM_TRACKS][(beat < 16) ? 0 : (beat < 32) ? 1 : 2], beats, picture, x, y, flip);

			// The stand waits for him, with the microphone or without it
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			const bool hasDropped = isBooed() || (mSong >= 0.0f && !isPlaying());
			const bool isOnStand = !hasDropped && !isRapping && !(mSong < 0.0f && mTime > 0.9f);
			art.drawProp(isOnStand ? props::MICROPHONE : props::STAND, 84.0f, (float)FLOOR + 3.0f, true, white);
			for (int k = 0; k < 4; ++k)				// His shadow
				drawer.drawRect(Recti(roundToInt(x) - 30 + k * 3, FLOOR - 1 + k, 60 - k * 6, 1), Color(0.0f, 0.0f, 0.0f, alpha * 0.4f));
			static props::Smoother gSmoother;
			art.drawProp(gSmoother.update(picture), x, y, flip, white);
			if (hasDropped)
			{
				// Mic drop! Poor thing
				const float fall = std::min(droppedFor / 0.34f, 1.0f);
				const float hop = clamp((droppedFor - 0.34f) / 0.3f, 0.0f, 1.0f);
				art.drawProp(props::MIC, (float)WAWARIO_X - 52.0f - hop * 9.0f, (float)FLOOR - 50.0f * (1.0f - fall * fall) - std::sin(hop * 3.14159f) * 9.0f, false, white);
			}
		}

		void Stage::renderWords(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const wawaraps::Track& track = wawaraps::getTrack(mTrack);
			const int ticks = (int)(mSong * 60.0f);
			const int line = wawaraps::getLineAt(track, ticks);
			if (line < 0)
				return;

			// One line, or two if it's a long one. What has been said is gold, and a clove of garlic jumps along
			Font& font = global::mOxyfontRegular;
			const wawaraps::Line& words = track.mLines[line];
			struct Word { std::string mText; int mX = 0, mRow = 0, mWidth = 0, mTicks = 0; };
			std::vector<Word> list;
			std::string text;
			for (int k = 0; k < words.mCount; ++k)
			{
				const wawaraps::Syllable& syllable = track.mSyllables[words.mFirst + k];
				Word word;
				word.mText = wawaraps::getSyllable(syllable, mVictim.mName);
				word.mTicks = syllable.mTicks;
				text += word.mText;
				list.push_back(word);
			}
			size_t split = list.size();
			if (font.getWidth(text) > 372)
			{
				const int half = font.getWidth(text) / 2;
				int best = 9999;
				std::string before;
				for (size_t k = 0; k + 1 < list.size(); ++k)
				{
					before += list[k].mText;
					const int apart = std::abs(font.getWidth(before) - half);
					if (list[k].mText.back() != ' ' || apart >= best)
						continue;
					best = apart;
					split = k + 1;
				}
			}
			const int rows = (split < list.size()) ? 2 : 1;
			for (int row = 0; row < rows; ++row)
			{
				const size_t from = (row == 0) ? 0 : split;
				const size_t to = (row == 0) ? split : list.size();
				std::string all;
				for (size_t k = from; k < to; ++k)
					all += list[k].mText;
				const int left = 200 - font.getWidth(all) / 2;
				std::string before;
				for (size_t k = from; k < to; ++k)
				{
					list[k].mX = left + font.getWidth(before);
					list[k].mRow = row;
					list[k].mWidth = font.getWidth(list[k].mText);
					before += list[k].mText;
				}
			}
			const int top = (rows == 2) ? 32 : 39;
			int current = -1;
			for (size_t k = 0; k < list.size(); ++k)
				current = (ticks >= list[k].mTicks) ? (int)k : current;
			for (size_t k = 0; k < list.size(); ++k)
			{
				const bool isNow = ((int)k == current && ticks < list[k].mTicks + 14);
				const uint32 color = ((int)k <= current) ? (isNow ? 0xffffff : GOLD) : 0x7888c8;
				drawer.printText(font, Recti(list[k].mX, top + list[k].mRow * 14 - (isNow ? 2 : 0), 0, 10), list[k].mText, 4, withAlpha(color, alpha));
			}

			// From one syllable to the next, always there in time
			const Word& next = list[std::min(current + 1, (int)list.size() - 1)];
			const Word& last = list[std::max(current, 0)];
			const float middle = (float)(next.mX + font.getWidth(next.mText.substr(0, next.mText.find(' '))) / 2);
			const float from = (current >= 0) ? (float)(last.mX + font.getWidth(last.mText.substr(0, last.mText.find(' '))) / 2) : (middle - 40.0f);
			const int start = (current >= 0) ? last.mTicks : (next.mTicks - 24);
			const float way = (next.mTicks > start) ? clamp(((float)ticks - (float)start) / (float)(next.mTicks - start), 0.0f, 1.0f) : 0.0f;
			const float fromY = (float)(top + ((current >= 0) ? last.mRow : 0) * 14);
			const float toY = (float)(top + next.mRow * 14);
			const int x = roundToInt(from + (middle - from) * way);
			const int y = roundToInt(fromY + (toY - fromY) * way - 6.0f - std::sin(way * 3.14159f) * 8.0f);
			static const int CLOVE[7] = { 1, 1, 3, 5, 6, 6, 4 };
			for (int k = 0; k < 7; ++k)
			{
				drawer.drawRect(Recti(x - CLOVE[k] / 2 - 1, y - 5 + k, CLOVE[k] + 2, 1), withAlpha(0x181828, alpha));
				drawer.drawRect(Recti(x - CLOVE[k] / 2, y - 5 + k, CLOVE[k], 1), withAlpha((k < 2) ? 0xa8c070 : 0xfff4dc, alpha));
			}
		}

		void Stage::render(Art& art, float alpha)
		{
			if (mTrack < 0)
				return;
			Drawer& drawer = EngineMain::instance().getDrawer();
			const wawaraps::Track& track = wawaraps::getTrack(mTrack);
			const int beat = getBeats();
			const float beats = isPlaying() ? (mSong * 60.0f / (float)track.mBeat) : 0.0f;
			const float pulse = isPlaying() ? (1.0f - (beats - (float)beat)) : 0.0f;

			// The curtain, lights that change with the beat, and the stage
			for (int k = 0; k < 20; ++k)
			{
				static const uint32 FOLDS[4] = { 0x3c0c28, 0x501034, 0x64143e, 0x480e2e };
				drawer.drawRect(Recti(k * 20, 18, 20, FLOOR - 18), withAlpha(FOLDS[k & 3], alpha));
			}
			for (int k = 0; k < 4; ++k)
			{
				const uint32 color = LIGHTS[(k + beat) % 6];
				const float swing = std::sin(beats * 0.7854f + (float)k * 1.7f) * 46.0f;
				const float light = alpha * (0.07f + pulse * 0.10f);
				for (int step = 0; step < 7; ++step)
				{
					const float down = (float)(step + 1) / 7.0f;
					const int width = 10 + roundToInt(down * 46.0f);
					drawer.drawRect(Recti(50 + k * 100 + roundToInt(swing * down) - width / 2, 18 + step * 22, width, 22), withAlpha(color, light));
				}
			}
			drawer.drawRect(Recti(0, FLOOR - 10, 400, 24), withAlpha(0x8a5220, alpha));
			drawer.drawRect(Recti(0, FLOOR - 10, 400, 2), withAlpha(0xe8a850, alpha));
			for (int k = 0; k < 9; ++k)
				drawer.drawRect(Recti(k * 50 - 20 + 12, FLOOR - 8, 1, 14), withAlpha(0x603810, alpha));
			drawer.drawRect(Recti(0, FLOOR + 6, 400, 8), withAlpha(0x502c0c, alpha));
			for (int k = 0; k < 20; ++k)
				drawer.drawRect(Recti(8 + k * 20, FLOOR + 8, 4, 4), withAlpha(((k + beat) & 1) ? 0xffe880 : 0x806020, alpha));

			// Two boxes that are far too loud
			for (int k = 0; k < 2; ++k)
			{
				const int x = (k == 0) ? 8 : 352;
				const int grow = (pulse > 0.6f) ? 1 : 0;
				drawer.drawRect(Recti(x, 94, 40, FLOOR - 96), withAlpha(0x14141c, alpha));
				drawer.drawRect(Recti(x + 1, 95, 38, FLOOR - 98), withAlpha(0x2a2a38, alpha));
				for (int i = 0; i < 2; ++i)
				{
					const int middle = (i == 0) ? 111 : 143;
					const int size = ((i == 0) ? 9 : 14) + grow;
					for (int row = -size; row <= size; ++row)
					{
						const int half = roundToInt(std::sqrt((float)(size * size - row * row)));
						drawer.drawRect(Recti(x + 20 - half, middle + row, half * 2, 1), withAlpha((std::abs(row) < size / 2) ? 0x50506a : 0x0c0c12, alpha));
					}
					drawer.drawRect(Recti(x + 17 - grow, middle - 3 - grow, 6 + grow * 2, 6 + grow * 2), withAlpha(0x9090a8, alpha));
				}
			}

			// The one it's about: a poster, which he has already been at with his pen
			{
				const int x = 262;
				const int y = 72;
				drawer.drawRect(Recti(x - 2, y - 2, 74, 86), withAlpha(0x5c3410, alpha));
				drawer.drawRect(Recti(x, y, 70, 82), withAlpha(0xe8d8a8, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(x + 35, y + 3, 0, 8), mVictim.mIsMe ? "THIS IS YOU!" : "UGLY! STINKS!", 5, withAlpha(0xff5040, alpha));
				const int shake = (pulse > 0.75f) ? 1 : 0;
				art.drawPortrait(mVictim.mIsBadnik, mVictim.mFigure, Recti(x + 3, y + 13 - shake, 64, 50), Color(1.0f, 1.0f, 1.0f, alpha), 2.0f);
				art.drawProp(props::MOUSTACHE, (float)(x + 42), (float)(y + 47 - shake), false, Color(1.0f, 1.0f, 1.0f, alpha));
				std::string name = mVictim.mName;
				while (name.length() > 3 && global::mOxyfontSmall.getWidth(name) > 66)
					name.pop_back();
				drawer.printText(global::mOxyfontSmall, Recti(x + 35, y + 66, 0, 10), name, 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}

			renderWawario(art, alpha);

			for (const Tomato& tomato : mTomatoes)
			{
				// Splat!
				const float way = clamp(tomato.mTime * 2.4f, 0.0f, 1.0f);
				if (way < 1.0f)
				{
					art.drawProp(props::TOMATO, tomato.mFromX + (tomato.mX - tomato.mFromX) * way, 226.0f + (tomato.mY - 226.0f) * way - std::sin(way * 3.14159f) * 46.0f, ((int)(way * 8.0f) & 1) != 0, Color(1.0f, 1.0f, 1.0f, alpha), 1.4f - way * 0.4f);
					continue;
				}
				const float fade = alpha * clamp((2.6f - tomato.mTime) * 2.0f, 0.0f, 1.0f);
				// It slides down slowly
				art.drawProp(props::TOMATO_SPLAT, tomato.mX, tomato.mY + std::max(tomato.mTime - 0.4f, 0.0f) * 9.0f, tomato.mX > (float)WAWARIO_X, Color(1.0f, 1.0f, 1.0f, fade), (tomato.mTime < 0.5f) ? 1.2f : 0.9f);
			}

			// What's on, and what he says
			drawer.drawRect(Recti(0, 0, 400, 18), withAlpha(0x100818, alpha));
			drawer.drawRect(Recti(0, 17, 400, 1), withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(6, 4, 0, 10), std::string("WAWARIO:  ") + track.mTitle, 4, withAlpha(GOLD, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(394, 5, 0, 8), "TRACK " + std::to_string(mTrack + 1) + " OF " + std::to_string(wawaraps::NUM_TRACKS), 6, withAlpha(0xff9ac8, alpha));
			drawer.drawRect(Recti(0, 22, 400, 40), Color(0.02f, 0.02f, 0.08f, alpha * 0.8f));
			if (isPlaying())
				renderWords(alpha);
			else
			{
				static const char* const GRABS[4] = { "GIMME THAT MIC!", "MOVE! IT'S RAP TIME!", "ENOUGH TALKING! MY TURN!", "IS THIS THING ON?! WAAA!" };
				static const char* const BOWS[4] = { "WAWARIO OUT! *DROPS THE MIC*", "THANK YOU! NO REFUNDS!", "YOU MAY CRY NOW!", "THAT WAS A MASTERPIECE! LIKE ME!" };
				static const char* const HURTS[4] = { "FINE! YOU'RE NOT READY FOR ART!", "BOO?! I BOO YOU! TWICE!", "YOU'LL MISS ME WHEN I'M FAMOUS!", "WHO THREW THAT?! ...TASTES GOOD!" };
				static const char* const LOSES[6] = { "YOU HAVE NO TASTE! NOT EVEN GARLIC!", "I'LL REMEMBER YOUR FACES! AND FEET!", "THE BOOS WERE OUT OF TUNE!", "THAT'S \"BRAVO\" IN MY LANGUAGE!", "WRONG! COUNT AGAIN! WITH MY FIST!", "I ONLY HEAR LOVE! LOUD, UGLY LOVE!" };
				static const char* const WINS[3] = { "I KNEW IT! I'M THE BEST!", "FREE GARLIC FOR MY FANS!", "I'D LIKE TO THANK ME!" };
				if (mVerdictTime >= 0.0f && !isBooed())
				{
					// How it stands: green against red, across the whole screen
					const int all = std::max(mCheers + mBoos, 1);
					const int width = (mCheers + mBoos == 0) ? 150 : (300 * mCheers / all);
					drawer.printText(global::mSonicFontB, Recti(200, 24, 0, 10), (mDecidedTime < 0.0f) ? "CHEER OR BOO" : (mCheers > mBoos) ? "THEY LOVE IT" : (mCheers == mBoos) ? "HALF AND HALF" : "BOOOOOOOOOO", 5, withAlpha((mDecidedTime < 0.0f) ? 0xffffff : (mCheers > mBoos) ? 0x80ff90 : 0xff7060, alpha));
					drawer.drawRect(Recti(49, 45, 302, 12), withAlpha(0x000000, alpha));
					drawer.drawRect(Recti(50, 46, width, 10), withAlpha(0x30b850, alpha));
					drawer.drawRect(Recti(50 + width, 46, 300 - width, 10), withAlpha(0xd83828, alpha));
					drawer.printText(global::mOxyfontRegular, Recti(42, 46, 0, 10), std::to_string(mCheers), 6, withAlpha(0x80ff90, alpha));
					drawer.printText(global::mOxyfontRegular, Recti(358, 46, 0, 10), std::to_string(mBoos), 4, withAlpha(0xff7060, alpha));
					if (mDecidedTime > 0.3f)
					{
						const std::string answer = (mCheers > mBoos) ? WINS[mTrack % 3] : LOSES[mTrack % 6];
						const int half = global::mOxyfontRegular.getWidth(answer) / 2 + 8;
						const int left = std::max(WAWARIO_X - half, 6);
						drawer.drawRect(Recti(left, 66, half * 2, 17), withAlpha(0x181018, alpha));
						drawer.drawRect(Recti(left + 1, 67, half * 2 - 2, 15), withAlpha(0xffffff, alpha));
						for (int k = 0; k < 6; ++k)
							drawer.drawRect(Recti(WAWARIO_X - 4 + k, 82 + k, 7 - k, 1), withAlpha(0xffffff, alpha));
						drawer.printText(global::mOxyfontRegular, Recti(left + half, 70, 0, 10), answer, 5, withAlpha(0xffe040, alpha));
					}
					return;
				}
				const bool isShaking = (mSong < 0.0f && mTime < 1.0f) || (isBooed() && mBooedTime < 0.5f);
				const char* text = isBooed() ? HURTS[mTrack & 3] : (mSong < 0.0f) ? GRABS[mTrack & 3] : BOWS[mTrack & 3];
				drawer.printText(global::mSonicFontB, Recti(200 + (isShaking ? (((int)(mTime * 40.0f) & 1) ? 2 : -2) : 0), 34, 0, 10), text, 5, withAlpha(isBooed() ? 0xff7060 : 0xffffff, alpha));
			}
		}
	}
}

#endif
