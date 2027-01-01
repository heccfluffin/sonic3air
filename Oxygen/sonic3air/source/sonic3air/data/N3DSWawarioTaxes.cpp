/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's tax office (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSWawarioTaxes.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSTaxArt.h"
#include "sonic3air/data/N3DSWawario.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/N3DSSpyProps.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSFlickbookItems.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/platform/3ds/N3DSTaxForms.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/FontCollection.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace wawariotaxes
	{
		namespace
		{
			using namespace pranktools;
			using namespace taxforms;
			using gearsounds::Sound;
			namespace props = spygame::props;

			EmulatorInterface& emu()	{ return EmulatorInterface::instance(); }

			// Everything's measured from the middle of the screen
			const int PAPER_X = -100, PAPER_Y = 36;
			const int DESK_Y = 166;
			const int PLAYER_X = -132;
			const int BOSS_X = 131;
			const uint16 ROOM_QUEUE = 0xf000;		// Above the HUD, and everything else of the game

			// These come out of the ROM: Launch Base has just the right walls for him, and what a view
			enum { WALL = taxart::NUM_PICTURES, VIEW, OUTSIDE, NUM_OFFICE_PICTURES };

			struct Pictures
			{
				DrawerTexture mPaper;
				DrawerTexture mTrays[2];
				DrawerTexture mGold;
				DrawerTexture mStamp;
				DrawerTexture mShredder;
				DrawerTexture mInspector[4];
				DrawerTexture mOutfit[4];
				DrawerTexture mThings[6];
				DrawerTexture mFolders[2], mFly[3], mCoins[3], mCup, mPot;
				bool mHasInspector = false;
				int mThingsOfForm = -1;
			};

			struct Show
			{
				bool mIsOpen = false;
				Office mOffice;
				std::unique_ptr<Pictures> mPictures;
				uint16 mInputBefore = 0;

				std::string mLine;
				int mLineTicks = 0;
				int mQuietTicks = 0;
				int mSaid[(int)Talk::_NUM] = { 0 };

				props::Prop mPose = props::WAWARIO_CLERK0;
				int mPoseTicks = 0;				// Until he's back at his "work"
				int mShake = 0;
				int mJoy = 0;					// Of the one behind the desk: above 0 good, below 0 not
				int mHop = 0;
				int mPile = 7;					// Papers
				int mMore = 0;					// He's found some
				uint8 mTurnedTo = 0;

				std::string mDestination;
				int mThrow = 0;					// Ticks since he decided that they won't need the door
				int mPick = 0;
			};
			Show gShow;

			uint64 gKeys[NUM_OFFICE_PICTURES] = { 0 };

			void say(const char* text, int ticks, props::Prop pose)
			{
				gShow.mLine = text;
				gShow.mLineTicks = ticks;
				gShow.mPose = pose;
				gShow.mPoseTicks = ticks;
				gShow.mQuietTicks = 0;
			}

			void sayAny(Talk talk, int ticks, props::Prop pose)
			{
				// One after the other, from somewhere on
				int& said = gShow.mSaid[(int)talk];
				if (said == 0)
					said = 1 + (int)(roll() * 20.0f);
				++said;
				say(getLine(talk, said), ticks, pose);
			}

			Input readInput()
			{
				Input input;
				const uint16 now = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const uint16 pressed = now & ~gShow.mInputBefore;
				gShow.mInputBefore = now;
				input.mButton = (pressed & 0x0070) != 0;
				input.mDirections[UP] = (pressed & 0x0001) != 0;
				input.mDirections[DOWN] = (pressed & 0x0002) != 0;
				input.mDirections[LEFT] = (pressed & 0x0004) != 0;
				input.mDirections[RIGHT] = (pressed & 0x0008) != 0;
				return input;
			}

			void playEvents(const Office& office)
			{
				const uint32_t events = office.mEvents;
				if (events & EVENT_NEW_FORM)
				{
					gearsounds::play(Sound::PAGE);
					gShow.mPile = std::max(gShow.mPile - 1, 0);
					if (gShow.mPile == 0)
					{
						gShow.mPile = 9;
						gShow.mMore = 90;
						say("OH! I FOUND SOME MORE!", 90, props::WAWARIO_CLERK3);
						playSound(0x5d);
						gShow.mShake = 16;
					}
					else if (office.mKind == Kind::HIDE)
						sayAny(Talk::INSPECTOR, 110, props::WAWARIO_CLERK2);
				}
				if (events & EVENT_GO)
					gearsounds::play(Sound::GO);
				if (events & EVENT_STAMP)
				{
					playSound(0x5d);
					gShow.mShake = 7;
				}
				if (events & EVENT_BLOT)
				{
					playSound(0x5f);
					gShow.mShake = 3;
				}
				if (events & EVENT_STEP)
				{
					gShow.mHop = 8;
					switch (office.mKind)
					{
						case Kind::SHRED:	gearsounds::play(Sound::BUZZ);		break;
						case Kind::HIDE:	gearsounds::play(Sound::BUY);		break;
						case Kind::PAY:		gearsounds::play(Sound::BUY);		break;
						case Kind::SIGN:	gearsounds::play(Sound::TAP);		break;
						default:			gearsounds::play(Sound::COUNT);		break;
					}
				}
				if (events & EVENT_MOVE)
					gearsounds::play(Sound::TAP);
				if (events & EVENT_WRONG)
				{
					gearsounds::play(Sound::REFUSED);
					gShow.mShake = 8;
				}
				if (events & EVENT_TURNS)
					gearsounds::play(Sound::PING);
				if (events & EVENT_SOLVED)
				{
					gearsounds::play(Sound::WIN);
					sayAny(Talk::SOLVED, 120, props::WAWARIO_CLERK3);
					gShow.mJoy = RESULT_TICKS;
				}
				if (events & EVENT_FAILED)
				{
					gearsounds::play(Sound::LOSE);
					const bool wasCaught = (office.mKind == Kind::HIDE && office.mLook == Office::Look::LOOKS);
					sayAny(wasCaught ? Talk::CAUGHT : Talk::FAILED, 120, props::WAWARIO_CLERK2);
					gShow.mJoy = -RESULT_TICKS;
					gShow.mShake = 12;
				}
				if (events & EVENT_CLOSING)
				{
					gearsounds::play(Sound::RINGING);
					say(getLine(Talk::CLOSING, 0), 96, props::WAWARIO_CLERK2);
				}
			}

			// ----- Painting -----

			Vec2i getPictureSize(int picture)
			{
				return (picture == WALL) ? Vec2i(400, 148) : (picture == VIEW) ? Vec2i(72, 70) : (picture == OUTSIDE) ? Vec2i(400, 240) : taxart::getSize(picture);
			}

			void paintFromRom(int picture, Bitmap& bitmap)
			{
				static const uint8 LAUNCH_BASE = 6;
				using Piece = romsprites::LevelPiece;
				bool isGood = false;
				if (picture == WALL)
				{
					std::vector<Piece> pieces;
					for (int x = 0; x < 400; x += 128)
					{
						pieces.push_back(Piece { false, 16640, 0, Recti(x, 0, std::min(128, 400 - x), 128) });
						pieces.push_back(Piece { false, 16640, 256, Recti(x, 128, std::min(128, 400 - x), 20) });
					}
					isGood = romsprites::drawLevelPieces(LAUNCH_BASE, 0, &pieces[0], pieces.size(), 400, 148, bitmap);
				}
				else if (picture == VIEW)
				{
					const Piece piece { true, 292, 26, Recti(0, 0, 72, 70) };
					isGood = romsprites::drawLevelPieces(LAUNCH_BASE, 0, &piece, 1, 72, 70, bitmap);
				}
				else
				{
					// The animated lights of the tower are only numbers in the level's own tiles, so it gets more of its bricks there
					const Piece pieces[3] = { { true, 232, 0, Recti(0, 0, 400, 240) }, { true, 240, 144, Recti(24, 144, 16, 48) }, { true, 240, 144, Recti(392, 144, 8, 48) } };
					isGood = romsprites::drawLevelPieces(LAUNCH_BASE, 0, pieces, 3, 400, 240, bitmap);
				}
				if (!isGood)
				{
					const Vec2i size = getPictureSize(picture);
					bitmap.create(size.x, size.y, (picture == WALL) ? 0xff482448 : 0xffd89048);
				}
			}

			void drawPicture(int picture, int x, int y, uint16 queue, bool flip = false, const Color& color = Color::WHITE)
			{
				// "x" is the middle, "y" the lower end
				RenderParts::instance().getSpriteManager().drawCustomSprite(getPicture(picture), Vec2i(x, y - getPictureSize(picture).y / 2), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color);
			}

			void setTexture(DrawerTexture& texture, int picture)
			{
				taxart::paint(picture, texture.accessBitmap());
				texture.bitmapUpdated();
			}

			// The usual small letters have a dark shadow, which makes them hard to read on paper
			Font& getInkFont()
			{
				static Font font;
				static bool isRegistered = false;
				if (!isRegistered)
					FontCollection::instance().registerManagedFont(font, "oxyfont_tiny");
				isRegistered = true;
				return font;
			}

			// Robotnik, as a tax collector. His own jacket in the colors of a suit, with a shirt below it; the rest is laid over it, see "taxart::OUTFIT"
			void wearSuit(Bitmap& bitmap, int down)
			{
				if (bitmap.getWidth() != 32 || bitmap.getHeight() != 56)
					return;
				const auto toColor = [](uint32 rgb)  { return 0xff000000 | ((rgb & 0xff) << 16) | (rgb & 0xff00) | (rgb >> 16); };
				const uint32 WHITE = toColor(0xfcfcfc), LIGHT = toColor(0xb4b4d8), GRAY = toColor(0x6c6c90), CLOTH = toColor(0x484870), DARK = toColor(0x242448);
				for (int y = 12 + down; y < 56; ++y)
				{
					for (int x = 0; x < 32; ++x)
					{
						uint32& pixel = bitmap.getData()[x + y * 32];
						if ((pixel >> 24) == 0)
							continue;
						const int r = pixel & 0xff, g = (pixel >> 8) & 0xff, b = (pixel >> 16) & 0xff, row = y - down;
						const bool isRed = (r > 200 && g < 60), isDarkRed = (r > 100 && r < 200 && g < 60);
						const bool isYellow = (r > 200 && g > 150 && b < 80), isBrown = (r > 150 && r < 210 && g > 80 && g < 140 && b < 100);
						if (row == 12 && !isYellow && !isBrown)
							continue;			// Still his mustache
						if ((isRed || isDarkRed) && x >= 7 && x <= 12 && row <= 20)
							pixel = (x > 8) ? WHITE : LIGHT;
						else if (isRed)
							pixel = ((x & 3) == 1) ? GRAY : CLOTH;
						else if (isDarkRed)
							pixel = DARK;
						else if (isYellow)
							pixel = GRAY;
						else if (isBrown)
							pixel = CLOTH;
						else if (r < 60 && g < 60 && row >= 26 && row < 38 && (x % 5) == 2 && x > 3 && x < 28)
							pixel = DARK;
					}
				}
			}

			void preparePictures()
			{
				if (!gShow.mPictures)
				{
					using ArtLoad = romsprites::ArtLoad;
					gShow.mPictures = std::make_unique<Pictures>();
					Pictures& pictures = *gShow.mPictures;
					setTexture(pictures.mPaper, taxart::PAPER);
					for (int k = 0; k < 2; ++k)
						setTexture(pictures.mTrays[k], taxart::TRAY + k);
					setTexture(pictures.mGold, taxart::GOLD);
					setTexture(pictures.mStamp, taxart::STAMP);
					setTexture(pictures.mShredder, taxart::SHREDDER);
					for (int k = 0; k < 2; ++k)
						setTexture(pictures.mFolders[k], taxart::FOLDER + k);
					for (int k = 0; k < 3; ++k)
					{
						setTexture(pictures.mFly[k], taxart::FLY + k);
						setTexture(pictures.mCoins[k], taxart::COIN + k);
					}
					setTexture(pictures.mCup, taxart::CUP);
					setTexture(pictures.mPot, taxart::POT);
					// A complete stranger. Two frames calm, two with his mustache flaring
					pictures.mHasInspector = true;
					for (int k = 0; k < 4; ++k)
					{
						const romsprites::RomSprite sprite = { { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x76, 0 } }, 0x069e80, { { 0x06847c, 0x8466, (uint8)k, 0, 0, 0x200 } } };
						pictures.mHasInspector = romsprites::draw(sprite, false, pictures.mInspector[k].accessBitmap()) && pictures.mHasInspector;
						wearSuit(pictures.mInspector[k].accessBitmap(), (k == 1) ? 1 : 0);
						pictures.mInspector[k].bitmapUpdated();
						setTexture(pictures.mOutfit[k], taxart::OUTFIT + k);
					}
				}
				Pictures& pictures = *gShow.mPictures;
				const Office& office = gShow.mOffice;
				if ((office.mKind == Kind::SORT || office.mKind == Kind::BALANCE) && pictures.mThingsOfForm != office.mForm)
				{
					pictures.mThingsOfForm = office.mForm;
					const bool isPile = (office.mKind == Kind::BALANCE);
					for (size_t k = 0; k < (isPile ? office.mPile.size() : office.mThings.size()) && k < 6; ++k)
					{
						Bitmap& bitmap = pictures.mThings[k].accessBitmap();
						bitmap.create(flickbook::ITEM_SIZE, flickbook::ITEM_SIZE, 0);
						const int item = flickbook::findItem(isPile ? office.mPile[k] : office.mThings[k].mName);
						if (item >= 0)
							flickbook::paintItem(reinterpret_cast<uint32_t*>(bitmap.getData()), item);
						pictures.mThings[k].bitmapUpdated();
					}
				}
			}

#include "sonic3air/data/N3DSWawarioTaxThrow.h"

			void drawPictureAt(Drawer& drawer, DrawerTexture& texture, float x, float y, float scale = 1.0f, const Color& color = Color::WHITE)
			{
				const Vec2i size = texture.getSize();
				drawer.drawRect(Rectf(x, y, (float)size.x * scale, (float)size.y * scale), texture, color);
			}

			void drawBox(Drawer& drawer, const Recti& rect, const Color& edge, const Color& inside, int thickness = 1)
			{
				// A button with cut corners: light from above, dark below, striped where that begins
				const int width = rect.width - thickness * 2, height = rect.height - thickness * 2, x = rect.x + thickness, y = rect.y + thickness;
				const Color light(std::min(inside.r * 1.15f + 0.12f, 1.0f), std::min(inside.g * 1.15f + 0.12f, 1.0f), std::min(inside.b * 1.15f + 0.12f, 1.0f), inside.a), shade(inside.r * 0.66f, inside.g * 0.64f, inside.b * 0.74f, inside.a);
				drawer.drawRect(Recti(rect.x + 1, rect.y, rect.width - 2, rect.height), edge);
				drawer.drawRect(Recti(rect.x, rect.y + 1, rect.width, rect.height - 2), edge);
				drawer.drawRect(Recti(x, y, width, height), inside);
				drawer.drawRect(Recti(x, y, width, 1), light);
				drawer.drawRect(Recti(x, y, 1, height), light);
				drawer.drawRect(Recti(x, y + height - 2, width, 2), shade);
				drawer.drawRect(Recti(x + width - 1, y + 1, 1, height - 1), shade);
				for (int k = x + 1; k < x + width - 1; k += 2)
					drawer.drawRect(Recti(k, y + height - 3, 1, 1), shade);
			}

			void printLoud(Drawer& drawer, Font& font, const Recti& rect, const std::string& text, const Color& color, const Color& edge)
			{
				for (int k = 0; k < 4; ++k)
					drawer.printText(font, rect + Vec2i((k & 1) ? 1 : -1, (k & 2) ? 1 : -1), text, 5, edge);
				drawer.printText(font, rect, text, 5, color);
			}

			void drawArrow(Drawer& drawer, int direction, int middleX, int middleY, int size, const Color& color, const Color& edge)
			{
				for (int pass = 0; pass < 2; ++pass)
				{
					const int reach = (pass == 0) ? size + 2 : size;
					const Color& now = (pass == 0) ? edge : color;
					for (int k = 0; k < reach; ++k)
					{
						// The tip first, then the shaft
						const int half = (k * 2 <= reach + 1) ? k : reach / 3;
						const int at = k - reach / 2 - ((pass == 0) ? 0 : 0);
						const bool lies = (direction == LEFT || direction == RIGHT);
						const int along = (direction == UP || direction == LEFT) ? at : -at;
						const Recti rect = lies ? Recti(middleX + along, middleY - half, 1, half * 2 + 1) : Recti(middleX - half, middleY + along, half * 2 + 1, 1);
						drawer.drawRect(rect, now);
						if (pass == 1 && half > 0)
						{
							// Two sides, like something cut out of metal
							const Color light(std::min(now.r + 0.3f, 1.0f), std::min(now.g + 0.3f, 1.0f), std::min(now.b + 0.3f, 1.0f), now.a), shade(now.r * 0.6f, now.g * 0.55f, now.b * 0.7f, now.a);
							drawer.drawRect(Recti(rect.x, rect.y, 1, 1), light);
							if (half > 1)
								drawer.drawRect(lies ? Recti(rect.x, middleY + 1, 1, half) : Recti(middleX + 1, rect.y, half, 1), shade);
						}
					}
				}
			}

			const Color INK(0.14f, 0.12f, 0.30f);
			const Color RED_INK(0.82f, 0.10f, 0.12f);
			const Color GREEN_INK(0.08f, 0.52f, 0.18f);
			const Color NO_EDGE(1.0f, 1.0f, 1.0f, 0.0f);

			void drawMustache(Drawer& drawer, int x, int y, const Color& color)
			{
				// What his stamp looks like
				static const int8 ROWS[7][4] = { { -14, -12, 12, 14 }, { -14, -10, 10, 14 }, { -13, -7, 7, 13 }, { -12, 0, 0, 12 }, { -10, -1, 1, 10 }, { -8, -2, 2, 8 }, { -6, -3, 3, 6 } };
				for (int k = 0; k < 7; ++k)
				{
					drawer.drawRect(Recti(x + ROWS[k][0], y + k, ROWS[k][1] - ROWS[k][0] + 1, 1), color);
					drawer.drawRect(Recti(x + ROWS[k][2], y + k, ROWS[k][3] - ROWS[k][2] + 1, 1), color);
				}
			}

			void renderStamps(Drawer& drawer, const Office& office, int x, int y)
			{
				const int line = y + 82;
				for (float blot : office.mBlots)
				{
					const int at = x + 10 + roundToInt(blot * 180.0f);
					drawer.drawRect(Recti(at - 6, line + 9, 12, 7), Color(0.55f, 0.10f, 0.14f));
					drawer.drawRect(Recti(at - 4, line + 7, 8, 11), Color(0.55f, 0.10f, 0.14f));
					drawer.drawRect(Recti(at + 8, line + 14, 2, 2), Color(0.55f, 0.10f, 0.14f));
				}
				for (const Office::Box& box : office.mBoxes)
				{
					const int at = x + 10 + roundToInt(box.mX * 180.0f);
					drawBox(drawer, Recti(at - 19, line, 38, 24), box.mIsStamped ? GREEN_INK : INK, box.mIsStamped ? Color(0.86f, 1.0f, 0.86f) : Color(0.94f, 0.94f, 1.0f), 2);
					if (box.mIsStamped)
						drawMustache(drawer, at, line + 9, RED_INK);
					else
						drawer.printText(getInkFont(), Recti(at - 19, line, 38, 24), "STAMP", 5, Color(0.55f, 0.55f, 0.75f));
				}
				if (office.mPhase != Phase::WORK && !office.mWasSolved && office.mPhase != Phase::INTRO)
					return;
				const float down = (office.mStampTicks < 5) ? 1.0f : saturate(1.0f - (float)(office.mStampTicks - 8) / 8.0f);
				drawPictureAt(drawer, gShow.mPictures->mStamp, (float)x + 10.0f + office.mMarker * 180.0f - 18.0f, (float)line - 40.0f + down * 20.0f);
			}

			void renderThings(Drawer& drawer, const Office& office, int x, int y)
			{
				drawer.printText(getInkFont(), Recti(x, y + 21, 200, 10), getRule(office.mRule).mText, 5, RED_INK);
				const int ticks = office.mThingTicks;
				const Recti bin(x + 7, y + 82, 50, 28), box(x + 140, y + 82, 50, 28);
				const bool justDone = (ticks < 14 && office.mFlies != 0);
				const Color flash = office.mFlewRight ? Color(0.75f, 1.0f, 0.75f) : Color(1.0f, 0.72f, 0.72f);
				for (int k = 0; k < 2; ++k)
				{
					const Recti& rect = (k == 0) ? bin : box;
					drawPictureAt(drawer, gShow.mPictures->mTrays[k], (float)rect.x, (float)rect.y);
					if (justDone && (office.mFlies > 0) == (k == 1))
						drawer.drawRect(Recti(rect.x + 4, rect.y + 12, 42, 7), flash);
					drawer.printText(getInkFont(), rect + Vec2i(0, 2), (k == 0) ? "BIN" : "DEDUCT", 5, INK);
				}
				drawArrow(drawer, LEFT, x + 32, y + 70, 11, Color(0.72f, 0.10f, 0.12f), INK);
				drawArrow(drawer, RIGHT, x + 165, y + 70, 11, Color(0.86f, 0.72f, 0.14f), INK);
				if (justDone && office.mDone > 0)
				{
					const float way = (float)ticks / 14.0f;
					drawPictureAt(drawer, gShow.mPictures->mThings[office.mDone - 1], (float)x + 100.0f + (float)office.mFlies * way * 69.0f - 25.0f * (1.0f - way * 0.6f), (float)y + 38.0f + way * 52.0f - std::sin(way * PI_FLOAT) * 22.0f, 1.5f * (1.0f - way * 0.6f), Color(1.0f, 1.0f, 1.0f, 1.0f - way * 0.5f));
				}
				if (office.mDone < (int)office.mThings.size() && office.mPhase != Phase::RESULT)
				{
					const float in = saturate((float)ticks / 7.0f);
					const float size = 1.5f * (0.4f + 0.6f * in);
					drawPictureAt(drawer, gShow.mPictures->mThings[office.mDone], (float)x + 100.0f - 17.0f * size, (float)y + 63.0f - 17.0f * size - (1.0f - in) * 20.0f, size);
				}
			}

			void renderQuestion(Drawer& drawer, const Office& office, int x, int y)
			{
				drawer.printText(getInkFont(), Recti(x, y + 22, 200, 12), office.mQuestion.mText, 5, INK);
				for (int k = 0; k < 3; ++k)
				{
					const Recti rect(x + 16, y + 39 + k * 22, 168, 18);
					const bool isChosen = (office.mChoice == k);
					const bool isOver = (office.mPhase == Phase::RESULT);
					const bool isRight = (office.mQuestion.mRight == k);
					const Color inside = (isOver && isRight) ? Color(0.72f, 1.0f, 0.72f) : (isOver && isChosen) ? Color(1.0f, 0.72f, 0.72f) : isChosen ? Color(1.0f, 0.93f, 0.55f) : Color(0.94f, 0.94f, 1.0f);
					drawBox(drawer, rect, isChosen ? RED_INK : Color(0.62f, 0.62f, 0.82f), inside, isChosen ? 2 : 1);
					drawer.printText(getInkFont(), rect, office.mQuestion.mAnswers[k], 5, INK);
				}
			}

			void renderSignature(Drawer& drawer, const Office& office, int x, int y)
			{
				// Loops and hooks, and far too much of everything
				const float share = (float)office.mDone / (float)SIGN_STROKES;
				const int points = roundToInt(share * 420.0f);
				Vec2f pen((float)x + 26.0f, (float)y + 74.0f);
				for (int k = 0; k <= points; ++k)
				{
					const float t = (float)k / 420.0f;
					const float fade = 1.0f - 0.45f * t;
					pen.x = (float)x + 26.0f + t * 138.0f + std::sin(t * 50.0f) * 7.0f * fade;
					pen.y = (float)y + 70.0f - std::sin(t * 50.0f * 0.5f + 0.4f) * 19.0f * fade + std::cos(t * 91.0f) * 4.0f + ((t > 0.9f) ? (t - 0.9f) * 120.0f : 0.0f);
					drawer.drawRect(Recti(roundToInt(pen.x), roundToInt(pen.y), 2, 2), Color(0.10f, 0.15f, 0.65f));
				}
				drawer.drawRect(Recti(x + 20, y + 94, 160, 1), INK);
				drawer.printText(getInkFont(), Recti(x + 20, y + 96, 160, 9), "WAWARIO, HIMSELF, HONEST", 5, Color(0.55f, 0.55f, 0.75f));
				if (office.mPhase == Phase::RESULT)
					return;
				// The pen, and where it has to go
				for (int k = 0; k < 18; ++k)
					drawer.drawRect(Recti(roundToInt(pen.x) + 2 + k / 2, roundToInt(pen.y) - 2 - k, 3, 1), (k < 3) ? INK : (k > 14) ? Color(0.95f, 0.75f, 0.15f) : Color(0.80f, 0.10f, 0.15f));
				const bool left = office.mPenIsLeft;
				drawArrow(drawer, LEFT, x + 14, y + 36, left ? 15 : 11, left ? Color(1.0f, 0.55f, 0.10f) : Color(0.80f, 0.80f, 0.92f), Color::WHITE);
				drawArrow(drawer, RIGHT, x + 186, y + 36, left ? 11 : 15, left ? Color(0.80f, 0.80f, 0.92f) : Color(1.0f, 0.55f, 0.10f), Color::WHITE);
			}

			void renderShredder(Drawer& drawer, const Office& office, int x, int y)
			{
				const float share = (float)office.mDone / (float)std::max(office.mNeeded, 1);
				const int shake = (gShow.mHop > 0) ? ((gShow.mHop & 1) ? 1 : -1) : 0;
				const int top = y + 24 + roundToInt(share * 44.0f);
				if (office.mDone < office.mNeeded)
				{
					drawBox(drawer, Recti(x + 72 + shake, top, 56, y + 70 - top), INK, Color(1.0f, 0.97f, 0.82f));
					for (int k = 0; k < 4 && top + 8 + k * 9 < y + 66; ++k)
						drawer.printText(getInkFont(), Recti(x + 72 + shake, top + 4 + k * 9, 56, 9), (k == 0) ? "SECRET" : (k == 1) ? "GOLD: YES" : (k == 2) ? "LOTS" : "OOPS", 5, RED_INK);
				}
				drawPictureAt(drawer, gShow.mPictures->mShredder, (float)(x + 40 + shake), (float)(y + 62));
				// What's left of the truth
				for (int k = 0; k < 11; ++k)
				{
					const int length = clamp(office.mDone * 2 + ((k * 7) % 5) - 4, 0, 30);
					const int sway = roundToInt(std::sin((float)(office.mTicks + k * 9) * 0.15f) * 2.0f);
					drawer.drawRect(Recti(x + 48 + k * 9 + sway, y + 107, 4, length), (k & 1) ? Color(1.0f, 0.97f, 0.82f) : Color(0.90f, 0.85f, 0.72f));
				}
			}

			void renderInspector(Drawer& drawer, const Office& office, int middle, int down)
			{
				// Without a paper: he's standing right there, and so is the gold
				const int ticks = office.mPhaseTicks;
				const bool isOver = (office.mPhase == Phase::RESULT);
				const bool looks = (office.mLook == Office::Look::LOOKS);
				const bool turns = (office.mLook == Office::Look::TURNS);
				const bool wasCaught = (isOver && !office.mWasSolved);
				int frame = ((office.mTicks / 16) & 1);
				if (looks || wasCaught)
					frame = wasCaught ? (2 + ((ticks / 5) & 1)) : 2;
				const bool flip = !(looks || turns || wasCaught);			// Away from it
				float walk = (office.mPhase == Phase::INTRO) ? (1.0f - saturate((float)ticks / 40.0f)) : (isOver && !wasCaught) ? saturate((float)(ticks - 14) / 40.0f) : 0.0f;
				const int x = middle + 52 + roundToInt(walk * 190.0f) + (wasCaught ? ((ticks / 2) & 1) * 2 : 0);
				const int y = down + 113 - ((walk > 0.0f) ? (office.mTicks / 5 & 1) * 2 : 0);
				Pictures& pictures = *gShow.mPictures;
				const Vec2f uv0(flip ? 1.0f : 0.0f, 0.0f), uv1(flip ? 0.0f : 1.0f, 1.0f);
				const auto drawFlipped = [&](DrawerTexture& texture, int left, int top)
				{
					const Vec2i size = texture.getSize();
					drawer.drawRect(Rectf((float)left, (float)top, (float)size.x, (float)size.y), texture, uv0, uv1, Color::WHITE);
				};
				if (pictures.mHasInspector)
				{
					const Vec2i size = pictures.mInspector[frame].getSize(), outfit = pictures.mOutfit[frame].getSize();
					const int left = flip ? (x + 16 - size.x) : (x - 16);
					drawFlipped(pictures.mInspector[frame], left, y);
					drawFlipped(pictures.mOutfit[frame], flip ? (x + 16 + taxart::OUTFIT_CORNER.x - outfit.x) : (x - 16 - taxart::OUTFIT_CORNER.x), y - taxart::OUTFIT_CORNER.y);
				}
				if (turns || looks || wasCaught)
				{
					const bool blink = turns && ((office.mTicks / 4) & 1);
					if (!blink)
						printLoud(drawer, global::mSonicFontC, Recti(x - 20, y - 46, 40, 20), turns ? "?" : "!", turns ? Color(1.0f, 0.9f, 0.3f) : Color(1.0f, 0.25f, 0.2f), Color(0.1f, 0.0f, 0.1f));
				}
				if (looks || wasCaught)
				{
					// Those eyes!
					for (int k = 0; k < 90; k += 2)
						drawer.drawRect(Recti(x - 14 - k, y + 6 + k * 2 / 5 - k / 8, 2, 4 + k / 3), Color(1.0f, 0.3f, 0.2f, 0.34f * (1.0f - (float)k / 110.0f)));
				}

				// Ten bars, the top one goes first
				static const int8 BARS[10][2] = { { 0, 3 }, { -10, 2 }, { 10, 2 }, { -20, 1 }, { 0, 1 }, { 20, 1 }, { -30, 0 }, { -10, 0 }, { 10, 0 }, { 30, 0 } };
				const auto drawBarOfGold = [&](int atX, int atY)
				{
					drawPictureAt(drawer, gShow.mPictures->mGold, (float)(atX - 11), (float)(atY - 12));
				};
				for (int k = 9; k >= office.mDone; --k)
					drawBarOfGold(middle - 40 + BARS[k][0], down + DESK_Y - 1 - BARS[k][1] * 11);
				if (gShow.mHop > 0 && office.mDone > 0 && office.mDone <= 10 && !wasCaught)
				{
					const float way = 1.0f - (float)gShow.mHop / 8.0f;
					const int8* bar = BARS[office.mDone - 1];
					drawBarOfGold(middle - 40 + roundToInt((float)bar[0] * (1.0f - way) - way * 50.0f), down + DESK_Y - 1 - roundToInt((float)bar[1] * 11.0f * (1.0f - way) + std::sin(way * PI_FLOAT) * 18.0f));
				}
			}

			void renderRoute(Drawer& drawer, const Office& office, int x, int y)
			{
				const int shake = (office.mShake > 0) ? (((office.mShake / 2) & 1) ? 2 : -2) : 0;
				for (int k = 0; k < (int)office.mRoute.size(); ++k)
				{
					const bool isDone = (k < office.mDone), isNext = (k == office.mDone && office.mPhase != Phase::RESULT);
					const Recti rect(x + 7 + k * 27 + (isNext ? shake : 0), y + 46 - (isNext ? 3 : 0), 24, isNext ? 32 : 26);
					drawBox(drawer, rect, isNext ? RED_INK : INK, isDone ? Color(0.72f, 1.0f, 0.72f) : isNext ? ((office.mShake > 0) ? Color(1.0f, 0.72f, 0.72f) : Color(1.0f, 0.93f, 0.55f)) : Color(0.94f, 0.94f, 1.0f), isNext ? 2 : 1);
					drawArrow(drawer, office.mRoute[(size_t)k], rect.x + rect.width / 2, rect.y + rect.height / 2, isNext ? 15 : 12, isDone ? GREEN_INK : isNext ? RED_INK : Color(0.35f, 0.35f, 0.60f), NO_EDGE);
				}
				static const char* const DESKS[8] = { "DESK 1", "ALSO DESK 1", "THE OTHER DESK", "LUNCH", "DESK 1 AGAIN", "A CLOSET", "MY COUSIN'S DESK", "DONE! ...FOR NOW" };
				drawer.printText(getInkFont(), Recti(x, y + 84, 200, 12), "NEXT: " + std::string(DESKS[clamp(office.mDone, 0, 7)]), 5, INK);
			}

			void renderPile(Drawer& drawer, const Office& office, int x, int y)
			{
				const int down = y + 108;
				const bool fell = (office.mPhase == Phase::RESULT && !office.mWasSolved && std::fabs(office.mTilt) >= 1.0f);
				const float side = (office.mTilt < 0.0f) ? -1.0f : 1.0f;
				drawBox(drawer, Recti(x + 72, down, 56, 6), Color(0.28f, 0.16f, 0.0f), Color(0.98f, 0.72f, 0.10f));
				for (int k = 0; k < (int)office.mPile.size(); ++k)
				{
					const float up = (float)k * 20.0f;
					float atX = (float)x + 100.0f + std::sin(office.mTilt * 0.85f) * (up + 8.0f) * 1.1f;
					float atY = (float)down - 23.0f - up * std::cos(office.mTilt * 0.85f);
					if (fell)
					{
						// All over the place
						const float ticks = (float)std::min(office.mPhaseTicks, 26);
						atX += side * ticks * (0.5f + (float)k * 0.5f);
						atY = std::min(atY + ticks * ticks * 0.16f, (float)down - 17.0f);
					}
					drawPictureAt(drawer, gShow.mPictures->mThings[k], atX - 12.0f, atY, 0.72f);
				}
				// Which way it leans
				const bool isClose = (std::fabs(office.mTilt) > 0.55f);
				drawArrow(drawer, LEFT, x + 20, y + 66, 15, (office.mTilt > 0.08f) ? (isClose ? Color(1.0f, 0.25f, 0.12f) : Color(1.0f, 0.55f, 0.10f)) : Color(0.80f, 0.80f, 0.92f), INK);
				drawArrow(drawer, RIGHT, x + 180, y + 66, 15, (office.mTilt < -0.08f) ? (isClose ? Color(1.0f, 0.25f, 0.12f) : Color(1.0f, 0.55f, 0.10f)) : Color(0.80f, 0.80f, 0.92f), INK);
				for (int k = 0; k < office.mNeeded; ++k)
					drawBox(drawer, Recti(x + 10 + k * 9, y + 20, 7, 7), INK, (k < office.mDone) ? Color(0.35f, 0.90f, 0.40f) : Color(0.94f, 0.94f, 1.0f));
			}

			void renderFly(Drawer& drawer, const Office& office, int x, int y)
			{
				static const Vec2i PLACES[4] = { Vec2i(36, 66), Vec2i(164, 66), Vec2i(100, 36), Vec2i(100, 97) };
				const int shake = (office.mShake > 0) ? (((office.mShake / 2) & 1) ? 2 : -2) : 0;
				for (int k = 0; k < 4; ++k)
				{
					const bool isMissed = (office.mHitTicks < 18 && !office.mWasHit && office.mHitAt == k);
					drawBox(drawer, Recti(x + PLACES[k].x - 21 + (isMissed ? shake : 0), y + PLACES[k].y - 15, 42, 30), isMissed ? RED_INK : Color(0.62f, 0.62f, 0.82f), isMissed ? Color(1.0f, 0.72f, 0.72f) : Color(0.94f, 0.94f, 1.0f));
					drawArrow(drawer, k, x + PLACES[k].x, y + PLACES[k].y, 15, Color(0.78f, 0.78f, 0.92f), NO_EDGE);
				}
				drawer.printText(getInkFont(), Recti(x + 70, y + 61, 60, 10), std::to_string(office.mDone) + " OF " + std::to_string(office.mNeeded), 5, INK);
				if (office.mHitTicks < 22 && office.mWasHit)
					drawPictureAt(drawer, gShow.mPictures->mFly[2], (float)(x + PLACES[office.mHitAt].x - 16), (float)(y + PLACES[office.mHitAt].y - 14));
				if (office.mPhase == Phase::RESULT && office.mWasSolved)
					return;
				const float way = saturate((float)office.mFlyTicks / (float)FLY_TICKS);
				const Vec2i& from = PLACES[office.mFlyBefore];
				const Vec2i& to = PLACES[office.mFly];
				const float atX = (float)from.x + (float)(to.x - from.x) * way + ((way < 1.0f) ? 0.0f : std::sin((float)office.mTicks * 0.9f));
				const float atY = (float)from.y + (float)(to.y - from.y) * way - std::sin(way * PI_FLOAT) * 16.0f;
				drawPictureAt(drawer, gShow.mPictures->mFly[(office.mTicks / 2) & 1], (float)x + atX - 16.0f, (float)y + atY - 14.0f);
			}

			void renderCoins(Drawer& drawer, const Office& office, int x, int y)
			{
				const int shake = (office.mShake > 0) ? (((office.mShake / 2) & 1) ? 2 : -2) : 0;
				const auto box = [&](int left, const char* text, int value, const Color& color)
				{
					drawBox(drawer, Recti(left, y + 20, 84, 20), INK, Color(0.94f, 0.94f, 1.0f));
					drawer.printText(getInkFont(), Recti(left + 7, y + 20, 50, 20), text, 4, INK);
					drawer.printText(getInkFont(), Recti(left + 7, y + 20, 70, 20), std::to_string(value), 6, color);
				};
				box(x + 12, "HE OWES", office.mNeeded, RED_INK);
				box(x + 104 + shake, "PAID", office.mDone, (office.mShake > 0) ? RED_INK : GREEN_INK);
				static const int WIDE[3] = { 21, 27, 33 };
				for (int k = 0; k < 3; ++k)
				{
					const int middle = x + 38 + k * 62;
					const bool isPaid = (office.mLastCoin == COINS[k] && office.mCoinTicks < 12);
					drawArrow(drawer, (k == 0) ? LEFT : (k == 1) ? UP : RIGHT, middle, y + 54, 13, isPaid ? Color(1.0f, 0.55f, 0.10f) : Color(0.80f, 0.80f, 0.92f), INK);
					drawPictureAt(drawer, gShow.mPictures->mCoins[k], (float)middle - (float)WIDE[k] * 0.5f, (float)(y + 88 - WIDE[k] / 2));
					drawer.printText(getInkFont(), Recti(middle - 20, y + 82, 39, 12), std::to_string(COINS[k]), 5, Color(0.28f, 0.10f, 0.0f));
					if (isPaid)
					{
						const float way = (float)office.mCoinTicks / 12.0f;
						drawPictureAt(drawer, gShow.mPictures->mCoins[k], (float)middle - (float)WIDE[k] * 0.5f + ((float)(x + 146) - (float)middle) * way, (float)(y + 88 - WIDE[k] / 2) - 58.0f * way, 1.0f - way * 0.5f);
					}
				}
			}

			void renderFolders(Drawer& drawer, const Office& office, int x, int y)
			{
				const bool isOver = (office.mPhase == Phase::RESULT);
				const bool showsForm = (office.mSwapTicks < -10 && office.mSwaps > 0) || isOver;
				const bool choosing = (office.mPhase == Phase::WORK && office.mSwaps == 0);
				const float way = (office.mSwaps == 0 || office.mSwapTicks < 0) ? 1.0f : saturate((float)office.mSwapTicks / (float)SWAP_TICKS);
				for (int pass = 0; pass < 2; ++pass)
				{
					for (int k = 0; k < 3; ++k)
					{
						const int from = office.mPlacesBefore[k], to = office.mPlaces[k];
						const bool inFront = (to >= from);			// One passes in front, the other one behind
						if (inFront != (pass == 1))
							continue;
						const float atX = (float)x + 12.0f + 63.0f * ((float)from + (float)(to - from) * way);
						const float atY = (float)y + 52.0f + ((to == from) ? 0.0f : std::sin(way * PI_FLOAT) * (inFront ? 14.0f : -14.0f));
						if (isOver && office.mPicked == k)
							drawBox(drawer, Recti(roundToInt(atX) - 5, roundToInt(atY) + 5, 60, 46), office.mWasSolved ? GREEN_INK : RED_INK, office.mWasSolved ? Color(0.72f, 1.0f, 0.72f) : Color(1.0f, 0.72f, 0.72f), 2);
						drawPictureAt(drawer, gShow.mPictures->mFolders[(showsForm && k == (int)office.mRoute[0]) ? 1 : 0], atX, atY);
					}
				}
				for (int k = 0; k < 3 && choosing; ++k)
					drawArrow(drawer, (k == 0) ? LEFT : (k == 1) ? UP : RIGHT, x + 37 + k * 63, y + 40 + ((office.mTicks / 8) & 1), 15, Color(1.0f, 0.55f, 0.10f), INK);
			}

			void renderCoffee(Drawer& drawer, const Office& office, int x, int y)
			{
				static const int INSIDE = 54;
				const int cupX = x + 60, cupY = y + 54, floor = cupY + 56;
				const int level = roundToInt(office.mLevel * (float)INSIDE), line = floor - roundToInt(office.mLine * (float)INSIDE), reach = roundToInt(LINE_REACH * (float)INSIDE);
				drawer.drawRect(Recti(cupX + 4, cupY, 47, 56), Color(0.90f, 0.95f, 1.0f));
				drawer.drawRect(Recti(cupX + 4, line - reach, 47, reach * 2 + 1), Color(0.72f, 1.0f, 0.72f));
				const bool pours = (office.mPhase == Phase::WORK && office.mPourTicks == 0);
				if (pours)
				{
					const int sway = (office.mTicks / 3) & 1;
					drawer.drawRect(Recti(cupX + 33 + sway, y + 40, 5, floor - level - y - 40), Color(0.42f, 0.20f, 0.04f));
					drawer.drawRect(Recti(cupX + 34 + sway, y + 40, 2, floor - level - y - 40), Color(0.72f, 0.42f, 0.14f));
				}
				if (level > 0)
				{
					drawer.drawRect(Recti(cupX + 4, floor - level, 47, level), Color(0.34f, 0.15f, 0.03f));
					drawer.drawRect(Recti(cupX + 7, floor - level, 6, level), Color(0.50f, 0.25f, 0.06f));
					drawer.drawRect(Recti(cupX + 40, floor - level, 11, level), Color(0.22f, 0.08f, 0.02f));
					drawer.drawRect(Recti(cupX + 4, floor - level, 47, 2), Color(0.85f, 0.62f, 0.32f));
				}
				drawPictureAt(drawer, gShow.mPictures->mCup, (float)cupX, (float)cupY);
				drawer.drawRect(Recti(cupX - 4, line, 59, 1), RED_INK);
				drawArrow(drawer, RIGHT, cupX - 10, line, 9, RED_INK, NO_EDGE);
				drawPictureAt(drawer, gShow.mPictures->mPot, (float)(cupX + 32), (float)(y + 15 - (pours ? 0 : 4)));
				drawer.printText(getInkFont(), Recti(x + 8, y + 22, 60, 10), "CUP " + std::to_string(std::min(office.mDone + 1, office.mNeeded)) + " OF " + std::to_string(office.mNeeded), 1, INK);
			}

			void renderForm(Drawer& drawer, const Office& office, int middle, int down)
			{
				const float ticks = (float)office.mPhaseTicks;
				float shift = 0.0f;
				if (office.mPhase == Phase::INTRO)
					shift = -(1.0f - saturate(ticks / 14.0f)) * 150.0f;
				else if (office.mPhase == Phase::RESULT && ticks > (float)(RESULT_TICKS - 12))
					shift = -(ticks - (float)(RESULT_TICKS - 12)) / 12.0f * 190.0f;		// Done, and out of sight
				const int x = middle + PAPER_X, y = down + PAPER_Y + roundToInt(shift);
				if (office.mKind != Kind::HIDE)
				{
					drawPictureAt(drawer, gShow.mPictures->mPaper, (float)x, (float)y);
					drawer.printText(global::mOxyfontTiny, Recti(x + 2, y + 2, 196, 12), getTitle(office.mKind, office.mTitle), 5, Color(1.0f, 0.97f, 0.72f));
				}
				switch (office.mKind)
				{
					case Kind::STAMP:		renderStamps(drawer, office, x, y);			break;
					case Kind::SORT:		renderThings(drawer, office, x, y);			break;
					case Kind::QUESTION:	renderQuestion(drawer, office, x, y);		break;
					case Kind::SIGN:		renderSignature(drawer, office, x, y);		break;
					case Kind::SHRED:		renderShredder(drawer, office, x, y);		break;
					case Kind::HIDE:		renderInspector(drawer, office, middle, down);	break;
					case Kind::ROUTE:		renderRoute(drawer, office, x, y);			break;
					case Kind::BALANCE:		renderPile(drawer, office, x, y);			break;
					case Kind::SWAT:		renderFly(drawer, office, x, y);			break;
					case Kind::PAY:			renderCoins(drawer, office, x, y);			break;
					case Kind::FOLLOW:		renderFolders(drawer, office, x, y);		break;
					case Kind::POUR:		renderCoffee(drawer, office, x, y);			break;
					default:				break;
				}

				if (office.mPhase == Phase::INTRO)
				{
					// What to do, in big letters
					const float in = saturate((ticks - 8.0f) / 8.0f);
					const int wobble = ((office.mPhaseTicks / 3) & 1);
					if (in > 0.0f)
					{
						const int width = roundToInt(160.0f * in);
						drawBox(drawer, Recti(middle - width / 2, down + PAPER_Y + 42 + wobble, width, 30), Color(1.0f, 0.82f, 0.15f, in), Color(0.24f, 0.06f, 0.36f, in), 2);
						if (in >= 1.0f)
							printLoud(drawer, global::mSonicFontC, Recti(middle - 100, down + PAPER_Y + 42 + wobble, 200, 30), getCommand(office.mKind), Color(1.0f, 0.95f, 0.45f), Color(0.4f, 0.05f, 0.0f));
					}
				}
				else if (office.mPhase == Phase::WORK)
				{
					// The time that's left for this one
					const float left = 1.0f - saturate(ticks / (float)std::max(office.mLimit, 1));
					const int top = down + PAPER_Y + 124;
					drawer.drawRect(Recti(middle - 92, top, 184, 5), Color(0.10f, 0.04f, 0.14f));
					drawer.drawRect(Recti(middle - 91, top + 1, roundToInt(182.0f * left), 3), (left < 0.3f) ? (((office.mTicks / 6) & 1) ? Color(1.0f, 0.3f, 0.2f) : Color(1.0f, 0.7f, 0.3f)) : Color(0.35f, 0.95f, 0.45f));
				}
				else if (office.mPhase == Phase::RESULT)
				{
					const float in = saturate(ticks / 6.0f);
					const int grow = roundToInt((1.0f - in) * 30.0f);
					const Color color = office.mWasSolved ? Color(0.06f, 0.55f, 0.16f) : Color(0.85f, 0.08f, 0.10f);
					const Recti rect(middle - 64 - grow, y + 46 - grow / 3, 128 + grow * 2, 30 + grow * 2 / 3);
					drawBox(drawer, rect, color, Color(1.0f, 1.0f, 1.0f, 0.94f), 3);
					drawBox(drawer, Recti(rect.x + 5, rect.y + 5, rect.width - 10, rect.height - 10), color, color, 1);
					drawer.printText(global::mOxyfontRegular, rect, office.mWasSolved ? "APPROVED!" : "REJECTED!", 5, Color::WHITE);
				}
			}

			void renderTally(Drawer& drawer, const Office& office, int middle, int down)
			{
				const int ticks = office.mPhaseTicks;
				if (ticks < 60 || ticks > 236)
					return;
				// Once he's seen it, he gets hungry
				const float in = saturate((float)(ticks - 60) / 14.0f);
				const float eaten = saturate((float)(ticks - 196) / 36.0f);
				const int y = down + PAPER_Y + roundToInt((1.0f - in) * 180.0f);
				const int shift = roundToInt(eaten * 120.0f);
				const int width = roundToInt(200.0f * (1.0f - eaten));
				const int x = middle + PAPER_X + shift;
				drawer.drawRect(Rectf((float)x, (float)y, (float)width, 122.0f), gShow.mPictures->mPaper, Recti(0, 0, std::max(width, 1), 122), Color::WHITE);
				for (int k = 0; k < 6 && eaten > 0.0f; ++k)
					drawer.drawRect(Recti(x + width - 12, y + k * 21 + ((ticks / 6) & 1) * 8, 12, 11), Color(0.28f, 0.13f, 0.42f));		// Bites
				if (eaten > 0.0f)
					return;
				drawer.printText(global::mOxyfontTiny, Recti(x + 2, y + 2, 196, 12), "TAX RETURN OF WAWARIO, ALL OF IT", 5, Color(1.0f, 0.97f, 0.72f));
				const auto line = [&](int from, int top, const char* text, const std::string& value, const Color& color)
				{
					if (ticks < from)
						return;
					drawer.printText(getInkFont(), Recti(x + 16, y + top, 120, 12), text, 1, INK);
					drawer.printText(getInkFont(), Recti(x + 130, y + top, 54, 12), value, 3, color);
				};
				line(80, 28, "FORMS DONE", std::to_string(office.mSolved) + " OF " + std::to_string(ENOUGH_FORMS), (office.mSolved >= ENOUGH_FORMS) ? GREEN_INK : RED_INK);
				line(96, 42, "FORMS RUINED", std::to_string(std::max(office.mForm - office.mSolved, 0)), RED_INK);
				line(112, 56, "WAWARIO'S REFUND", "9,999,999", GREEN_INK);
				line(128, 70, "WAWARIO'S THANKS", "NONE", RED_INK);
				line(146, 88, "YOUR SHARE", std::to_string(office.getRings()) + " RINGS", RED_INK);
			}
		}


		uint64 getPicture(int picture)
		{
			uint64& key = gKeys[picture];
			if (key != 0 && SpriteCollection::instance().hasSprite(key))
				return key;
			key = rmx::getMurmur2_64(String(0, "n3ds_wawario_tax_%d", picture));
			SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
			ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
			if (picture < taxart::NUM_PICTURES)
				taxart::paint(picture, sprite.accessBitmap());
			else
				paintFromRom(picture, sprite.accessBitmap());
			sprite.mOffset = Vec2i(-sprite.accessBitmap().getWidth() / 2, -sprite.accessBitmap().getHeight() / 2);
			++item.mChangeCounter;
			return key;
		}

		void drawGlass(const Vec2i& window, int age, float toSide, uint16 queue)
		{
			if (age < 0 || age > 90)
				return;
			for (int k = 0; k < 26; ++k)
			{
				// From all over it, and the nearer to the middle the faster
				const float startX = (float)((k * 37) % 72) - 36.0f, startY = (float)((k * 53) % 70) - 35.0f;
				const float speedX = startX * 0.045f + toSide * (1.1f + (float)((k * 29) % 17) * 0.14f), speedY = startY * 0.04f - 1.3f - (float)((k * 13) % 11) * 0.17f;
				const float time = (float)age;
				const Vec2i at(window.x + roundToInt(startX + speedX * time), window.y + roundToInt(startY + speedY * time + 0.075f * time * time));
				if (at.y > 260 || at.y < -20)
					continue;
				const float turn = ((k & 1) ? 0.16f : -0.13f) * time + (float)k;
				RenderParts::instance().getSpriteManager().drawCustomSprite(getPicture(taxart::SHARD + ((k % 9 == 8) ? 3 : k % 3)), at, 0, 0x40, queue, Color(1.0f, 1.0f, 1.0f, saturate((90.0f - time) / 20.0f)), turn);
			}
		}

		void openOffice(const std::string& destination)
		{
			gShow = Show();
			gShow.mIsOpen = true;
			gShow.mOffice.start((uint32_t)(roll() * 1000000.0f));
			gShow.mDestination = destination;
			gShow.mPick = (int)(roll() * 64.0f);
		}

		bool updateOffice()
		{
			Show& show = gShow;
			Office& office = show.mOffice;
			if (!show.mIsOpen)
				return false;
			musiclock::keepSong(AudioOut::instance().prepareWawarioTaxMusic());
			if (office.mTicks == 0)
			{
				AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
				musiclock::onStop(0);
				musiclock::keepSong(AudioOut::instance().prepareWawarioTaxMusic());
				changeMusic(emu().readMemory8(0xffffff91));
				preparePictures();
				show.mInputBefore = 0xffff;			// Whatever is held down since before doesn't count
			}
			if (office.isOver() && office.mEnding != Office::Ending::DOOR)
				updateThrow();
			office.update(readInput());
			ControlsIn::instance().removeInputFlags(0, 0x007f);
			show.mLineTicks = std::max(show.mLineTicks - 1, 0);
			show.mPoseTicks = std::max(show.mPoseTicks - 1, 0);
			show.mShake = std::max(show.mShake - 1, 0);
			show.mHop = std::max(show.mHop - 1, 0);
			show.mMore = std::max(show.mMore - 1, 0);
			show.mJoy += (show.mJoy > 0) ? -1 : (show.mJoy < 0) ? 1 : 0;
			playEvents(office);

			if (office.mPhase == Phase::HELLO)
			{
				if (office.mPhaseTicks == 6)
					say(getLine(Talk::HELLO, 0), 56, props::WAWARIO_CLERK3);
				else if (office.mPhaseTicks == 64)
					say(getLine(Talk::HELLO, 1), 64, props::WAWARIO_CLERK2);
				else if (office.mPhaseTicks == 130)
					say(getLine(Talk::HELLO, 2), 84, props::WAWARIO_CLERK1);
			}
			else if (office.mPhase == Phase::TALLY)
			{
				const int ticks = office.mPhaseTicks;
				if (ticks == 100)
					say(getLine(Talk::CLOSING, 1), 90, props::WAWARIO_CLERK4);
				else if (ticks == 196)
					say(getLine(Talk::CLOSING, 2), 92, props::WAWARIO_CLERK1);
				else if (ticks == 296 && office.mEnding == Office::Ending::DOOR)
					say(getLine(Talk::CLOSING, 3), 100, props::WAWARIO_CLERK3);
				if (ticks > 196 && ticks < 236 && ticks % 9 == 0)
					playSound(0x5f);
				if (ticks == 146)
					gearsounds::play(Sound::BUY);
			}
			else if (show.mThrow == 0 && show.mLineTicks == 0 && ++show.mQuietTicks > 150)
				sayAny(Talk::WORK, 120, (roll() < 0.5f) ? props::WAWARIO_CLERK1 : props::WAWARIO_CLERK4);

			// The one who does all the work
			emu().writeMemory8(0xffffb02e, 0x81);
			emu().writeMemory32(0xffffb018, 0);
			emu().writeMemory16(0xffffb01c, 0);
			const int out = show.mThrow - THROW_OUTSIDE;
			uint8 animation = (show.mJoy > 0) ? 0x13 : (show.mJoy < 0) ? 0x08 : 0x05;
			if (show.mThrow >= THROW_GRAB)
				animation = (show.mThrow < THROW_TOSS || (out >= OUT_STOPS && out < OUT_KICK)) ? 0x0e : 0x02;
			emu().writeMemory8(0xffffb020, animation);
			emu().writeMemory8(0xffffb02a, emu().readMemory8(0xffffb02a) & 0xfe);		// To the right, where the paper is
			return !office.isOver() || (office.mEnding != Office::Ending::DOOR && show.mThrow < THROW_END);
		}

		bool wasThrownOut()  { return gShow.mIsOpen && gShow.mThrow >= THROW_END; }

		void drawOffice()
		{
			const Show& show = gShow;
			const Office& office = show.mOffice;
			if (!show.mIsOpen || office.mTicks == 0)
				return;
			const int middle = (int)VideoOut::instance().getScreenWidth() / 2;
			const int shake = (show.mShake > 0) ? (((show.mShake / 2) & 1) ? 1 : -1) * std::min(1 + show.mShake / 5, 3) : 0;
			const bool isWide = (middle >= 190);

			// The room, from back to front
			for (int k = -1; k <= 0; ++k)		// There's nothing above and below it
				drawBar((float)emu().readMemory16(0xffffee80), (float)emu().readMemory16(0xffffee84) + (k ? 0.0f : 150.0f), 400.0f, k ? 20.0f : 90.0f, Color(0.08f, 0.03f, 0.10f), ROOM_QUEUE);
			const int thrown = show.mThrow;
			const auto drawDarkness = [&](float dark)
			{
				if (dark > 0.0f)
					drawBar((float)emu().readMemory16(0xffffee80), (float)emu().readMemory16(0xffffee84), 400.0f, 240.0f, Color(0.0f, 0.0f, 0.0f, saturate(dark)), ROOM_QUEUE + 0x80);
			};
			if (thrown >= THROW_OUTSIDE)
			{
				drawOutside(thrown - THROW_OUTSIDE);
				drawDarkness(saturate((float)(thrown - THROW_END + 22) / 20.0f));
				return;
			}
			const Vec2i window(middle + getWindowX(), 86 + shake);
			const bool isBroken = (thrown >= THROW_CRASH);
			drawPicture(WALL, middle, 169 + shake, ROOM_QUEUE + 1);
			drawPicture(VIEW, window.x, window.y + 35, ROOM_QUEUE + 2);
			drawPicture(isBroken ? taxart::WINDOW_BROKEN : taxart::WINDOW, window.x, window.y + 43, ROOM_QUEUE + 6);
			drawPicture(taxart::PORTRAIT, middle + (isWide ? 150 : 128), 106 + shake, ROOM_QUEUE + 6);
			if (isWide)
				drawPicture(taxart::FILES, middle - 171, 196 + shake, ROOM_QUEUE + 7);

			// Behind the desk: whoever it is, standing on a few books
			const float busy = (office.mPhase == Phase::WORK) ? std::fabs(std::sin((float)office.mTicks * 0.16f)) * 1.5f : 0.0f;
			const float hop = (show.mHop > 0) ? std::sin((float)show.mHop / 8.0f * PI_FLOAT) * 5.0f : 0.0f;
			Vec2f player((float)(middle + PLAYER_X), 146.0f + (float)shake - busy - hop);
			const Vec2i lifter(middle - 62, 182 + shake);
			const Vec2f lifted((float)lifter.x + ((thrown > THROW_GRAB + 20) ? std::sin((float)thrown * 1.3f) * 2.0f : 0.0f), (float)lifter.y - 74.0f);
			uint16 playerQueue = ROOM_QUEUE + 0x10;
			bool isThere = true;
			if (thrown >= THROW_GRAB && thrown < THROW_TOSS)
			{
				player += (lifted - player) * saturate((float)(thrown - THROW_GRAB) / 14.0f);
				playerQueue = ROOM_QUEUE + 0x1c;
			}
			else if (thrown >= THROW_TOSS && thrown < THROW_CRASH)
			{
				const float way = (float)(thrown - THROW_TOSS) / (float)(THROW_CRASH - THROW_TOSS);
				player = lifted + (Vec2f(window) - lifted) * way;
				playerQueue = ROOM_QUEUE + 0x1c;
			}
			else if (thrown >= THROW_CRASH)
			{
				// On the other side now, and getting smaller. Then it goes down
				const float way = (float)(thrown - THROW_CRASH) / 30.0f;
				player = Vec2f(window) + Vec2f(-10.0f * way, -18.0f * std::sin(way * PI_FLOAT) + 26.0f * way * way);
				playerQueue = ROOM_QUEUE + 3;
				isThere = (way < 1.0f);
				if (isThere)
					changeCharacter(Vec2f(1.0f, 1.0f) * (0.85f - 0.6f * way), nullptr);
			}
			if (isThere)
				moveCharacter(Vec2i(roundToInt(player.x), roundToInt(player.y)), playerQueue);
			else
				moveCharacter(Vec2i(-200, -200), ROOM_QUEUE);
			if (isBroken)
				drawGlass(window, thrown - THROW_CRASH, 0.6f, ROOM_QUEUE + 0x1d);

			const bool talks = (show.mLineTicks > 0 && show.mPoseTicks > 0);
			props::Prop pose = talks ? show.mPose : props::WAWARIO_CLERK0;
			if (talks && (pose == props::WAWARIO_CLERK1 || pose == props::WAWARIO_CLERK2) && ((office.mTicks / 7) & 1))
				pose = (pose == props::WAWARIO_CLERK1) ? props::WAWARIO_CLERK0 : props::WAWARIO_CLERK1;		// Talking with his hands
			const int jump = (show.mJoy > 0) ? roundToInt(std::fabs(std::sin((float)show.mJoy * 0.22f)) * 9.0f) : 0;
			const int tremble = (show.mJoy < 0) ? (((office.mTicks / 2) & 1) ? 1 : -1) : 0;
			const Vec2i atDesk(middle + BOSS_X + tremble, 182 + shake - jump);
			if (thrown < THROW_WARP)
				drawHim(pose, atDesk, false, ROOM_QUEUE + 0x18);
			else
			{
				// Why walk?
				if (thrown < THROW_WARP + 14)
					drawAppearing(props::WAWARIO_WARP, atDesk, false, thrown - THROW_WARP, true, ROOM_QUEUE + 0x18);
				if (thrown < THROW_WARP + 10)
					drawAppearing(props::WAWARIO_WARP, lifter, false, thrown - THROW_WARP, false, ROOM_QUEUE + 0x1a);
				else if (thrown >= THROW_FOLLOW)
					drawAppearing(props::WAWARIO_WARP, lifter, false, thrown - THROW_FOLLOW, true, ROOM_QUEUE + 0x1a);
				else
				{
					const bool laughs = (thrown > THROW_CRASH + 30);
					drawHim((thrown < THROW_GRAB) ? props::WAWARIO_GRIP : (thrown < THROW_TOSS + 10) ? props::WAWARIO_HEAVE : !laughs ? props::WAWARIO_WARP : ((thrown / 8) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1, lifter, false, ROOM_QUEUE + 0x1a);
				}
			}

			drawPicture(taxart::DESK, middle, 224 + shake, ROOM_QUEUE + 0x20);
			for (int k = 0; k < 3 && show.mOffice.mKind != Kind::HIDE; ++k)		// There it's part of the pile
				drawPicture(taxart::GOLD, middle - 69 + ((k == 2) ? 10 : k * 21), 173 - ((k == 2) ? 11 : 0) + shake, ROOM_QUEUE + 0x21);
			drawPicture(taxart::BOOKS, middle + 84, 171 + shake, ROOM_QUEUE + 0x21);
			if (isWide)
			{
				drawPicture(taxart::LAMP, middle + 180, 173 + shake, ROOM_QUEUE + 0x21);
				for (int k = 0; k < show.mPile; ++k)
				{
					const int falls = (show.mMore > 0) ? std::max(show.mMore - 70 + k * 3, 0) * 9 : 0;
					drawPicture(taxart::PILE + (k * 5 + 3) % 4, middle - 178 + ((k * 7) % 5) - 2, 173 - k * 5 - falls + shake, (uint16)(ROOM_QUEUE + 0x22 + k));
				}
			}
			drawDarkness(1.0f - saturate((float)office.mTicks / 24.0f) + ((office.mPhase == Phase::TALLY && office.mEnding == Office::Ending::DOOR) ? saturate((float)(office.mPhaseTicks - TALLY_TICKS + 22) / 20.0f) : 0.0f));
		}

		void renderOffice(Drawer& drawer, int width, int height, const std::string& from)
		{
			Show& show = gShow;
			const Office& office = show.mOffice;
			if (!show.mIsOpen || office.mTicks == 0)
				return;
			const int middle = width / 2;
			const int down = (height - (int)VideoOut::instance().getScreenHeight()) / 2;
			preparePictures();
			if (office.mPhase == Phase::INTRO || office.mPhase == Phase::WORK || office.mPhase == Phase::RESULT)
				renderForm(drawer, office, middle, down);
			else if (office.mPhase == Phase::TALLY)
				renderTally(drawer, office, middle, down);

			// Above it all: how much longer
			const float in = saturate((float)office.mTicks / 24.0f);
			if (show.mThrow < THROW_OUTSIDE)
			{
				const int top = roundToInt((in - 1.0f) * 30.0f);
				drawer.drawRect(Recti(0, top, width, down + 20), Color(0.20f, 0.05f, 0.32f));
				drawer.drawRect(Recti(0, top + down + 20, width, 2), Color(0.98f, 0.82f, 0.12f));
				const int seconds = office.getSecondsLeft();
				const bool isLate = (seconds <= 10 && seconds > 0 && ((office.mTicks / 10) & 1));
				drawer.printText(global::mOxyfontRegular, Recti(10, top + down + 3, 0, 14), "FORMS " + std::to_string(office.mSolved) + "/" + std::to_string(ENOUGH_FORMS), 4, Color(1.0f, 0.88f, 0.30f));
				drawer.printText(global::mSonicFontC, Recti(middle - 40, top + down + 1, 80, 18), String(0, "%d:%02d", seconds / 60, seconds % 60).toStdString(), 5, isLate ? Color(1.0f, 0.3f, 0.2f) : Color(1.0f, 0.95f, 0.5f));
				drawer.printText(global::mOxyfontTiny, Recti(width - 10, top + down + 3, 0, 14), "Thanks to " + from, 6, Color::WHITE);
			}

			// What he says goes below, so it's never in the way. And what to press, unless he's talking
			const int bottom = height - down;
			if (show.mLineTicks > 0)
			{
				const int shake = ((show.mLineTicks / 2) & 1) ? 1 : -1;
				const int half = global::mOxyfontRegular.getWidth(show.mLine) / 2 + 12;
				const int talkerX = (show.mThrow >= THROW_WARP) ? -62 : BOSS_X;
				drawBox(drawer, Recti(middle - half, bottom - 26, half * 2, 21), Color(0.98f, 0.82f, 0.12f), Color(0.20f, 0.05f, 0.32f, 0.95f));
				for (int k = 0; k < 6; ++k)
					drawer.drawRect(Recti(std::min(middle + talkerX - 14, middle + half - 12) + k, bottom - 26 - 6 + k, 12 - k * 2 + 4, 1), Color(0.98f, 0.82f, 0.12f));
				printLoud(drawer, global::mOxyfontRegular, Recti(middle - half + shake, bottom - 26, half * 2, 21), show.mLine, Color(1.0f, 0.85f, 0.25f), Color(0.25f, 0.05f, 0.0f));
			}
			if (office.mPhase == Phase::INTRO || office.mPhase == Phase::WORK)
			{
				const char* help = getHelp(office);
				const int half = global::mOxyfontTiny.getWidth(String(help)) / 2 + 8;
				const int y = down + DESK_Y + 2;
				drawer.drawRect(Recti(middle - half, y, half * 2, 14), Color(0.10f, 0.02f, 0.16f, 0.88f));
				drawer.printText(global::mOxyfontTiny, Recti(middle - half, y, half * 2, 14), String(help), 5, Color::WHITE);
			}
		}

		void refusePause()
		{
			sayAny(Talk::PAUSE, 100, props::WAWARIO_CLERK2);
		}

		int closeOffice()
		{
			const int rings = gShow.mOffice.getRings();
			gShow = Show();
			// They take a lot of memory for something that's seen once
			for (uint64& key : gKeys)
			{
				if (key != 0 && SpriteCollection::instance().hasSprite(key))
				{
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
					static_cast<ComponentSprite*>(item.mSprite)->accessBitmap().create(1, 1, 0);
					++item.mChangeCounter;
				}
				key = 0;
			}
			return rings;
		}
	}
}

#endif
