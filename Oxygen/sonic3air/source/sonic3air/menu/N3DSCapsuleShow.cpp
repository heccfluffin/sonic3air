/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's capsule machine on the top screen (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSCapsuleShow.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/EngineMain.h"
#include "oxygen/application/input/InputManager.h"
#include "oxygen/platform/3ds/N3DSJournal.h"

#include <3ds.h>


namespace n3ds
{
	namespace capsules
	{
		namespace
		{
			const uint8 MUSIC_MACHINE = 0x1e;		// The gumball machine's
			const uint8 MUSIC_ALL = 0x2b;			// An emerald
			const uint8 SFX_MOVE = 0x5b;
			const uint8 SFX_BACK = 0xad;
			const uint8 SFX_NO = 0xb2;
			const uint8 SFX_PAY = 0xb0;
			const uint8 SFX_CRANK = 0xd2;
			const uint8 SFX_BOUNCE = 0x5d;
			const uint8 SFX_POP = 0x3d;
			const uint8 SFX_NEW = 0x63;
			const uint8 SFX_DOUBLE = 0x33;
			const uint8 SFX_RARE = 0xb3;

			const float PAYING_SECONDS = 0.55f;
			const float TURNING_SECONDS = 1.0f;
			const float FALLING_SECONDS = 0.8f;
			const float SHAKING_SECONDS = 1.1f;
			const float SEVERAL_EACH = 0.22f;		// Until the next one opens

			// Where the machine is in its level, and here
			const int VIEW_X = 160;
			const int VIEW_Y = 50;
			const int FLOOR = 206;
			const int MACHINE_X = 256 - VIEW_X;		// Its middle
			const int CRANK_Y = 201 - VIEW_Y;
			const int PILE_Y = 153 - VIEW_Y;
			const int CHUTE_Y = 217 - VIEW_Y;
			const int PLAYER_X = 188;

			// Of the gumball stage's sprites
			enum MachineFrame { CRANK_1 = 0, CRANK_2, CRANK_3, CRANK_4, PILE, CHECKERS };
			const uint8 MACHINE_FRAMES[6] = { 5, 6, 7, 20, 22, 19 };

			const char* const WELCOME[] = { "Capsules! Get your capsules! One voucher each!", "Step up! Every capsule is a winner. For me!", "Collect them all! I made far too many.", "My finest work. Tiny, and only slightly evil!" };
			const char* const NO_VOUCHERS[] = { "No voucher, no capsule! This isn't a charity!", "Come back with a voucher, hedgehog!" };
			const char* const TURNING[] = { "Round and round it goes!", "No kicking the machine!", "Ooh, I can hear it rattle!", "Stand back! It jams sometimes." };
			const char* const NEW_ONE[] = { "Straight from my factory!", "Careful! The paint is still wet.", "Handmade! By robots.", "One less in my warehouse!" };
			const char* const DOUBLE[] = { "Again? Hohoho! Have some rings.", "Two of them? Now they can be friends!", "I'll buy it back. Don't tell anyone!" };
			const char* const RARE[] = { "WHAT?! Who put THAT in there?!", "Give it back! That one's MINE!", "I only made a few of those!" };

			template<int COUNT> constexpr int getCount(const char* const (&)[COUNT])  { return COUNT; }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			void playSound(uint8 sfx)  { GameMenuBase::playMenuSound(sfx); }

			Color withAlpha(uint32 rgb, float alpha, float light = 1.0f)
			{
				const auto part = [&](int shift)  { return saturate((float)((rgb >> shift) & 0xff) / 255.0f * light); };
				return Color(part(16), part(8), part(0), alpha);
			}

			uint32 getColor(Rarity rarity)
			{
				switch (rarity)
				{
					case Rarity::COMMON:	return 0x48b860;
					case Rarity::UNCOMMON:	return 0x3090f0;
					case Rarity::RARE:		return 0xb850f0;
					default:				return 0xf04028;
				}
			}
			const uint32 GOLD = 0xf0b020;

			void drawBox(Drawer& drawer, const Recti& rect, const Color& border, const Color& inside)
			{
				// With cut corners, like the game's own boxes
				drawer.drawRect(Recti(rect.x + 2, rect.y, rect.width - 4, rect.height), border);
				drawer.drawRect(Recti(rect.x, rect.y + 2, 2, rect.height - 4), border);
				drawer.drawRect(Recti(rect.x + rect.width - 2, rect.y + 2, 2, rect.height - 4), border);
				drawer.drawRect(Recti(rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4), inside);
			}

			void drawTicket(Drawer& drawer, int x, int y, float alpha)
			{
				drawer.drawRect(Recti(x - 11, y - 6, 22, 12), Color(0.35f, 0.18f, 0.0f, alpha));
				drawer.drawRect(Recti(x - 10, y - 5, 20, 10), Color(1.0f, 0.85f, 0.3f, alpha));
				drawer.drawRect(Recti(x - 5, y - 5, 1, 10), Color(0.7f, 0.45f, 0.1f, alpha));
				drawer.drawRect(Recti(x - 1, y - 2, 8, 1), Color(0.6f, 0.3f, 0.05f, alpha));
				drawer.drawRect(Recti(x - 1, y + 1, 6, 1), Color(0.6f, 0.3f, 0.05f, alpha));
			}

			void makeGold(Bitmap& bitmap)
			{
				static const int DARK[3] = { 0x30, 0x18, 0x00 }, MIDDLE[3] = { 0xe8, 0x98, 0x10 }, BRIGHT[3] = { 0xff, 0xfc, 0xe0 };
				uint32* data = bitmap.getData();
				for (int k = 0; k < bitmap.getPixelCount(); ++k)
				{
					const uint32 pixel = data[k];
					if ((pixel >> 24) == 0)
						continue;
					const int light = std::min((int)((pixel & 0xff) * 5 + (pixel >> 8 & 0xff) * 8 + (pixel >> 16 & 0xff) * 3) / 16 + 12, 255);
					const int* from = (light < 128) ? DARK : MIDDLE;
					const int* to = (light < 128) ? MIDDLE : BRIGHT;
					const int share = (light & 127) * 2;
					uint32 result = pixel & 0xff000000;
					for (int part = 0; part < 3; ++part)
						result |= (uint32)(from[part] + (to[part] - from[part]) * share / 256) << (part * 8);
					data[k] = result;
				}
			}
		}


		void Show::start(uint8 character)
		{
			stop();
			mPlayer.set((character == 2) ? gear::Character::TAILS : (character == 3) ? gear::Character::KNUCKLES : gear::Character::SONIC, true);
			mClock = 0.0f;
			mSelected = 0;
			mShownKinds = get().getNumKinds();
			mShownGold = get().getNumGold();
			mCapsules.clear();
			setPhase(Phase::IDLE);
			if (journal::get().mVouchers == 0)
				say("You can look at your shelves with Y. A capsule costs a voucher!");
			else
				say(WELCOME, getCount(WELCOME));
		}

		void Show::stop()
		{
			mPlayer.release();
			mActorPictures.clear();
			mBackground.reset();
			for (auto& picture : mMachineFrames)
				picture.reset();
			for (auto& picture : mHost)
				picture.reset();
			for (auto& pair : mFigures)
			{
				pair[0].reset();
				pair[1].reset();
			}
		}

		void Show::setPhase(Phase phase)
		{
			if (phase == Phase::IDLE)
				AudioOut::instance().setMenuMusic(MUSIC_MACHINE);		// In case it was the one for all figures
			mPhase = phase;
			mTime = 0.0f;
			mSounds = 0;
		}

		void Show::say(const std::string& line)
		{
			mLine = line;
			mLineTime = 0.0f;
		}

		void Show::say(const char* const* lines, int count)
		{
			int index = (int)random((uint32)count);
			if (lines[index] == mLine)
				index = (index + 1) % count;
			say(std::string(lines[index]));
		}

		void Show::prepare()
		{
			// One thing each frame
			if (mDidPrepare)
				return;
			mDidPrepare = true;
			if (!mBackground)
			{
				mBackground.reset(new Picture());
				romsprites::LevelView view;
				view.mZone = 0x13;
				view.mBackgroundX = 40;
				view.mBackgroundY = 10;
				view.mHasForeground = true;
				view.mForegroundX = VIEW_X;
				view.mForegroundY = VIEW_Y;
				Bitmap& bitmap = mBackground->mTexture.accessBitmap();
				if (romsprites::drawLevel(view, 400, FLOOR, bitmap))
				{
					mBackground->mSize = bitmap.getSize();
					mBackground->mTexture.bitmapUpdated();
				}
				else
					RMX_LOG_INFO("Capsules: the machine could not be drawn from the ROM");
				return;
			}
			if (!mMachineFrames[0])
			{
				for (auto& picture : mMachineFrames)
					picture.reset(new Picture());
				const romsprites::RomSprite sprite = { { { romsprites::ArtLoad::Type::NEMESIS, 0x19385a, 0x2b60 } }, 0x0a9bbc, { { 0x06148a, 0xa15b, 0, 0, 0, 0x100 } }, 0, 0, 0x0a9bdc };
				romsprites::drawFrames(sprite, MACHINE_FRAMES, NUM_MACHINE_FRAMES, [this](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					Picture& picture = *mMachineFrames[index];
					picture.mTexture.accessBitmap() = bitmap;
					picture.mTexture.bitmapUpdated();
					picture.mSize = bitmap.getSize();
					picture.mOrigin = origin;
				});
				return;
			}
			for (int k = 0; k < 2; ++k)
			{
				if (mHost[k])
					continue;
				mHost[k].reset(new Picture());
				if (robotnikraid::paintRobotnik(k, false, mHost[k]->mTexture.accessBitmap(), mHost[k]->mOrigin))
				{
					mHost[k]->mSize = mHost[k]->mTexture.accessBitmap().getSize();
					mHost[k]->mTexture.bitmapUpdated();
				}
				return;
			}
			if (!mPlayer.prepare())
				mDidPrepare = false;		// Time for a figure
		}

		bool Show::drawFigure(int figure, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			switch (figure)
			{
				case SONIC:
				case TAILS:
				case KNUCKLES:
				{
					const gear::Character character = (figure == TAILS) ? gear::Character::TAILS : (figure == KNUCKLES) ? gear::Character::KNUCKLES : gear::Character::SONIC;
					gear::Actor actor;
					actor.set(character, false);
					while (actor.prepare()) {}
					const gear::SpriteFrame* frame = actor.getFrame(gear::getMoves(character).mCheer[3]);
					if (nullptr == frame || frame->mBitmap.empty())
						return false;
					const gear::SpriteFrame* tails = (figure == TAILS) ? actor.getTails(0, false) : nullptr;
					if (nullptr == tails || tails->mBitmap.empty())
					{
						outBitmap = frame->mBitmap;
						outOrigin = frame->mOrigin;
						return true;
					}
					// The tails belong behind him
					outOrigin = Vec2i(std::max(frame->mOrigin.x, tails->mOrigin.x), std::max(frame->mOrigin.y, tails->mOrigin.y));
					const Vec2i size1 = frame->mBitmap.getSize() - frame->mOrigin;
					const Vec2i size2 = tails->mBitmap.getSize() - tails->mOrigin;
					outBitmap.create(outOrigin.x + std::max(size1.x, size2.x), outOrigin.y + std::max(size1.y, size2.y), 0);
					for (const gear::SpriteFrame* part : { tails, frame })
					{
						for (int y = 0; y < part->mBitmap.getHeight(); ++y)
						{
							for (int x = 0; x < part->mBitmap.getWidth(); ++x)
							{
								const uint32 pixel = part->mBitmap.getPixel(x, y);
								if ((pixel >> 24) != 0)
									outBitmap.setPixel(x + outOrigin.x - part->mOrigin.x, y + outOrigin.y - part->mOrigin.y, pixel);
							}
						}
					}
					return true;
				}

				case FLICKY:
				case RING_MONITOR:
				case S_MONITOR:
				{
					gear::SpriteFrame frame;
					if (!((figure == FLICKY) ? gear::drawCritter(true, 0, frame) : gear::drawMonitor((figure == S_MONITOR) ? 10 : 4, frame)))
						return false;
					outBitmap = frame.mBitmap;
					outOrigin = frame.mOrigin;
					return true;
				}

				case ROBOTNIK:
					return robotnikraid::paintRobotnik(0, false, outBitmap, outOrigin);

				case GOLDEN_RING:
				{
					const romsprites::RomSprite sprite = { { { romsprites::ArtLoad::Type::OBJECT_FRAME, 0x061abe, 8, 0x0d8766 } }, 0x0a8b7c, { { 0x0619e0, 0x2000, 8, 0, 0, 0x100 } } };
					return romsprites::draw(sprite, false, outBitmap, &outOrigin);
				}

				default:
				{
					gear::BadnikPicture picture;
					picture.set(figure);
					picture.prepare();
					if (picture.mFrames[0].empty())
						return false;
					outBitmap = picture.mFrames[0];
					outOrigin = picture.mOrigins[0];
					return true;
				}
			}
		}

		Show::Picture* Show::getFigure(int figure, bool gold)
		{
			std::unique_ptr<Picture>& picture = mFigures[figure][gold ? 1 : 0];
			if (!picture)
			{
				if (mDidPrepare)
					return nullptr;
				mDidPrepare = true;
				picture.reset(new Picture());
				Bitmap& bitmap = picture->mTexture.accessBitmap();
				if (drawFigure(figure, bitmap, picture->mOrigin) && !bitmap.empty())
				{
					if (gold)
						makeGold(bitmap);
					picture->mTexture.bitmapUpdated();
					picture->mSize = bitmap.getSize();
				}
				else
					RMX_LOG_INFO("Capsules: " << getInfo(figure).mName << " could not be drawn from the ROM");
			}
			return picture.get();
		}

		Show::Picture* Show::getActorPicture(const gear::SpriteFrame* frame)
		{
			if (nullptr == frame || frame->mBitmap.empty())
				return nullptr;
			std::unique_ptr<Picture>& picture = mActorPictures[frame];
			if (!picture)
			{
				picture.reset(new Picture());
				// They face to the right, but the machine is on the left
				const int width = frame->mBitmap.getWidth();
				Bitmap& bitmap = picture->mTexture.accessBitmap();
				bitmap = frame->mBitmap;
				for (int y = 0; y < bitmap.getHeight(); ++y)
				{
					for (int x = 0; x < width; ++x)
						bitmap.setPixel(x, y, frame->mBitmap.getPixel(width - 1 - x, y));
				}
				picture->mTexture.bitmapUpdated();
				picture->mSize = bitmap.getSize();
				picture->mOrigin = Vec2i(width - frame->mOrigin.x, frame->mOrigin.y);
			}
			return picture.get();
		}


		void Show::buy(int count)
		{
			if (!capsules::buy(count, mCapsules))
			{
				playSound(SFX_NO);
				if (journal::get().mVouchers == 0)
					say(NO_VOUCHERS, getCount(NO_VOUCHERS));
				else
					say("Ten at once? You need ten vouchers for that!");
				if (mPhase != Phase::IDLE)
					setPhase(Phase::IDLE);
				return;
			}
			AudioOut::instance().setMenuMusic(MUSIC_MACHINE);		// In case it was the one for all figures
			setPhase(Phase::PAYING);
			playSound(SFX_PAY);
			say(TURNING, getCount(TURNING));
		}

		void Show::reveal()
		{
			mShownKinds = get().getNumKinds();
			mShownGold = get().getNumGold();
			bool allDone = false;
			bool special = false;
			bool anyNew = false;
			for (const Capsule& capsule : mCapsules)
			{
				allDone |= (capsule.mAllDone || capsule.mAllGold);
				special |= (capsule.mIsNewGold || (capsule.mIsNew && getInfo(capsule.mFigure).mRarity >= Rarity::RARE));
				anyNew |= capsule.mIsNew;
			}
			if (allDone)
			{
				AudioOut::instance().setMenuMusic(MUSIC_ALL);
				say("ALL of them?! My factory is EMPTY! You... you collector!");
			}
			else if (special)
				say(RARE, getCount(RARE));
			else if (anyNew)
				say(NEW_ONE, getCount(NEW_ONE));
			else
				say(DOUBLE, getCount(DOUBLE));
			if (mCapsules.size() == 1)
				playSound(special ? SFX_RARE : anyNew ? SFX_NEW : SFX_DOUBLE);
		}

		bool Show::update(float timeElapsed)
		{
			timeElapsed = std::min(timeElapsed, 0.1f);
			mDidPrepare = false;
			prepare();
			mClock += timeElapsed;
			mTime += timeElapsed;
			mLineTime += timeElapsed;

			const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
			const bool accept = (keys.Start.justPressed() || keys.A.justPressed());
			const bool back = (keys.Back.justPressed() || keys.B.justPressed());
			const auto soundAt = [this](int index, float time, uint8 sfx)
			{
				if (mSounds == index && mTime >= time)
				{
					++mSounds;
					playSound(sfx);
				}
			};
			switch (mPhase)
			{
				case Phase::IDLE:
				{
					if (mTime < 0.15f)
						break;				// Not with the same press of the button as before
					if (back)
					{
						playSound(SFX_BACK);
						return false;
					}
					if (accept)
						buy(1);
					else if (keys.X.justPressed())
						buy(SEVERAL_COUNT);
					else if (keys.Y.justPressed())
					{
						playSound(SFX_MOVE);
						setPhase(Phase::SHELVES);
					}
					break;
				}

				case Phase::PAYING:
				{
					if (mTime >= PAYING_SECONDS || accept)
						setPhase(Phase::TURNING);
					break;
				}

				case Phase::TURNING:
				{
					soundAt(0, 0.0f, SFX_CRANK);
					soundAt(1, 0.5f, SFX_CRANK);
					if (mTime >= TURNING_SECONDS || (accept && mTime > 0.1f))
						setPhase(Phase::FALLING);
					break;
				}

				case Phase::FALLING:
				{
					soundAt(0, 0.3f, SFX_BOUNCE);
					if (mTime >= FALLING_SECONDS || (accept && mTime > 0.1f))
					{
						const bool several = (mCapsules.size() > 1);
						setPhase(several ? Phase::SEVERAL : Phase::SHAKING);
					}
					break;
				}

				case Phase::SHAKING:
				{
					soundAt(0, 0.1f, SFX_MOVE);
					soundAt(1, 0.45f, SFX_MOVE);
					soundAt(2, 0.8f, SFX_MOVE);
					if (mTime >= SHAKING_SECONDS || (accept && mTime > 0.1f))
					{
						setPhase(Phase::OPEN);
						reveal();
					}
					break;
				}

				case Phase::SEVERAL:
				{
					const int count = (int)mCapsules.size();
					if (mSounds < count && mTime >= 0.4f + (float)mSounds * SEVERAL_EACH)
					{
						const Capsule& capsule = mCapsules[mSounds];
						playSound((capsule.mIsNewGold || (capsule.mIsNew && getInfo(capsule.mFigure).mRarity >= Rarity::RARE)) ? SFX_RARE : capsule.mIsNew ? SFX_NEW : SFX_POP);
						if (++mSounds == count)
							reveal();
					}
					if (mSounds < count)
					{
						if (accept || back)
							mTime = std::max(mTime, 0.4f + (float)count * SEVERAL_EACH);		// All at once
						break;
					}
					if (keys.X.justPressed() || accept)
						buy((accept && journal::get().mVouchers < SEVERAL_COUNT) ? 1 : SEVERAL_COUNT);
					else if (back)
					{
						playSound(SFX_BACK);
						setPhase(Phase::IDLE);
					}
					break;
				}

				case Phase::OPEN:
				{
					if (mTime < 0.4f)
						break;
					if (accept)
						buy(1);
					else if (keys.X.justPressed())
						buy(SEVERAL_COUNT);
					else if (keys.Y.justPressed())
					{
						playSound(SFX_MOVE);
						mSelected = mCapsules[0].mFigure;
						setPhase(Phase::SHELVES);
					}
					else if (back)
					{
						playSound(SFX_BACK);
						setPhase(Phase::IDLE);
					}
					break;
				}

				case Phase::SHELVES:
				{
					const int before = mSelected;
					const int columns = FIGURES_PER_SHELF / 2;
					const int page = mSelected / FIGURES_PER_SHELF;
					const int place = mSelected % FIGURES_PER_SHELF;
					if (keys.L.justPressedOrRepeat())
						mSelected = ((page + NUM_SHELVES - 1) % NUM_SHELVES) * FIGURES_PER_SHELF + place;
					else if (keys.R.justPressedOrRepeat())
						mSelected = ((page + 1) % NUM_SHELVES) * FIGURES_PER_SHELF + place;
					else if (keys.Left.justPressedOrRepeat())
						mSelected = (place % columns == 0) ? (((page + NUM_SHELVES - 1) % NUM_SHELVES) * FIGURES_PER_SHELF + place + columns - 1) : (mSelected - 1);
					else if (keys.Right.justPressedOrRepeat())
						mSelected = (place % columns == columns - 1) ? (((page + 1) % NUM_SHELVES) * FIGURES_PER_SHELF + place - columns + 1) : (mSelected + 1);
					else if (keys.Up.justPressed() || keys.Down.justPressed())
						mSelected = page * FIGURES_PER_SHELF + (place + columns) % FIGURES_PER_SHELF;
					mSelected = clamp(mSelected, 0, NUM_FIGURES - 1);
					if (mSelected != before)
						playSound(SFX_MOVE);
					if ((back || accept || keys.Y.justPressed()) && mTime > 0.15f)
					{
						playSound(SFX_BACK);
						setPhase(Phase::IDLE);
					}
					break;
				}
			}
			return true;
		}


		void Show::drawPicture(const Picture& picture, int x, int y, const Color& color)
		{
			if (picture.mSize.x > 0)
				EngineMain::instance().getDrawer().drawRect(Recti(x - picture.mOrigin.x, y - picture.mOrigin.y, picture.mSize.x, picture.mSize.y), const_cast<DrawerTexture&>(picture.mTexture), color);
		}

		void Show::drawFigureOn(int figure, bool gold, int centerX, int bottom, int maxWidth, int maxHeight, int maxSize, const Color& color)
		{
			const Picture* picture = getFigure(figure, gold);
			if (nullptr == picture || picture->mSize.x <= 0)
				return;
			int width = picture->mSize.x;
			int height = picture->mSize.y;
			int size = maxSize;
			while (size > 1 && (width * size > maxWidth || height * size > maxHeight))
				--size;
			width *= size;
			height *= size;
			if (width > maxWidth || height > maxHeight)
			{
				const float scale = std::min((float)maxWidth / (float)width, (float)maxHeight / (float)height);
				width = roundToInt((float)width * scale);
				height = roundToInt((float)height * scale);
			}
			EngineMain::instance().getDrawer().drawRect(Recti(centerX - width / 2, bottom - height, width, height), const_cast<DrawerTexture&>(picture->mTexture), color);
		}

		void drawCapsule(int x, int y, int size, uint32 rgb, float open, float alpha)
		{
			// The half widths of a ball that's 28 pixels large
			static const int8 HALF[14] = { 4, 7, 9, 10, 11, 12, 12, 13, 13, 14, 14, 14, 14, 14 };
			Drawer& drawer = EngineMain::instance().getDrawer();
			const int gap = roundToInt(open * 26.0f) * size;
			const float light = alpha * (1.0f - open * open);
			if (light <= 0.01f)
				return;
			const auto row = [&](int left, int width, int line, int shift, const Color& color)
			{
				drawer.drawRect(Recti(x + left * size, y + (line - 14) * size + shift, width * size, size), color);
			};
			// Like the balls of the machine: one color that's darker further down, with a light at the top and one at the bottom
			for (int k = 0; k < 28; ++k)
			{
				const bool isTop = (k < 14);
				const int half = HALF[isTop ? k : (27 - k)];
				const int shift = isTop ? -gap : gap;
				row(-half, half * 2, k, shift, withAlpha(rgb, light, 0.22f));
				if (k == 0 || k == 27)
					continue;
				const int inner = half - 1;
				row(-inner, inner * 2, k, shift, withAlpha(rgb, light, isTop ? (1.12f - (float)k * 0.02f) : (0.66f - (float)(k - 14) * 0.012f)));
				if (k == 14)
				{
					// The two colors run into each other
					for (int x = -inner; x < inner; x += 2)
						row(x, 1, k, shift, withAlpha(rgb, light, 0.86f));
				}
			}
			row(-3, 6, 2, -gap, Color(1.0f, 1.0f, 1.0f, light));
			row(-4, 8, 3, -gap, Color(1.0f, 1.0f, 1.0f, light));
			row(-3, 6, 4, -gap, Color(1.0f, 1.0f, 1.0f, light));
			row(-4, 8, 25, gap, withAlpha(rgb, light, 1.5f));

			// His mustache, in the middle. It's his machine, after all
			static const char* const MUSTACHE[6] = { "......mm..mm......", "....mmmmmmmmmm....", "m..mmmmmmmmmmmm..m", "mmmmmmmmmmmmmmmmmm", ".mmmmmm.mm.mmmmmm.", "...mm........mm..." };
			for (int line = 0; line < 6; ++line)
			{
				for (int x = 0; x < 18; )
				{
					int end = x + 1;
					while (end < 18 && MUSTACHE[line][end] == MUSTACHE[line][x])
						++end;
					if (MUSTACHE[line][x] == 'm')
						row(x - 9, end - x, line + 10, (line < 4) ? -gap : gap, withAlpha(0xfff0e0, light));
					x = end;
				}
			}
		}

		void Show::renderMachine(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.12f, 0.02f, 0.2f, alpha));
			int shakeX = 0;
			if (mPhase == Phase::TURNING)
				shakeX = ((int)(mTime * 30.0f) & 1) * 2 - 1;
			if (mBackground)
				drawPicture(*mBackground, 0, 0, white);
			if (!mMachineFrames[0])
				return;

			// The balls in it, which jump around while it's working
			const int jump = (mPhase == Phase::TURNING) ? roundToInt(std::fabs(std::sin(mTime * 14.0f)) * -3.0f) : 0;
			drawPicture(*mMachineFrames[PILE], MACHINE_X + shakeX, PILE_Y + jump, white);

			// The capsules that come out
			if (mPhase == Phase::FALLING)
			{
				drawer.pushScissor(Recti(MACHINE_X - 20, CHUTE_Y, 400, FLOOR - CHUTE_Y + 2));
				const int count = std::min((int)mCapsules.size(), 5);
				for (int k = 0; k < count; ++k)
				{
					const float time = mTime - (float)k * 0.08f;
					if (time <= 0.0f)
						continue;
					const float fall = std::min(time / 0.3f, 1.0f);
					const float bounce = (time > 0.3f) ? std::fabs(std::sin((time - 0.3f) * 9.0f)) * std::max(0.0f, 1.0f - (time - 0.3f) * 2.0f) * 10.0f : 0.0f;
					const int y = CHUTE_Y - 14 + roundToInt(fall * fall * (float)(FLOOR - CHUTE_Y)) - roundToInt(bounce);
					const int x = MACHINE_X + ((time > 0.3f) ? roundToInt((time - 0.3f) * (float)(50 + k * 14)) : 0);
					drawCapsule(x, y, 1, mCapsules[k].mIsGold ? GOLD : getColor(getInfo(mCapsules[k].mFigure).mRarity), 0.0f, alpha);
				}
				drawer.popScissor();
			}

			static const uint8 TURN[8] = { CRANK_1, CRANK_2, CRANK_3, CRANK_4, CRANK_1, CRANK_2, CRANK_3, CRANK_4 };
			const int step = (mPhase == Phase::TURNING) ? ((int)(mTime * 16.0f) & 7) : 0;
			drawPicture(*mMachineFrames[TURN[step]], MACHINE_X + shakeX, CRANK_Y, white);

			// The floor
			const Picture& checkers = *mMachineFrames[CHECKERS];
			if (checkers.mSize.x > 0)
			{
				for (int x = 0; x < 400; x += checkers.mSize.x)
					drawer.drawRect(Recti(x, FLOOR, checkers.mSize.x, checkers.mSize.y), const_cast<DrawerTexture&>(checkers.mTexture), white);
			}
			drawer.drawRect(Recti(0, FLOOR + 32, 400, 2), Color(0.3f, 0.05f, 0.05f, alpha));

			if (mPhase == Phase::PAYING)
			{
				const float part = saturate(mTime / PAYING_SECONDS);
				const int x = roundToInt((float)PLAYER_X + (float)(MACHINE_X - PLAYER_X) * part);
				const int y = roundToInt((float)(FLOOR - 40) + (float)(CRANK_Y - 20 - FLOOR + 40) * part - std::sin(part * 3.1416f) * 34.0f);
				for (int k = 0; k < ((mCapsules.size() > 1) ? 3 : 1); ++k)
					drawTicket(drawer, x + k * 4, y - k * 4, alpha);
			}
		}

		void Show::renderHost(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const bool isTalking = (mLineTime < 1.6f);
			const Picture* picture = mHost[isTalking ? ((int)(mLineTime * 7.0f) & 1) : 0].get();
			if (nullptr != picture)
				drawPicture(*picture, 354, 62 + roundToInt(std::sin(mClock * 2.0f) * 3.0f), Color(1.0f, 1.0f, 1.0f, alpha));
			if (mLine.empty())
				return;
			const Recti box(172, 26, 138, 42);
			drawBox(drawer, box, Color(0.95f, 0.35f, 0.25f, alpha), Color(0.2f, 0.03f, 0.07f, alpha));
			for (int k = 0; k < 7; ++k)
			{
				drawer.drawRect(Recti(box.x + box.width - 2 + k, box.y + 16 + k / 2, 1, 9 - k), Color(0.95f, 0.35f, 0.25f, alpha));
				if (k < 5)
					drawer.drawRect(Recti(box.x + box.width - 2 + k, box.y + 18 + k / 2, 1, 5 - k), Color(0.2f, 0.03f, 0.07f, alpha));
			}
			std::vector<std::wstring> lines;
			global::mOxyfontTiny.wordWrapText(lines, box.width - 10, String(mLine));
			size_t left = (size_t)(mLineTime * 45.0f) + 1;
			const int top = box.y + (box.height - (int)lines.size() * 10) / 2 + 1;
			for (size_t k = 0; k < lines.size() && left > 0; ++k)
			{
				const std::wstring part = lines[k].substr(0, left);
				left -= std::min(left, lines[k].length() + 1);
				drawer.printText(global::mOxyfontTiny, Recti(box.x + 6, top + (int)k * 10, 0, 10), WString(part), 1, Color(1.0f, 0.95f, 0.85f, alpha));
			}
		}

		void Show::renderPlayer(float alpha)
		{
			const gear::Moves& moves = gear::getMoves(mPlayer.getCharacter());
			const int tick = (int)(mClock * 60.0f);
			const bool isCheering = (mPhase == Phase::PAYING || mPhase == Phase::FALLING);
			const uint8 frame = isCheering ? moves.mCheer[std::min((tick / 6) % 8, 3)] : moves.mStand;
			const int bottom = mPlayer.getBottom(frame);
			const int y = FLOOR - bottom;
			const Color white(1.0f, 1.0f, 1.0f, alpha);
			if (mPlayer.getCharacter() == gear::Character::TAILS)
			{
				const Picture* tails = getActorPicture(mPlayer.getTails(tick, false));
				if (nullptr != tails)
					drawPicture(*tails, PLAYER_X, y, white);
			}
			const Picture* picture = getActorPicture(mPlayer.getFrame(frame));
			if (nullptr != picture)
				drawPicture(*picture, PLAYER_X, y, white);
		}

		void Show::renderInfo(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const uint32 vouchers = journal::get().mVouchers;
			const Recti box(224, 92, 168, 102);
			drawBox(drawer, box, Color(1.0f, 0.8f, 0.2f, alpha), Color(0.05f, 0.05f, 0.24f, alpha * 0.92f));
			drawTicket(drawer, box.x + 20, box.y + 16, alpha);
			drawer.printText(global::mOxyfontRegular, Recti(box.x + 38, box.y + 11, 0, 10), (vouchers == 1) ? String("1 voucher") : String(0, "%u vouchers", vouchers), 1, Color(1.0f, 0.9f, 0.4f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(box.x + 10, box.y + 30, 0, 10), String(0, "Figures: %d of %d", mShownKinds, NUM_FIGURES), 1, Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(box.x + box.width - 10, box.y + 30, 0, 10), String(0, "Gold: %d", mShownGold), 3, Color(1.0f, 0.8f, 0.2f, alpha));
			const Recti bar(box.x + 10, box.y + 44, box.width - 20, 5);
			drawer.drawRect(bar, Color(0.0f, 0.0f, 0.0f, alpha));
			drawer.drawRect(Recti(bar.x + 1, bar.y + 1, (bar.width - 2) * mShownKinds / NUM_FIGURES, 3), Color(0.35f, 0.9f, 0.4f, alpha));
			const Color active(1.0f, 1.0f, 1.0f, alpha);
			const Color off(0.5f, 0.5f, 0.6f, alpha);
			drawer.printText(global::mOxyfontSmall, Recti(box.x + 10, box.y + 55, 0, 10), "A: Turn the crank", 1, (vouchers >= 1) ? active : off);
			drawer.printText(global::mOxyfontSmall, Recti(box.x + 10, box.y + 69, 0, 10), "X: Ten at once", 1, (vouchers >= SEVERAL_COUNT) ? active : off);
			drawer.printText(global::mOxyfontSmall, Recti(box.x + 10, box.y + 83, 0, 10), "Y: My shelves", 1, active);
			drawer.printText(global::mOxyfontSmall, Recti(box.x + box.width - 10, box.y + 83, 0, 10), "B: Back", 3, active);
		}

		void Show::renderReveal(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Capsule& capsule = mCapsules[0];
			const Info info = getInfo(capsule.mFigure);
			const uint32 color = capsule.mIsGold ? GOLD : getColor(info.mRarity);
			const bool isOpen = (mPhase == Phase::OPEN);
			const float in = isOpen ? 1.0f : saturate(mTime / 0.2f);
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.02f, 0.01f, 0.1f, alpha * 0.82f * in));
			const int centerX = 200;
			const int centerY = 80;
			if (!isOpen)
			{
				// Three jolts
				int shake = 0;
				for (const float start : { 0.1f, 0.45f, 0.8f })
				{
					if (mTime >= start && mTime < start + 0.2f)
						shake = roundToInt(std::sin((mTime - start) * 60.0f) * 5.0f);
				}
				const int size = 1 + (int)(in * 1.99f);
				getFigure(capsule.mFigure, capsule.mIsGold);		// So it's there in time
				drawCapsule(centerX + shake, centerY, size, color, 0.0f, alpha);
				return;
			}

			// Light from behind that turns
			const float appear = saturate(mTime / 0.35f);
			for (int ray = 0; ray < 10; ++ray)
			{
				const float angle = mClock * 0.5f + (float)ray * 0.6283f;
				for (int k = 2; k < 13; ++k)
				{
					const float distance = (float)k * 7.0f * appear;
					const int size = 3 + k;
					drawer.drawRect(Recti(centerX + roundToInt(std::cos(angle) * distance) - size / 2, centerY + roundToInt(std::sin(angle) * distance * 0.8f) - size / 2, size, size), withAlpha(color, alpha * 0.28f * (1.0f - (float)k / 14.0f)));
				}
			}

			// It stands on a little base in the color of how rare it is
			const int bottom = centerY + 42;
			drawer.drawRect(Recti(centerX - 34, bottom, 68, 3), withAlpha(color, alpha, 1.25f));
			drawer.drawRect(Recti(centerX - 38, bottom + 3, 76, 6), withAlpha(color, alpha, 0.8f));
			drawer.drawRect(Recti(centerX - 38, bottom + 9, 76, 1), withAlpha(color, alpha, 0.35f));
			drawFigureOn(capsule.mFigure, capsule.mIsGold, centerX, bottom + 1, 130, 78, 2, Color(1.0f, 1.0f, 1.0f, alpha * appear));
			drawCapsule(centerX, centerY, 2, color, saturate(mTime / 0.4f), alpha);
			if (mTime < 0.25f)
				drawer.drawRect(Recti(0, 0, 400, 240), Color(1.0f, 1.0f, 1.0f, alpha * (1.0f - mTime / 0.25f) * 0.7f));

			const Color white(1.0f, 1.0f, 1.0f, alpha);
			if (capsule.mIsNew || capsule.mIsNewGold)
			{
				const float blink = 0.7f + 0.3f * std::sin(mClock * 8.0f);
				drawer.printText(global::mSonicFontB, Recti(centerX + 74, 40, 0, 10), "NEW", 5, Color(1.0f, 0.9f, 0.2f, alpha * blink));
			}
			else
				drawer.printText(global::mOxyfontRegular, Recti(centerX + 74, 40, 0, 10), String(0, "No. %d", get().getCount(capsule.mFigure)), 5, Color(0.7f, 0.8f, 1.0f, alpha));

			drawer.printText(global::mOxyfontRegular, Recti(centerX, 141, 0, 10), capsule.mIsGold ? String(std::string("Golden ") + info.mName) : String(info.mName), 5, white);
			drawer.printText(global::mOxyfontTiny, Recti(centerX, 154, 0, 10), gear::getRarityName(info.mRarity), 5, withAlpha(color, alpha, 1.25f));
			drawer.printText(global::mOxyfontSmall, Recti(centerX, 167, 0, 10), info.mNote, 5, Color(0.8f, 0.85f, 1.0f, alpha));
			std::string reward;
			if (capsule.mRings > 0)
				reward = "+" + std::to_string(capsule.mRings) + " rings for your bank";
			if (capsule.mHasBox)
				reward += (reward.empty() ? "" : ", ") + std::string("+1 bonus box");
			if (capsule.mAllDone)
				reward += ", +" + std::to_string(ALL_XP) + " XP";
			if (!reward.empty())
				drawer.printText(global::mOxyfontSmall, Recti(centerX, 184, 0, 10), reward, 5, Color(1.0f, 0.85f, 0.25f, alpha));
			if (capsule.mAllDone || capsule.mAllGold)
				drawer.printText(global::mSonicFontB, Recti(centerX, 12, 0, 10), capsule.mAllGold ? "ALL OF THEM IN GOLD" : "ALL FIGURES", 5, Color(1.0f, 0.9f, 0.3f, alpha));

			const uint32 vouchers = journal::get().mVouchers;
			drawer.printText(global::mOxyfontSmall, Recti(centerX, 207, 0, 10), (vouchers > 0) ? String(0, "A: Another one (%u left)     Y: Shelves     B: Back", vouchers) : String("Y: Shelves     B: Back"), 5, white);
		}

		void Show::renderSeveral(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.02f, 0.01f, 0.1f, alpha * 0.85f * saturate(mTime / 0.2f)));
			uint32 rings = 0;
			int boxes = 0;
			int numNew = 0;
			bool allDone = false;
			for (int k = 0; k < (int)mCapsules.size(); ++k)
			{
				const Capsule& capsule = mCapsules[k];
				const Info info = getInfo(capsule.mFigure);
				const uint32 color = capsule.mIsGold ? GOLD : getColor(info.mRarity);
				const int x = 44 + (k % 5) * 78;
				const int bottom = 80 + (k / 5) * 80;
				getFigure(capsule.mFigure, capsule.mIsGold);
				const float open = saturate((mTime - 0.4f - (float)k * SEVERAL_EACH) / 0.3f);
				if (open > 0.0f)
				{
					drawer.drawRect(Recti(x - 26, bottom, 52, 2), withAlpha(color, alpha, 1.25f));
					drawer.drawRect(Recti(x - 28, bottom + 2, 56, 4), withAlpha(color, alpha, 0.8f));
					drawFigureOn(capsule.mFigure, capsule.mIsGold, x, bottom + 1, 68, 52, 1, Color(1.0f, 1.0f, 1.0f, alpha * open));
					drawer.printText(global::mOxyfontTiny, Recti(x, bottom + 9, 0, 10), info.mName, 5, Color(1.0f, 1.0f, 1.0f, alpha * open));
					if (capsule.mIsNew || capsule.mIsNewGold)
						drawer.printText(global::mOxyfontTiny, Recti(x + 24, bottom - 60, 0, 10), capsule.mIsNewGold ? "GOLD!" : "NEW!", 5, Color(1.0f, 0.9f, 0.2f, alpha * open));
					rings += capsule.mRings;
					boxes += capsule.mHasBox ? 1 : 0;
					numNew += capsule.mIsNew ? 1 : 0;
					allDone |= (capsule.mAllDone || capsule.mAllGold);
				}
				drawCapsule(x, bottom - 20, 1, color, open, alpha);
			}
			std::string line = (mSounds < (int)mCapsules.size() && numNew == 0) ? std::string() : (numNew == 0) ? std::string("Nothing new") : (std::to_string(numNew) + " new");
			if (rings > 0)
				line += ",  +" + std::to_string(rings) + " rings";
			if (boxes > 0)
				line += ",  +" + std::to_string(boxes) + ((boxes == 1) ? " bonus box" : " bonus boxes");
			drawer.printText(global::mSonicFontB, Recti(200, 5, 0, 10), allDone ? "ALL FIGURES" : "TEN CAPSULES", 5, Color(1.0f, 0.85f, 0.25f, alpha));
			drawer.printText(global::mOxyfontRegular, Recti(200, 187, 0, 10), line, 5, Color(1.0f, 0.85f, 0.25f, alpha));
			if (mSounds >= (int)mCapsules.size())
			{
				const uint32 vouchers = journal::get().mVouchers;
				drawer.printText(global::mOxyfontSmall, Recti(200, 207, 0, 10), (vouchers >= SEVERAL_COUNT) ? String(0, "A: Ten more (%u left)     B: Back", vouchers) : (vouchers > 0) ? String(0, "A: One more (%u left)     B: Back", vouchers) : String("B: Back"), 5, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}

		void Show::renderShelves(float alpha)
		{
			Drawer& drawer = EngineMain::instance().getDrawer();
			const Collection& collection = get();
			drawer.drawRect(Recti(0, 0, 400, 240), Color(0.04f, 0.01f, 0.12f, alpha * 0.8f));
			const int page = mSelected / FIGURES_PER_SHELF;
			int there = 0;
			for (int k = 0; k < FIGURES_PER_SHELF; ++k)
			{
				const int figure = page * FIGURES_PER_SHELF + k;
				if (figure >= NUM_FIGURES)
					break;
				const Info info = getInfo(figure);
				const int x = 38 + (k % 6) * 65;
				const int bottom = 74 + (k / 6) * 70;
				const bool has = (collection.getCount(figure) > 0);
				const bool gold = collection.hasGold(figure);
				there += has ? 1 : 0;
				if (k % 6 == 0)
				{
					// The board they stand on
					drawer.drawRect(Recti(4, bottom + 6, 392, 3), Color(1.0f, 0.82f, 0.3f, alpha));
					drawer.drawRect(Recti(4, bottom + 9, 392, 5), Color(0.8f, 0.45f, 0.08f, alpha));
					drawer.drawRect(Recti(4, bottom + 14, 392, 2), Color(0.35f, 0.15f, 0.03f, alpha));
				}
				if (figure == mSelected)
				{
					const float blink = 0.22f + 0.08f * std::sin(mClock * 6.0f);
					drawer.drawRect(Recti(x - 32, bottom - 53, 64, 59), Color(1.0f, 1.0f, 1.0f, alpha * blink));
				}
				const uint32 color = has ? getColor(info.mRarity) : 0x606070;
				drawer.drawRect(Recti(x - 24, bottom, 48, 2), withAlpha(color, alpha, 1.25f));
				drawer.drawRect(Recti(x - 26, bottom + 2, 52, 4), withAlpha(color, alpha, 0.8f));
				drawFigureOn(figure, gold, x, bottom + 1, 60, 50, 1, has ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(0.0f, 0.0f, 0.04f, alpha * 0.75f));
				if (!has)
					drawer.printText(global::mOxyfontRegular, Recti(x, bottom - 28, 0, 10), "?", 5, Color(0.6f, 0.6f, 0.75f, alpha));
			}
			drawer.printText(global::mSonicFontB, Recti(8, 6, 0, 10), String(0, "SHELF %d", page + 1), 1, Color(1.0f, 0.85f, 0.25f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(200, 5, 0, 10), String(0, "< L     %d of %d     R >", there, std::min(FIGURES_PER_SHELF, NUM_FIGURES - page * FIGURES_PER_SHELF)), 5, Color(1.0f, 1.0f, 1.0f, alpha));
			drawer.printText(global::mOxyfontSmall, Recti(392, 5, 0, 10), String(0, "All: %d / %d", collection.getNumKinds(), NUM_FIGURES), 3, Color(1.0f, 1.0f, 1.0f, alpha));

			const Info info = getInfo(mSelected);
			const int count = collection.getCount(mSelected);
			const Recti box(4, 166, 392, 52);
			drawBox(drawer, box, withAlpha((count > 0) ? getColor(info.mRarity) : 0x606070, alpha), Color(0.05f, 0.05f, 0.2f, alpha));
			if (count > 0)
			{
				drawer.printText(global::mOxyfontRegular, Recti(box.x + 10, box.y + 7, 0, 10), info.mName, 1, Color(1.0f, 1.0f, 1.0f, alpha));
				drawer.printText(global::mOxyfontTiny, Recti(box.x + box.width - 10, box.y + 8, 0, 10), String(0, "%s   x%d%s", gear::getRarityName(info.mRarity), count, collection.hasGold(mSelected) ? "   GOLD" : ""), 3, withAlpha(getColor(info.mRarity), alpha, 1.25f));
				drawer.printText(global::mOxyfontSmall, Recti(box.x + 10, box.y + 24, 0, 10), info.mNote, 1, Color(0.8f, 0.85f, 1.0f, alpha));
			}
			else
			{
				drawer.printText(global::mOxyfontRegular, Recti(box.x + 10, box.y + 7, 0, 10), "???", 1, Color(0.7f, 0.7f, 0.8f, alpha));
				drawer.printText(global::mOxyfontSmall, Recti(box.x + 10, box.y + 24, 0, 10), "Still in one of the capsules", 1, Color(0.6f, 0.65f, 0.8f, alpha));
			}
			drawer.printText(global::mOxyfontTiny, Recti(box.x + box.width - 10, box.y + 38, 0, 10), "B: Back", 3, Color(0.8f, 0.8f, 0.9f, alpha));
		}

		void Show::render(float alpha)
		{
			renderMachine(alpha);
			renderPlayer(alpha);
			if (mPhase == Phase::SHELVES)
			{
				renderShelves(alpha);
				return;
			}
			if (mPhase == Phase::SEVERAL)
			{
				renderSeveral(alpha);
				return;
			}
			if (mPhase == Phase::SHAKING || mPhase == Phase::OPEN)
			{
				renderReveal(alpha);
				return;
			}
			renderInfo(alpha);
			renderHost(alpha);
			Drawer& drawer = EngineMain::instance().getDrawer();
			drawer.drawRect(Recti(0, 0, 400, 17), Color(0.35f, 0.02f, 0.08f, alpha));
			drawer.drawRect(Recti(0, 17, 400, 1), Color(1.0f, 0.8f, 0.2f, alpha));
			drawer.printText(global::mSonicFontB, Recti(200, 4, 0, 10), "THE CAPSULE MACHINE", 5, Color(1.0f, 0.9f, 0.3f, alpha));
		}
	}
}

#endif
