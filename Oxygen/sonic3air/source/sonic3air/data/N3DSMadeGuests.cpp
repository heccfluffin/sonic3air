/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: badniks from other zones, weather and more in the made-up acts (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeGuests.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSPetArt.h"

#include "sonic3air/audio/AudioOut.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/rendering/sprite/PaletteSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace madeguests
	{
		namespace
		{
			using madeact::Act;
			using madeact::Weather;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void setSprite(uint64 key, const Bitmap& bitmap, const Vec2i& origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap() = bitmap;
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			// ----- Badniks -----

			// Everyone behaves as in their own zone, with the speeds and distances of the original scripts
			enum Who
			{
				BLOOMINATOR = 0, RHINOBOT = 1, MONKEY_DUDE = 2, BUGGERNAUT = 5, BUBBLES = 11, MANTIS = 12, CLAMER = 13, BATBOT = 15, TECHNOSQUEEK = 16, BLASTER = 17,
				PENGUINATOR = 18, STAR_POINTER = 19, ORBINAUT = 21, RIBOT = 22, FLYBOT = 24, MADMOLE = 25, MUSHMEANIE = 26, BUTTERDROID = 27, DRAGONFLY = 28, SKORP = 30,
				IWAMODOKI = 34, SPIKEBONKER = 37
			};
			struct Traits
			{
				static const int MAX_FRAMES = 11;
				int mBadnik;
				bool mFlies;
				bool mOnlyBody;				// What moves on its own is drawn one by one
				bool mFramesOfParts;
				int mNumFrames;
				uint8 mFrames[MAX_FRAMES];	// Of its mappings
			};
			const Traits TRAITS[] =
			{
				{ BLOOMINATOR,	false, false, false, 2, { 2, 4 } },						// Spitting, and what it spits
				{ RHINOBOT,		false, false, false, 4, { 4, 5, 6, 7 } },				// Dust
				{ MONKEY_DUDE,	false, false, false, 1, { 6 } },						// Coconut
				{ BUGGERNAUT,	true,  false, false, 3, { 3, 4, 5 } },					// Its little one
				{ BUBBLES,		true,  false, false, 2, { 3, 4 } },						// Spikes on their way, and out
				{ MANTIS,		false },
				{ CLAMER,		false, false, false, 4, { 3, 1, 7, 9 } },				// Closed, opening, aiming; shot
				{ BATBOT,		true },
				{ TECHNOSQUEEK,	false },
				{ BLASTER,		false, false, false, 6, { 3, 4, 7, 8, 9, 10 } },		// Flash; shot
				{ PENGUINATOR,	false, false, false, 2, { 3, 4 } },						// Getting down, and on its belly
				{ STAR_POINTER,	true,  true,  false, 1, { 1 } },						// One of what's flying around it
				{ ORBINAUT,		true,  true,  false, 1, { 1 } },
				{ RIBOT,		false, true,  false, 2, { 6, 7 } },						// Chain, weight
				{ FLYBOT,		true },
				{ MADMOLE,		false, true,  false, 10, { 4, 13, 5, 6, 7, 8, 9, 10, 11, 12 } },	// With empty hands; hatch; mushroom
				{ MUSHMEANIE,	false, true,  true,	 1, { 0 } },						// Cap
				{ BUTTERDROID,	true },
				{ DRAGONFLY,	true },
				{ SKORP,		false, true,  false, 2, { 3, 4 } },						// Chain, sting
				{ IWAMODOKI,	false, false, false, 7, { 0, 1, 4, 6, 7, 8, 9 } },		// Just a rock; looking; nervous; what's left
				{ SPIKEBONKER,	true,  true,  false, 1, { 1 } }							// Ball
			};
			const Traits& getTraits(int badnik)
			{
				static const Traits OTHER = { -1, false, false, false, 0, {} };
				for (const Traits& traits : TRAITS)
				{
					if (traits.mBadnik == badnik)
						return traits;
				}
				return OTHER;
			}

			const int MOLE_STEP = 4;
			const int MOLE_STEPS = 9;		// All the way out with the last one

			struct Kind
			{
				bool mIsReady = false;
				int mWho = -1;
				bool mFlies = false;
				uint64 mKeys[2] = { 0, 0 };
				uint64 mExtras[Traits::MAX_FRAMES] = { 0 };
				uint64 mMole[2][MOLE_STEPS] = { { 0 } };	// With its mushroom and without; more and more of it looks out
				int mWidth = 0, mHeight = 0;
				int mBottom = 0;			// From its middle to the feet
			};
			Kind gKinds[Act::NUM_GUEST_KINDS];

			struct Guest
			{
				bool mGone = false;
				bool mAwake = false;
				Vec2f mPosition;			// Its feet
				Vec2f mSpeed;
				bool mToRight = false;
				int mTicks = 0;				// Since it woke up
				int mState = 0;
				int mWait = 0;				// Ticks in that state
				int mCount = 0;				// Depends on who it is
				int mTall = 0;				// The tree
				float mAngle = 0.0f;
			};
			std::vector<Guest> gGuests;		// In the same order as in the act

			struct Shot
			{
				bool mActive = false;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mGravity = 0.0f;
				int mAge = 0;
				int mKind = 0;
				int mFrame = 0;				// The first of its pictures, and how many there are
				int mNumFrames = 1;
			};
			Shot gShots[12];

			struct Puff						// Dust and the like
			{
				int mAge = -1;
				Vec2f mPosition;
				int mKind = 0;
				int mFrame = 0, mNumFrames = 0;
				bool mFlip = false;
			};
			Puff gPuffs[8];

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			// Monkey Dude never leaves its tree
			const int TRUNK = 16;
			uint64 gTreeKeys[2] = { 0, 0 };		// A part of the trunk, the leaves
			void prepareTree()
			{
				static const char* const PARTS[2][20] =
				{
					{ ".#bbccba#.", ".#abbbba#.", "#aabccbaa#", "#abbccbba#", ".#abbbba#.", ".#bbccba#.", ".#abccba#.", "#aabbbbaa#", "#abbccbba#", ".#abbbba#." },
					{ "..........#####....####.........", ".......###eefe##.##efee###......", ".....##eeffeedd###deeffeee##....", "...##eefeeedddd#e#dddeeefeee#...", "..#eefeeddd###dee##dddddeeffe#..", ".#efeedd###..#deed#.##dddeeffe#.",
					  "#efeed##....#ddeed#...###ddeefe#", "#feed#.....#ddeeed#......#ddeef#", "#eed#......#deeed#........#ddee#", "#ed#......#deeed#..........#dee#", "#e#.......#deed#............#de#", ".#........#ded#..............#d#", "...........#d#................#.", "............#..................." }
				};
				static const uint32 COLORS[7] = { 0xff182840, 0xff284878, 0xff3870a8, 0xff58a0d8, 0xff186028, 0xff30a040, 0xff70e080 };
				const Vec2i sizes[2] = { Vec2i(10, 10), Vec2i(32, 14) };
				for (int k = 0; k < 2; ++k)
				{
					Bitmap bitmap;
					bitmap.create(sizes[k].x * (k + 1), sizes[k].y * (k + 1), 0);
					for (int y = 0; y < bitmap.getHeight(); ++y)
					{
						for (int x = 0; x < bitmap.getWidth(); ++x)
						{
							// The leaves are twice the size, with the edges smoothed a bit
							const char* row = PARTS[k][y / (k + 1)];
							const char c = row[x / (k + 1)];
							if (c != '.')
								bitmap.setPixel(x, y, COLORS[(c == '#') ? 0 : (c - 'a' + 1)]);
						}
					}
					gTreeKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_tree_%d", k));
					setSprite(gTreeKeys[k], bitmap, (k == 0) ? Vec2i(5, 10) : Vec2i(32, 18));
				}
			}

			int getGround(const Act& act, const madeact::Guest& home, int x)
			{
				const std::vector<int16_t>& heights = (home.mLayer >= 0) ? act.mSurface[home.mLayer] : act.mGround;
				return (x >= 0 && x < (int)heights.size()) ? heights[(size_t)x] : -1;
			}

			// Not down a cliff or up a wall, and not too far away
			bool canGo(const Act& act, const madeact::Guest& home, float x, float y, int reach)
			{
				const int ground = getGround(act, home, roundToInt(x));
				return std::abs(roundToInt(x) - home.mX) <= reach && ground > 0 && std::abs((float)ground - y) <= 9.0f;
			}

			// False at the end of its way
			bool walk(const Act& act, const madeact::Guest& home, Guest& guest, float speed, int reach)
			{
				const float x = guest.mPosition.x + speed;
				const bool isFree = canGo(act, home, x + ((speed > 0.0f) ? 6.0f : -6.0f), guest.mPosition.y, reach);
				if (isFree)
					guest.mPosition.x = x;
				const int ground = getGround(act, home, roundToInt(guest.mPosition.x));
				if (ground > 0)
					guest.mPosition.y = (float)ground;
				return isFree;
			}

			// True when it's back on the ground
			bool fly(const Act& act, const madeact::Guest& home, Guest& guest, int reach)
			{
				guest.mSpeed.y += 0.21875f;
				guest.mPosition.y += guest.mSpeed.y;
				const float x = guest.mPosition.x + guest.mSpeed.x;
				const int next = getGround(act, home, roundToInt(x));
				if (std::abs(roundToInt(x) - home.mX) <= reach && next > 0 && guest.mPosition.y <= (float)next + 6.0f)
					guest.mPosition.x = x;
				else
					guest.mSpeed.x = -guest.mSpeed.x;
				const int ground = getGround(act, home, roundToInt(guest.mPosition.x));
				if (guest.mSpeed.y <= 0.0f || guest.mPosition.y < (float)ground)
					return false;
				guest.mPosition.y = (float)ground;
				guest.mSpeed = Vec2f(0.0f, 0.0f);
				return true;
			}

			// Through the air, but not through walls
			void drift(Guest& guest, const Kind& kind)
			{
				const int side = (guest.mSpeed.x > 0.0f) ? 12 : -12;
				const int middle = roundToInt(guest.mPosition.y) - kind.mHeight / 2;
				if (!robotnikraid::isSolid(roundToInt(guest.mPosition.x + guest.mSpeed.x) + side, middle))
					guest.mPosition.x += guest.mSpeed.x;
				else
					guest.mSpeed.x = -guest.mSpeed.x * 0.5f;
				const int edge = (guest.mSpeed.y > 0.0f) ? 2 : -kind.mHeight;
				if (!robotnikraid::isSolid(roundToInt(guest.mPosition.x), roundToInt(guest.mPosition.y + guest.mSpeed.y) + edge))
					guest.mPosition.y += guest.mSpeed.y;
				else
					guest.mSpeed.y = (guest.mSpeed.y > 0.0f) ? -0.5f : 0.5f;
			}
			void chase(Guest& guest, const Kind& kind, const Vec2f& target, float most, float mostY, float power)
			{
				guest.mSpeed.x = clamp(guest.mSpeed.x + ((target.x > guest.mPosition.x) ? power : -power), -most, most);
				guest.mSpeed.y = clamp(guest.mSpeed.y + ((target.y > guest.mPosition.y - (float)kind.mHeight * 0.5f) ? power : -power), -mostY, mostY);
				drift(guest, kind);
			}
			void setState(Guest& guest, int state)
			{
				guest.mState = state;
				guest.mWait = 0;
			}

			void shoot(int kind, int frame, int numFrames, const Vec2f& from, const Vec2f& speed, float gravity, uint8 sfx = 0x4d)
			{
				for (Shot& shot : gShots)
				{
					if (shot.mActive)
						continue;
					shot = Shot();
					shot.mActive = true;
					shot.mKind = kind;
					shot.mFrame = frame;
					shot.mNumFrames = numFrames;
					shot.mPosition = from;
					shot.mSpeed = speed;
					shot.mGravity = gravity;
					if (sfx != 0)
						playSound(sfx);
					return;
				}
			}
			void puff(int kind, int frame, int numFrames, const Vec2f& position, bool flip)
			{
				for (Puff& puff : gPuffs)
				{
					if (puff.mAge >= 0)
						continue;
					puff.mAge = 0;
					puff.mKind = kind;
					puff.mFrame = frame;
					puff.mNumFrames = numFrames;
					puff.mPosition = position;
					puff.mFlip = flip;
					return;
				}
			}

			void move(const Act& act, const madeact::Guest& home, const Kind& kind, Guest& guest, const Vec2f& character, bool isOnScreen)
			{
				const Vec2f origin = guest.mPosition - Vec2f(0.0f, (float)kind.mBottom);
				const Vec2f way = character - origin;
				const float distance = std::fabs(way.x);
				const bool isRight = (way.x > 0.0f);
				const bool isLooking = (isRight == guest.mToRight);			// At the character
				const float direction = guest.mToRight ? 1.0f : -1.0f;
				const int me = home.mKind;
				++guest.mWait;
				switch (kind.mWho)
				{
					case BLOOMINATOR:
						// Two spiky balls, one to each side. Nobody ever told it where to aim
						if (!isOnScreen)
							guest.mWait = std::min(guest.mWait, 88);
						else if (guest.mWait == 126 || guest.mWait == 142)
							shoot(me, 1, 1, origin + Vec2f(0.0f, -16.0f), Vec2f(((++guest.mCount) % 2 != 0) ? -1.0f : 1.0f, -5.0f), 0.21875f);
						else if (guest.mWait >= 152)
							guest.mWait = 0;
						break;

					case RHINOBOT:
						if (guest.mState == 0)
						{
							// To and fro, with a slide before it turns around
							guest.mSpeed.x = clamp(guest.mSpeed.x + direction * 0.0625f, -2.5f, 2.5f);
							const float stop = guest.mSpeed.x * guest.mSpeed.x / 0.125f + 8.0f;
							if (!canGo(act, home, guest.mPosition.x + direction * stop, guest.mPosition.y, 150) && guest.mSpeed.x * direction > 0.0f)
							{
								guest.mToRight = !guest.mToRight;
								puff(me, 0, 4, origin + Vec2f(direction * 12.0f, 8.0f), guest.mToRight);
							}
							else if (isLooking && isOnScreen && distance < 96.0f && std::fabs(way.y) < 32.0f && guest.mSpeed.x * direction > 0.0f)
								setState(guest, 1);
							if (!walk(act, home, guest, guest.mSpeed.x, 150))
								guest.mSpeed.x = 0.0f;
						}
						else if (guest.mState == 1)
						{
							if (guest.mWait % 8 == 1)
								puff(me, 0, 4, origin + Vec2f(direction * -16.0f, 8.0f), guest.mToRight);
							if (guest.mWait == 1)
								playSound(0x3c);
							if (guest.mWait >= 32)
								setState(guest, 2);
						}
						else if (!walk(act, home, guest, direction * 4.0f, 190) || guest.mWait > 60)
						{
							guest.mSpeed.x = direction * 2.0f;
							setState(guest, 0);
						}
						break;

					case MONKEY_DUDE:
					{
						// Up and down on the trunk, with a coconut at each end
						if (guest.mTall == 0)
						{
							guest.mTall = 56;
							while (guest.mTall < 136 && !robotnikraid::isSolid(home.mX, home.mY - guest.mTall - 34) && !robotnikraid::isSolid(home.mX, home.mY - guest.mTall - 42))
								guest.mTall += 8;
							guest.mPosition = Vec2f((float)home.mX + direction * 13.0f, (float)home.mY - 24.0f);
							guest.mCount = 1;			// Upwards
						}
						const float goal = (float)home.mY - ((guest.mCount != 0) ? (float)(guest.mTall - 26) : 24.0f);
						if (guest.mState == 0)
						{
							if ((guest.mWait % 16) < 8)
								guest.mPosition.y += clamp(goal - guest.mPosition.y, -1.0f, 1.0f);
							if (std::fabs(goal - guest.mPosition.y) < 1.0f)
								setState(guest, 1);
						}
						else if (guest.mWait == 40 && isOnScreen && distance < 220.0f)
							shoot(me, 0, 1, origin + Vec2f(direction * 18.0f, -14.0f), Vec2f(clamp(way.x / 44.0f, -3.2f, 3.2f), -3.4f), 0.15f, 0x51);
						else if (guest.mWait >= 60)
						{
							guest.mCount ^= 1;
							setState(guest, 0);
						}
						break;
					}

					case BUGGERNAUT:
						// A dash after the character, then it needs a rest
						guest.mToRight = (guest.mState == 0) ? isRight : (guest.mSpeed.x > 0.0f);
						if (guest.mState == 0)
						{
							guest.mSpeed = guest.mSpeed * 0.92f;
							drift(guest, kind);
							if (guest.mWait >= 64 && isOnScreen)
								setState(guest, 1);
						}
						else
						{
							chase(guest, kind, character, 2.0f, 2.0f, 0.0625f);
							if (guest.mWait >= 128)
								setState(guest, 0);
						}
						break;

					case BUBBLES:
						guest.mPosition.x += direction * 0.5f;
						if ((guest.mPosition.x - (float)home.mX) * direction > 64.0f || robotnikraid::isSolid(roundToInt(guest.mPosition.x + direction * 14.0f), roundToInt(origin.y)))
							guest.mToRight = !guest.mToRight;
						guest.mPosition.y = (float)home.mY - 40.0f - 12.0f * std::sin((float)guest.mTicks * 0.05f);
						break;

					case MANTIS:
						// It just waits. And then it jumps, right where it is
						if (guest.mState == 0)
						{
							guest.mToRight = isRight;
							if (guest.mWait > 24 && distance < 64.0f && isOnScreen)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							if (guest.mWait >= 14)
							{
								setState(guest, 2);
								guest.mSpeed = Vec2f(0.0f, -6.0f);
							}
						}
						else if (fly(act, home, guest, 20))
							setState(guest, 0);
						break;

					case CLAMER:
						if (guest.mState == 0)
						{
							guest.mToRight = isRight;
							if (guest.mWait > 40 && distance < 96.0f && isOnScreen)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							if (guest.mWait == 24)
								shoot(me, 3, 1, origin + Vec2f(direction * 16.0f, 2.0f), Vec2f(direction * 2.0f, 0.0f), 0.0f);
							if (guest.mWait >= 70)
								setState(guest, 0);
						}
						else if (guest.mWait >= 24)		// Just shut
							setState(guest, 0);
						break;

					case BATBOT:
						// Asleep, until someone passes below
						if (guest.mState == 0)
						{
							guest.mToRight = isRight;
							if (distance < 64.0f && isOnScreen)
								setState(guest, 1);
						}
						else
						{
							guest.mToRight = isRight;
							chase(guest, kind, character, 2.0f, 2.0f, 0.03125f);
						}
						break;

					case TECHNOSQUEEK:
						// As if there was a spring between both ends of its way
						if (guest.mCount == 0)
						{
							guest.mCount = 24;
							while (guest.mCount < 88 && canGo(act, home, (float)(home.mX + guest.mCount + 10), (float)home.mY, 120) && canGo(act, home, (float)(home.mX - guest.mCount - 10), (float)home.mY, 120))
								guest.mCount += 8;
						}
						{
							const float angle = (float)guest.mTicks * 0.045f;
							guest.mPosition.x = (float)home.mX + std::sin(angle) * (float)guest.mCount;
							guest.mToRight = (std::cos(angle) > 0.0f);
							const int ground = getGround(act, home, roundToInt(guest.mPosition.x));
							if (ground > 0)
								guest.mPosition.y = (float)ground;
						}
						break;

					case BLASTER:
						if (guest.mState == 0)
						{
							if (!walk(act, home, guest, direction * 0.5f, 96))
								guest.mToRight = !guest.mToRight;
							if (guest.mWait > 60 && isLooking && isOnScreen && distance < 128.0f)
								setState(guest, 1);
						}
						else if (guest.mWait == 16)
						{
							puff(me, 0, 2, origin + Vec2f(direction * 27.0f, -22.0f), guest.mToRight);
							shoot(me, 2, 4, origin + Vec2f(direction * 32.0f, -32.0f), Vec2f(direction * 2.0f, -4.0f), 0.21875f);
						}
						else if (guest.mWait >= 48)
							setState(guest, 0);
						break;

					case PENGUINATOR:
						// A few steps, and then down on its belly
						if (guest.mState == 0)
						{
							if (!walk(act, home, guest, direction * 0.75f, 130))
								guest.mToRight = !guest.mToRight;
							if (guest.mWait > 64 && isOnScreen && canGo(act, home, guest.mPosition.x + direction * 60.0f, guest.mPosition.y, 180))
							{
								guest.mSpeed.x = direction * 3.0f;
								setState(guest, 1);
							}
						}
						else
						{
							if (guest.mWait > 40)
								guest.mSpeed.x *= 0.96f;
							if (!walk(act, home, guest, guest.mSpeed.x, 190))
							{
								guest.mToRight = !guest.mToRight;
								guest.mSpeed.x *= -0.7f;
							}
							if (std::fabs(guest.mSpeed.x) < 0.3f)
								setState(guest, 0);
						}
						break;

					case STAR_POINTER:
						if (guest.mTicks == 1)
							guest.mCount = 0x0f;		// One bit for each star
						guest.mAngle += guest.mToRight ? 0.0123f : -0.0123f;
						guest.mPosition.x += direction * 0.5f;
						if ((guest.mPosition.x - (float)home.mX) * direction > 120.0f || robotnikraid::isSolid(roundToInt(guest.mPosition.x + direction * 24.0f), roundToInt(origin.y)))
							guest.mToRight = !guest.mToRight;
						if (distance < 128.0f && isOnScreen)
							guest.mState = 1;
						for (int k = 0; k < 4 && guest.mState == 1; ++k)
						{
							// They leave one by one, each when it's at the very bottom
							const float angle = guest.mAngle + (float)k * 1.5707963f;
							if ((guest.mCount & (1 << k)) != 0 && guest.mWait > 40 && std::sin(angle) > 0.95f)
							{
								guest.mCount &= ~(1 << k);
								guest.mWait = 0;
								shoot(me, 0, 1, origin + Vec2f(std::cos(angle), std::sin(angle)) * 18.0f, Vec2f(isRight ? 1.6f : -1.6f, 0.0f), 0.0f);
							}
						}
						break;

					case ORBINAUT:
					{
						// It's shy: it doesn't move while someone's running
						const bool isRunning = (emu().readMemory8(0xffffb02a) & 0x02) == 0 && emu().readMemory16(0xffffb018) != 0;
						guest.mAngle += 0.049f;
						guest.mToRight = isRight;
						if (!isRunning && distance > 2.0f && !robotnikraid::isSolid(roundToInt(guest.mPosition.x + direction * 24.0f), roundToInt(origin.y)))
							guest.mPosition.x += isRight ? 0.5f : -0.5f;
						break;
					}

					case RIBOT:
						// Its weights do the work
						if (guest.mWait % 64 == 1 && isOnScreen)
							playSound(0x74);
						if (guest.mWait >= 128)
							guest.mWait = 0;
						break;

					case FLYBOT:
						if (guest.mState == 0)
						{
							guest.mToRight = isRight;
							const Vec2f above(character.x + (isRight ? -70.0f : 70.0f), character.y - 60.0f);
							chase(guest, kind, above, 2.0f, 1.0f, 0.0625f);
							if (guest.mWait > 90 && distance < 96.0f && way.y > 24.0f && isOnScreen)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							// Here it comes
							if (guest.mWait >= 24)
							{
								guest.mToRight = isRight;
								guest.mSpeed = Vec2f(isRight ? 2.0f : -2.0f, 2.0f);
								setState(guest, 2);
								playSound(0x4d);
							}
						}
						else
						{
							if (guest.mWait > 32)
								guest.mSpeed.y = std::max(guest.mSpeed.y - 0.0625f * 1.5f, -2.0f);
							drift(guest, kind);
							if (guest.mWait > 74)
								setState(guest, 0);
						}
						break;

					case MADMOLE:
						// Out of its hatch, throws its mushroom, and away again
						if (guest.mState == 0)
						{
							guest.mCount = 0;
							guest.mToRight = isRight;
							if (guest.mWait > 60 && distance < 160.0f && std::fabs(way.y) < 120.0f && isOnScreen)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							guest.mCount = std::min(guest.mWait, 32);
							if (guest.mWait == 64)
								shoot(me, 2, 8, origin + Vec2f(direction * 8.0f, -14.0f), Vec2f(clamp(way.x / 44.0f, -3.0f, 3.0f), -3.6f), 0.15f, 0x51);
							if (guest.mWait >= 96)
								setState(guest, 2);
						}
						else
						{
							guest.mCount = std::max(32 - guest.mWait, 0);
							if (guest.mCount == 0)
								setState(guest, 0);
						}
						break;

					case MUSHMEANIE:
						if (guest.mTicks == 1)
							guest.mCount = 1;		// With its cap on
						if (guest.mState == 0)
						{
							if (distance < 128.0f && isOnScreen && guest.mWait > 10)
							{
								guest.mSpeed = Vec2f(isRight ? 1.0f : -1.0f, ((guest.mTicks / 7) % 2 == 0) ? -3.0f : -4.0f);
								guest.mToRight = isRight;
								setState(guest, 1);
							}
						}
						else if (fly(act, home, guest, 150))
							setState(guest, 0);
						break;

					case BUTTERDROID:
						guest.mToRight = isRight;
						if (isOnScreen || guest.mState == 1)
						{
							guest.mState = 1;
							chase(guest, kind, character, 1.0f, 1.0f, 0.015625f);
						}
						break;

					case DRAGONFLY:
						// Up and down, all day long, with a break at both ends
						{
							const int part = guest.mTicks % 160;
							const float height = (part < 64) ? (float)part / 64.0f : (part < 80) ? 1.0f : (part < 144) ? (1.0f - (float)(part - 80) / 64.0f) : 0.0f;
							const float smooth = height * height * (3.0f - 2.0f * height);
							const float y = (float)home.mY - 20.0f - smooth * 96.0f;
							if (!robotnikraid::isSolid(home.mX, roundToInt(y) - kind.mHeight))
								guest.mPosition.y = y;
							if (part == 72 || part == 152)
								guest.mToRight = isRight;
						}
						break;

					case SKORP:
						if (guest.mState == 0)
						{
							if (!walk(act, home, guest, direction * 0.5f, 80))
								guest.mToRight = !guest.mToRight;
							if (guest.mWait > 40 && isLooking && isOnScreen && distance > 32.0f && distance < 128.0f && std::fabs(way.y) < 40.0f)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							if (guest.mWait >= 16)
							{
								setState(guest, 2);
								playSound(0x74);
							}
						}
						else if (guest.mWait >= 32)
							setState(guest, 0);
						break;

					case IWAMODOKI:
						// A rock like any other. Better don't stay there
						guest.mToRight = false;
						if (guest.mState == 0)
						{
							if (distance < 64.0f && std::fabs(way.y) < 90.0f && isOnScreen)
								setState(guest, 1);
						}
						else if (guest.mWait >= 64)
						{
							guest.mGone = true;
							robotnikraid::spawnExplosion(roundToInt(origin.x), roundToInt(origin.y));
							shoot(me, 5, 1, origin + Vec2f(-4.0f, 4.0f), Vec2f(-4.0f, -2.0f), 0.21875f);
							shoot(me, 5, 1, origin + Vec2f(4.0f, 4.0f), Vec2f(4.0f, -2.0f), 0.21875f, 0);
							shoot(me, 6, 1, origin + Vec2f(-8.0f, -8.0f), Vec2f(-2.0f, -4.0f), 0.21875f, 0);
							shoot(me, 6, 1, origin + Vec2f(8.0f, -8.0f), Vec2f(2.0f, -4.0f), 0.21875f, 0);
						}
						break;

					case SPIKEBONKER:
						guest.mPosition.y = (float)home.mY - 46.0f - 8.0f * std::sin((float)guest.mTicks * 0.06f);
						if (guest.mState == 0)
						{
							guest.mPosition.x += direction * 0.5f;
							if ((guest.mPosition.x - (float)home.mX) * direction > 80.0f || robotnikraid::isSolid(roundToInt(guest.mPosition.x + direction * 20.0f), roundToInt(origin.y)))
								guest.mToRight = !guest.mToRight;
							if (guest.mWait > 50 && isLooking && isOnScreen && distance < 96.0f && std::fabs(way.y) < 60.0f)
							{
								setState(guest, 1);
								playSound(0x74);
							}
						}
						else if (guest.mWait >= 64)
							setState(guest, 0);
						break;

					default:
						if (!walk(act, home, guest, direction * 0.6f, 90))
							guest.mToRight = !guest.mToRight;
						break;
				}
			}

			// What hurts in any case, be it rolling or not
			const int SKORP_LINKS = 6;
			Vec2f getSting(const Guest& guest)		// From the middle; it reaches over its head and all the way to the front
			{
				const float part = (guest.mState == 2) ? std::sin(std::min((float)guest.mWait / 32.0f, 1.0f) * 3.1415927f) : (guest.mState == 1) ? -0.12f : 0.0f;
				return Vec2f((guest.mToRight ? 1.0f : -1.0f) * (-4.0f + part * 48.0f), -34.0f + part * part * 26.0f);
			}
			Vec2f getWeight(const Guest& guest, int side)
			{
				const int part = guest.mWait - side * 64;
				const float reach = (part < 0 || part >= 48) ? 0.0f : (part < 16) ? (float)(part * 4) : (part < 32) ? 64.0f : (float)((48 - part) * 4);
				return Vec2f((side == 0 ? -1.0f : 1.0f) * (26.0f + reach), 1.0f);
			}
			int getThreats(const Kind& kind, const Guest& guest, Vec2f* outPositions, float& outRadius)
			{
				int count = 0;
				switch (kind.mWho)
				{
					case STAR_POINTER:
					case ORBINAUT:
						outRadius = 7.0f;
						for (int k = 0; k < 4; ++k)
						{
							const float angle = guest.mAngle + (float)k * 1.5707963f;
							if (kind.mWho == ORBINAUT || (guest.mCount & (1 << k)) != 0)
								outPositions[count++] = Vec2f(std::cos(angle), std::sin(angle)) * ((kind.mWho == ORBINAUT) ? 16.0f : 18.0f);
						}
						break;
					case RIBOT:
						outRadius = 9.0f;
						for (int side = 0; side < 2; ++side)
							outPositions[count++] = getWeight(guest, side);
						break;
					case SKORP:
						outRadius = 7.0f;
						if (guest.mState == 2)
							outPositions[count++] = getSting(guest);
						break;
					case SPIKEBONKER:
					{
						outRadius = 9.0f;
						const float reach = (guest.mState == 1) ? (std::sin((float)guest.mWait / 64.0f * 3.1415927f) * 96.0f) : 0.0f;
						const float swing = (guest.mState == 1) ? 0.0f : (std::cos((float)guest.mTicks * 0.06f) * 7.0f);
						outPositions[count++] = Vec2f((guest.mToRight ? reach : -reach) + swing, 20.0f);
						break;
					}
					default:
						break;
				}
				return count;
			}
			bool isSpiky(const Kind& kind, const Guest& guest)
			{
				return kind.mWho == BUBBLES && (guest.mTicks % 180) >= 116 && (guest.mTicks % 180) < 172;
			}

			void updateShots(const Vec2f& character, int cameraX, int cameraY)
			{
				for (Shot& shot : gShots)
				{
					if (!shot.mActive)
						continue;
					++shot.mAge;
					shot.mSpeed.y += shot.mGravity;
					shot.mPosition = shot.mPosition + shot.mSpeed;
					const int x = roundToInt(shot.mPosition.x);
					const int y = roundToInt(shot.mPosition.y);
					if (x < cameraX - 40 || x > cameraX + VideoOut::instance().getScreenWidth() + 40 || y < cameraY - 160 || y > cameraY + 280 || shot.mAge >= 400 || (shot.mAge > 6 && robotnikraid::isSolid(x, y)))
						shot.mActive = false;
					else if (std::fabs(character.x - shot.mPosition.x) < 11.0f && std::fabs(character.y - shot.mPosition.y) < 17.0f)
					{
						// Any shield keeps those away, as with the game's own ones
						const uint8 shields = emu().readMemory8(0xffffb02b) & 0x70;
						if (shields == 0 && !eggrobos::isCharacterAttacking() && eggrobos::canCharacterBeHurt())
						{
							shot.mActive = false;
							robotnikraid::hurtCharacter(shot.mSpeed.x < 0.0f);
						}
						else if (shields != 0)
						{
							shot.mSpeed = Vec2f((shot.mPosition.x > character.x) ? 4.0f : -4.0f, -2.5f);
							shot.mAge = 300;
						}
					}
				}
				for (Puff& puff : gPuffs)
				{
					if (puff.mAge >= 0 && ++puff.mAge >= puff.mNumFrames * 4)
						puff.mAge = -1;
				}
			}

			void drawGuest(const madeact::Guest& home, const Kind& kind, const Guest& guest, int cameraX, int cameraY)
			{
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				const int x = roundToInt(guest.mPosition.x) - cameraX;
				const int y = roundToInt(guest.mPosition.y) - cameraY;
				const int middle = y - kind.mBottom;
				const uint8 flip = guest.mToRight ? 0x01 : 0x00;
				const float way = guest.mToRight ? 1.0f : -1.0f;
				const auto draw = [&](uint64 key, float offsetX, float offsetY, uint8 flags, uint16 queue)
				{
					if (key != 0)
						spriteManager.drawCustomSprite(key, Vec2i(x + roundToInt(offsetX), middle + roundToInt(offsetY)), 0, flags, queue, Color::WHITE);
				};
				uint64 body = kind.mKeys[(guest.mTicks / (kind.mFlies ? 4 : 7)) % 2];		// Its origin is at the feet
				uint64 pose = 0;																// And that one's in its middle
				switch (kind.mWho)
				{
					case BLOOMINATOR:
						body = kind.mKeys[0];
						if (guest.mWait >= 118)
							pose = kind.mExtras[0];
						break;
					case RHINOBOT:
						if (guest.mState == 1)
							body = kind.mKeys[(guest.mWait / 2) % 2];
						break;
					case MONKEY_DUDE:
					{
						const int treeX = home.mX - cameraX;
						const int treeY = home.mY - cameraY;
						for (int up = 0; up < guest.mTall; up += 10)
							spriteManager.drawCustomSprite(gTreeKeys[0], Vec2i(treeX, treeY - up), 0, 0, 0x9c00, Color::WHITE);
						spriteManager.drawCustomSprite(gTreeKeys[1], Vec2i(treeX, treeY - guest.mTall), 0, 0, 0x9c02, Color::WHITE);
						body = kind.mKeys[(guest.mState == 0) ? ((guest.mWait / 8) % 2) : (guest.mWait > 30 && guest.mWait < 48) ? 1 : 0];
						break;
					}
					case BUGGERNAUT:
						draw(kind.mExtras[(guest.mTicks / 3) % 3], way * -32.0f, 4.0f * std::sin((float)guest.mTicks * 0.1f), flip, 0x9cff);
						break;
					case BUBBLES:
						if (isSpiky(kind, guest))
							pose = kind.mExtras[1];
						else if ((guest.mTicks % 180) >= 104)
							pose = kind.mExtras[0];
						break;
					case MANTIS:
						body = kind.mKeys[(guest.mState == 1 || (guest.mState == 2 && guest.mSpeed.y < 0.0f)) ? 1 : 0];
						break;
					case CLAMER:
						if (guest.mState != 1)
							pose = kind.mExtras[0];
						else
							pose = (guest.mWait < 10 || guest.mWait > 60) ? kind.mExtras[1] : kind.mExtras[2];
						break;
					case BATBOT:
						if (guest.mState == 0)
							body = kind.mKeys[0];
						break;
					case BLASTER:
						if (guest.mState == 1)
							body = kind.mKeys[0];
						break;
					case PENGUINATOR:
						if (guest.mState == 1)
							pose = (guest.mWait < 8 || std::fabs(guest.mSpeed.x) < 0.7f) ? kind.mExtras[0] : kind.mExtras[1];
						break;
					case RIBOT:
						for (int side = 0; side < 2; ++side)
						{
							const Vec2f weight = getWeight(guest, side);
							const float from = (side == 0) ? -14.0f : 14.0f;
							const int links = std::max(1, roundToInt(std::fabs(weight.x - from) / 10.0f));
							for (int k = 0; k < links; ++k)
								draw(kind.mExtras[0], from + (weight.x - from) * (float)k / (float)links, 0.0f, 0, 0x9cfe);
						}
						break;
					case FLYBOT:
						if (guest.mState == 1)
							body = kind.mKeys[(guest.mWait / 2) % 2];
						break;
					case MADMOLE:
					{
						const int step = guest.mCount / MOLE_STEP;
						body = 0;
						if (step > 0)
							spriteManager.drawCustomSprite(kind.mMole[(guest.mState == 2 || guest.mWait >= 64) ? 1 : 0][std::min(step, MOLE_STEPS - 1)], Vec2i(x, y - 4), 0, flip, 0x9d00, Color::WHITE);
						if (kind.mExtras[1] != 0)
							spriteManager.drawCustomSprite(kind.mExtras[1], Vec2i(x, y - 3), 0, 0, 0x9d02, Color::WHITE);
						break;
					}
					case MUSHMEANIE:
						if (guest.mState == 0)
							body = kind.mKeys[0];
						if (guest.mCount != 0)
							draw(kind.mExtras[0], 0.0f, 0.0f, 0, 0x9d02);
						break;
					case SKORP:
					{
						const Vec2f from(way * -16.0f, -13.0f);
						const Vec2f to = getSting(guest);
						const float bow = (guest.mState == 2) ? 14.0f : 4.0f;
						for (int k = 0; k < SKORP_LINKS; ++k)
						{
							const float part = (float)k / (float)SKORP_LINKS;
							const float around = std::sin(part * 3.1415927f);
							const Vec2f link = from + (to - from) * part + Vec2f(way * -around * ((guest.mState == 2) ? 0.0f : 9.0f), -around * bow);
							draw(kind.mExtras[0], link.x, link.y, flip, 0x9cfe);
						}
						draw(kind.mExtras[1], to.x, to.y, flip, 0x9cff);
						if (guest.mState != 0)
							body = kind.mKeys[0];
						break;
					}
					case IWAMODOKI:
						pose = (guest.mState == 0) ? kind.mExtras[((guest.mTicks % 150) > 140) ? 1 : 0] : (guest.mWait < 10) ? kind.mExtras[1] : ((guest.mWait / ((guest.mWait > 36) ? 3 : 6)) % 2 == 0) ? kind.mExtras[2] : 0;
						break;
					default:
						break;
				}
				if (pose != 0)
					draw(pose, 0.0f, 0.0f, flip, 0x9d00);
				else if (body != 0)
					spriteManager.drawCustomSprite(body, Vec2i(x, y), 0, flip, 0x9d00, Color::WHITE);

				if (kind.mWho != SKORP)
				{
					Vec2f threats[4];
					float radius = 0.0f;
					const int count = getThreats(kind, guest, threats, radius);
					const bool isBehind = (kind.mWho == SPIKEBONKER && guest.mState == 0 && std::sin((float)guest.mTicks * 0.06f) < 0.0f);
					for (int k = 0; k < count; ++k)
						draw(kind.mExtras[(kind.mWho == RIBOT) ? 1 : 0], threats[k].x, threats[k].y, 0, isBehind ? 0x9cff : 0x9d01);
				}
			}

			// ----- Weather -----

			const int NUM_WEATHER_FRAMES = 2;
			uint64 gWeatherKeys[(int)Weather::_NUM][NUM_WEATHER_FRAMES] = { { 0 } };

			void prepareWeather(Weather weather)
			{
				struct Picture
				{
					const char* mRows[NUM_WEATHER_FRAMES][7];
					uint32 mColors[3];			// For 'a', 'b' and 'c'
				};
				static const Picture PICTURES[(int)Weather::_NUM - 1] =
				{
					{ { { "...a...", ".a.b.a.", "..bab..", "ab.a.ba", "..bab..", ".a.b.a.", "...a..." }, { ".......", ".......", "...a...", "..aba..", "...a...", ".......", "......." } }, { 0xffffffff, 0xffffe8c8, 0 } },
					{ { { ".......", "....aa.", "..aaba.", ".aabaa.", ".abaa..", "ca.....", "......." }, { ".......", ".......", "..aaaa.", "caabbaa", "..aaaa.", ".......", "......." } }, { 0xff3098f0, 0xff1860c0, 0xff104080 } },
					{ { { ".......", "...aa..", "..aabb.", ".aabba.", ".abba..", "..a....", "......." }, { ".......", ".......", ".aaaa..", ".abbba.", "..aaa..", ".......", "......." } }, { 0xffd8b8ff, 0xffb888f8, 0 } },
					{ { { ".......", "...a...", "..aba..", ".abcba.", "..aba..", "...a...", "......." }, { ".......", ".......", "...a...", "..aba..", "...a...", ".......", "......." } }, { 0xff1848e0, 0xff30a0ff, 0xffa0f0ff } },
					{ { { "...a...", "...b...", "...b...", "abbcbba", "...b...", "...b...", "...a..." }, { ".......", ".......", "...a...", "..aca..", "...a...", ".......", "......." } }, { 0xffffb090, 0xffffe0c0, 0xffffffff } },
					{ { { "..aaa..", ".a...a.", "a.b...a", "a.....a", "a.....a", ".a...a.", "..aaa.." }, { ".......", "..aa...", ".a..a..", ".a..a..", "..aa...", ".......", "......." } }, { 0xffffe0a8, 0xffffffff, 0 } }
				};
				if (weather == Weather::NONE)
					return;
				const Picture& picture = PICTURES[(int)weather - 1];
				for (int k = 0; k < NUM_WEATHER_FRAMES; ++k)
				{
					Bitmap bitmap;
					bitmap.create(7, 7, 0);
					for (int i = 0; i < 49; ++i)
					{
						const char c = picture.mRows[k][i / 7][i % 7];
						if (c != '.')
							bitmap.setPixel(i % 7, i / 7, picture.mColors[c - 'a']);
					}
					uint64& key = gWeatherKeys[(int)weather][k];
					key = rmx::getMurmur2_64(String(0, "n3ds_madeguests_weather_%d_%d", (int)weather, k));
					setSprite(key, bitmap, Vec2i(3, 3));
				}
			}

			int gTicks = 0;

			void drawWeather(Weather weather, int cameraX, int cameraY)
			{
				if (weather == Weather::NONE || gWeatherKeys[(int)weather][0] == 0)
					return;
				const int NUM_PARTS = 22;
				const int width = VideoOut::instance().getScreenWidth() + 24;
				const int height = 224 + 24;
				const bool rises = (weather == Weather::EMBERS || weather == Weather::BUBBLES);
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				for (int k = 0; k < NUM_PARTS; ++k)
				{
					// The ones further away are smaller, slower, and behind everything
					const uint32 dice = (uint32)(k + 1) * 2654435761u;
					const bool isNear = (k % 3 == 0);
					const float time = (float)gTicks * (isNear ? 1.0f : 0.6f);
					const float depth = isNear ? 1.0f : 0.5f;
					const float phase = (float)(dice >> 24) * 0.0245f;
					float speedX = 0.0f;
					float speedY = 0.0f;
					float sway = 0.0f;
					switch (weather)
					{
						case Weather::SNOW:		speedX = -0.25f;  speedY = 0.9f;  sway = 8.0f;  break;
						case Weather::LEAVES:	speedX = -1.1f;   speedY = 0.8f;  sway = 16.0f;  break;
						case Weather::PETALS:	speedX = 0.8f;    speedY = 0.6f;  sway = 12.0f;  break;
						case Weather::EMBERS:	speedX = 0.3f;    speedY = -0.8f;  sway = 6.0f;  break;
						case Weather::BUBBLES:	speedY = -0.6f;  sway = 7.0f;  break;
						default: break;			// Stardust just hangs there and twinkles
					}
					const float fullX = (float)(dice & 0x3ff) + time * speedX + std::sin(time * 0.04f + phase) * sway - (float)cameraX * depth;
					const float fullY = (float)((dice >> 10) & 0x3ff) + time * speedY - (float)cameraY * depth;
					const int x = roundToInt(fullX - std::floor(fullX / (float)width) * (float)width) - 12;
					const int y = roundToInt(fullY - std::floor(fullY / (float)height) * (float)height) - 12;
					const bool isSmall = (weather == Weather::STARDUST) ? (std::sin(time * 0.08f + phase * 3.0f) < 0.3f) : (weather == Weather::LEAVES || weather == Weather::PETALS) ? (std::sin(time * 0.07f + phase) > 0.0f) : !isNear;
					const float alpha = rises ? saturate((float)y / 60.0f) : (weather == Weather::STARDUST) ? (0.5f + 0.5f * std::sin(time * 0.08f + phase * 3.0f)) : 1.0f;
					if (alpha > 0.05f)
						spriteManager.drawCustomSprite(gWeatherKeys[(int)weather][isSmall ? 1 : 0], Vec2i(x, y), 0, 0x40, isNear ? 0xb000 : 0x1f00, Color(1.0f, 1.0f, 1.0f, isNear ? alpha : (alpha * 0.75f)));
				}
			}

			// ----- Behind the foreground -----

			// All of it that's in the same piece of the level makes one picture. There are only as many sprites as fit on the screen
			struct Backing
			{
				int mX = 0, mY = 0;				// In the level
				int mWidth = 0, mHeight = 0;
				std::vector<const madeact::Behind*> mParts;
				int mSlot = -1;
				int mSecret = -1;				// In front of everything, but it goes away when the character gets there
			};
			std::vector<Backing> gBackings;
			static const int NUM_SLOTS = 30;
			struct Slot
			{
				uint64 mKey = 0;
				int mBacking = -1;
				int mLastUse = 0;
			};
			Slot gSlots[NUM_SLOTS];
			std::vector<float> gSecrets;		// How much there is to see of each one's wall

			void collectBackings(const Act& act)
			{
				gBackings.clear();
				for (Slot& slot : gSlots)
					slot.mBacking = -1;
				std::map<int, std::vector<const madeact::Behind*>> pieces;
				gSecrets.assign(act.mSecrets.size(), 1.0f);
				for (const madeact::Behind& behind : act.mBehind)
					pieces[(behind.mX / 8) * 256 + behind.mY / 8].push_back(&behind);
				for (const madeact::Behind& front : act.mFronts)
				{
					for (size_t k = 0; k < act.mSecrets.size(); ++k)
					{
						const madeact::Secret& secret = act.mSecrets[k];
						const int x = front.mX * madeact::BLOCK, y = front.mY * madeact::BLOCK;
						if (x < secret.mFromX || x >= secret.mToX || y < secret.mFromY || y >= secret.mToY)
							continue;
						pieces[((int)k + 1) * 0x100000 + (front.mX / 8) * 256 + front.mY / 8].push_back(&front);
						break;
					}
				}
				for (const auto& [number, parts] : pieces)
				{
					Backing backing;
					int left = 0x7fff, top = 0x7fff, right = 0, bottom = 0;
					for (const madeact::Behind* part : parts)
					{
						left = std::min<int>(left, part->mX);
						top = std::min<int>(top, part->mY);
						right = std::max<int>(right, part->mX + 1);
						bottom = std::max<int>(bottom, part->mY + 1);
					}
					backing.mX = left * madeact::BLOCK;
					backing.mY = top * madeact::BLOCK;
					backing.mWidth = (right - left) * madeact::BLOCK;
					backing.mHeight = (bottom - top) * madeact::BLOCK;
					backing.mParts = parts;
					backing.mSecret = number / 0x100000 - 1;
					gBackings.push_back(backing);
				}
			}

			// From the same blocks and patterns the game uses for the level right now
			void paintBacking(const Act& act, const Backing& backing, uint64 key)
			{
				PaletteBitmap bitmap;
				bitmap.create(backing.mWidth, backing.mHeight, 0);
				const uint8* vram = emu().getVRam();
				for (const madeact::Behind* part : backing.mParts)
				{
					const int left = part->mX * madeact::BLOCK - backing.mX;
					const int top = part->mY * madeact::BLOCK - backing.mY;
					const uint32 address = 0xffff9000 + (uint32)(part->mBlock & 0x3ff) * 8;
					for (int y = 0; y < madeact::BLOCK; ++y)
					{
						const int fromY = (part->mBlock & 0x800) ? (15 - y) : y;
						for (int x = 0; x < madeact::BLOCK; ++x)
						{
							if (y < part->mTop[x])
								continue;
							if (backing.mSecret >= 0 && !act.mSecrets[(size_t)backing.mSecret].mIsCave)			// Only down to the floor
							{
								const size_t place = (size_t)(part->mX * madeact::BLOCK + x);
								if (place < act.mSurface[1].size() && part->mY * madeact::BLOCK + y >= act.mSurface[1][place])
									continue;
							}
							const int fromX = (part->mBlock & 0x400) ? (15 - x) : x;
							const uint16 pattern = emu().readMemory16(address + (uint32)((fromY / 8) * 4 + (fromX / 8) * 2));
							const int column = (pattern & 0x0800) ? (7 - fromX % 8) : (fromX % 8);
							const int row = (pattern & 0x1000) ? (7 - fromY % 8) : (fromY % 8);
							const uint8 both = vram[(size_t)((pattern & 0x07ff) * 32 + row * 4 + column / 2) ^ 1];
							const uint8 color = (column & 1) ? (both & 0x0f) : (both >> 4);
							if (color != 0)
								bitmap.setPixel(left + x, top + y, (uint8)(((pattern >> 9) & 0x30) | color));
						}
					}
				}
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreatePaletteSprite(key);
				static_cast<PaletteSprite*>(item.mSprite)->createFromBitmap(std::move(bitmap), Vec2i(0, 0));
				++item.mChangeCounter;
			}

			void drawBackings(const Act& act, int cameraX, int cameraY)
			{
				if ((int8)emu().readMemory8(0xfffff711) <= 0)		// global.level_started: not all of the art is there yet
					return;
				const int screenWidth = VideoOut::instance().getScreenWidth();
				int painted = 0;
				const int characterX = emu().readMemory16(0xffffb010);
				const int characterY = emu().readMemory16(0xffffb014);
				for (size_t k = 0; k < gSecrets.size() && k < act.mSecrets.size(); ++k)
				{
					const madeact::Secret& secret = act.mSecrets[k];
					const bool isInside = (characterX > secret.mFromX - 6 && characterX < secret.mToX + 6 && characterY > secret.mFromY && characterY < secret.mToY);
					gSecrets[k] = clamp(gSecrets[k] + (isInside ? -0.08f : 0.05f), 0.0f, 1.0f);
					// It's dark in there, instead of the sky. Not where the cliff's edge is, that's the way in
					const size_t before = (size_t)std::max(secret.mFromX - 24, 0);
					const bool isFromLeft = (before < act.mGround.size() && std::abs(act.mGround[before] - secret.mToY) <= 8);
					const Recti rect(secret.mFromX + (isFromLeft ? 16 : 0) - cameraX, secret.mFromY - cameraY, secret.mToX - secret.mFromX - 16, secret.mToY - secret.mFromY);
					if (secret.mIsCave && rect.x < screenWidth && rect.x + rect.width > 0 && rect.y < 240 && rect.y + rect.height > 0)
						RenderParts::instance().getSpriteManager().addRectangle(rect, Color(0.09f, 0.06f, 0.12f), 0x1fd0, SpriteManager::Space::SCREEN, false);
				}
				for (size_t k = 0; k < gBackings.size(); ++k)
				{
					Backing& backing = gBackings[k];
					const int x = backing.mX - cameraX;
					const int y = backing.mY - cameraY;
					if (x > screenWidth + 48 || y > 224 + 48 || x + backing.mWidth < -48 || y + backing.mHeight < -48)
						continue;
					if (backing.mSlot < 0 || gSlots[backing.mSlot].mBacking != (int)k || !SpriteCollection::instance().hasSprite(gSlots[backing.mSlot].mKey))
					{
						const bool isVisible = (x < screenWidth && y < 224 && x + backing.mWidth > 0 && y + backing.mHeight > 0);
						if (painted >= 2 && !isVisible)
							continue;
						// The one that hasn't been needed for the longest time
						int best = 0;
						for (int i = 1; i < NUM_SLOTS; ++i)
						{
							if (gSlots[i].mLastUse < gSlots[best].mLastUse)
								best = i;
						}
						Slot& slot = gSlots[best];
						if (slot.mKey == 0)
							slot.mKey = rmx::getMurmur2_64(String(0, "n3ds_madeguests_behind_%d", best));
						slot.mBacking = (int)k;
						backing.mSlot = best;
						paintBacking(act, backing, slot.mKey);
						++painted;
					}
					gSlots[backing.mSlot].mLastUse = gTicks;
					RenderParts::instance().getSpriteManager().drawCustomSprite(gSlots[backing.mSlot].mKey, Vec2i(x, y), 0, 0, (backing.mSecret >= 0) ? 0xa900 : 0x1fe0,
																					 Color(1.0f, 1.0f, 1.0f, (backing.mSecret >= 0) ? (0.15f + 0.85f * gSecrets[(size_t)backing.mSecret]) : 1.0f));
				}
			}
		}


		void clear()
		{
			gGuests.clear();
			gBackings.clear();
			for (Kind& kind : gKinds)
				kind = Kind();
			for (Shot& shot : gShots)
				shot.mActive = false;
		}

		void restart(const Act& act)
		{
			gGuests.assign(act.mGuests.size(), Guest());
			for (Shot& shot : gShots)
				shot.mActive = false;
			for (Slot& slot : gSlots)
				slot.mBacking = -1;			// The level's art has been loaded again
		}

		void prepare(const Act& act)
		{
			clear();
			collectBackings(act);
			restart(act);
			prepareWeather(act.mWeather);
			std::string names;
			for (int k = 0; k < Act::NUM_GUEST_KINDS; ++k)
			{
				if (act.mGuests.empty())
					break;
				Kind& kind = gKinds[k];
				const int badnik = act.mGuestKinds[k];
				// Some of them have another color, too. Not gold: that means something else
				pet::Look look;
				look.mKind = badnik;
				const uint32 dice = (act.mSeed ^ (uint32)(k * 0x51ed27u)) * 2654435761u;
				if ((dice >> 8) % 5 < 2)
					look.mColor = (pet::Color)(1 + (dice >> 16) % ((uint32)pet::Color::SHADOW));
				gear::PetPicture picture;
				const Traits& traits = getTraits(badnik);
				picture.set(look, traits.mOnlyBody);
				for (int i = 0; i < 12 && picture.prepare(); ++i) {}
				if (!picture.isReady())
					continue;
				for (int i = 0; i < 2; ++i)
				{
					kind.mKeys[i] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_%d_%d", k, i));
					setSprite(kind.mKeys[i], picture.getFrame(i), picture.getOrigin(i) + Vec2i(0, picture.getBottom()));
				}
				kind.mWho = badnik;
				kind.mFlies = traits.mFlies;
				kind.mWidth = picture.getBodySize().x;
				kind.mHeight = picture.getBodySize().y;
				kind.mBottom = picture.getBottom();
				Bitmap empty;
				Vec2i emptyOrigin;
				if (traits.mNumFrames > 0)
				{
					gear::drawBadnikFrames(badnik, traits.mFrames, traits.mNumFrames, traits.mFramesOfParts, [&](int i, Bitmap& bitmap, const Vec2i& origin)
					{
						if (bitmap.empty())
							return;
						picture.recolorFrame(bitmap);
						kind.mExtras[i] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_%d_extra_%d", k, i));
						setSprite(kind.mExtras[i], bitmap, origin);
						if (badnik == MADMOLE && i == 0)
						{
							empty = bitmap;
							emptyOrigin = origin;
						}
					});
				}
				if (badnik == MONKEY_DUDE)
					prepareTree();
				for (int i = 0; i < 2 && badnik == MADMOLE; ++i)
				{
					// Only what's above the hatch
					const Bitmap& source = (i == 0 || empty.empty()) ? picture.getFrame(0) : empty;
					const Vec2i origin = (i == 0 || empty.empty()) ? picture.getOrigin(0) : emptyOrigin;
					for (int step = 1; step < MOLE_STEPS; ++step)
					{
						const int below = 32 - step * MOLE_STEP;			// The part of it that's still in there
						const int height = clamp(origin.y + picture.getBottom() - below, 1, source.getHeight());
						Bitmap part;
						part.create(source.getWidth(), height, 0);
						for (int y = 0; y < height; ++y)
							memcpy(part.getPixelPointer(0, y), source.getPixelPointer(0, y), (size_t)source.getWidth() * 4);
						kind.mMole[i][step] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_%d_mole_%d_%d", k, i, step));
						setSprite(kind.mMole[i][step], part, Vec2i(origin.x, origin.y + picture.getBottom() - below));
					}
				}
				kind.mIsReady = true;
				names += std::string(names.empty() ? "" : ", ") + badniks::getInfo(badnik).mName;
			}
			RMX_LOG_INFO("Act Machine: " << act.mGuests.size() << " guests (" << names << "), " << gBackings.size() << " pictures behind the foreground, colors turned by " << act.mHue << ", song "
						 << rmx::hexString(act.mMusic, 2) << ", weather " << (int)act.mWeather);
		}

		void update(const Act& act)
		{
			++gTicks;
			if ((int8)emu().readMemory8(0xfffff711) <= 0 || gGuests.size() != act.mGuests.size())
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			const Vec2f character((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
			const uint8 state = emu().readMemory8(0xffffb005);
			for (size_t k = 0; k < gGuests.size(); ++k)
			{
				const madeact::Guest& home = act.mGuests[k];
				if (home.mX < cameraX - 420)
					continue;
				if (home.mX > cameraX + screenWidth + 420)
					break;
				Guest& guest = gGuests[k];
				const Kind& kind = gKinds[home.mKind];
				if (guest.mGone || !kind.mIsReady)
					continue;
				const int distance = std::max(std::max(cameraX - home.mX, home.mX - cameraX - screenWidth), std::max(cameraY - home.mY, home.mY - cameraY - 224) - 100);
				if (!guest.mAwake || distance > 330)
				{
					if (guest.mAwake || distance < 80 || distance > 330)
					{
						// At home, and it wakes up shortly before it can be seen
						guest = Guest();
						guest.mPosition = Vec2f((float)home.mX, (float)home.mY - (kind.mFlies ? ((kind.mWho == BATBOT) ? 80.0f : 44.0f) : 0.0f));
						guest.mToRight = (character.x > (float)home.mX);
						guest.mAwake = (distance < 80);
					}
					if (!guest.mAwake)
						continue;
				}
				++guest.mTicks;
				const int x = roundToInt(guest.mPosition.x) - cameraX;
				const int y = roundToInt(guest.mPosition.y) - cameraY;
				const bool isOnScreen = (x > -20 && x < screenWidth + 20 && y > 0 && y < 224 + kind.mHeight);
				move(act, home, kind, guest, character, isOnScreen);

				if (!isOnScreen || state >= 0x06 || guest.mGone)
					continue;
				if (eggrobos::canCharacterBeHurt())
				{
					Vec2f threats[4];
					float radius = 0.0f;
					const int count = getThreats(kind, guest, threats, radius);
					bool isHit = false;
					for (int i = 0; i < count && !isHit; ++i)
					{
						const Vec2f there = guest.mPosition + threats[i] - Vec2f(0.0f, (float)kind.mBottom) - character;
						isHit = (std::fabs(there.x) < radius + 7.0f && std::fabs(there.y) < radius + 13.0f);
						if (isHit)
							robotnikraid::hurtCharacter(there.x > 0.0f);
					}
					if (isHit)
						continue;
				}
				if (kind.mWho == MADMOLE && guest.mCount < 16)
					continue;			// It's not there
				const float distanceX = std::fabs(character.x - guest.mPosition.x);
				const float distanceY = std::fabs(character.y - (guest.mPosition.y - (float)kind.mHeight * 0.5f));
				const float reachX = std::min((float)kind.mWidth, 52.0f) * 0.42f;
				const float reachY = std::min((float)kind.mHeight, 52.0f) * 0.42f;
				if (distanceX >= reachX + 9.0f || distanceY >= reachY + 15.0f)
					continue;
				if (kind.mWho == CLAMER && character.y < guest.mPosition.y - (float)kind.mHeight * 0.6f)
				{
					// Snap! It throws everybody away who gets on it
					setState(guest, 2);
					robotnikraid::bounceCharacter();
				}
				else if (kind.mWho == IWAMODOKI && guest.mState == 0)
					setState(guest, 1);
				else if (kind.mWho == MUSHMEANIE && guest.mCount != 0 && eggrobos::isCharacterAttacking())
				{
					// Only its cap comes off
					guest.mCount = 0;
					guest.mSpeed = Vec2f((character.x < guest.mPosition.x) ? 1.5f : -1.5f, -3.0f);
					setState(guest, 1);
					puff(home.mKind, 0, 1, guest.mPosition - Vec2f(0.0f, (float)kind.mBottom + 10.0f), false);
					robotnikraid::bounceCharacter();
				}
				else if (eggrobos::isCharacterAttacking() && !isSpiky(kind, guest))
				{
					guest.mGone = true;
					eggrobos::popBadnik(roundToInt(guest.mPosition.x), roundToInt(guest.mPosition.y) - kind.mHeight / 2);
				}
				else if (eggrobos::canCharacterBeHurt())
					robotnikraid::hurtCharacter(character.x < guest.mPosition.x);
			}
			if (state < 0x06)
				updateShots(character, cameraX, cameraY);
		}

		void draw(const Act& act, int cameraX, int cameraY)
		{
			drawBackings(act, cameraX, cameraY);
			drawWeather(act.mWeather, cameraX, cameraY);
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const int screenWidth = VideoOut::instance().getScreenWidth();
			for (size_t k = 0; k < gGuests.size() && k < act.mGuests.size(); ++k)
			{
				const Guest& guest = gGuests[k];
				if (!guest.mAwake || guest.mGone)
					continue;
				const Kind& kind = gKinds[act.mGuests[k].mKind];
				const int x = roundToInt(guest.mPosition.x) - cameraX;
				const int y = roundToInt(guest.mPosition.y) - cameraY;
				if (x < -80 || x > screenWidth + 80 || y < -20 || y > 330)
					continue;
				drawGuest(act.mGuests[k], kind, guest, cameraX, cameraY);
			}
			for (const Shot& shot : gShots)
			{
				const uint64 key = gKinds[shot.mKind].mExtras[shot.mFrame + (gTicks / 4) % shot.mNumFrames];
				if (shot.mActive && key != 0)
					spriteManager.drawCustomSprite(key, Vec2i(roundToInt(shot.mPosition.x) - cameraX, roundToInt(shot.mPosition.y) - cameraY), 0, (shot.mSpeed.x > 0.0f) ? 0x01 : 0x00, 0x9d08, Color::WHITE);
			}
			for (const Puff& puff : gPuffs)
			{
				const uint64 key = (puff.mAge >= 0) ? gKinds[puff.mKind].mExtras[puff.mFrame + std::min(puff.mAge / 4, puff.mNumFrames - 1)] : 0;
				if (key != 0)
					spriteManager.drawCustomSprite(key, Vec2i(roundToInt(puff.mPosition.x) - cameraX, roundToInt(puff.mPosition.y) - cameraY), 0, puff.mFlip ? 0x01 : 0x00, 0x9d04, Color::WHITE);
			}
		}
	}
}

#endif
