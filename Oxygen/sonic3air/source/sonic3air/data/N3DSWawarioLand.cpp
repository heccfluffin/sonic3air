/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario Land (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSWawarioLand.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSWawario.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/helper/BlueSpheresRendering.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSSpyProps.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace wawarioland
	{
		namespace
		{
			using namespace pranktools;
			using gearsounds::Sound;
			namespace props = spygame::props;

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }
			Vec2f getCharacter()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			Vec2i getCamera()			{ return Vec2i(emu().readMemory16(0xffffee80), emu().readMemory16(0xffffee84)); }
			int pickOne(int number)		{ return std::min((int)(roll() * (float)number), number - 1); }

			// ----- What he says, here and there -----

			struct Line
			{
				std::string mText;
				int mTicks = 0;
				void say(const char* text, int ticks)  { mText = text; mTicks = ticks; }
			};

			void drawLoud(Drawer& drawer, int width, int height, const std::string& text, int left, const Vec2i& mouth)
			{
				const int shake = ((left / 2) & 1) ? 1 : -1;
				const int side = global::mOxyfontRegular.getWidth(text) / 2 + 6;
				const Recti rect(clamp(mouth.x, side, std::max(width - side, side)) - 110 + shake, clamp(mouth.y, 44, height - 46), 220, 18);
				const float alpha = saturate((float)left / 10.0f);
				for (int k = 0; k < 4; ++k)
					drawer.printText(global::mOxyfontRegular, rect + Vec2i((k & 1) ? 1 : -1, (k & 2) ? 1 : -1), text, 5, Color(0.25f, 0.05f, 0.0f, alpha));
				drawer.printText(global::mOxyfontRegular, rect, text, 5, Color(1.0f, 0.85f, 0.25f, alpha));
			}

			void drawWawario(int prop, int x, int y, bool flip, uint16 queue, float scale = 1.0f, const Color& color = Color::WHITE, float angle = 0.0f)
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(wawarioprank::getPicture(prop), Vec2i(x, y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
			}

			props::Prop getStep(int ticks)
			{
				static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
				return STEPS[ticks & 3];
			}

			props::Prop getSpin(int ticks)
			{
				static const props::Prop STEPS[4] = { props::WAWARIO_SPIN0, props::WAWARIO_SPIN1, props::WAWARIO_SPIN2, props::WAWARIO_SPIN3 };
				return STEPS[ticks & 3];
			}

			// ----- The chase -----

			const int COMES_AFTER = 150;
			const int GIVES_UP_AFTER = 60 * 40;
			const int CAUGHT_TICKS = 84;
			const int MAX_MISSES = 4;
			const float LEAP_TICKS = 34.0f;
			const int PUNCH_AT = 26;				// After the kick: he winds up first
			const int PUNCH_TICKS = 120;

			struct Hunter
			{
				bool mIsBlueSpheres = false;
				int mRedecorated = 0;		// From 0 to 40: completely his
				uint32 mColorsBefore = 0;	// Of the floor
				bool mKnowsSky = false;
				uint16 mSkyBefore[3] = {};
				uint16 mSkyNow[3] = {};
				bool mIsHere = false;
				bool mGaveUp = false;
				int mTicks = 0;
				int mCaught = 0;
				Vec2f mPosition;			// In the level, or in cells of the Blue Spheres' grid
				Vec2f mSpeed;
				int mMisses = 0;
				int mAway = 0;				// Until he comes back
				int mLeap = 0;
				bool mDecided = false;		// Whether to leap
				bool mToRight = true;
				uint64 mSongBefore = 0;
				Line mLine;
				Vec2i mMouth;				// On the screen

				// Whoever got kicked in here
				bool mIsKick = false;
				int mPaints = 0;			// Everything blue
				bool mPainted = false;
				bool mAttacks = false;
				bool mTouchedRed = false;
				int mCell = -1;				// Where they are, and whether that one was red already when they got there: collected ones turn red, too
				bool mCellIsRed = false;
			};
			Hunter gHunter;

			float wrap(float distance)  { return distance - std::round(distance / 32.0f) * 32.0f; }

			void playSong(uint64 key)
			{
				AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
				musiclock::onStop(0);
				if (key != 0)
				{
					AudioOut::instance().playAudioDirect(key, AudioOut::SoundRegType::MUSIC, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_MUSIC);
					musiclock::gLast = key;
				}
			}

			Vec2f getCell()  { return Vec2f((float)emu().readMemory16(0xffffe422) / 256.0f, (float)emu().readMemory16(0xffffe424) / 256.0f); }

			void appearAhead(float distance)
			{
				const float angle = (float)emu().readMemory8(0xffffe426) / 128.0f * PI_FLOAT;
				gHunter.mPosition = getCell() + Vec2f(-std::sin(angle) * distance, -std::cos(angle) * distance);
				gHunter.mDecided = false;
			}

			void updateOnSpheres()
			{
				Hunter& hunter = gHunter;
				if (hunter.mAway > 0)
				{
					if (--hunter.mAway == 0)
					{
						static const char* const LINES[4] = { "SHORTCUT! WAHAHA!", "THIS BALL IS ROUND! I CHECKED!", "GUESS WHO! IT'S ME!", "I WASN'T DONE!" };
						hunter.mLine.say(LINES[(hunter.mMisses - 1) & 3], 80);
						appearAhead(8.5f);
					}
					return;
				}
				const Vec2f cell = getCell();
				const Vec2f way(wrap(cell.x - hunter.mPosition.x), wrap(cell.y - hunter.mPosition.y));
				const float distance = way.length();
				const uint8 jump = emu().readMemory8(0xffffe432);
				const float speed = 0.010f + (float)hunter.mMisses * 0.007f;
				if (distance > 0.01f)
					hunter.mPosition += way * (std::min(speed, distance) / distance);
				if (hunter.mTicks % 11 == 0 && distance < 7.0f)
					playSound(0x5f);

				// Once he knows how that works, he leaps as well. Most of the time
				if (hunter.mLeap > 0)
					++hunter.mLeap;
				if (jump != 0 && distance < 2.4f && !hunter.mDecided)
				{
					hunter.mDecided = true;
					if (hunter.mMisses > 0 && roll() < 0.62f)
						hunter.mLeap = 1;
				}
				if (hunter.mLeap > (int)LEAP_TICKS)
					hunter.mLeap = 0;

				if (distance < 0.6f)
				{
					if (jump == 0 || hunter.mLeap > 0)
					{
						hunter.mCaught = 1;
						return;
					}
					// Right over his head
					++hunter.mMisses;
					hunter.mAway = 130;
					hunter.mLeap = 0;
					static const char* const LINES[4] = { "HEY! NO JUMPING!", "MY HAT! MIND THE HAT!", "STAND STILL, WILL YA?!", "" };
					if (hunter.mMisses < MAX_MISSES)
						hunter.mLine.say(LINES[hunter.mMisses - 1], 90);
					else
						hunter.mGaveUp = true;
				}
				else if (distance > 11.0f)
				{
					hunter.mAway = 60;			// Left behind somewhere. He knows a shortcut
					hunter.mMisses = std::max(hunter.mMisses, 1);
				}
			}

			// ----- Redecorated: his colors on the floor, his things in the sky, and his moustache on whatever doesn't roll away in time -----

			const uint32 STAGE_COLORS = 0xffffe446;		// Where the two colors of the floor are, normally in the ROM
			const uint32 OWN_COLORS = 0x803f00;			// His are in the memory that the game's scripts share
			const uint32 SKY_COLORS = 0xfffffc50;		// Three of them: the sky itself, and the stars

			uint16 mixColors(uint16 from, uint16 to, float part)
			{
				uint16 result = 0;
				for (int shift = 0; shift < 12; shift += 4)
				{
					const float a = (float)((from >> shift) & 0x0e), b = (float)((to >> shift) & 0x0e);
					result |= (uint16)((roundToInt((a + (b - a) * part) * 0.5f) * 2) << shift);
				}
				return result;
			}

			void paintSky(float part)
			{
				static const uint16 SKY[3] = { 0x0804, 0x00ae, 0x08ee };
				Hunter& hunter = gHunter;
				if (!hunter.mKnowsSky)
				{
					// Not before the picture has faded in
					if (emu().readMemory32(SKY_COLORS) != emu().readMemory32(SKY_COLORS + 0x80) || emu().readMemory16(SKY_COLORS + 4) != emu().readMemory16(SKY_COLORS + 0x84))
						return;
					for (uint32 k = 0; k < 3; ++k)
						hunter.mSkyBefore[k] = hunter.mSkyNow[k] = emu().readMemory16(SKY_COLORS + k * 2);
					hunter.mKnowsSky = true;
				}
				for (uint32 k = 0; k < 3; ++k)
				{
					if (emu().readMemory16(SKY_COLORS + k * 2) != hunter.mSkyNow[k])
						return;			// The game fades it out
				}
				for (uint32 k = 0; k < 3; ++k)
				{
					hunter.mSkyNow[k] = mixColors(hunter.mSkyBefore[k], SKY[k], part);
					emu().writeMemory16(SKY_COLORS + k * 2, hunter.mSkyNow[k]);
				}
			}

			void paintFloor(float part)
			{
				Hunter& hunter = gHunter;
				if (hunter.mColorsBefore == 0)
				{
					hunter.mColorsBefore = emu().readMemory32(STAGE_COLORS);
					if (hunter.mColorsBefore == OWN_COLORS || hunter.mColorsBefore == 0)		// From a save state
					{
						hunter.mColorsBefore = 0;
						return;
					}
				}
				for (uint32 k = 0; k < 0x26; k += 2)
				{
					// Purple and gold by turns, four entries each. What comes after them isn't the floor's
					const uint16 before = emu().readMemory16(hunter.mColorsBefore + k);
					emu().writeMemory16(OWN_COLORS + k, (k < 0x20) ? mixColors(before, (k & 8) ? 0x00ae : 0x0a06, part) : before);
				}
				emu().writeMemory32(STAGE_COLORS, OWN_COLORS);
			}

			void redecorate()
			{
				Hunter& hunter = gHunter;
				const bool isHis = hunter.mIsHere && !hunter.mGaveUp;
				hunter.mRedecorated = clamp(hunter.mRedecorated + (isHis ? 1 : -1), 0, 40);
				if (hunter.mRedecorated == 0 && !isHis)
					return;
				paintFloor((float)hunter.mRedecorated / 40.0f);
				paintSky((float)hunter.mRedecorated / 40.0f);
			}

			void cleanUp()
			{
				// As it was before, if it's still there
				if (gHunter.mColorsBefore == 0 || emu().readMemory32(STAGE_COLORS) != OWN_COLORS)
					return;
				paintSky(0.0f);
				emu().writeMemory32(STAGE_COLORS, gHunter.mColorsBefore);
			}

			void decorateSpheres();

			// ----- After the kick -----

			const uint32 SPHERES = 0xfffff100;		// 32 x 32 of them
			const int PAINT_FROM = 74;
			const int PAINT_TICKS = 64;
			const int PAINTS_UNTIL = 230;			// Then he's gone again. For a while
			const int ATTACKS_AT = PAINTS_UNTIL + 60 * 7;

			void paintBlue()
			{
				// All around them first, and then further and further away
				const Vec2f cell = getCell();
				const float reach = (float)(gHunter.mPaints - PAINT_FROM) / (float)PAINT_TICKS * 23.0f;
				int painted = 0;
				for (int k = 0; k < 32 * 32; ++k)
				{
					if (emu().readMemory8(SPHERES + (uint32)k) != 1 || Vec2f(wrap((float)(k & 31) - cell.x), wrap((float)(k >> 5) - cell.y)).length() > reach)
						continue;
					emu().writeMemory8(SPHERES + (uint32)k, 2);
					++painted;
				}
				if (painted > 0)
				{
					emu().writeMemory16(0xffffe438, (uint16)std::min(emu().readMemory16(0xffffe438) + painted, 999));
					emu().writeMemory8(0xffffe43c, 0xff);
					if (gHunter.mPaints % 4 == 0)
						playSound(0x65);
				}
			}

			bool touchesRed()
			{
				// Before the game would notice: that's from 0x1f on, with steps of up to 0x20
				const int x = emu().readMemory16(0xffffe422);
				const int y = emu().readMemory16(0xffffe424);
				const int cell = (((y + 0x80) >> 8) & 31) * 32 + (((x + 0x80) >> 8) & 31);
				if (cell != gHunter.mCell)
				{
					gHunter.mCell = cell;
					gHunter.mCellIsRed = (emu().readMemory8(SPHERES + (uint32)cell) == 1);
				}
				if ((emu().readMemory8(0xffffe432) & 0x80) != 0)
					return false;
				const auto isClose = [](int position) { return ((position + 0x60) & 0xff) < 0xc0; };
				return gHunter.mCellIsRed && isClose(x) && isClose(y) && emu().readMemory8(SPHERES + (uint32)gHunter.mCell) == 1;
			}

			void updateKicked()
			{
				Hunter& hunter = gHunter;
				if (touchesRed() || emu().readMemory8(0xffffe44c) != 0)
				{
					// Red, or none left at all. He's got rules
					hunter.mTouchedRed = true;
					emu().writeMemory8(SPHERES + (uint32)std::max(hunter.mCell, 0), 0);		// He keeps that one. The game would end the stage otherwise
					hunter.mPaints = std::max(hunter.mPaints, PAINTS_UNTIL);
					hunter.mAway = 0;
					hunter.mLeap = 0;
					appearAhead(1.15f);
					hunter.mCaught = 1;
					return;
				}
				++hunter.mPaints;
				if (hunter.mPaints >= PAINT_FROM && hunter.mPaints < PAINT_FROM + PAINT_TICKS)
					paintBlue();
				if (hunter.mPaints == PAINT_FROM + 30)
				{
					static const char* const LINES[4] = { "MUCH BETTER! BLUE FOR EVERYONE!", "TA-DAAA! ALL BLUE! I'M AN ARTIST!", "NO MORE RED! YOU'RE WELCOME!", "NOW IT'S EASY! NO TRICKS! HEHEHE!" };
					hunter.mLine.say(LINES[pickOne(4)], 110);
				}
				if (hunter.mPaints < ATTACKS_AT)
					return;
				if (!hunter.mAttacks)
				{
					hunter.mAttacks = true;
					static const char* const LINES[5] = { "HEY! THOSE ARE MY BLUE ONES!", "THIEF! PUT THEM BACK! ALL OF THEM!", "SURPRISE! IT WAS A TRICK! WAHAHA!", "WHO SAID YOU COULD TOUCH THOSE?!", "TIME'S UP! I MADE THAT UP!" };
					hunter.mLine.say(LINES[pickOne(5)], 110);
					gearsounds::play(Sound::PRANK);
					appearAhead(9.0f);
				}
				// He comes right at them, however they turn. And who jumps gets hit in the air
				const Vec2f cell = getCell();
				const Vec2f way(wrap(cell.x - hunter.mPosition.x), wrap(cell.y - hunter.mPosition.y));
				const float distance = way.length();
				if (distance > 10.5f)
					appearAhead(7.5f);
				else if (distance > 0.01f)
					hunter.mPosition += way * (std::min(0.035f, distance) / distance);
				if (hunter.mTicks % 9 == 0 && distance < 8.0f)
					playSound(0x5f);
				if (distance < 1.3f)
				{
					appearAhead(1.15f);
					hunter.mCaught = 1;
				}
			}

			void updateInBonusStage()
			{
				Hunter& hunter = gHunter;
				const Vec2f character = getCharacter();
				const Vec2f way = character - hunter.mPosition;
				const float distance = way.length();
				const float fastest = 1.7f + std::min((float)hunter.mTicks * 0.0016f, 2.4f);
				if (distance > 1.0f)
				{
					const Vec2f wanted = way * (fastest / distance);
					hunter.mSpeed += (wanted - hunter.mSpeed) * 0.06f;
				}
				hunter.mPosition += hunter.mSpeed;
				if (distance > 420.0f)
					hunter.mPosition = character - way * (400.0f / distance);
				if (std::fabs(way.x) > 4.0f)
					hunter.mToRight = (way.x > 0.0f);
				if (hunter.mTicks % 12 == 0)
					playSound(0x5f);
				if (distance < 25.0f)
					hunter.mCaught = 1;
			}
		}


		void startChase(bool isBlueSpheres, bool isKick)
		{
			if (gHunter.mIsBlueSpheres)
				cleanUp();
			gHunter = Hunter();
			gHunter.mIsBlueSpheres = isBlueSpheres;
			gHunter.mIsKick = isKick && isBlueSpheres;
		}

		Chase updateChase()
		{
			Hunter& hunter = gHunter;
			++hunter.mTicks;
			if (hunter.mIsBlueSpheres)
				redecorate();
			hunter.mLine.mTicks = std::max(hunter.mLine.mTicks - 1, 0);
			if (hunter.mGaveUp)
			{
				hunter.mAway = 1000;
				return (hunter.mLine.mTicks > 0) ? Chase::GOES_ON : Chase::GAVE_UP;
			}
			if (hunter.mIsBlueSpheres && !hunter.mIsKick && emu().readMemory8(0xffffe44c) != 0)
				return Chase::GAVE_UP;					// It's over, one way or the other
			if (!hunter.mIsHere)
			{
				const bool isReady = !hunter.mIsBlueSpheres || (emu().readMemory8(0xffffe450) != 0 && emu().readMemory16(0xffffe428) != 0);
				if (!isReady)
					hunter.mTicks = 0;
				const bool isRed = hunter.mIsKick && isReady && touchesRed();
				if (hunter.mTicks < COMES_AFTER && !isRed)
					return Chase::GOES_ON;
				hunter.mIsHere = true;
				hunter.mSongBefore = musiclock::gLast;
				playSong(hunter.mIsBlueSpheres ? AudioOut::instance().prepareWawarioSpecialMusic() : AudioOut::instance().prepareWawarioMusic());
				static const char* const LINES[4] = { "YOU CAN'T HIDE IN HERE!!", "OHO! SO THAT'S WHERE YOU ARE!", "NICE PLACE! IT'S MINE NOW!", "FOUND YA! WAHAHA!" };
				hunter.mLine.say(LINES[pickOne(4)], 100);
				if (hunter.mIsKick)
				{
					static const char* const YUCK[4] = { "RED ONES?! YUCK! WAIT...", "WHO PAINTED THIS?! TERRIBLE!", "TOO MUCH RED! WAWA FIX!", "I HATE RED! IT TASTES RED!" };
					hunter.mLine.say(YUCK[pickOne(4)], PAINT_FROM + 6);
					if (isRed)
					{
						updateKicked();			// Right now, there's no time to lose
						return (hunter.mCaught > 0) ? Chase::CAUGHT : Chase::GOES_ON;
					}
				}
				else if (hunter.mIsBlueSpheres)
				{
					appearAhead(8.5f);
				}
				else
				{
					hunter.mToRight = (emu().readMemory8(0xffffb02a) & 0x01) == 0;
					const float edge = (float)VideoOut::instance().getScreenWidth() * 0.5f + 44.0f;
					hunter.mPosition = Vec2f((float)(getCamera().x + VideoOut::instance().getScreenWidth() / 2) + (hunter.mToRight ? -edge : edge), getCharacter().y);
				}
				return Chase::GOES_ON;
			}
			if (hunter.mIsKick)
				updateKicked();
			else if (hunter.mIsBlueSpheres)
				updateOnSpheres();
			else
				updateInBonusStage();
			if (!hunter.mGaveUp && !hunter.mIsKick && hunter.mTicks > GIVES_UP_AFTER && hunter.mCaught == 0)
				hunter.mGaveUp = true;
			if (hunter.mGaveUp)
				hunter.mLine.say("BAH! I DIDN'T EVEN WANT YA!", 110);
			return (hunter.mCaught > 0) ? Chase::CAUGHT : Chase::GOES_ON;
		}

		bool updateCaught()
		{
			Hunter& hunter = gHunter;
			hunter.mLine.mTicks = std::max(hunter.mLine.mTicks - 1, 0);
			if (hunter.mIsKick)
			{
				if (hunter.mCaught == 1 && hunter.mTouchedRed)
				{
					gearsounds::play(Sound::CATCH);
					static const char* const LINES[4] = { "YOU TOUCHED RED! COME WITH ME!", "NO RED ONES! HOUSE RULES!", "GOTCHA! RED MEANS WAWARIO LAND!", "BAD! NOW YOU HAVE TO SEE MY PARK!" };
					hunter.mLine.say(LINES[pickOne(4)], PUNCH_TICKS);
				}
				else if (hunter.mCaught == 1)
				{
					static const char* const LINES[4] = { "SAY HELLO TO MY FIST!", "NEXT STOP: WAWARIO LAND!!", "OUT YOU GO! BY AIR MAIL!", "THIS IS GONNA BE GREAT!" };
					hunter.mLine.say(LINES[pickOne(4)], PUNCH_TICKS);
				}
				if (hunter.mCaught == PUNCH_AT && !hunter.mTouchedRed)
				{
					playSound(0x5d);
					gearsounds::play(Sound::KICK);
				}
				++hunter.mCaught;
				ControlsIn::instance().removeInputFlags(0, 0xffff);
				emu().writeMemory16(0xffffe428, 0);
				if (hunter.mCaught >= PUNCH_AT && !hunter.mTouchedRed)
				{
					// Up, and away. Nothing pulls them back down
					emu().writeMemory8(0xffffe432, 0x80);
					emu().writeMemory32(0xffffb040, 0xffe80000);
				}
				return hunter.mCaught < PUNCH_TICKS;
			}
			if (hunter.mCaught == 1)
			{
				playSound(0x5d);
				gearsounds::play(Sound::CATCH);
				static const char* const LINES[4] = { "GOTCHA! TO WAWARIO LAND!!", "WAHAHA! FIELD TRIP!!", "YOU'RE MY GUEST! NO CHOICE!", "WANNA SEE MY PARK? YOU DO!" };
				hunter.mLine.say(LINES[pickOne(4)], CAUGHT_TICKS + 10);
			}
			++hunter.mCaught;
			ControlsIn::instance().removeInputFlags(0, 0xffff);
			if (hunter.mIsBlueSpheres)
			{
				emu().writeMemory16(0xffffe428, 0);
			}
			else
			{
				emu().writeMemory32(0xffffb018, 0);
				emu().writeMemory16(0xffffb01c, 0);
			}
			return hunter.mCaught < CAUGHT_TICKS;
		}

		void drawChase()
		{
			Hunter& hunter = gHunter;
			if (!hunter.mIsHere)
				return;
			if (hunter.mIsBlueSpheres)
			{
				decorateSpheres();
				if (hunter.mIsKick && !hunter.mAttacks && hunter.mCaught == 0)
				{
					// First he only looks in from the side
					const float in = saturate((float)hunter.mPaints / 14.0f) * saturate((float)(PAINTS_UNTIL - hunter.mPaints) / 14.0f);
					const int x = (int)VideoOut::instance().getScreenWidth() - 46 + roundToInt((1.0f - in) * 130.0f);
					const bool paints = (hunter.mPaints >= PAINT_FROM - 8 && hunter.mPaints < PAINT_FROM + PAINT_TICKS);
					const int prop = paints ? props::WAWARIO_POINT : (hunter.mPaints < PAINT_FROM) ? props::WAWARIO_SHOUT0 : ((hunter.mPaints / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
					if (in > 0.0f)
						drawWawario(prop, x, 214, true, 0x9e40);
					hunter.mMouth = Vec2i(x - 50, 122);
					return;
				}
				if (hunter.mAway > 0)
				{
					hunter.mMouth = Vec2i(VideoOut::instance().getScreenWidth() / 2, 90);
					return;
				}
				Vec2f place;
				float size = 0.0f;
				if (!BlueSpheresRendering::project(hunter.mPosition, emu().readMemory16(0xffffe422), emu().readMemory16(0xffffe424), emu().readMemory8(0xffffe426), place, size))
				{
					hunter.mMouth = Vec2i(VideoOut::instance().getScreenWidth() / 2, 70);
					return;
				}
				const float scale = std::min(size / (float)0x4500, 1.35f);
				const float up = (hunter.mLeap > 0) ? std::sin((float)hunter.mLeap / LEAP_TICKS * PI_FLOAT) * 58.0f * scale : 0.0f;
				const int x = roundToInt(place.x) + ((int)VideoOut::instance().getScreenWidth() - 400) / 2, y = roundToInt(place.y - up) + 1;
				const uint16 queue = (uint16)(((size < (float)0x1b00) ? 0x2000 : 0x9000) + roundToInt(size) / 0x100 + 1);
				const int grabs = ((hunter.mCaught / 6) & 1) ? props::WAWARIO_GRAB0 : props::WAWARIO_GRAB1;
				const int prop = (hunter.mCaught > 0 && hunter.mTouchedRed) ? grabs : (hunter.mCaught > 0 && hunter.mIsKick && hunter.mCaught < PUNCH_AT + 22) ? ((hunter.mCaught < PUNCH_AT) ? props::WAWARIO_UPPER0 : props::WAWARIO_UPPER1) :
								 (hunter.mCaught > 0) ? (((hunter.mCaught / 6) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1) : (hunter.mLeap > 0) ? props::WAWARIO_JUMP : getStep(hunter.mTicks / 5);
				const float light = saturate(0.45f + size / (float)0x4000);
				drawWawario(prop, x, y, false, queue, scale, Color(light, light, std::min(light + 0.08f, 1.0f), 1.0f));
				hunter.mMouth = Vec2i(x, y - roundToInt(76.0f * scale));
				return;
			}
			if (hunter.mGaveUp)
				hunter.mPosition.x += hunter.mToRight ? -4.0f : 4.0f;
			const Vec2i place(roundToInt(hunter.mPosition.x) - getCamera().x, roundToInt(hunter.mPosition.y) - getCamera().y);
			const int bob = roundToInt(std::sin((float)hunter.mTicks * 0.12f) * 4.0f);
			const int prop = (hunter.mCaught > 0) ? (((hunter.mCaught / 6) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1) : getStep(hunter.mTicks / 4);
			static props::Smoother gSmoother;
			drawWawario(gSmoother.update((props::Prop)prop), place.x, place.y + 26 + bob, hunter.mCaught == 0 && (hunter.mToRight == hunter.mGaveUp), 0x9e20);
			hunter.mMouth = Vec2i(place.x, place.y - 52);
		}

		void renderChase(Drawer& drawer, int width, int height)
		{
			const Hunter& hunter = gHunter;
			if (hunter.mCaught > 1)
			{
				// Yellow and purple from both sides, tasteful as always
				const float shut = saturate((float)(hunter.mCaught - (hunter.mIsKick ? PUNCH_TICKS : CAUGHT_TICKS) + 40) / 32.0f);
				if (shut > 0.0f)
				{
					const int ROWS = 10;
					const int part = height / ROWS + 1;
					for (int k = 0; k < ROWS; ++k)
					{
						const int reach = roundToInt(saturate(shut * 1.6f - (float)k * 0.06f) * (float)width);
						drawer.drawRect(Recti((k & 1) ? (width - reach) : 0, k * part, reach, part), (k & 1) ? Color(0.42f, 0.13f, 0.62f) : Color(0.98f, 0.82f, 0.12f));
					}
					if (shut > 0.75f)
						drawer.printText(global::mSonicFontC, Recti(0, height / 2 - 12, width, 24), "WAAAA!", 5, Color::WHITE);
				}
			}
			if (hunter.mLine.mTicks > 0)
				drawLoud(drawer, width, height, hunter.mLine.mText, hunter.mLine.mTicks, hunter.mMouth + Vec2i(0, (height - (int)VideoOut::instance().getScreenHeight()) / 2));
		}

		void stopChase(bool withMusic)
		{
			if (withMusic && gHunter.mIsHere && gHunter.mSongBefore != 0)
				playSong(gHunter.mSongBefore);
			if (gHunter.mIsBlueSpheres)
				cleanUp();
			gHunter = Hunter();
		}

		uint64 getSongBefore()  { return gHunter.mSongBefore; }


		// ----- Wawario Land -----

		namespace
		{
			enum Picture { GATE = 0, GARLIC, BIG_GARLIC, PEDESTAL, STATUE, MUSTACHE, FACE, SIGN_0, NUM_PICTURES = SIGN_0 + 8 };
			uint64 gKeys[NUM_PICTURES] = { 0 };
			const char* const SIGNS[8] = { "BUY GARLIC!", "THE SEA IS A SOUP", "NO REFUNDS", "PARKING: 900 RINGS", "SMELLS GREAT!", "BEWARE OF ME", "EXIT: NO", "I PAID FOR THIS SIGN" };

			void printOn(Bitmap& bitmap, Font& font, const std::string& text, int middle, int top, uint32 color, uint32 shadow)
			{
				Bitmap letters;
				Vec2i position;
				font.printBitmap(letters, position, Recti(0, 0, 0, 0), text, 1);
				const int left = middle - letters.getWidth() / 2;
				for (int pass = (shadow != 0) ? 0 : 1; pass < 2; ++pass)
				{
					for (int y = 0; y < letters.getHeight(); ++y)
					{
						for (int x = 0; x < letters.getWidth(); ++x)
						{
							const int toX = left + x + (pass == 0 ? 1 : 0), toY = top + y + (pass == 0 ? 1 : 0);
							if ((letters.getPixel(x, y) >> 24) >= 0x80 && toX >= 0 && toY >= 0 && toX < bitmap.getWidth() && toY < bitmap.getHeight())
								bitmap.setPixel(toX, toY, (pass == 0) ? shadow : color);
						}
					}
				}
			}

			inline uint32 rgb(uint32 color)  { return 0xff000000 | ((color & 0xff) << 16) | (color & 0xff00) | ((color >> 16) & 0xff); }

			void paintGarlic(Bitmap& bitmap, int width, int height)
			{
				// A bulb with a tip, three cloves and purple streaks
				const float middle = (float)(width - 1) * 0.5f;
				const float top = (float)height * 0.30f;
				for (int y = 0; y < height; ++y)
				{
					const float down = ((float)y - top) / ((float)height - top);		// 0 to 1 for the bulb
					float half;
					if (down < 0.0f)
						half = (float)width * (0.07f + 0.05f * (1.0f + down * 2.0f));
					else
						half = (float)width * 0.49f * std::pow(std::sin(std::min(down * 0.88f + 0.10f, 1.0f) * PI_FLOAT), 0.62f);
					for (int x = 0; x < width; ++x)
					{
						const float from = ((float)x - middle) / std::max(half, 0.5f);
						if (std::fabs(from) > 1.0f)
							continue;
						const bool isEdge = std::fabs((float)x - middle) > half - 1.0f || y == height - 1 || y == 0;
						const float clove = std::fabs(std::fabs(from) - 0.42f);
						uint32 color = (from < -0.5f) ? 0xfffbe8 : (from < 0.35f) ? 0xf6eed2 : (from < 0.72f) ? 0xe0d2b0 : 0xbca78c;
						if (down > 0.0f && clove < 0.05f + 0.6f / (float)width)
							color = 0xb294a8;
						else if (down > 0.35f && down < 0.9f && ((x * 7 + y / 3) % 9) == 0)
							color = 0xc9a4c8;
						if (down < 0.0f)
							color = (from < 0.0f) ? 0xd8e08c : 0x9cb050;
						if (isEdge)
							color = 0x4a3040;
						bitmap.setPixel(x, y, rgb(color));
					}
				}
			}

			void paintBoard(Bitmap& bitmap, int left, int top, int width, int height)
			{
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const int edge = std::min(std::min(x, width - 1 - x), std::min(y, height - 1 - y));
						const uint32 color = (edge == 0) ? 0x2c1038 : (edge < 4) ? ((((x + y) / 5) & 1) ? 0xffd820 : 0x7c2cac) : (edge == 4) ? 0x2c1038 : (y < 9) ? 0x9c48cc : 0x8434b4;
						bitmap.setPixel(left + x, top + y, rgb(color));
					}
				}
			}

			void paintPost(Bitmap& bitmap, int left, int top, int bottom, int width)
			{
				for (int y = top; y < bottom; ++y)
				{
					for (int x = 0; x < width; ++x)
						bitmap.setPixel(left + x, y, rgb((x == 0 || x == width - 1) ? 0x2c1038 : ((((x + y) / 6) & 1) ? ((x < width / 2) ? 0xfff084 : 0xf0c018) : ((x < width / 2) ? 0xb868e0 : 0x7c2cac))));
				}
			}

			void paint(int picture, Bitmap& bitmap, Vec2i& origin)
			{
				if (picture == GARLIC || picture == BIG_GARLIC)
				{
					const Vec2i size = (picture == GARLIC) ? Vec2i(17, 20) : Vec2i(61, 70);
					bitmap.create(size.x, size.y, 0);
					paintGarlic(bitmap, size.x, size.y);
					origin = Vec2i(size.x / 2, (picture == GARLIC) ? size.y : size.y - 5);
				}
				else if (picture == GATE)
				{
					bitmap.create(212, 132, 0);
					paintPost(bitmap, 10, 30, 132, 14);
					paintPost(bitmap, 188, 30, 132, 14);
					paintBoard(bitmap, 0, 10, 212, 40);
					printOn(bitmap, global::mSonicFontC, "WAWARIO LAND", 106, 22, rgb(0xffe838), 0);
					origin = Vec2i(106, 132);
				}
				else if (picture == PEDESTAL)
				{
					bitmap.create(92, 34, 0);
					for (int y = 0; y < 34; ++y)
					{
						const int in = (y < 6 || y > 27) ? 0 : 6;
						for (int x = in; x < 92 - in; ++x)
						{
							const bool isEdge = (x == in || x == 91 - in || y == 0 || y == 33 || y == 6 || y == 27);
							bitmap.setPixel(x, y, rgb(isEdge ? 0x4c2c08 : (y < 6) ? 0xffe880 : (y > 27) ? 0xb87c18 : (x < 46) ? 0xe8b830 : 0xcc9820));
						}
					}
					printOn(bitmap, global::mSmallfont, "THE BEST: ME", 46, 13, rgb(0x4c2c08), 0);
					origin = Vec2i(46, 34);
				}
				else if (picture == STATUE)
				{
					// All of it gold. He says
					const Vec2i size = props::getSize(props::WAWARIO_LAUGH0);
					origin = props::getOrigin(props::WAWARIO_LAUGH0);
					bitmap.create(size.x, size.y, 0);
					props::paint(bitmap, origin.x, origin.y, props::WAWARIO_LAUGH0);
					static const uint32 GOLD[6] = { 0x3c2004, 0x8c5c10, 0xc08c18, 0xe8b830, 0xffdc60, 0xfffbd0 };
					for (int y = 0; y < size.y; ++y)
					{
						for (int x = 0; x < size.x; ++x)
						{
							const uint32 color = bitmap.getPixel(x, y);
							if ((color >> 24) == 0)
								continue;
							const float light = ((float)(color & 0xff) * 0.36f + (float)((color >> 8) & 0xff) * 0.50f + (float)((color >> 16) & 0xff) * 0.14f) / 255.0f;
							bitmap.setPixel(x, y, rgb(GOLD[clamp((int)(std::pow(light, 0.75f) * 6.6f), 0, 5)]));
						}
					}
				}
				else if (picture == FACE)
				{
					// All of it that matters
					static const char* const ROWS[14] =
					{
						"..........OOOOO............",
						".........OsssssO...........",
						"........OsWWsssnO..........",
						"........OsWssssnO..........",
						"........OssssssnO..........",
						"........OnsssnnnO..........",
						".OO.....OOnnnnnOO.....OO...",
						"OKKO..OOKKOOOOOKKOO..OKKO..",
						"OKvKOOKvvKKKKKKKvvKOOKvKO..",
						"OKvvKKvvvvKKKKKvvvvKKvvKO..",
						".OKvvvvvvKKKOKKKvvvvvvKO...",
						".OKKKvvKKKOO.OOKKKvvKKKO...",
						"..OOKKKKOO.....OOKKKKOO....",
						"....OOOO.........OOOO......"
					};
					bitmap.create(27, 14, 0);
					for (int y = 0; y < 14; ++y)
					{
						for (int x = 0; x < 27; ++x)
						{
							const char c = ROWS[y][x];
							if (c != '.')
								bitmap.setPixel(x, y, rgb((c == 'O') ? 0x240024 : (c == 'K') ? 0x482424 : (c == 'v') ? 0x904824 : (c == 's') ? 0xfcb46c : (c == 'n') ? 0xd86c48 : 0xffffff));
						}
					}
					origin = Vec2i(13, 7);
				}
				else if (picture == MUSTACHE)
				{
					// Clouds, but better
					bitmap.create(72, 26, 0);
					for (int y = 0; y < 26; ++y)
					{
						for (int x = 0; x < 72; ++x)
						{
							const float from = std::fabs((float)x - 35.5f);
							const float line = 13.0f - 5.0f * std::sin(from * 0.115f) + ((from > 24.0f) ? -(from - 24.0f) * 0.7f : 0.0f);
							const float thick = (from < 2.0f) ? 3.0f : 7.5f * std::sin(std::min(from / 36.0f, 1.0f) * PI_FLOAT * 0.92f + 0.22f);
							const float distance = std::fabs((float)y - line);
							if (distance < thick)
								bitmap.setPixel(x, y, rgb((distance > thick - 1.2f) ? 0xc8b0dc : ((float)y < line - 1.0f) ? 0xffffff : 0xece0f8));
						}
					}
					origin = Vec2i(36, 13);
				}
				else
				{
					const std::string text = SIGNS[picture - SIGN_0];
					const int width = global::mOxyfontSmall.getWidth(text) + 26;
					bitmap.create(width, 62, 0);
					paintPost(bitmap, width / 2 - 5, 24, 62, 10);
					paintBoard(bitmap, 0, 0, width, 28);
					printOn(bitmap, global::mOxyfontSmall, text, width / 2, 10, rgb(0xfff4c0), 0);
					origin = Vec2i(width / 2, 62);
				}
			}

			void drawPicture(int picture, int x, int y, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, float scale = 1.0f)
			{
				uint64& key = gKeys[picture];
				if (key == 0 || !SpriteCollection::instance().hasSprite(key))
				{
					key = rmx::getMurmur2_64(String(0, "n3ds_wawarioland_%d", picture));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					Vec2i origin;
					paint(picture, sprite.accessBitmap(), origin);
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				}
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(x, y), 0, 0x40, queue, color, angle, scale);
			}

			void decorateSpheres()
			{
				const float in = (float)gHunter.mRedecorated / 40.0f;
				if (in <= 0.0f)
					return;
				const int width = (int)VideoOut::instance().getScreenWidth();
				const int turned = emu().readMemory8(0xffffe426);

				// The sky turns with whoever is running
				static const struct { int mPicture; int mPlace; int mHeight; float mScale; } THINGS[9] =
				{
					{ MUSTACHE, 40, 30, 1.0f }, { BIG_GARLIC, 180, 44, 0.5f }, { MUSTACHE, 330, 40, 0.6f }, { GARLIC, 430, 30, 1.0f }, { MUSTACHE, 560, 32, 1.2f },
					{ BIG_GARLIC, 700, 46, 0.6f }, { MUSTACHE, 810, 24, 0.7f }, { BIG_GARLIC, 940, 42, 0.5f }, { MUSTACHE, 1130, 38, 0.9f }
				};
				for (int k = 0; k < 9; ++k)
				{
					const int x = ((THINGS[k].mPlace + turned * 5) % 1280 + 1280) % 1280 - 160;
					if (x < -60 || x > width + 60)
						continue;
					const float time = (float)gHunter.mTicks * 0.03f + (float)k * 1.9f;
					drawPicture(THINGS[k].mPicture, x, THINGS[k].mHeight + roundToInt(std::sin(time) * 5.0f - (1.0f - in) * 90.0f), 0x1fe0, Color::WHITE, std::sin(time * 0.7f) * 0.25f, THINGS[k].mScale);
				}

				// The nearest ones first, that's as many as anybody can count while running
				struct Near { float mSize; Vec2f mPlace; };
				static std::vector<Near> gNear;
				gNear.clear();
				const int px = emu().readMemory16(0xffffe422), py = emu().readMemory16(0xffffe424);
				for (int dy = -5; dy <= 5; ++dy)
				{
					for (int dx = -5; dx <= 5; ++dx)
					{
						const int cx = ((px + 0x80) >> 8) + dx, cy = ((py + 0x80) >> 8) + dy;
						if (emu().readMemory8(SPHERES + (uint32)((cy & 31) * 32 + (cx & 31))) != 2)
							continue;
						Near near;
						if (BlueSpheresRendering::project(Vec2f((float)cx, (float)cy), (uint16)px, (uint16)py, (uint8)turned, near.mPlace, near.mSize) && near.mSize >= (float)0x2400 && near.mPlace.y < 240.0f)
							gNear.push_back(near);
					}
				}
				std::sort(gNear.begin(), gNear.end(), [](const Near& a, const Near& b)  { return a.mSize > b.mSize; });
				if (gNear.size() > 14)
					gNear.resize(14);
				const int lifted = (int)emu().readMemory16(0xffffe44a);		// When all of them are found
				for (const Near& near : gNear)
				{
					const float scale = std::min(near.mSize / (float)0x4500, 1.0f);
					const float light = saturate(0.45f + near.mSize / (float)0x4000);
					drawPicture(FACE, roundToInt(near.mPlace.x) + (width - 400) / 2, roundToInt(near.mPlace.y - 13.0f * scale) - lifted, (uint16)(0x9001 + roundToInt(near.mSize) / 0x100), Color(light, light, light, 1.0f), 0.0f, scale * in);
				}
			}

			// ----- Everybody there -----

			const int GARLIC_NEEDED = 10;

			struct Resident
			{
				enum class Mode { WALKS, LAUGHS, HITS, FLIES };
				Mode mMode = Mode::WALKS;
				float mScale = 1.0f;
				Vec2f mPosition;			// The feet
				Vec2f mSpeed;
				float mGoal = 0.0f;			// How far from the player it's going
				int mTicks = 0;
				int mWait = 0;				// Until the next silly thing
				int mGag = 0;
				bool mToRight = true;
				Color mColor = Color::WHITE;
				Line mLine;
			};

			struct Garlic
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mTicks = 0;
				int mBounces = 0;
			};

			struct Land
			{
				int mTicks = 0;
				int mLeaves = 0;
				int mEaten = 0;
				int mShake = 0;
				int mStars = 0;
				Vec2f mStarsAt;
				float mLastX = 0.0f;
				std::vector<Resident> mResidents;
				std::vector<Garlic> mGarlics;
				Line mLine;					// From the loudspeakers
			};
			Land gLand;

			float getGround(float x)  { return (float)madezone::getGround(roundToInt(x)); }

			void dropGarlic(const Vec2f& position, const Vec2f& speed)
			{
				if (gLand.mGarlics.size() >= 14)
					return;
				Garlic garlic;
				garlic.mPosition = position;
				garlic.mSpeed = speed;
				gLand.mGarlics.push_back(garlic);
			}

			void updateGarlics(const Vec2f& character)
			{
				if (gLand.mTicks % 105 == 60 && gLand.mLeaves == 0)
					dropGarlic(Vec2f(character.x + (roll() - 0.5f) * 300.0f, character.y - 170.0f), Vec2f());
				for (Garlic& garlic : gLand.mGarlics)
				{
					++garlic.mTicks;
					garlic.mSpeed.y = std::min(garlic.mSpeed.y + 0.16f, 5.0f);
					garlic.mPosition += garlic.mSpeed;
					const float ground = getGround(garlic.mPosition.x);
					if (garlic.mPosition.y >= ground)
					{
						garlic.mPosition.y = ground;
						if (++garlic.mBounces < 4)
						{
							garlic.mSpeed.y = -std::fabs(garlic.mSpeed.y) * 0.55f;
							garlic.mSpeed.x *= 0.7f;
						}
						else
						{
							garlic.mSpeed = Vec2f();
						}
					}
					if (garlic.mTicks > 16 && std::fabs(garlic.mPosition.x - character.x) < 21.0f && std::fabs(garlic.mPosition.y - 9.0f - character.y) < 28.0f && gLand.mLeaves == 0)
					{
						garlic.mTicks = 100000;
						++gLand.mEaten;
						playSound(0x33);
						if (gLand.mEaten >= GARLIC_NEEDED)
						{
							gLand.mLeaves = 1;
							gLand.mLine.say("ENOUGH! TAKE IT ALL AND GO HOME!", 130);
						}
						else if (gLand.mEaten % 2 == 1)
						{
							static const char* const LINES[5] = { "HEY! THAT'S MY LUNCH!", "THAT ONE WAS FRESH!", "I COUNTED THOSE! ... TWICE!", "STOP EATING MY PARK!", "THOSE ARE FOR LOOKING AT!" };
							gLand.mLine.say(LINES[(gLand.mEaten / 2) % 5], 100);
						}
					}
				}
				gLand.mGarlics.erase(std::remove_if(gLand.mGarlics.begin(), gLand.mGarlics.end(), [](const Garlic& garlic) { return garlic.mTicks > 700; }), gLand.mGarlics.end());
			}

			void updateResident(Resident& resident, const Vec2f& character)
			{
				++resident.mTicks;
				resident.mWait = std::max(resident.mWait - 1, 0);
				resident.mLine.mTicks = std::max(resident.mLine.mTicks - 1, 0);
				const float distance = character.x - resident.mPosition.x;
				const float reach = 14.0f + 20.0f * resident.mScale;
				if (std::fabs(distance) > 520.0f)
					resident.mPosition.x = character.x + ((distance > 0.0f) ? 460.0f : -460.0f);		// There's always more of them ahead
				const float ground = getGround(resident.mPosition.x);
				if (resident.mMode != Resident::Mode::FLIES)
					resident.mPosition.y = ground + 1.0f;

				switch (resident.mMode)
				{
					case Resident::Mode::WALKS:
					{
						const float to = character.x + resident.mGoal - resident.mPosition.x;
						resident.mToRight = (to > 0.0f);
						const float fastest = (resident.mScale > 1.3f) ? 1.6f : (resident.mScale < 0.8f) ? 4.2f : 3.0f;
						resident.mSpeed.x += clamp(clamp(to * 0.04f, -fastest, fastest) - resident.mSpeed.x, -0.2f, 0.2f);
						resident.mPosition.x += resident.mSpeed.x;
						if (std::fabs(to) < 12.0f || resident.mTicks > 260)
						{
							// Somewhere else is always better
							resident.mGoal = (roll() < 0.45f) ? 0.0f : (roll() - 0.5f) * 460.0f;
							resident.mTicks = 0;
							if (roll() < 0.6f && std::none_of(gLand.mResidents.begin(), gLand.mResidents.end(), [](const Resident& other) { return other.mLine.mTicks > 0; }))
							{
								static const char* const LINES[10] = { "WELCOME TO ME!", "ONE TICKET? 5,000 RINGS!", "I BUILT THIS! MYSELF! TODAY!", "DON'T TOUCH THE STATUE!", "HE LOOKS LIKE ME! COPYCAT!",
																	   "IT'S-A LUNCH TIME! AGAIN!", "WHO ARE ALL THESE GUYS?!", "THE RIDES ARE IMAGINARY!", "SMELL THAT? THAT'S QUALITY!", "I'M THE REAL ONE!" };
								resident.mLine.say(LINES[pickOne(10)], 100);
							}
						}
						if (std::fabs(distance) < reach && std::fabs(resident.mPosition.y - 19.0f - character.y) < 20.0f + 28.0f * resident.mScale && gLand.mLeaves == 0)
						{
							if (isRolling())
							{
								// Bowled over
								resident.mMode = Resident::Mode::FLIES;
								resident.mTicks = 0;
								resident.mSpeed = Vec2f((distance > 0.0f) ? -2.6f : 2.6f, -6.5f + resident.mScale);
								resident.mPosition.y -= 4.0f;
								const int garlics = (resident.mScale > 1.3f) ? 3 : (resident.mScale < 0.8f) ? 1 : 2;
								for (int k = 0; k < garlics; ++k)
									dropGarlic(resident.mPosition - Vec2f(0.0f, 26.0f), Vec2f((roll() - 0.5f) * 4.0f, -3.0f - roll() * 1.5f));
								static const char* const LINES[4] = { "OOF! MY GARLIC!", "WAAAAAA!", "SECURITY! ... OH, THAT'S ME!", "OW! MY EVERYTHING!" };
								resident.mLine.say(LINES[pickOne(4)], 80);
								playSound(0x5d);
								if ((emu().readMemory8(0xffffb02a) & 0x02) != 0 && (int16)emu().readMemory16(0xffffb01a) > 0)
									emu().writeMemory16(0xffffb01a, (uint16)-emu().readMemory16(0xffffb01a));		// Bounces off
							}
							else if (resident.mWait == 0 && isFree() && !isUntouchable())
							{
								resident.mMode = Resident::Mode::HITS;
								resident.mToRight = (distance > 0.0f);
								resident.mTicks = 0;
								resident.mGag = (resident.mScale > 1.3f) ? 2 : pickOne(2);
							}
						}
						break;
					}

					case Resident::Mode::HITS:
					{
						if (resident.mTicks == 20)
						{
							if (std::fabs(distance) < reach + 26.0f && isFree() && !isUntouchable())
							{
								playSound(0x5d);
								gLand.mStars = 1;
								gLand.mStarsAt = character;
								if (resident.mGag == 2)
									push((distance > 0.0f) ? 1.5f : -1.5f, -7.5f, true);
								else
									push(resident.mToRight ? 6.0f : -6.0f, -4.0f, true);
							}
							if (resident.mGag == 2)
							{
								gLand.mShake = 24;
								playSound(0x5f);
							}
						}
						if (resident.mTicks > 40)
						{
							resident.mMode = Resident::Mode::LAUGHS;
							resident.mTicks = 0;
							static const char* const LINES[5] = { "WAHAHAHA!", "THAT'S A FREE RIDE!", "AGAIN! AGAIN!", "NO EXTRA CHARGE!", "WAWA! NUMBER ONE!" };
							resident.mLine.say(LINES[pickOne(5)], 80);
						}
						break;
					}

					case Resident::Mode::LAUGHS:
						if (resident.mTicks > 80)
						{
							resident.mMode = Resident::Mode::WALKS;
							resident.mGoal = (roll() < 0.5f) ? 220.0f : -220.0f;
							resident.mSpeed = Vec2f();
							resident.mTicks = 0;
							resident.mWait = 200 + pickOne(160);
						}
						break;

					case Resident::Mode::FLIES:
						resident.mSpeed.y += 0.21875f;
						resident.mPosition += resident.mSpeed;
						if (resident.mPosition.y > ground + 1.0f && resident.mSpeed.y > 0.0f)
						{
							resident.mPosition.y = ground + 1.0f;
							resident.mMode = Resident::Mode::WALKS;
							resident.mGoal = (distance > 0.0f) ? -260.0f : 260.0f;
							resident.mTicks = 0;
							resident.mWait = 180;
							playSound(0x5f);
						}
						break;
				}
			}

			void drawResident(const Resident& resident, const Vec2i& camera)
			{
				props::Prop picture;
				bool isTurned = true;
				float y = resident.mPosition.y;
				if (resident.mMode == Resident::Mode::FLIES)
				{
					picture = getSpin(resident.mTicks / 3);
				}
				else if (resident.mMode == Resident::Mode::LAUGHS)
				{
					picture = ((resident.mTicks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
					isTurned = false;
				}
				else if (resident.mMode == Resident::Mode::HITS)
				{
					if (resident.mGag == 2)
					{
						picture = props::WAWARIO_STOMP;
						y -= std::max(std::sin((float)resident.mTicks / 20.0f * PI_FLOAT), 0.0f) * 40.0f;
						isTurned = false;
					}
					else if (resident.mGag == 1)
						picture = (resident.mTicks < 20) ? props::WAWARIO_SHOUT0 : props::WAWARIO_SHOUT1;
					else
						picture = (resident.mTicks < 18) ? props::WAWARIO_PUNCH0 : props::WAWARIO_PUNCH1;
				}
				else
				{
					picture = getStep(resident.mTicks / ((resident.mScale < 0.8f) ? 3 : (resident.mScale > 1.3f) ? 8 : 5));
				}
				drawWawario(picture, roundToInt(resident.mPosition.x) - camera.x, roundToInt(y) - camera.y, isTurned && !resident.mToRight, (resident.mScale > 1.3f) ? 0x9e18 : 0x9e20, resident.mScale, resident.mColor);
			}

			// The way starts over after 2048 pixels, and it's always the place that's closest
			int getPlace(int place, int middle)  { return middle + (((place - middle) % 2048) + 2048 + 1024) % 2048 - 1024; }
		}

		void openLand()
		{
			gLand = Land();
			struct Kind { float mScale; float mPlace; Color mColor; };
			static const Kind KINDS[4] = { { 1.0f, 240.0f, Color(1.0f, 1.0f, 1.0f) }, { 1.55f, 420.0f, Color(1.0f, 1.0f, 1.0f) }, { 0.55f, -260.0f, Color(1.0f, 1.0f, 1.0f) }, { 1.0f, -430.0f, Color(0.78f, 1.0f, 0.82f) } };
			for (const Kind& kind : KINDS)
			{
				Resident resident;
				resident.mScale = kind.mScale;
				resident.mGoal = kind.mPlace;		// From the player; that's not known yet
				resident.mColor = kind.mColor;
				resident.mWait = 150;
				gLand.mResidents.push_back(resident);
			}
			gLand.mLine.say("WELCOME TO WAWARIO LAND!!", 150);
		}

		void refusePause(bool inLand)
		{
			static const char* const LINES[4] = { "NO PAUSE! WAWARIO IS COMING!", "PAUSE IS CLOSED TODAY!", "YOU PRESS THAT AGAIN, I EAT IT!", "NO, NO, NO! YOU STAY!" };
			static const char* const LAND_LINES[5] = { "THE EXIT? WAWARIO ATE IT!", "YOU PAID FOR THE WHOLE DAY!", "NOBODY LEAVES! CLEAN PLATES FIRST!", "NO PAUSE IN WAWARIO LAND! READ THE SIGN!", "TAKE THE GARLIC, THEN GO!" };
			static int number = 0;
			++number;
			if (inLand)
				gLand.mLine.say(LAND_LINES[number % 5], 110);
			else
				gHunter.mLine.say(LINES[number % 4], 90);
		}

		bool updateLand()
		{
			Land& land = gLand;
			musiclock::keepSong(AudioOut::instance().prepareWawarioLandMusic());
			const Vec2f character = getCharacter();
			if (land.mTicks == 0)
			{
				AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
				musiclock::onStop(0);
				musiclock::keepSong(AudioOut::instance().prepareWawarioLandMusic());
				changeMusic(emu().readMemory8(0xffffff91));
				for (Resident& resident : land.mResidents)
					resident.mPosition = Vec2f(character.x + resident.mGoal, character.y);
				land.mLastX = character.x;
			}
			// When the way starts over, everybody comes along
			const float jump = character.x - land.mLastX;
			land.mLastX = character.x;
			if (std::fabs(jump) > 1000.0f)
			{
				for (Resident& resident : land.mResidents)
					resident.mPosition.x += jump;
				for (Garlic& garlic : land.mGarlics)
					garlic.mPosition.x += jump;
				land.mStarsAt.x += jump;
			}
			++land.mTicks;
			land.mLine.mTicks = std::max(land.mLine.mTicks - 1, 0);
			land.mShake = std::max(land.mShake - 1, 0);
			land.mStars = (land.mStars > 0 && land.mStars < 40) ? land.mStars + 1 : 0;
			updateGarlics(character);
			for (Resident& resident : land.mResidents)
				updateResident(resident, character);
			if (land.mLeaves == 0 && land.mTicks >= LAND_TICKS)
			{
				land.mLeaves = 1;
				land.mLine.say("CLOSING TIME! EVERYBODY OUT!", 130);
			}
			if (land.mLeaves > 0)
			{
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				if (++land.mLeaves > 140)
					return false;
			}
			else if (land.mTicks % 900 == 700)
			{
				static const char* const LINES[3] = { "LOST CHILD AT THE ENTRANCE! IT'S MINE!", "TODAY'S SPECIAL: GARLIC! ALSO TOMORROW'S!", "PLEASE DON'T FEED THE BIG ONE!" };
				land.mLine.say(LINES[(land.mTicks / 900) % 3], 150);
			}
			return true;
		}

		void drawLand()
		{
			const Land& land = gLand;
			if (land.mTicks == 0)
				return;
			const int width = VideoOut::instance().getScreenWidth();
			Vec2i camera = getCamera();
			if (land.mShake > 0)
				camera.y += ((land.mShake / 2) & 1) ? 2 : -2;
			const int middle = camera.x + width / 2;

			for (int k = 0; k < 5; ++k)
			{
				// Far away, and in no hurry
				const int span = width + 120;
				const int x = (((k * 137 + land.mTicks / 6 - camera.x / 5) % span) + span) % span - 60;
				drawPicture(MUSTACHE, x, 24 + ((k * 53) % 44), 0x1f00, Color(1.0f, 1.0f, 1.0f, 0.85f), 0.0f, (k & 1) ? 0.7f : 1.0f);
			}
			const auto drawAt = [&](int picture, int place, int half, float scale = 1.0f)
			{
				const int x = getPlace(place, middle);
				if (x > camera.x - half && x < camera.x + width + half)
					drawPicture(picture, x - camera.x, roundToInt(getGround((float)x)) - camera.y + 3, 0x1f80, Color::WHITE, 0.0f, scale);
			};
			drawAt(GATE, 620, 110);
			static const int SIGN_PLACES[8] = { 330, 860, 1010, 1230, 1470, 1690, 1890, 80 };
			for (int k = 0; k < 8; ++k)
				drawAt(SIGN_0 + k, SIGN_PLACES[k], 100);
			static const int GARLIC_PLACES[6] = { 210, 760, 1120, 1360, 1590, 1980 };
			for (int k = 0; k < 6; ++k)
				drawAt(BIG_GARLIC, GARLIC_PLACES[k], 60, (k & 1) ? 0.75f : 1.0f);
			{
				const int x = getPlace(460, middle);
				if (x > camera.x - 90 && x < camera.x + width + 90)
				{
					const int ground = roundToInt(getGround((float)x)) - camera.y + 3;
					drawPicture(STATUE, x - camera.x, ground - 32, 0x1f81, Color::WHITE, 0.0f, 1.25f);
					drawPicture(PEDESTAL, x - camera.x, ground, 0x1f82);
					if ((land.mTicks & 32) != 0)
						drawBar((float)(x - 18 + (land.mTicks / 64) % 3 * 16), (float)(ground + camera.y - 74 - (land.mTicks / 64) % 2 * 20), 3.0f, 3.0f, Color(1.0f, 1.0f, 0.9f), 0x1f83);
				}
			}

			for (const Garlic& garlic : land.mGarlics)
			{
				if (garlic.mTicks > 640 && (garlic.mTicks & 4))
					continue;
				drawPicture(GARLIC, roundToInt(garlic.mPosition.x) - camera.x, roundToInt(garlic.mPosition.y) - camera.y + 1, 0x9e10, Color::WHITE, (garlic.mBounces < 4) ? std::sin((float)garlic.mTicks * 0.15f) * 0.4f : 0.0f);
			}
			for (const Resident& resident : land.mResidents)
				drawResident(resident, camera);
			if (land.mStars > 0)
			{
				for (int k = 0; k < 8; ++k)
				{
					const float angle = (float)k * 0.785f + 0.3f;
					const float distance = 8.0f + (float)land.mStars * 1.7f;
					const float size = std::max(7.0f - (float)land.mStars * 0.17f, 1.0f);
					const float x = land.mStarsAt.x + std::cos(angle) * distance, y = land.mStarsAt.y + std::sin(angle) * distance;
					drawBar(x - size, y, size * 2.0f + 1.0f, 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
					drawBar(x, y - size, 1.0f, size * 2.0f + 1.0f, Color(1.0f, 1.0f, 0.5f), 0x9e32);
				}
			}
		}

		void renderLand(Drawer& drawer, int width, int height, const std::string& from)
		{
			const Land& land = gLand;
			if (land.mTicks == 0)
				return;
			const int down = (height - (int)VideoOut::instance().getScreenHeight()) / 2;
			const Vec2i camera = getCamera();
			for (const Resident& resident : land.mResidents)
			{
				const int x = roundToInt(resident.mPosition.x) - camera.x;
				if (resident.mLine.mTicks > 0 && x > -20 && x < width + 20)
					drawSpeech(drawer, width, height, resident.mLine.mText, 1000, resident.mLine.mTicks, Vec2i(clamp(x, 30, width - 30), roundToInt(resident.mPosition.y - 60.0f * resident.mScale) - camera.y + down));
			}
			if (land.mLine.mTicks > 0)
				drawLoud(drawer, width, height, land.mLine.mText, land.mLine.mTicks, Vec2i(width / 2, 48));

			const float in = saturate((float)land.mTicks / 20.0f);
			const int y = height - roundToInt(in * 30.0f);
			drawer.drawRect(Recti(0, y, width, 30), Color(0.20f, 0.05f, 0.32f, 0.88f));
			drawer.drawRect(Recti(0, y, width, 2), Color(0.98f, 0.82f, 0.12f));
			drawer.printText(global::mOxyfontRegular, Recti(10, y + 5, 0, 10), "GARLIC " + std::to_string(std::min(land.mEaten, GARLIC_NEEDED)) + " / " + std::to_string(GARLIC_NEEDED), 1, Color(1.0f, 0.88f, 0.30f));
			drawer.printText(global::mOxyfontTiny, Recti(10, y + 18, 0, 10), "Take all of it, and he'll throw you out! Thanks to " + from, 1, Color::WHITE);
			const int left = std::max(LAND_TICKS - land.mTicks, 0) / 60;
			drawer.printText(global::mSonicFontC, Recti(width - 10, y + 7, 0, 18), String(0, "%d:%02d", left / 60, left % 60).toStdString(), 3, Color(1.0f, 0.9f, 0.4f));
		}
	}
}

#endif
