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
#include "sonic3air/data/N3DSMadeVisitors.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSPetArt.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/N3DSSpark.h"

#include "sonic3air/audio/AudioOut.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSUnlocks.h"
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
				IWAMODOKI = 34, SPIKEBONKER = 37,
				CATERKILLER = 3, BLASTOID = 4, TURBO_SPIKER = 8, SPIKER = 10, SPARKLE = 14, SNALE_BLASTER = 20, CLUCKOID = 29, ROCKN = 31, SANDWORM = 32, FIREWORM = 33,
				TOXOMISTER = 35, CHAINSPIKE = 38
			};
			struct Traits
			{
				static const int MAX_FRAMES = 13;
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
				{ SPIKEBONKER,	true,  true,  false, 3, { 1, 2, 3 } },					// Ball: near, on its way around, and behind it
				{ CATERKILLER,	true,  true,  false, 2, { 1, 2 } },						// The rest of it
				{ BLASTOID,		false, false, false, 2, { 2, 3 } },						// Shot
				{ TURBO_SPIKER,	false, true,  false, 3, { 3, 4, 5 } },					// Its house; flame
				{ SPIKER,		false, true,  false, 5, { 1, 2, 3, 4, 5 } },			// Pressed down; what it shoots from; shot
				{ SPARKLE,		true,  false, false, 6, { 2, 3, 4, 5, 6, 7 } },			// Lightning; sparks
				{ SNALE_BLASTER, false, true, false, 7, { 1, 2, 3, 4, 5, 7, 9 } },		// Coming out; lid, gun, shot
				{ CLUCKOID,		false, false, false, 13, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 } },	// Breathing in and out
				{ ROCKN,		false, true,  false, 2, { 2, 3 } },						// Third step; eyes
				{ SANDWORM,		false, true,  false, 7, { 1, 3, 4, 5, 6, 7, 8 } },		// The rest of it; something's in the sand; sand
				{ FIREWORM,		true,  true,  true,	 5, { 1, 3, 4, 5, 6 } },			// The rest of it; flames
				{ TOXOMISTER,	false, true,  false, 7, { 0, 2, 3, 4, 5, 6, 7 } },		// Column; smoke
				{ CHAINSPIKE,	true,  true,  false, 5, { 2, 4, 5, 6, 7 } }				// Spike, on longer and longer chains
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
				Vec2f mCloud;				// Smoke
				static const int MAX_SEGMENTS = 6;
				int mNumSegments = 0;		// Of those that are long
				Vec2f mSegments[MAX_SEGMENTS];
			};
			std::vector<Guest> gGuests;		// In the same order as in the act, and then the ones that were dropped into it
			std::vector<madeact::Guest> gDropped;
			const int8 DROPPED = -2;		// Instead of a layer
			inline const madeact::Guest& getHome(const Act& act, size_t index)  { return (index < act.mGuests.size()) ? act.mGuests[index] : gDropped[index - act.mGuests.size()]; }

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
				bool mIsHarmless = false;	// Just a piece of something
			};
			Shot gShots[16];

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
			const int SEGMENT = 24;				// Three rings of it
			uint64 gTreeKeys[2] = { 0, 0 };		// A part of the trunk, the leaves
			void prepareTree()
			{
				// One of Angel Island's palms: a part of its trunk, and its top with as much of the trunk below it
				const romsprites::LevelPiece pieces[2] = { { false, 6208, 1032, Recti(0, 0, 16, SEGMENT) }, { false, 6160, 942, Recti(0, 0, 105, 90 + SEGMENT) } };
				for (int k = 0; k < 2; ++k)
				{
					Bitmap bitmap;
					if (!romsprites::drawLevelPieces(0, 0, &pieces[k], 1, pieces[k].mTarget.width, pieces[k].mTarget.height, bitmap, 0))
						return;
					gTreeKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_tree_%d", k));
					setSprite(gTreeKeys[k], bitmap, (k == 0) ? Vec2i(8, SEGMENT) : Vec2i(56, 90));
				}
			}

			// Rock'n's rock is one of Sandopolis' own big rocks
			uint64 gRockKeys[2] = { 0, 0 };		// The whole one, and a piece of it
			void prepareRock()
			{
				const Recti PIECE(-22, -2, 11, 8);		// Seen from the middle of the picture
				for (int k = 0; k < 2; ++k)
				{
					romsprites::RomSprite sprite;
					sprite.mLoads[0] = { romsprites::ArtLoad::Type::NEMESIS, 0x14f9fe, 0x7920 };
					sprite.mPaletteLine2 = 0x0a951c;
					sprite.mParts[0] = { 0x04182e, 0x43d9, (uint8)(k * 2) };		// It falls apart in the third picture
					Bitmap bitmap;
					Vec2i origin;
					if (!romsprites::draw(sprite, false, bitmap, &origin) || bitmap.getWidth() < 46 || bitmap.getHeight() < 16)
						return;
					if (k == 1)
					{
						// Just one of the pieces
						Bitmap piece;
						piece.create(PIECE.width, PIECE.height, 0);
						for (int y = 0; y < PIECE.height; ++y)
						{
							for (int x = 0; x < PIECE.width; ++x)
							{
								const int fromX = origin.x + PIECE.x + x, fromY = origin.y + PIECE.y + y;
								if (fromX >= 0 && fromY >= 0 && fromX < bitmap.getWidth() && fromY < bitmap.getHeight())
									piece.setPixel(x, y, bitmap.getPixel(fromX, fromY));
							}
						}
						bitmap = piece;
						origin = Vec2i(PIECE.width / 2, PIECE.height / 2);
					}
					else
						origin.y += 16;
					gRockKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_rock_%d", k));
					setSprite(gRockKeys[k], bitmap, origin);
				}
			}

			int getGround(const Act& act, const madeact::Guest& home, int x)
			{
				if (home.mLayer == DROPPED)
				{
					// Nobody measured that before
					for (int y = home.mY - 48; y < home.mY + 60; y += 2)
					{
						if (robotnikraid::isSolid(x, y))
							return y;
					}
					return -1;
				}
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

			// How far it's free on both sides, up to there
			int getRoom(const madeact::Guest& home, int most, int fromHeight, int toHeight)
			{
				int room = 0;
				for (; room < most; room += 8)
				{
					for (int height = fromHeight; height <= toHeight; height += 12)
					{
						if (robotnikraid::isSolid(home.mX - room - 8, home.mY - height) || robotnikraid::isSolid(home.mX + room + 8, home.mY - height))
							return room;
					}
				}
				return room;
			}

			// The way of the long ones: along the top, a turn, back below it, another turn. All parts follow the first one
			const float TURN = 16.0f;
			Vec2f getLoop(float way, float length, bool& outToRight)
			{
				const float turn = 3.1415927f * TURN;
				way = std::fmod(way, (length + turn) * 2.0f);
				const bool isBack = (way >= length + turn);
				if (isBack)
					way -= length + turn;
				Vec2f result;
				if (way < length)
					result = Vec2f(length * 0.5f - way, 4.0f * std::sin(way * 0.196f));
				else
				{
					const float angle = (way - length) / TURN;
					result = Vec2f(length * -0.5f - TURN * std::sin(angle), TURN - TURN * std::cos(angle));
				}
				outToRight = (way > length + turn * 0.5f) != isBack;
				return isBack ? Vec2f(-result.x, 2.0f * TURN - result.y) : result;
			}

			void growTree(const madeact::Guest& home, Guest& guest)
			{
				guest.mTall = 56;
				while (guest.mTall < 136 && !robotnikraid::isSolid(home.mX, home.mY - guest.mTall - 34) && !robotnikraid::isSolid(home.mX, home.mY - guest.mTall - 42) && !robotnikraid::isSolid(home.mX, home.mY - guest.mTall - 82))
					guest.mTall += 8;
			}

			uint8 getShields()			{ return emu().readMemory8(0xffffb02b) & 0x70; }		// Fire, lightning, bubble

			void pushCharacter(int pixels)
			{
				const int x = emu().readMemory16(0xffffb010);
				const int y = emu().readMemory16(0xffffb014);
				if (!robotnikraid::isSolid(x + pixels + ((pixels > 0) ? 11 : -11), y))
					emu().writeMemory16(0xffffb010, (uint16)(x + pixels));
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

			const int SPARKLE_WAY = 104;

			int getCluckoidPicture(int ticks)			// -1 at the end
			{
				static const uint8 TIMES[14] = { 8, 8, 8, 8, 40, 4, 4, 4, 4, 8, 8, 8, 8, 32 };
				for (int k = 0; k < 14; ++k)
				{
					ticks -= TIMES[k];
					if (ticks < 0)
						return k;
				}
				return -1;
			}

			// Toxomister's smoke: hangs there, sinks to the ground, and if somebody gets into it, it stays with them until they shake it off
			void updateSmoke(const Act& act, const madeact::Guest& home, Guest& guest, const Vec2f& origin, const Vec2f& character, bool isOnScreen)
			{
				const float direction = guest.mToRight ? 1.0f : -1.0f;
				guest.mPosition.y = (float)home.mY - 32.0f;
				if (guest.mState == 0)
				{
					guest.mToRight = (character.x > guest.mPosition.x);
					if (guest.mWait >= 32 && isOnScreen)
					{
						guest.mCloud = origin + Vec2f((guest.mToRight ? 12.0f : -12.0f), 8.0f);
						setState(guest, 1);
						playSound(0x97);
					}
					return;
				}
				const bool isInAir = (emu().readMemory8(0xffffb02a) & 0x02) != 0;
				const uint8 animation = emu().readMemory8(0xffffb020);
				if (guest.mState < 4)
				{
					const int ground = getGround(act, home, roundToInt(guest.mCloud.x));
					if (guest.mState == 1)
					{
						guest.mCloud.x += direction * 0.25f;
						if (guest.mWait >= 112)
							setState(guest, 2);
					}
					else if (guest.mState == 2)
					{
						guest.mCloud.y += 0.25f;
						if (ground < 0 || guest.mCloud.y >= (float)ground - 8.0f || guest.mWait > 400)
							setState(guest, 3);
					}
					else if (guest.mWait >= 128)
						setState(guest, 0);
					if (guest.mState != 0 && guest.mWait > 24 && std::fabs(character.x - guest.mCloud.x) < 20.0f && std::fabs(character.y - guest.mCloud.y) < 24.0f &&
						animation != 0x02 && (getShields() & 0x40) == 0 && eggrobos::canCharacterBeHurt())
					{
						setState(guest, 4);
						guest.mCount = 0;
						guest.mTall = emu().readMemory16(0xfffff604) >> 8 & 0x0c;
					}
					return;
				}
				// Left, right, left, right!
				guest.mCloud = character;
				const int pad = emu().readMemory16(0xfffff604) >> 8 & 0x0c;
				if (pad != 0 && pad != guest.mTall)
				{
					guest.mTall = pad;
					++guest.mCount;
				}
				if (guest.mCount > 5 || animation == 0x09 || !eggrobos::canCharacterBeHurt())
				{
					setState(guest, 0);
					guest.mWait = -60;
					return;
				}
				for (const uint32 address : { 0xffffb018u, isInAir ? 0xffffb01au : 0xffffb01cu })
				{
					const int16 speed = (int16)emu().readMemory16(address);
					emu().writeMemory16(address, (uint16)(int16)(speed - (speed >> 3)));
				}
				if (guest.mWait >= 60)
				{
					guest.mWait = 0;
					guest.mCount = 0;
					const uint16 rings = emu().readMemory16(0xfffffe20);
					if (rings > 0)
					{
						emu().writeMemory16(0xfffffe20, (uint16)(rings - 1));
						emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);
						playSound(0xb9);
					}
					else
						robotnikraid::hurtCharacter(false);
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
				const bool isNear = (distance < 300.0f && std::fabs(way.y) < 200.0f);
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
							growTree(home, guest);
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
					{
						// The ball circles around it, 32 frames each time ("mCount" is its angle, 256 for a whole turn; 0 is in front). Thrown from
						// there: 128 pixels far, half a turn on the spot, and back
						const int THROW = 32;
						guest.mPosition.y = (float)home.mY - 44.0f + 2.5f * std::sin((float)guest.mTicks * 0.0981748f);
						const bool isTurning = (guest.mState == 0 || (guest.mState == 1 && guest.mCount != 0) || (guest.mState == 3 && guest.mCount != 128));
						if (guest.mState == 1 && guest.mCount == 0)
							setState(guest, 2);
						else if (guest.mState == 2 && guest.mWait >= THROW)
							setState(guest, 3);
						else if (guest.mState == 3 && guest.mCount == 128)
							setState(guest, 4);
						else if (guest.mState == 4 && guest.mWait >= THROW)
							setState(guest, 0);
						if (isTurning)
							guest.mCount = (guest.mCount - 8) & 0xff;
						if (guest.mState != 0)
							break;		// It stays where it is until it has its ball back
						guest.mPosition.x += direction * 0.5f;
						if ((guest.mPosition.x - (float)home.mX) * direction > 32.0f || robotnikraid::isSolid(roundToInt(guest.mPosition.x + direction * 20.0f), roundToInt(origin.y)))
							guest.mToRight = !guest.mToRight;
						else if (isLooking && isOnScreen && distance < 96.0f && std::fabs(way.y) < 90.0f)
						{
							setState(guest, 1);
							playSound(0x8a);
						}
						break;
					}

					case CATERKILLER:
					case FIREWORM:
					{
						const bool isFire = (kind.mWho == FIREWORM);
						const float height = isFire ? 58.0f : 74.0f;
						if (guest.mTicks == 1)
							guest.mCount = std::max(getRoom(home, 120, roundToInt(height) - 32, roundToInt(height) + 8) - 24, 8) * 2;
						if (guest.mState == 0)
						{
							// The one from the lava waits in the ground
							guest.mNumSegments = 0;
							guest.mPosition = Vec2f((float)home.mX, (float)home.mY + 24.0f);
							if (!isFire || (distance < 128.0f && isOnScreen))
								setState(guest, 1);
							break;
						}
						const float speed = isFire ? 1.25f : 1.0f;
						const float start = (float)guest.mCount * 0.5f;			// In the middle
						bool toRight = false;
						guest.mNumSegments = isFire ? 4 : 6;
						for (int k = guest.mNumSegments; k >= 0; --k)
						{
							const float way = (float)guest.mWait * speed - (float)k * (isFire ? 15.0f : ((k == 6) ? 10.8f : 11.0f));
							Vec2f position = getLoop(std::max(start + way, 0.0f), (float)guest.mCount, toRight) + Vec2f((float)home.mX, (float)home.mY - height);
							if (isFire)
								position.y += std::max((36.0f - std::max(way, 0.0f)) * 2.2f, 0.0f);		// Out of the ground
							if (k == 0)
							{
								guest.mPosition = position + Vec2f(0.0f, (float)kind.mBottom);
								guest.mToRight = toRight;
							}
							else
								guest.mSegments[k - 1] = position;
						}
						break;
					}

					case BLASTOID:
						// Three shots, and it doesn't even look where to
						if (!isOnScreen || distance >= 128.0f)
							guest.mWait = std::min(guest.mWait, 0);
						else if (guest.mWait == 12 || guest.mWait == 27 || guest.mWait == 42)
							shoot(me, 0, 2, origin + Vec2f(direction * 20.0f, -7.0f), Vec2f(direction * 2.0f, -1.0f), 0.0f);
						else if (guest.mWait >= 150)
							guest.mWait = 0;
						break;

					case TURBO_SPIKER:
						if (guest.mState == 0)
						{
							if (guest.mWait > 30 && isLooking && isOnScreen && distance < 96.0f && std::fabs(way.y) < 100.0f)
								setState(guest, 1);
							else if (guest.mCount > 0)
							{
								if (--guest.mCount == 0)
									guest.mToRight = !guest.mToRight;
							}
							else if (!walk(act, home, guest, direction * 0.5f, 70))
								guest.mCount = 16;
						}
						else if (guest.mState == 1)
						{
							// Without its house it's a lot faster
							if (guest.mWait >= 16)
							{
								shoot(me, 0, 1, origin + Vec2f(direction * -4.0f, 0.0f), Vec2f(direction * 1.0f, -4.0f), 0.0f, 0xa2);
								guest.mToRight = !guest.mToRight;
								setState(guest, 2);
							}
						}
						else if (!walk(act, home, guest, direction * 2.0f, 210))
							guest.mToRight = !guest.mToRight;
						break;

					case SPIKER:
						// Comes up a bit, and shoots to the side somebody's at
						if (guest.mCount > 0)
							--guest.mCount;				// Still wobbling
						if (guest.mState == 0)
						{
							guest.mPosition.y = std::min(guest.mPosition.y + 1.0f, (float)home.mY + 3.0f);
							if (distance < 64.0f && isOnScreen && guest.mWait > 8)
								setState(guest, 1);
						}
						else
						{
							guest.mToRight = isRight;
							guest.mPosition.y = std::max(guest.mPosition.y - 1.0f, (float)home.mY - 5.0f);
							if (guest.mWait % 88 == 24)
								shoot(me, 4, 1, origin + Vec2f(isRight ? 20.0f : -20.0f, 12.0f), Vec2f(isRight ? 2.0f : -2.0f, -2.0f), 0.0f);
							if (distance >= 72.0f)
								setState(guest, 0);
						}
						break;

					case SPARKLE:
						// It charges, and then it's at the other end of its lightning
						if (guest.mTicks == 1)
						{
							guest.mPosition.y = (float)home.mY - 6.0f;
							guest.mTall = 1;
							for (int height = 30; height <= SPARKLE_WAY + 36; height += 12)
							{
								if (robotnikraid::isSolid(home.mX, home.mY - height))
									guest.mTall = 0;		// No room for that
							}
						}
						if (guest.mState == 0)
						{
							guest.mToRight = isRight;
							if (distance < 128.0f && isOnScreen)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							if (guest.mWait >= 56)
							{
								setState(guest, 2);
								playSound(0x79);
								if (guest.mTall != 0)
								{
									guest.mCount ^= 1;		// 1 for up there
									guest.mPosition.y += (guest.mCount != 0) ? (float)-SPARKLE_WAY : (float)SPARKLE_WAY;
								}
								for (int side = -1; side <= 1; side += 2)
									shoot(me, 4, 2, Vec2f(guest.mPosition.x + (float)side * 8.0f, guest.mPosition.y - 12.0f), Vec2f((float)side * 2.5f, (guest.mCount != 0) ? -1.0f : -4.0f), 0.17f, 0);
							}
						}
						else if (guest.mWait >= 48)
							setState(guest, 0);
						break;

					case SNALE_BLASTER:
					{
						// At home it's on a wall. A tree does it, too
						if (guest.mTall == 0)
						{
							growTree(home, guest);
							guest.mPosition = Vec2f((float)home.mX + direction * 17.0f, (float)home.mY - 30.0f);
							guest.mCount = 1;			// Upwards
						}
						const bool isInDanger = (distance < 60.0f && std::fabs(way.y) < 60.0f && eggrobos::isCharacterAttacking());
						if (guest.mState != 2 && isInDanger && guest.mWait > 6)
							setState(guest, 2);
						else if (guest.mState == 0)
						{
							if (guest.mWait % 10 == 0)
								guest.mPosition.y += (guest.mCount != 0) ? -3.0f : 3.0f;
							if (guest.mPosition.y < (float)(home.mY - guest.mTall + 26))
								guest.mCount = 0;
							else if (guest.mPosition.y > (float)home.mY - 12.0f)
								guest.mCount = 1;
							if (guest.mWait >= 64)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							if ((guest.mWait == 24 || guest.mWait == 40) && isOnScreen && distance < 240.0f)
								shoot(me, 6, 1, origin + Vec2f(direction * 12.0f, (guest.mWait == 24) ? 0.0f : 7.0f), Vec2f(direction * 2.0f, (guest.mWait == 24) ? -1.0f : 1.0f), 0.0f);
							if (guest.mWait >= 90)
								setState(guest, 0);
						}
						else if (guest.mWait >= 80)
							setState(guest, 0);
						break;
					}

					case CLUCKOID:
						if (guest.mState == 0)
						{
							guest.mToRight = isRight;
							if (guest.mWait > 60 && distance < 128.0f && std::fabs(way.y) < 64.0f && isOnScreen)
								setState(guest, 1);
						}
						else
						{
							// All of that breath has to go somewhere
							const int picture = getCluckoidPicture(guest.mWait);
							if (picture >= 7)
							{
								if (guest.mCount == 0)
									playSound(0x97);
								guest.mCount = 1;
								if (isLooking && distance < 200.0f && std::fabs(way.y) < 64.0f && eggrobos::canCharacterBeHurt())
									pushCharacter(roundToInt(direction * (1.0f + (200.0f - distance) * 0.018f)));
							}
							else if (picture < 0)
							{
								guest.mCount = 0;
								setState(guest, 0);
							}
						}
						break;

					case ROCKN:
						// Just a rock, really. Until someone's close enough
						if (guest.mState == 0)
						{
							guest.mAngle = std::max(guest.mAngle - 2.0f, 0.0f);			// How far it's up
							guest.mToRight = isRight;
							if (distance < 56.0f && std::fabs(way.y) < 64.0f && isOnScreen && guest.mWait > 20)
								setState(guest, 1);
						}
						else if (guest.mState == 1)
						{
							if (guest.mWait > 14)
								guest.mAngle = std::min(guest.mAngle + 2.0f, 16.0f);
							if (guest.mWait > 24)
								setState(guest, 2);
						}
						else
						{
							if (std::fabs(way.y) < 40.0f && distance > 6.0f && distance < 160.0f)
								guest.mToRight = isRight;
							walk(act, home, guest, direction * 0.5f, 120);
							if (guest.mWait > 300 && distance > 120.0f)
								setState(guest, 0);
						}
						break;

					case SANDWORM:
						if (guest.mTicks == 1)
						{
							guest.mCount = 64;
							while (guest.mCount > 16 && !(std::abs(getGround(act, home, home.mX - guest.mCount) - home.mY) <= 14 && std::abs(getGround(act, home, home.mX + guest.mCount) - home.mY) <= 14))
								guest.mCount -= 8;
							guest.mWait = 50;
						}
						guest.mNumSegments = 0;
						if (guest.mState == 0)
						{
							guest.mPosition = Vec2f((float)home.mX - direction * (float)guest.mCount, (float)home.mY + 30.0f);
							if (guest.mWait >= 128 && isNear)
							{
								setState(guest, 1);
								guest.mWait = 0;
							}
						}
						if (guest.mState == 1)
						{
							// One after the other, all in the same bow
							const float from = (float)getGround(act, home, roundToInt((float)home.mX - direction * (float)guest.mCount));
							const float to = (float)getGround(act, home, roundToInt((float)home.mX + direction * (float)guest.mCount));
							static const int DELAYS[6] = { 0, 5, 11, 17, 23, 29 };
							for (int k = 0; k < 6; ++k)
							{
								const float part = (float)(guest.mWait - DELAYS[k]) / 64.0f;
								const Vec2f position((float)home.mX + direction * (float)guest.mCount * (part * 2.0f - 1.0f), from + (to - from) * part - 256.0f * part * (1.0f - part));
								const bool isOut = (part >= 0.0f && part <= 1.0f);
								if (k == 0)
									guest.mPosition = isOut ? (position + Vec2f(0.0f, (float)kind.mBottom)) : Vec2f(position.x, (float)home.mY + 60.0f);
								else if (isOut)
									guest.mSegments[guest.mNumSegments++] = position;
							}
							if ((guest.mWait == 1 || guest.mWait == 64) && isNear)
							{
								playSound(0x6c);
								const float x = (float)home.mX + direction * (float)((guest.mWait == 1) ? -guest.mCount : guest.mCount);
								for (int side = -1; side <= 1; ++side)
									puff(me, 3, 4, Vec2f(x + (float)side * 6.0f, ((guest.mWait == 1) ? from : to) - ((side == 0) ? 18.0f : 11.0f)), side > 0);
							}
							if (guest.mWait >= 64 + 30)
							{
								guest.mToRight = !guest.mToRight;
								setState(guest, 0);
							}
						}
						break;

					case TOXOMISTER:
						updateSmoke(act, home, guest, origin, character, isOnScreen);
						break;

					case CHAINSPIKE:
						if (guest.mTicks == 1)
							guest.mTall = getRoom(home, 80, 60, 108);
						guest.mPosition.y = (float)home.mY - 74.0f + 3.0f * std::sin((float)guest.mTicks * 0.05f);
						if (guest.mState <= 1 && guest.mCount == 0 && distance < 16.0f && way.y > 0.0f && isOnScreen)
							setState(guest, 2);
						else if (guest.mState == 0)
						{
							if (guest.mCount > 0)
								--guest.mCount;
							if (guest.mWait >= 100 && guest.mTall > 16)
							{
								setState(guest, 1);
								if (isOnScreen)
									playSound(0x74);
							}
						}
						else if (guest.mState == 1)
						{
							// All the way to the other side at once
							const float part = std::min((float)guest.mWait / 26.0f, 1.0f);
							const float smooth = part * part * (3.0f - 2.0f * part);
							guest.mPosition.x = (float)home.mX + direction * (float)guest.mTall * (smooth * 2.0f - 1.0f);
							if (part >= 1.0f)
							{
								guest.mToRight = !guest.mToRight;
								setState(guest, 0);
							}
						}
						else if (guest.mState == 2)
						{
							if (guest.mWait >= 24)
							{
								setState(guest, 3);
								playSound(0x74);
							}
						}
						else
						{
							// Quickly down, slowly up again
							const float most = clamp((float)getGround(act, home, roundToInt(guest.mPosition.x)) - origin.y - 27.0f, 0.0f, 96.0f);
							const float down = (float)(guest.mWait * 8);
							guest.mAngle = (down < most) ? down : std::min(most, most - ((float)guest.mWait - most / 8.0f - 20.0f) * 2.0f);
							if (guest.mAngle <= 0.0f)
							{
								guest.mAngle = 0.0f;
								guest.mCount = 60;
								setState(guest, 0);
							}
						}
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
			const int MAX_THREATS = 8;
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
						const float out = (guest.mState == 2) ? (float)std::min(guest.mWait * 4, 128) : (guest.mState == 3) ? 128.0f : (guest.mState == 4) ? (float)std::max(128 - guest.mWait * 4, 0) : 0.0f;
						outPositions[count++] = Vec2f((guest.mToRight ? out : -out) + std::sin((float)guest.mCount * 0.0245437f) * 12.0f, 20.0f);
						break;
					}
					case CATERKILLER:
					case FIREWORM:
					case SANDWORM:
						outRadius = 4.0f;
						for (int k = 0; k < guest.mNumSegments; ++k)
							outPositions[count++] = guest.mSegments[k] - guest.mPosition + Vec2f(0.0f, (float)kind.mBottom);
						break;
					case TURBO_SPIKER:
						outRadius = 5.0f;
						if (guest.mState < 2)		// From above, there's its house
							outPositions[count++] = Vec2f(guest.mToRight ? -4.0f : 4.0f, -18.0f);
						break;
					case SPARKLE:
						outRadius = 5.0f;
						if (guest.mState == 2 && guest.mWait < 14 && guest.mTall != 0 && (getShields() & 0x20) == 0)
						{
							for (int k = 0; k < 6; ++k)
								outPositions[count++] = Vec2f(0.0f, ((guest.mCount != 0) ? 1.0f : -1.0f) * (float)(k * 20));
						}
						break;
					case CHAINSPIKE:
						outRadius = 4.0f;
						outPositions[count++] = Vec2f(-20.0f, 0.0f);
						outPositions[count++] = Vec2f(20.0f, 0.0f);
						for (int k = 0; k < 5 && k * 22 <= roundToInt(guest.mAngle); ++k)
							outPositions[count++] = Vec2f(0.0f, 20.0f + guest.mAngle - (float)(k * 22));
						break;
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
					if (x < cameraX - 40 || x > cameraX + VideoOut::instance().getScreenWidth() + 40 || y < cameraY - 160 || y > cameraY + 280 || shot.mAge >= 400 || (shot.mAge > 6 && !shot.mIsHarmless && robotnikraid::isSolid(x, y)))
						shot.mActive = false;
					else if (!shot.mIsHarmless && std::fabs(character.x - shot.mPosition.x) < 11.0f && std::fabs(character.y - shot.mPosition.y) < 17.0f)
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

			// Who comes out of the ground is usually behind the foreground. But where that has a wall behind everybody, as in Lava Reef, nobody would ever see them: there,
			// they're in front of it, and what's in the ground is cut off
			struct Cut
			{
				uint64 mKey = 0;
				uint64 mSource = 0;
				int mHeight = 0;
			};
			std::vector<Cut> gCuts;			// Used again and again
			size_t gNumCuts = 0;			// In this frame

			bool hasWall(const Act& act, const madeact::Guest& home)
			{
				const int width = act.mColumns * 8;
				const int x = home.mX / 16;
				const int y = home.mY / 16 - 2;
				return (x >= 0 && x < width && y >= 0 && (size_t)(y * width + x) < act.mBlocks.size() && (act.mBlocks[(size_t)(y * width + x)] & 0x3ff) != 0);
			}

			void drawAboveGround(uint64 key, const Vec2i& position, int ground, uint8 flags, uint16 queue)
			{
				SpriteCollection::Item* item = (key != 0) ? const_cast<SpriteCollection::Item*>(SpriteCollection::instance().getSprite(key)) : nullptr;
				if (nullptr == item || nullptr == item->mSprite)
					return;
				const ComponentSprite& source = *static_cast<const ComponentSprite*>(item->mSprite);
				const Bitmap& bitmap = source.getBitmap();
				const Vec2i offset = source.mOffset;
				const int height = ground - (position.y + offset.y);
				if (height <= 0 || bitmap.empty())
					return;
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				if (height >= bitmap.getHeight())
				{
					spriteManager.drawCustomSprite(key, position, 0, flags, queue, Color::WHITE);
					return;
				}
				if (gNumCuts == gCuts.size())
				{
					gCuts.push_back(Cut());
					gCuts.back().mKey = rmx::getMurmur2_64(String(0, "n3ds_madeguests_cut_%d", (int)gNumCuts));
				}
				Cut& cut = gCuts[gNumCuts++];
				if (cut.mSource != key || cut.mHeight != height)
				{
					Bitmap part;
					part.create(bitmap.getWidth(), height, 0);
					for (int y = 0; y < height; ++y)
						memcpy(part.getPixelPointer(0, y), bitmap.getPixelPointer(0, y), (size_t)bitmap.getWidth() * 4);
					setSprite(cut.mKey, part, Vec2i(-offset.x, -offset.y));
					cut.mSource = key;
					cut.mHeight = height;
				}
				spriteManager.drawCustomSprite(cut.mKey, position, 0, flags, queue, Color::WHITE);
			}

			void drawGuest(const madeact::Guest& home, const Kind& kind, const Guest& guest, int cameraX, int cameraY, bool hasWall)
			{
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				const int x = roundToInt(guest.mPosition.x) - cameraX;
				const int y = roundToInt(guest.mPosition.y) - cameraY;
				const int middle = y - kind.mBottom;
				const uint8 flip = guest.mToRight ? 0x01 : 0x00;
				const float way = guest.mToRight ? 1.0f : -1.0f;
				const uint16 IN_GROUND = 0x1fe8;												// Behind the foreground
				const auto place = [&](uint64 key, const Vec2i& position, uint8 flags, uint16 queue)
				{
					if (hasWall && queue <= IN_GROUND)
						drawAboveGround(key, position, home.mY - cameraY, flags, (uint16)(0x9d00 - IN_GROUND + queue));
					else
						spriteManager.drawCustomSprite(key, position, 0, flags, queue, Color::WHITE);
				};
				const auto draw = [&](uint64 key, float offsetX, float offsetY, uint8 flags, uint16 queue)
				{
					if (key != 0)
						place(key, Vec2i(x + roundToInt(offsetX), middle + roundToInt(offsetY)), flags, queue);
				};
				uint64 body = kind.mKeys[(guest.mTicks / (kind.mFlies ? 4 : 7)) % 2];		// Its origin is at the feet
				uint64 pose = 0;																// And that one's in its middle
				uint16 queue = 0x9d00;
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
						for (int up = 0; up + SEGMENT <= guest.mTall; up += SEGMENT)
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
					case CATERKILLER:
					case SANDWORM:
					case FIREWORM:
						if (kind.mWho != CATERKILLER)
						{
							queue = (kind.mWho == SANDWORM || (guest.mWait < 40 && guest.mState == 1)) ? IN_GROUND : 0x9d00;
							if (guest.mState == 0)
								body = 0;
						}
						if (kind.mWho == SANDWORM && guest.mState == 0 && guest.mWait > 64)
						{
							// There's something in the sand
							const int up = std::min((guest.mWait - 64) / 4, 6);
							const int bulgeX = roundToInt((float)home.mX - way * (float)guest.mCount);
							place(kind.mExtras[1 + (guest.mWait / 5) % 2], Vec2i(bulgeX - cameraX, home.mY + 4 - up - cameraY), flip, IN_GROUND);
						}
						for (int k = guest.mNumSegments - 1; k >= 0; --k)
						{
							const Vec2i there(roundToInt(guest.mSegments[k].x) - cameraX, roundToInt(guest.mSegments[k].y) - cameraY);
							place(kind.mExtras[(kind.mWho == CATERKILLER && k > 2) ? 1 : 0], there, flip, (uint16)(queue - 1 - k));
							// Each with its own flame, now and then
							const int flame = (guest.mTicks + k * 19) % 76;
							if (kind.mWho == FIREWORM && flame < 32)
								place(kind.mExtras[1 + flame / 8], there - Vec2i(0, 13), flip, (uint16)(queue - 1 - k));
						}
						break;
					case BLASTOID:
						body = kind.mKeys[((guest.mWait >= 12 && guest.mWait < 17) || (guest.mWait >= 27 && guest.mWait < 32) || (guest.mWait >= 42 && guest.mWait < 47)) ? 1 : 0];
						break;
					case TURBO_SPIKER:
						if (guest.mState == 1 || guest.mCount > 0)
							body = kind.mKeys[0];
						if (guest.mState < 2)
							draw(kind.mExtras[0], way * -4.0f, 0.0f, flip, 0x9cff);
						break;
					case SPIKER:
						queue = IN_GROUND;
						body = kind.mKeys[0];
						if (guest.mCount > 0)
							pose = kind.mExtras[((guest.mCount / 3) % 2 == 0) ? 0 : 1];
						for (int side = -1; side <= 1; side += 2)
						{
							const bool isShooting = (guest.mState == 1 && (side > 0) == guest.mToRight && guest.mWait % 88 >= 20 && guest.mWait % 88 < 32);
							draw(kind.mExtras[isShooting ? 3 : 2], (float)(side * 16), 12.0f, (side < 0) ? 0x01 : 0x00, IN_GROUND - 1);
						}
						break;
					case SPARKLE:
						body = kind.mKeys[(guest.mState == 1 && (guest.mWait / ((guest.mWait > 32) ? 2 : 5)) % 2 == 1) ? 1 : 0];
						if (guest.mState == 2 && guest.mWait < 14 && guest.mTall != 0)
							draw(kind.mExtras[std::min(guest.mWait / 3, 3)], 0.0f, ((guest.mCount != 0) ? 0.5f : -0.5f) * (float)SPARKLE_WAY, 0, 0x9cff);
						break;
					case SNALE_BLASTER:
					{
						const int treeX = home.mX - cameraX;
						const int treeY = home.mY - cameraY;
						for (int up = 0; up + SEGMENT <= guest.mTall; up += SEGMENT)
							spriteManager.drawCustomSprite(gTreeKeys[0], Vec2i(treeX, treeY - up), 0, 0, 0x9c00, Color::WHITE);
						spriteManager.drawCustomSprite(gTreeKeys[1], Vec2i(treeX, treeY - guest.mTall), 0, 0, 0x9c02, Color::WHITE);
						// 0 inside of its house, 4 all the way out
						const int out = (guest.mState == 0) ? (((guest.mWait / 10) % 2 == 0) ? 3 : 4) : (guest.mState == 1) ? 4 : (guest.mWait < 12) ? (3 - guest.mWait / 4) : (guest.mWait > 68) ? ((guest.mWait - 68) / 4) : 0;
						if (out == 0)
							body = kind.mKeys[0];
						else
							pose = kind.mExtras[out - 1];
						if (out == 0)
							draw(kind.mExtras[4], way * 8.0f, 4.0f, flip, 0x9d01);
						for (int k = 0; k < 2 && out >= 3; ++k)
							draw(kind.mExtras[5], way * 8.0f, (float)(k * 7), flip, 0x9d01);
						break;
					}
					case CLUCKOID:
						body = kind.mKeys[0];
						if (guest.mState == 1)
						{
							const int picture = getCluckoidPicture(guest.mWait);
							if (picture > 0)
								pose = kind.mExtras[picture - 1];
							for (int k = 0; k < 9 && picture >= 7; ++k)
							{
								// What it blows away
								const uint32 dice = (uint32)(k + 3) * 2654435761u;
								const float part = std::fmod((float)guest.mTicks * 0.035f + (float)(dice >> 24) / 256.0f, 1.0f);
								const int height = (int)((dice >> 12) % 44) - 26;
								const int length = 8 + (int)((dice >> 8) & 7);
								const Vec2i there(x + roundToInt(way * (20.0f + part * 170.0f)), middle + height + roundToInt(part * 8.0f));
								spriteManager.addRectangle(Recti(there.x - length / 2, there.y, length, 1), Color(1.0f, 1.0f, 1.0f, 0.75f * (1.0f - part)), 0x9d03, SpriteManager::Space::SCREEN, false);
							}
						}
						break;
					case ROCKN:
					{
						// The rock is on its head
						const int up = roundToInt(guest.mAngle);
						if (up > 0)
						{
							static const int STEPS[4] = { 0, 1, 2, 1 };
							const int step = (guest.mState == 2) ? STEPS[(guest.mTicks / 9) % 4] : 0;
							if (step == 2)
								pose = kind.mExtras[0];
							else
								body = kind.mKeys[step];
							if (up >= 16)
								draw(kind.mExtras[1], way * -12.0f, -13.0f, flip, 0x9d02);
						}
						else
							body = 0;
						spriteManager.drawCustomSprite(gRockKeys[0], Vec2i(x, y + 1 - up), 0, 0, 0x9d01, Color::WHITE);
						break;
					}
					case TOXOMISTER:
						body = kind.mKeys[0];
						draw(kind.mExtras[0], 0.0f, 24.0f, 0, 0x9cff);
						if (guest.mState != 0)
						{
							static const int8 PUFFS[7][2] = { { -12, 4 }, { 12, 4 }, { -8, -4 }, { 8, -4 }, { 0, -4 }, { -4, 4 }, { 4, 4 } };
							for (int k = 0; k < 7; ++k)
							{
								const int age = guest.mWait + ((guest.mState == 1) ? (-k * 4) : 400);
								if (age < 0)
									continue;
								const int size = std::min(age / 8, 5) - ((age > 48) ? ((age / 10 + k) % 3) : 0);
								const Vec2i there(roundToInt(guest.mCloud.x) - cameraX + PUFFS[k][0], roundToInt(guest.mCloud.y) - cameraY + PUFFS[k][1]);
								spriteManager.drawCustomSprite(kind.mExtras[1 + clamp(size, 0, 5)], there, 0, 0x40, 0x9d04, Color(1.0f, 1.0f, 1.0f, 0.6f));
							}
						}
						break;
					case CHAINSPIKE:
					{
						const int down = roundToInt(guest.mAngle);
						const int shake = (guest.mState == 2 && guest.mWait > 6) ? ((guest.mWait / 2) % 2) : 0;
						draw(kind.mExtras[(down <= 4) ? 0 : std::min(1 + (down - 5) / 20, 4)], 0.0f, 20.0f + guest.mAngle - (float)(shake * 2), 0, 0x9cff);
						break;
					}
					default:
						break;
				}
				if (pose != 0)
					draw(pose, 0.0f, 0.0f, flip, queue);
				else if (body != 0)
					place(body, Vec2i(x, y), flip, queue);

				if (kind.mWho == STAR_POINTER || kind.mWho == ORBINAUT || kind.mWho == RIBOT || kind.mWho == SPIKEBONKER)
				{
					Vec2f threats[MAX_THREATS];
					float radius = 0.0f;
					const int count = getThreats(kind, guest, threats, radius);
					const bool isBehind = (kind.mWho == SPIKEBONKER && guest.mCount >= 64 && guest.mCount < 192);
					const int size = (kind.mWho != SPIKEBONKER || guest.mCount <= 48 || guest.mCount > 208) ? 0 : (guest.mCount <= 80 || guest.mCount > 176) ? 1 : 2;
					for (int k = 0; k < count; ++k)
						draw(kind.mExtras[(kind.mWho == RIBOT) ? 1 : size], threats[k].x, threats[k].y, 0, isBehind ? 0x9cff : 0x9d01);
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
					{ { { "..aaa..", ".a...a.", "a.b...a", "a.....a", "a.....a", ".a...a.", "..aaa.." }, { ".......", "..aa...", ".a..a..", ".a..a..", "..aa...", ".......", "......." } }, { 0xffffe0a8, 0xffffffff, 0 } },
					{ { { ".......", "...aa..", "..aaaa.", "..aaaa.", "...aa..", ".......", "......." }, { ".......", ".......", ".......", "..aaa..", ".......", ".......", "......." } }, { 0xffffffff, 0, 0 } }		// Confetti: painted when it's drawn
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
						case Weather::CONFETTI:	speedX = 0.3f;    speedY = 1.0f;  sway = 9.0f;  break;
						case Weather::BUBBLES:	speedY = -0.6f;  sway = 7.0f;  break;
						default: break;			// Stardust just hangs there and twinkles
					}
					const float fullX = (float)(dice & 0x3ff) + time * speedX + std::sin(time * 0.04f + phase) * sway - (float)cameraX * depth;
					const float fullY = (float)((dice >> 10) & 0x3ff) + time * speedY - (float)cameraY * depth;
					const int x = roundToInt(fullX - std::floor(fullX / (float)width) * (float)width) - 12;
					const int y = roundToInt(fullY - std::floor(fullY / (float)height) * (float)height) - 12;
					const bool isSmall = (weather == Weather::STARDUST) ? (std::sin(time * 0.08f + phase * 3.0f) < 0.3f) : (weather == Weather::LEAVES || weather == Weather::PETALS || weather == Weather::CONFETTI) ? (std::sin(time * ((weather == Weather::CONFETTI) ? 0.16f : 0.07f) + phase) > 0.0f) : !isNear;
					const float alpha = rises ? saturate((float)y / 60.0f) : (weather == Weather::STARDUST) ? (0.5f + 0.5f * std::sin(time * 0.08f + phase * 3.0f)) : 1.0f;
					static const Color PAPERS[4] = { Color(1.0f, 0.35f, 0.35f), Color(1.0f, 0.85f, 0.2f), Color(0.4f, 0.9f, 0.45f), Color(0.45f, 0.65f, 1.0f) };
					const Color paint = (weather == Weather::CONFETTI) ? PAPERS[(dice >> 20) & 3] : Color::WHITE;
					if (alpha > 0.05f)
						spriteManager.drawCustomSprite(gWeatherKeys[(int)weather][isSmall ? 1 : 0], Vec2i(x, y), 0, 0x40, isNear ? 0xb000 : 0x1f00, Color(paint.r, paint.g, paint.b, isNear ? alpha : (alpha * 0.75f)));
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
					uint16 patterns[4];
					for (int k = 0; k < 4; ++k)
						patterns[k] = emu().readMemory16(address + (uint32)(k * 2));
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
							const uint16 pattern = patterns[(fromY / 8) * 2 + fromX / 8];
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

			// ----- Somebody hides in some of the caves -----

			struct Spark
			{
				int mSecret = -1;			// Which cave, -1 for none
				int mSide = 1;				// Where its end is
				float mX = 0.0f;
				bool mIsFound = false;
				int mTicks = 0;				// Since then
			};
			Spark gSpark;
			uint64 gSparkKeys[n3dsspark::NUM_FRAMES] = { 0 };

			void hideSpark(const Act& act)
			{
				gSpark = Spark();
				// The same for everybody who plays this act
				uint32 random = (act.mSeed ^ 0x5ea4c1a0) * 2654435761u;
				random ^= random >> 15;
				if (random % 4 != 0)
					return;
				std::vector<int> caves;
				for (size_t k = 0; k < act.mSecrets.size(); ++k)
				{
					if (act.mSecrets[k].mIsCave)
						caves.push_back((int)k);
				}
				if (caves.empty())
					return;
				gSpark.mSecret = caves[(random >> 8) % caves.size()];
				const madeact::Secret& secret = act.mSecrets[(size_t)gSpark.mSecret];
				const bool isFromLeft = secret.mIsFromLeft;
				gSpark.mSide = isFromLeft ? 1 : -1;
				gSpark.mX = (float)(isFromLeft ? (secret.mToX - 94) : (secret.mFromX + 94));		// Between the monitors and the rings
				for (int k = 0; k < n3dsspark::NUM_FRAMES; ++k)
				{
					gSparkKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_spark_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gSparkKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					sprite.accessBitmap() = gear::makeSpark(k);
					sprite.mOffset = Vec2i(-n3dsspark::WIDTH / 2, -n3dsspark::HEIGHT);
					++item.mChangeCounter;
				}
				RMX_LOG_INFO("Act Machine: a spark hides at " << roundToInt(gSpark.mX) << ", " << secret.mToY);
			}

			void updateSpark(const Act& act)
			{
				if (gSpark.mSecret < 0 || gSpark.mSecret >= (int)act.mSecrets.size())
					return;
				if (gSpark.mIsFound)
				{
					++gSpark.mTicks;
					if (gSpark.mTicks > 100)
						gSpark.mX += (float)gSpark.mSide * 3.0f;
					return;
				}
				const madeact::Secret& secret = act.mSecrets[(size_t)gSpark.mSecret];
				const float distanceX = std::fabs((float)emu().readMemory16(0xffffb010) - gSpark.mX);
				const int characterY = emu().readMemory16(0xffffb014);
				if (distanceX > 44.0f || characterY < secret.mFromY || characterY > secret.mToY || emu().readMemory8(0xffffb005) >= 0x04)
					return;
				gSpark.mIsFound = true;
				gSpark.mTicks = 0;
				unlocks::onSparkFound();
				pranktools::changeRings(10);
				pranktools::playSound(0x33);
				gear::showNotice("Claude", gear::getSparkLine(unlocks::getSparks()));
				RMX_LOG_INFO("Act Machine: found the spark, " << unlocks::getSparks() << " times now");
			}

			void drawSpark(const Act& act, int cameraX, int cameraY)
			{
				if (gSpark.mSecret < 0 || gSpark.mSecret >= (int)act.mSecrets.size() || gSpark.mTicks > 160)
					return;
				const madeact::Secret& secret = act.mSecrets[(size_t)gSpark.mSecret];
				const int x = roundToInt(gSpark.mX) - cameraX;
				const int y = secret.mToY - cameraY;
				if (x < -20 || x > VideoOut::instance().getScreenWidth() + 20 || y < 0 || y > 280)
					return;
				const bool runs = (gSpark.mTicks > 100);
				// Waiting, it breathes. Found, it jumps for joy
				const float hop = runs ? 0.0f : gSpark.mIsFound ? std::fabs(std::sin((float)gSpark.mTicks * 0.11f)) * 20.0f : (gTicks / 24 % 2) ? 1.0f : 0.0f;
				const float alpha = saturate((float)(160 - gSpark.mTicks) / 20.0f);
				const bool facesLeft = runs ? (gSpark.mSide < 0) : (gSpark.mSide > 0);
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				spriteManager.drawCustomSprite(gSparkKeys[runs ? (1 + gSpark.mTicks / 5 % 2) : 0], Vec2i(x, y - roundToInt(hop)), 0, facesLeft ? 0x01 : 0x00, 0x9b18, Color(1.0f, 1.0f, 1.0f, alpha));
				// A glimmer comes through the wall now and then. Who looks closely finds the way in
				if (!gSpark.mIsFound && gTicks % 100 < 12)
				{
					const int size = (gTicks % 100 < 4 || gTicks % 100 >= 8) ? 1 : 2;
					const int glimmerX = x + (gTicks / 100 * 7) % 24 - 12;
					const int glimmerY = y - 14 - (gTicks / 100 * 5) % 12;
					spriteManager.addRectangle(Recti(glimmerX - size * 2, glimmerY, size * 4 + 1, 1), Color(1.0f, 0.8f, 0.5f, 0.9f), 0xa980, SpriteManager::Space::SCREEN, false);
					spriteManager.addRectangle(Recti(glimmerX, glimmerY - size * 2, 1, size * 4 + 1), Color(1.0f, 0.8f, 0.5f, 0.9f), 0xa980, SpriteManager::Space::SCREEN, false);
				}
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
					const int gate = madevisitors::getGate(act, (int)k);		// Once a stone head is gone, the way stays open
					gSecrets[k] = clamp(gSecrets[k] + ((gate == 2 || (isInside && gate == 0)) ? -0.08f : 0.05f), 0.0f, 1.0f);
					// It's dark in there, instead of the sky. Not where the cliff's edge is, that's the way in
					const Recti rect(secret.mFromX + (secret.mIsFromLeft ? 16 : 0) - cameraX, secret.mFromY - cameraY, secret.mToX - secret.mFromX - 16, secret.mToY - secret.mFromY);
					if (secret.mIsCave && rect.x < screenWidth && rect.x + rect.width > 0 && rect.y < 240 && rect.y + rect.height > 0)
						RenderParts::instance().getSpriteManager().addRectangle(rect, Color(0.09f, 0.06f, 0.12f), 0x1fd0, SpriteManager::Space::SCREEN, false);
					// There's a draft: every few seconds, some dust comes out where the wall isn't one
					const int doorX = (secret.mIsFromLeft ? secret.mFromX : secret.mToX) - cameraX;
					const int doorY = secret.mToY - cameraY;
					if (secret.mIsCave && gate == 0 && !isInside && doorX > -40 && doorX < screenWidth + 40 && doorY > 0 && doorY < 260)
					{
						const int time = (gTicks + (int)k * 61) % 210;
						for (int grain = 0; grain < 6; ++grain)
						{
							const int age = time - grain * 7;
							if (age < 0 || age >= 56)
								continue;
							const float way = (float)(age * (9 + grain * 3)) / 14.0f;
							const float light = std::min(1.0f, (float)(56 - age) / 24.0f);
							const int size = ((grain % 2 == 0) ? 3 : 2) - ((age < 34) ? 0 : 1);
							const Recti dust(doorX + roundToInt(secret.mIsFromLeft ? -way : way), doorY - 7 - grain * 3 - age / 9 + roundToInt(std::sin((float)(age + grain * 20) * 0.16f) * 2.0f), size, size);
							SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
							spriteManager.addRectangle(dust, Color(0.62f, 0.52f, 0.42f, light), 0xa980, SpriteManager::Space::SCREEN, false);
							if (size > 1)
								spriteManager.addRectangle(Recti(dust.x, dust.y, size - 1, size - 1), Color(0.96f, 0.92f, 0.82f, light), 0xa980, SpriteManager::Space::SCREEN, false);
						}
					}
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
			gDropped.clear();
			gBackings.clear();
			for (Kind& kind : gKinds)
				kind = Kind();
			for (Cut& cut : gCuts)
				cut.mSource = 0;
			for (Shot& shot : gShots)
				shot.mActive = false;
		}

		int getNumGuests()			{ return (int)gGuests.size() - (int)gDropped.size(); }
		bool isGone(int index)		{ return index >= 0 && index < getNumGuests() && gGuests[index].mGone; }

		void takeAway(int index, bool withExplosion)
		{
			if (index < 0 || index >= getNumGuests() || gGuests[index].mGone)
				return;
			Guest& guest = gGuests[index];
			guest.mGone = true;
			if (withExplosion && guest.mAwake)
				robotnikraid::spawnExplosion(roundToInt(guest.mPosition.x), roundToInt(guest.mPosition.y) - 12);
		}

		bool isReadyToDrop(int kind)
		{
			return kind >= 0 && kind < Act::NUM_GUEST_KINDS && gKinds[kind].mIsReady;
		}

		void drop(int kind, int x, int ground)
		{
			madeact::Guest home;
			home.mX = x;
			home.mY = ground;
			home.mKind = (uint8_t)kind;
			home.mLayer = DROPPED;
			gDropped.push_back(home);
			gGuests.push_back(Guest());
		}

		bool isFlying(int kind)		{ return gKinds[kind].mFlies; }

		int drawFalling(int kind, int x, int y, uint16 queue)
		{
			const uint64 key = gKinds[kind].mKeys[(gTicks / 8) & 1];
			if (key != 0)
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(x, y), 0, 0, queue, Color::WHITE);
			return gKinds[kind].mHeight;
		}

		void removeDropped()
		{
			// They only were on a visit
			for (size_t k = 0; k < gDropped.size() && k < gGuests.size(); ++k)
			{
				const Guest& guest = gGuests[gGuests.size() - 1 - k];
				if (guest.mAwake && !guest.mGone)
					robotnikraid::spawnExplosion(roundToInt(guest.mPosition.x), roundToInt(guest.mPosition.y) - 12);
			}
			gGuests.resize(gGuests.size() - std::min(gDropped.size(), gGuests.size()));
			gDropped.clear();
			for (Shot& shot : gShots)
				shot.mActive = false;
		}

		void restart(const Act& act)
		{
			gSpark.mTicks = gSpark.mIsFound ? 9999 : 0;
			gDropped.clear();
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
			hideSpark(act);
			restart(act);
			prepareWeather(act.mWeather);
			std::string names;
			for (int k = 0; k < Act::NUM_GUEST_KINDS; ++k)
			{
				Kind& kind = gKinds[k];
				const int badnik = act.mGuestKinds[k];
				if (badnik == 0xff || (act.mGuests.empty() && !act.mLayout.empty()))		// Nobody of them is there
					continue;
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
						if (badnik == SPARKLE && i < 4 && bitmap.getHeight() > SPARKLE_WAY)
						{
							// Only as much lightning as there's room for
							const int skipped = (bitmap.getHeight() - SPARKLE_WAY) / 2;
							Bitmap part;
							part.create(bitmap.getWidth(), SPARKLE_WAY, 0);
							for (int y = 0; y < SPARKLE_WAY; ++y)
								memcpy(part.getPixelPointer(0, y), bitmap.getPixelPointer(0, y + skipped), (size_t)bitmap.getWidth() * 4);
							setSprite(kind.mExtras[i], part, Vec2i(origin.x, SPARKLE_WAY / 2));
							return;
						}
						setSprite(kind.mExtras[i], bitmap, origin);
						if (badnik == MADMOLE && i == 0)
						{
							empty = bitmap;
							emptyOrigin = origin;
						}
					});
				}
				if (badnik == MONKEY_DUDE || badnik == SNALE_BLASTER)
					prepareTree();
				if (badnik == ROCKN)
				{
					prepareRock();
					kind.mExtras[Traits::MAX_FRAMES - 1] = gRockKeys[1];
				}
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
			if ((int8)emu().readMemory8(0xfffff711) > 0)
				updateSpark(act);
			if ((int8)emu().readMemory8(0xfffff711) <= 0 || gGuests.size() != act.mGuests.size() + gDropped.size())
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			const Vec2f character((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014));
			const uint8 state = emu().readMemory8(0xffffb005);
			for (size_t k = 0; k < gGuests.size(); ++k)
			{
				const madeact::Guest& home = getHome(act, k);
				if (home.mX < cameraX - 420)
					continue;
				if (home.mX > cameraX + screenWidth + 420)
				{
					if (k < act.mGuests.size())
						k = act.mGuests.size() - 1;			// None of the others either
					continue;
				}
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
					Vec2f threats[MAX_THREATS];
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
				if (guest.mState == 0 && (kind.mWho == FIREWORM || kind.mWho == SANDWORM))
					continue;
				const bool isFalling = ((int16)emu().readMemory16(0xffffb01a) > 0);
				if (kind.mWho == ROCKN)
				{
					// The rock doesn't hurt. Whoever lands on it jumps off again
					const float top = guest.mPosition.y - guest.mAngle - 32.0f;
					if (std::fabs(character.x - guest.mPosition.x) < 26.0f && isFalling && character.y > top - 20.0f && character.y < top + 6.0f)
					{
						robotnikraid::bounceCharacter();
						continue;
					}
					if (guest.mState != 2)
						continue;
				}
				if (kind.mWho == SPIKER && isFalling && std::fabs(character.x - guest.mPosition.x) < 25.0f && character.y > guest.mPosition.y - 60.0f && character.y < guest.mPosition.y - 30.0f)
				{
					// They look bad, but those are springs
					emu().writeMemory8(0xffffb005, 0x02);
					emu().writeMemory16(0xffffb01a, (uint16)(int16)-0x680);
					emu().writeMemory8(0xffffb02a, (emu().readMemory8(0xffffb02a) | 0x02) & ~0x08);
					emu().writeMemory8(0xffffb040, 0);
					guest.mCount = 18;
					playSound(0xb1);
					continue;
				}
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
				else if (kind.mWho == SNALE_BLASTER && guest.mState == 2 && guest.mWait >= 12 && guest.mWait <= 68 && eggrobos::isCharacterAttacking())
				{
					// Its house is hard. That's what it has it for
					if (isFalling)
						robotnikraid::bounceCharacter();
				}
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
					for (int k = 0; k < 4 && kind.mWho == ROCKN; ++k)
					{
						shoot(home.mKind, Traits::MAX_FRAMES - 1, 1, guest.mPosition - Vec2f((float)(12 - k * 8), 34.0f), Vec2f((float)(k * 2 - 3) * 0.8f, (k % 3 == 0) ? -2.0f : -3.5f), 0.21875f, 0);
						for (Shot& shot : gShots)
							shot.mIsHarmless = shot.mIsHarmless || (shot.mKind == home.mKind);		// It has nothing else to throw
					}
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
			drawSpark(act, cameraX, cameraY);
			drawWeather(act.mWeather, cameraX, cameraY);
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const int screenWidth = VideoOut::instance().getScreenWidth();
			gNumCuts = 0;
			for (size_t k = 0; k < gGuests.size() && k < act.mGuests.size() + gDropped.size(); ++k)
			{
				const Guest& guest = gGuests[k];
				if (!guest.mAwake || guest.mGone)
					continue;
				const Kind& kind = gKinds[getHome(act, k).mKind];
				const int x = roundToInt(guest.mPosition.x) - cameraX;
				const int y = roundToInt(guest.mPosition.y) - cameraY;
				if (x < -80 || x > screenWidth + 80 || y < -20 || y > 330)
					continue;
				drawGuest(getHome(act, k), kind, guest, cameraX, cameraY, hasWall(act, getHome(act, k)));
			}
			for (const Shot& shot : gShots)
			{
				const uint64 key = gKinds[shot.mKind].mExtras[shot.mFrame + (gTicks / 4) % shot.mNumFrames];
				if (shot.mActive && gKinds[shot.mKind].mWho == TURBO_SPIKER)
					spriteManager.drawCustomSprite(gKinds[shot.mKind].mExtras[1 + (gTicks / 3) % 2], Vec2i(roundToInt(shot.mPosition.x) - cameraX - 4, roundToInt(shot.mPosition.y) - cameraY + 22), 0, 0, 0x9d07, Color::WHITE);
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
