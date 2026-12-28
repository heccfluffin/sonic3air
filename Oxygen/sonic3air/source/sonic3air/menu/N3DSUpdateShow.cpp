/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what happens while an update is downloading (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSUpdateShow.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearRadar.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"

#include <3ds.h>


namespace n3ds
{
	namespace updatescreen
	{
		namespace
		{
			using ArtLoad = romsprites::ArtLoad;

			const int SCREEN_WIDTH = 400;
			const int HUD_WIDTH = 140;				// Nobody talks over the score
			const float GRAVITY = 1100.0f;
			const float JUMP = 330.0f;
			const float BOUNCE = 290.0f;
			const float LEAD = 0.42f;				// Seconds from the jump until he comes down on something
			const float EFFECT_TIME = 6.0f;

			const uint8 SFX_JUMP = 0x62, SFX_POP = 0x3d, SFX_HIT = 0x6e, SFX_BANG = 0xb4, SFX_GIANT_RING = 0xb3, SFX_HURT = 0xb9;

			// Two badniks for each place, the numbers are the ones of the Badnik Radar
			struct Local
			{
				int mBadnik;
				bool mFlies;
			};
			const Local LOCALS[Show::NUM_PLACES][2] =
			{
				{ { 1, false }, { 3, true } },		// Rhinobot, Caterkiller Jr.
				{ { 8, false }, { 5, true } },		// Turbo Spiker, Buggernaut
				{ { 26, false }, { 27, true } },	// Mushmeanie, Butterdroid
				{ { 13, false }, { 15, true } }		// Clamer, Batbot
			};

			enum class Content { SHOES, STARS, LIFE, ROBOTNIK, _NUM };
			const uint8 CONTENT_FRAMES[(int)Content::_NUM] = { 5, 9, 2, 3 };

			enum PictureIndex
			{
				BADNIKS = 0,						// Two frames for each of the two
				EXPLOSIONS = BADNIKS + 4,
				FLICKY = EXPLOSIONS + 6,			// Falling out, and flying
				MONITORS = FLICKY + 3,
				ROBOTNIK = MONITORS + (int)Content::_NUM,		// Talking, and hurt
				TAILS = ROBOTNIK + 3,
				PROPELLER,
				KNUCKLES = PROPELLER + 2,
				GIANT_RING,							// Turning
				NUM_PICTURES = GIANT_RING + 6
			};
			struct Picture
			{
				DrawerTexture mTexture;
				Vec2i mOrigin;
				int mBottom = 0;					// From the origin, of what can be seen
				bool mIsTried = false;
				bool mIsThere = false;
			};

			enum class Act { BADNIKS, ROBOTNIK, MONITOR, TAILS, KNUCKLES, GIANT_RING, SPIKES, NONE };

			struct Target							// Something to run into
			{
				float mX = 0.0f;
				float mHeight = 0.0f;				// Of its middle
				int mKind = 0;
			};
			struct Piece							// Something that's left of it for a moment
			{
				enum class Kind { EXPLOSION, FLICKY, TEXT, CONTENT };
				Kind mKind = Kind::EXPLOSION;
				float mX = 0.0f, mY = 0.0f;
				float mAge = 0.0f;
				int mValue = 0;
			};

			void playSound(uint8 sound)
			{
				GameMenuBase::playMenuSound(sound);
			}
		}


		void Runner::jump(float rise)
		{
			mIsJumping = true;
			mIsOnArc = false;
			mRoll = 0.0f;
			mRise = rise;
		}

		void Runner::update(float timeElapsed)
		{
			mRoll = std::max(mRoll - timeElapsed, 0.0f);
			mHurt = std::max(mHurt - timeElapsed, 0.0f);
			if (!mIsJumping)
				return;
			mRise -= GRAVITY * timeElapsed;
			mHeight += mRise * timeElapsed;
			if (mHeight <= 0.0f && mRise < 0.0f)
			{
				mHeight = 0.0f;
				mIsJumping = false;
			}
		}


		struct Show::Internal
		{
			int mGroundY = 0;
			float mRunnerX = 0.0f;
			int mPlace = 0;
			Picture mPictures[NUM_PICTURES];
			int mNextPicture = 0;

			uint32 mRandom = 1;
			std::vector<Act> mDeck;
			Act mAct = Act::NONE;
			Act mComing = Act::NONE;			// Asked for by a monitor
			float mTime = 0.0f;					// Of all of it
			float mActTime = 0.0f;
			float mWait = 1.0f;
			float mFade = 1.0f;					// Everyone leaves at the end of the download
			int mRound = 0;
			int mLines[3] = { 0 };				// Which one comes next
			std::vector<Target> mTargets;
			std::vector<Piece> mPieces;
			int mChain = 0;
			int mScore = 0;
			int mHits = 0;
			bool mIsPlayed = false;
			int mPlayedActs = 0;

			float mX = 0.0f;					// Whoever's here
			float mY = 0.0f;
			int mPhase = 0;
			std::string mSpeech;

			int mNextRing = 25;					// The percent
			float mSincePlace = 0.0f;
			float mFlash = 0.0f;
			bool mGoes = false;
			float mShoes = 0.0f;
			float mStars = 0.0f;

			int roll(int count)
			{
				mRandom = mRandom * 1103515245 + 12345;
				return (int)((mRandom >> 16) % (uint32)count);
			}

			void load(int index)
			{
				Picture& picture = mPictures[index];
				if (picture.mIsTried)
					return;
				picture.mIsTried = true;
				Bitmap& bitmap = picture.mTexture.accessBitmap();
				bool success = false;
				if (index < EXPLOSIONS)
				{
					// The radar's pictures come in pairs
					const int first = index & ~1;
					gear::BadnikPicture badnik;
					badnik.set(LOCALS[mPlace][first / 2].mBadnik);
					while (badnik.prepare()) {}
					for (int k = 0; k < 2; ++k)
					{
						Picture& other = mPictures[first + k];
						other.mIsTried = true;
						other.mIsThere = !badnik.mFrames[k].empty();
						if (!other.mIsThere)
							continue;
						other.mTexture.accessBitmap() = badnik.mFrames[k];
						other.mOrigin = badnik.mOrigins[k];
						finish(other);
					}
					return;
				}
				else if (index < FLICKY)
				{
					const romsprites::RomSprite sprite = { { { ArtLoad::Type::NEMESIS, 0x0d73ce, 0xa000 } }, 0x0a8a3c, { { 0x083ffc, 0x8500, (uint8)(index - EXPLOSIONS), 0, 0, 0x100 } } };
					success = romsprites::draw(sprite, false, bitmap, &picture.mOrigin);
				}
				else if (index < ROBOTNIK)
				{
					gear::SpriteFrame frame;
					success = (index < MONITORS) ? gear::drawCritter(true, (uint8)((index - FLICKY + 2) % 3), frame) : gear::drawMonitor(CONTENT_FRAMES[index - MONITORS], frame);
					bitmap = frame.mBitmap;
					picture.mOrigin = frame.mOrigin;
				}
				else if (index < TAILS)
				{
					success = robotnikraid::paintRobotnik(index - ROBOTNIK, false, bitmap, picture.mOrigin);
				}
				else if (index < GIANT_RING)
				{
					// Frames of the characters, as for the pages of the Sonic Gear
					romsprites::RomSprite sprite;
					const bool isKnuckles = (index == KNUCKLES);
					const bool isPropeller = (index >= PROPELLER && index < KNUCKLES);
					const uint16 frame = isKnuckles ? 0xc0 : isPropeller ? (uint16)(0x27 + index - PROPELLER) : 0xa0;
					sprite.mLoads[0] = { ArtLoad::Type::CHARACTER_FRAME, isKnuckles ? 0x14bd0au : isPropeller ? 0x344d74u : 0x14a08au, frame, isKnuckles ? 0x1200e0u : isPropeller ? 0x336620u : 0x3200e0u };
					sprite.mPaletteLine1 = 0x0a8a3c;
					sprite.mPaletteLine0 = isKnuckles ? 0x0a8afc : 0;
					sprite.mParts[0] = { isKnuckles ? 0x14a8d6u : isPropeller ? 0x344bb8u : 0x148eb8u, 0x0000, (uint8)frame, 0, 0, 0x100 };
					success = romsprites::draw(sprite, false, bitmap, &picture.mOrigin);
				}
				else
				{
					romsprites::RomSprite sprite;
					const uint8 frame = (uint8)((index - GIANT_RING) * 2);
					sprite.mLoads[0] = { ArtLoad::Type::OBJECT_FRAME, 0x061abe, frame, 0x0d8766 };
					sprite.mPaletteLine1 = 0x0a8b7c;
					sprite.mParts[0] = { 0x0619e0, 0x2000, frame, 0, 0, 0x100 };
					success = romsprites::draw(sprite, false, bitmap, &picture.mOrigin);
				}
				picture.mIsThere = success && !bitmap.empty();
				if (picture.mIsThere)
					finish(picture);
				else
					RMX_LOG_INFO("Update screen: picture " << index << " could not be drawn from the ROM");
			}

			static void finish(Picture& picture)
			{
				const Bitmap& bitmap = picture.mTexture.accessBitmap();
				picture.mBottom = 0;
				for (int k = bitmap.getPixelCount() - 1; k >= 0; --k)
				{
					if ((bitmap.getData()[k] >> 24) != 0)
					{
						picture.mBottom = k / bitmap.getWidth() + 1 - picture.mOrigin.y;
						break;
					}
				}
				picture.mTexture.bitmapUpdated();
			}

			void draw(Drawer& drawer, int index, float x, float y, float alpha = 1.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f))
			{
				load(index);
				Picture& picture = mPictures[index];
				if (!picture.mIsThere || alpha <= 0.0f)
					return;
				const int width = std::max(roundToInt((float)picture.mTexture.getWidth() * scale.x), 1);
				const int height = std::max(roundToInt((float)picture.mTexture.getHeight() * scale.y), 1);
				drawer.drawRect(Recti(roundToInt(x - (float)picture.mOrigin.x * scale.x), roundToInt(y - (float)picture.mOrigin.y * scale.y), width, height), picture.mTexture, Color(1.0f, 1.0f, 1.0f, alpha));
			}

			void addPiece(Piece::Kind kind, float x, float y, int value = 0)
			{
				Piece piece;
				piece.mKind = kind;
				piece.mX = x;
				piece.mY = y;
				piece.mValue = value;
				mPieces.push_back(piece);
			}

			void addScore(int points, float x, float y)
			{
				mScore += points;
				addPiece(Piece::Kind::TEXT, x, y, points);
			}

			void begin(Act act)
			{
				mAct = act;
				mActTime = 0.0f;
				mPhase = 0;
				mChain = 0;
				mSpeech.clear();
				mTargets.clear();
				switch (act)
				{
					case Act::BADNIKS:
					{
						const int count = 1 + std::min(roll(3) + (mRound > 0 ? 1 : 0), 2) + ((mIsPlayed && mPlayedActs > 8) ? roll(2) : 0);
						for (int k = 0; k < count; ++k)
						{
							Target target;
							target.mKind = roll(2);
							target.mX = 440.0f + (float)k * (mIsPlayed ? (float)(110 + roll(70)) : 150.0f);
							target.mHeight = LOCALS[mPlace][target.mKind].mFlies ? 42.0f : 0.0f;
							mTargets.push_back(target);
						}
						break;
					}
					case Act::MONITOR:
					{
						Target target;
						target.mKind = mRound % (int)Content::_NUM;
						target.mX = 430.0f;
						mTargets.push_back(target);
						++mRound;
						break;
					}
					case Act::SPIKES:
					{
						// One to three rows of them, with enough room to land in between
						const int count = 1 + roll(std::min(1 + mPlayedActs / 5, 3));
						for (int k = 0; k < count; ++k)
						{
							Target target;
							target.mKind = 1 + roll(2);
							target.mX = 440.0f + (float)k * (250.0f + (float)roll(60));
							mTargets.push_back(target);
						}
						break;
					}
					case Act::GIANT_RING:
					{
						Target target;
						target.mX = 450.0f;
						target.mHeight = 46.0f;
						mTargets.push_back(target);
						break;
					}
					case Act::ROBOTNIK:
						mX = 470.0f;
						mY = (float)mGroundY - 96.0f;
						break;
					case Act::TAILS:
						mX = -50.0f;
						mY = (float)mGroundY - 105.0f;
						break;
					case Act::KNUCKLES:
						mX = -50.0f;
						mY = (float)mGroundY - 88.0f;
						break;
					default:
						break;
				}
			}

			void end()
			{
				mAct = Act::NONE;
				mTargets.clear();
				mSpeech.clear();
				mWait = mIsPlayed ? (0.25f + (float)roll(6) * 0.1f) : (0.9f + (float)roll(8) * 0.1f);
			}

			const char* nextLine(int who, const char* const* lines, int count)
			{
				return lines[mLines[who]++ % count];
			}

			void next(int percent)
			{
				if (mComing != Act::NONE)
				{
					begin(mComing);
					mComing = Act::NONE;
					return;
				}
				if (percent >= mNextRing && percent < 95 && mSincePlace > 8.0f)
				{
					mNextRing = (percent / 25 + 1) * 25;
					begin(Act::GIANT_RING);
					return;
				}
				if (mIsPlayed)
				{
					++mPlayedActs;
					if (mPlayedActs % 2 == 0)
					{
						begin((roll(4) == 0) ? Act::BADNIKS : Act::SPIKES);
						return;
					}
				}
				if (mDeck.empty())
				{
					// Everyone once, with badniks in between; the last one comes first
					static const Act ORDER[] = { Act::KNUCKLES, Act::BADNIKS, Act::TAILS, Act::MONITOR, Act::BADNIKS, Act::ROBOTNIK, Act::BADNIKS, Act::MONITOR };
					mDeck.assign(std::begin(ORDER), std::end(ORDER));
				}
				begin(mDeck.back());
				mDeck.pop_back();
			}

			// He jumps on time if nobody else makes him, and rolls if he's just down again
			bool meets(float distance, float speed, float reach, Runner& runner, float height = 0.0f, bool needsBall = true)
			{
				if (runner.mIsPlayed)
				{
					// He really has to be there
					if (distance > reach || distance < -reach || std::fabs(height - runner.mHeight) > 28.0f)
						return false;
					return !needsBall || runner.isBall() || mStars > 0.0f;
				}
				if (distance <= speed * LEAD && distance > speed * LEAD * 0.7f && !runner.isBall())
				{
					runner.jump(JUMP);
					playSound(SFX_JUMP);
				}
				if (distance > reach)
					return false;
				if (!runner.isBall())
					runner.mRoll = 0.4f;
				return true;
			}

			void hurt(Runner& runner)
			{
				if (runner.mHurt > 0.0f || mStars > 0.0f)
					return;
				runner.jump(210.0f);
				runner.mHurt = 1.6f;
				mChain = 0;
				++mHits;
				playSound(SFX_HURT);
			}

			void updateTargets(float timeElapsed, float way, Runner& runner)
			{
				// Badniks run away from him, but not fast enough
				const float approach = (mAct == Act::BADNIKS) ? std::max(way * 0.6f, 150.0f * timeElapsed) : std::max(way * 0.8f, 150.0f * timeElapsed);
				const float speed = approach / std::max(timeElapsed, 0.001f);
				for (size_t k = 0; k < mTargets.size(); )
				{
					Target& target = mTargets[k];
					target.mX -= approach;
					const float distance = target.mX - mRunnerX;
					if (mAct == Act::SPIKES)
					{
						// Those who don't play don't meet any
						if (std::fabs(distance) < 8.0f + (float)target.mKind * 8.0f && runner.mHeight < 13.0f && runner.mIsPlayed)
							hurt(runner);
						if (target.mX < -40.0f)
							mTargets.erase(mTargets.begin() + k);
						else
							++k;
						continue;
					}
					if (!meets(distance, speed, 16.0f, runner, std::max(target.mHeight - 14.0f, 0.0f), mAct != Act::GIANT_RING))
					{
						if (runner.mIsPlayed && mAct == Act::BADNIKS && std::fabs(distance) < 12.0f && std::fabs(std::max(target.mHeight - 14.0f, 0.0f) - runner.mHeight) < 22.0f)
							hurt(runner);
						if (target.mX < -40.0f)
							mTargets.erase(mTargets.begin() + k);
						else
							++k;
						continue;
					}
					const float y = (float)mGroundY - std::max(target.mHeight, 18.0f);
					if (mAct == Act::GIANT_RING)
					{
						playSound(SFX_GIANT_RING);
						mFlash = 1.0f;
						mGoes = true;
						mSincePlace = 0.0f;
						mTargets.clear();
						return;
					}
					playSound(SFX_POP);
					addPiece(Piece::Kind::EXPLOSION, target.mX, y);
					if (mAct == Act::BADNIKS)
					{
						static const int POINTS[3] = { 100, 200, 500 };
						addPiece(Piece::Kind::FLICKY, target.mX, y);
						addScore(POINTS[std::min(mChain, 2)], target.mX, y - 14.0f);
						++mChain;
					}
					else
					{
						addPiece(Piece::Kind::CONTENT, target.mX, y, target.mKind);
						switch ((Content)target.mKind)
						{
							case Content::SHOES:	mShoes = EFFECT_TIME;  break;
							case Content::STARS:	mStars = EFFECT_TIME;  break;
							case Content::ROBOTNIK:	mComing = Act::ROBOTNIK;  break;
							default:				addScore(1000, target.mX, y - 40.0f);  break;
						}
					}
					if (!runner.mIsOnArc && runner.mRoll <= 0.0f)
						runner.jump(BOUNCE);
					mTargets.erase(mTargets.begin() + k);
				}
				if (mTargets.empty())
					end();
			}

			void updateRobotnik(float timeElapsed, Runner& runner)
			{
				static const char* const DEMANDS[] = { "Is that an UPDATE? GIVE IT TO ME!", "Those megabytes are MINE!", "I'll put a BUG in it! Hohoho!", "This download needs MORE ROBOTNIK!" };
				static const char* const LEAVING[] = { "OW! Keep your update!", "My beautiful paint job!", "I'll be back in the NEXT build!", "I wasn't even in the changelog!" };
				switch (mPhase)
				{
					case 0:
						mX += (300.0f - mX) * std::min(timeElapsed * 3.5f, 1.0f);
						if (mActTime > 0.8f && mSpeech.empty())
							mSpeech = nextLine(0, DEMANDS, 4);
						if (mActTime > 3.0f)
						{
							mSpeech.clear();
							mPhase = 1;
						}
						break;
					case 1:
					{
						mX -= 270.0f * timeElapsed;
						mY += ((float)mGroundY - 40.0f - mY) * std::min(timeElapsed * 6.0f, 1.0f);
						const float height = std::max((float)mGroundY - mY - 40.0f, 0.0f);
						const bool isHit = meets(mX - mRunnerX - 10.0f, 270.0f, 20.0f, runner, height);
						if (!isHit && runner.mIsPlayed && std::fabs(mX - mRunnerX) < 20.0f && runner.mHeight < 34.0f)
						{
							hurt(runner);
							mSpeech = "Hohoho! Too slow!";
						}
						if (mX < -70.0f)
						{
							end();
							break;
						}
						if (isHit)
						{
							playSound(SFX_HIT);
							addPiece(Piece::Kind::EXPLOSION, mX - 10.0f, mY - 16.0f);
							addScore(1000, mX, mY - 40.0f);
							if (!runner.mIsOnArc)
								runner.jump(BOUNCE);
							mSpeech = nextLine(1, LEAVING, 4);
							mPhase = 2;
							mActTime = 0.0f;
						}
						break;
					}
					default:
						// Smoking, up and away
						mX += (60.0f + mActTime * 130.0f) * timeElapsed;
						mY -= ((mActTime < 1.0f) ? 45.0f : 25.0f) * timeElapsed;
						if (std::fmod(mActTime, 0.45f) < timeElapsed)
							addPiece(Piece::Kind::EXPLOSION, mX + (float)(roll(40) - 20), mY + (float)(roll(30) - 15));
						if (mX > 470.0f)
							end();
						break;
				}
			}

			void updateVisitor(float timeElapsed, int percent)
			{
				if (mAct == Act::TAILS)
				{
					static const char* const CHEERS[] = { "Keep running, Sonic!", "I checked: it's a good one!", "I packed it myself!" };
					if (mActTime < 3.6f)
						mX += (mRunnerX + 4.0f - mX) * std::min(timeElapsed * 2.5f, 1.0f);
					else
						mX += (mActTime - 3.4f) * 260.0f * timeElapsed;
					if (mActTime > 0.9f && mPhase == 0)
					{
						mPhase = 1;
						const char* cheer = nextLine(2, CHEERS, 3);
						mSpeech = (percent >= 10) ? (std::to_string(percent) + "% already! " + cheer) : std::string(cheer);
					}
					if (mActTime > 3.6f)
						mSpeech.clear();
				}
				else
				{
					// He overtakes, and wants everyone to know
					mX += ((mActTime < 1.0f) ? 190.0f : (mActTime < 3.0f) ? 45.0f : 260.0f) * timeElapsed;
					mY += std::sin(mActTime * 2.0f) * 8.0f * timeElapsed;
					if (mActTime > 0.9f && mPhase == 0)
					{
						mPhase = 1;
						mSpeech = (mPlace & 1) ? "Heh. I read the changelog already." : "You call that running?";
					}
				}
				if (mX > 460.0f)
					end();
			}

			void updatePieces(float timeElapsed, float way)
			{
				for (size_t k = 0; k < mPieces.size(); )
				{
					Piece& piece = mPieces[k];
					piece.mAge += timeElapsed;
					float life = 0.42f;
					switch (piece.mKind)
					{
						case Piece::Kind::EXPLOSION:
							piece.mX -= way * 0.3f;
							break;
						case Piece::Kind::FLICKY:
							// Out it falls, and then it's free
							life = 3.0f;
							piece.mX -= way * 0.25f;
							piece.mY += ((piece.mAge < 0.3f) ? -60.0f : -95.0f) * timeElapsed;
							break;
						case Piece::Kind::TEXT:
							life = 1.0f;
							piece.mY -= 28.0f * timeElapsed;
							break;
						case Piece::Kind::CONTENT:
							life = 1.1f;
							piece.mY -= std::max(75.0f - piece.mAge * 110.0f, 0.0f) * timeElapsed;
							break;
					}
					if (piece.mAge >= life)
						mPieces.erase(mPieces.begin() + k);
					else
						++k;
				}
			}

			void drawSpeech(Drawer& drawer, float x, float y)
			{
				if (mSpeech.empty())
					return;
				const int width = global::mOxyfontTiny.getWidth(mSpeech) + 14;
				const int left = clamp(roundToInt(x) - width / 2, HUD_WIDTH, std::max(HUD_WIDTH, SCREEN_WIDTH - 4 - width));
				const int top = std::max(roundToInt(y) - 18, 4);
				const Color border(1.0f, 1.0f, 1.0f, mFade);				// The border; the fonts have a dark outline, so it's dark inside
				const Color inside(0.06f, 0.1f, 0.35f, mFade);
				drawer.drawRect(Recti(left + 1, top - 1, width - 2, 18), border);
				drawer.drawRect(Recti(left - 1, top + 1, width + 2, 14), border);
				drawer.drawRect(Recti(left, top, width, 16), inside);
				const int tip = clamp(roundToInt(x), left + 6, left + width - 6);
				for (int k = 0; k < 4; ++k)
				{
					drawer.drawRect(Recti(tip - 5 + k, top + 16 + k, 10 - k * 2, 1), border);
					drawer.drawRect(Recti(tip - 4 + k, top + 16 + k, std::max(8 - k * 2, 1), 1), inside);
				}
				drawer.printText(global::mOxyfontTiny, Recti(left + 7, top + 3, 0, 10), mSpeech, 1, Color(1.0f, 1.0f, 1.0f, mFade));
			}
		};


		Show::Show(int groundY, int runnerX) :
			mInternal(new Internal)
		{
			mInternal->mGroundY = groundY;
			mInternal->mRunnerX = (float)runnerX;
			mInternal->mRandom = (uint32)(svcGetSystemTick() >> 6) | 1;
			for (int& line : mInternal->mLines)
				line = mInternal->roll(12);
			mInternal->mRound = mInternal->roll(4);
		}

		Show::~Show()
		{
		}

		void Show::setPlace(int place)
		{
			mInternal->mPlace = clamp(place, 0, NUM_PLACES - 1);
			for (int k = BADNIKS; k < EXPLOSIONS; ++k)
			{
				mInternal->mPictures[k].mIsTried = false;
				mInternal->mPictures[k].mIsThere = false;
			}
			mInternal->mNextPicture = 0;
		}

		bool Show::update(float timeElapsed, float way, bool isDownloading, int percent, Runner& runner)
		{
			Internal& show = *mInternal;
			show.mIsPlayed = runner.mIsPlayed;
			show.mTime += timeElapsed;
			show.mSincePlace += timeElapsed;
			show.updatePieces(timeElapsed, way);
			show.mShoes = std::max(show.mShoes - timeElapsed, 0.0f);
			show.mStars = std::max(show.mStars - timeElapsed, 0.0f);

			// One picture each time, so it doesn't stop for them later
			while (show.mNextPicture < NUM_PICTURES && show.mPictures[show.mNextPicture].mIsTried)
				++show.mNextPicture;
			if (show.mNextPicture < NUM_PICTURES)
				show.load(show.mNextPicture);

			if (show.mGoes)
			{
				// It's all white right now
				show.mGoes = false;
				show.end();
				return true;
			}
			show.mFlash = std::max(show.mFlash - timeElapsed * 1.8f, 0.0f);

			if (!isDownloading)
			{
				show.mFade = std::max(show.mFade - timeElapsed * 2.5f, 0.0f);
				if (show.mFade <= 0.0f && show.mAct != Act::NONE)
					show.end();
				if (show.mAct != Act::NONE && show.mTargets.empty())
					show.mX += 200.0f * timeElapsed;
				return false;
			}
			show.mFade = 1.0f;
			if (show.mAct == Act::NONE)
			{
				show.mWait -= timeElapsed;
				if (show.mWait <= 0.0f && show.mNextPicture >= NUM_PICTURES)
					show.next(percent);
				return false;
			}
			show.mActTime += timeElapsed;
			switch (show.mAct)
			{
				case Act::ROBOTNIK:		show.updateRobotnik(timeElapsed, runner);  break;
				case Act::TAILS:
				case Act::KNUCKLES:		show.updateVisitor(timeElapsed, percent);  break;
				default:				show.updateTargets(timeElapsed, way, runner);  break;
			}
			return false;
		}

		void Show::drawBehind(Drawer& drawer, const Runner& runner)
		{
			Internal& show = *mInternal;
			const float ground = (float)show.mGroundY;
			const int tick = (int)(show.mTime * 60.0f);
			for (const Target& target : show.mTargets)
			{
				if (target.mX > (float)SCREEN_WIDTH + 60.0f)
					continue;
				if (show.mAct == Act::SPIKES)
				{
					for (int k = 0; k < target.mKind * 2; ++k)
					{
						const int x = roundToInt(target.mX) + (k * 2 - target.mKind * 2 + 1) * 6;
						for (int y = 0; y < 22; ++y)
						{
							const int width = 1 + y * 10 / 22;
							drawer.drawRect(Recti(x - width / 2 - 1, (int)ground - 20 + y, width + 2, 1), Color(0.05f, 0.05f, 0.15f, show.mFade));
							drawer.drawRect(Recti(x - width / 2, (int)ground - 20 + y, width, 1), Color(0.55f, 0.57f, 0.72f, show.mFade));
							drawer.drawRect(Recti(x - width / 2, (int)ground - 20 + y, std::max(width / 3, 1), 1), Color(0.95f, 0.95f, 1.0f, show.mFade));
						}
					}
					continue;
				}
				if (show.mAct == Act::GIANT_RING)
				{
					show.draw(drawer, GIANT_RING + (tick / 6) % 6, target.mX, ground - target.mHeight, show.mFade);
					continue;
				}
				const int picture = (show.mAct == Act::MONITOR) ? (MONITORS + target.mKind) : (BADNIKS + target.mKind * 2 + ((tick / 8) & 1));
				show.load(picture);
				const float y = (target.mHeight > 0.0f) ? (ground - target.mHeight + std::sin(show.mTime * 6.0f + target.mX * 0.01f) * 4.0f) : (ground - (float)show.mPictures[picture].mBottom + 3.0f);
				show.draw(drawer, picture, target.mX, y, show.mFade);
			}
			if (show.mAct == Act::TAILS)
			{
				const float y = show.mY + std::sin(show.mTime * 3.5f) * 5.0f;
				show.draw(drawer, PROPELLER + ((tick / 2) & 1), show.mX, y, show.mFade);
				show.draw(drawer, TAILS, show.mX, y, show.mFade);
				show.drawSpeech(drawer, show.mX + 20.0f, y - 26.0f);
			}
			else if (show.mAct == Act::KNUCKLES)
			{
				show.draw(drawer, KNUCKLES, show.mX, show.mY, show.mFade);
				show.drawSpeech(drawer, show.mX + 10.0f, show.mY - 24.0f);
			}
		}

		void Show::drawInFront(Drawer& drawer, const Runner& runner)
		{
			Internal& show = *mInternal;
			const int tick = (int)(show.mTime * 60.0f);
			if (show.mAct == Act::ROBOTNIK)
			{
				const float y = show.mY + std::sin(show.mTime * 4.0f) * 4.0f;
				const int face = (show.mPhase == 2) ? 2 : show.mSpeech.empty() ? 0 : ((tick / 8) & 1);
				if (show.mPhase != 2 || show.mActTime > 0.5f || ((tick / 3) & 1) == 0)		// Blinks when he's hit
					show.draw(drawer, ROBOTNIK + face, show.mX, y, show.mFade);
				show.drawSpeech(drawer, show.mX, y - 48.0f);
			}
			if (show.mStars > 0.0f)
			{
				// Around him, as with the invincibility
				const float centerX = show.mRunnerX;
				const float centerY = (float)show.mGroundY - 18.0f - runner.mHeight;
				for (int k = 0; k < 8; ++k)
				{
					const float angle = show.mTime * 7.0f + (float)k * PI_FLOAT / 4.0f;
					const float radius = 22.0f + std::sin(show.mTime * 9.0f + (float)k * 2.0f) * 4.0f;
					const int size = 1 + ((tick / 4 + k) % 3);
					const int x = roundToInt(centerX + std::cos(angle) * radius);
					const int y = roundToInt(centerY + std::sin(angle) * radius);
					const Color color = (k & 1) ? Color(1.0f, 1.0f, 1.0f, std::min(show.mStars, 1.0f)) : Color(1.0f, 0.9f, 0.35f, std::min(show.mStars, 1.0f));
					drawer.drawRect(Recti(x - size, y, size * 2 + 1, 1), color);
					drawer.drawRect(Recti(x, y - size, 1, size * 2 + 1), color);
				}
			}
			for (const Piece& piece : show.mPieces)
			{
				switch (piece.mKind)
				{
					case Piece::Kind::EXPLOSION:
						show.draw(drawer, EXPLOSIONS + clamp((int)(piece.mAge / 0.07f), 0, 5), piece.mX, piece.mY);
						break;
					case Piece::Kind::FLICKY:
						show.draw(drawer, FLICKY + ((piece.mAge < 0.3f) ? 0 : (1 + ((int)(piece.mAge * 10.0f) & 1))), piece.mX, piece.mY);
						break;
					case Piece::Kind::TEXT:
					{
						const float alpha = std::min((1.0f - piece.mAge) * 3.0f, 1.0f);
						const std::string text = std::to_string(piece.mValue);
						drawer.printText(global::mOxyfontSmall, Recti(roundToInt(piece.mX) + 1, roundToInt(piece.mY) + 1, 0, 0), text, 5, Color(0.0f, 0.0f, 0.0f, 0.8f * alpha));
						drawer.printText(global::mOxyfontSmall, Recti(roundToInt(piece.mX), roundToInt(piece.mY), 0, 0), text, 5, Color(1.0f, 0.9f, 0.2f, alpha));
						break;
					}
					case Piece::Kind::CONTENT:
					{
						static const char* const NAMES[(int)Content::_NUM] = { "SPEED UP!", "INVINCIBLE!", "EXTRA LIFE!", "UH-OH..." };
						const float alpha = std::min((1.1f - piece.mAge) * 4.0f, 1.0f);
						const std::string text = NAMES[clamp(piece.mValue, 0, (int)Content::_NUM - 1)];
						drawer.printText(global::mOxyfontSmall, Recti(roundToInt(piece.mX) + 1, roundToInt(piece.mY) - 13, 0, 0), text, 5, Color(0.0f, 0.0f, 0.0f, 0.8f * alpha));
						drawer.printText(global::mOxyfontSmall, Recti(roundToInt(piece.mX), roundToInt(piece.mY) - 14, 0, 0), text, 5, Color(1.0f, 1.0f, 1.0f, alpha));
						break;
					}
				}
			}
		}

		void Show::drawFlash(Drawer& drawer, const Recti& rect)
		{
			if (mInternal->mFlash > 0.0f)
				drawer.drawRect(rect, Color(1.0f, 1.0f, 1.0f, std::min(mInternal->mFlash * 1.3f, 1.0f)));
		}

		bool Show::isFast() const	{ return mInternal->mShoes > 0.0f; }
		int Show::getScore() const	{ return mInternal->mScore; }

		int Show::takeHits()
		{
			const int hits = mInternal->mHits;
			mInternal->mHits = 0;
			return hits;
		}

		void Show::startPlaying()
		{
			mInternal->mScore = 0;
			mInternal->mPlayedActs = 0;
		}
	}
}

#endif
