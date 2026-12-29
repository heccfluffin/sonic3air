/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the fight against Mecha Sonic (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMechaBoss.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/palette/Palette.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace mechaboss
	{
		namespace
		{
			using namespace pranktools;

			// All of it is in the ROM: him (uncompressed, loaded a few patterns at a time), his effects, and the Master Emerald
			const uint32 ART = 0x175a9e;
			const uint32 DPLC = 0x185852;
			const uint32 MAPPINGS = 0x1853aa;
			const uint32 PALETTE = 0x07d850;
			const uint32 GOLD_PALETTE = 0x07dadc;
			const uint32 EFFECTS_ART = 0x17f738;
			const uint32 EFFECTS_MAPPINGS = 0x18561e;
			const uint32 EMERALD_ART = 0x17fcba;
			const uint32 EMERALD_MAPPINGS = 0x07d712;
			const uint32 CLAW_ART = 0x1607d8;			// What Robotnik takes the Master Emerald with, in Hidden Palace
			const uint32 CLAW_MAPPINGS = 0x067116;
			const uint32 CLAW_PALETTE = 0x069e80;

			const int NUM_FRAMES = 22;
			enum Frame { STAND = 0, LEAN = 1, LOW = 2, BALL = 3, UNFOLD = 6, CROUCH = 14, KNEEL = 15, CURLED = 16, RISE = 17, FALL = 18, CHARGE = 19, POWER = 20 };
			const int NUM_EFFECTS = 24;
			enum Effect { DUST = 1, ZAP = 4, JET = 8, ORB = 10, SPARK = 14, SCRAP = 17, RING_SHOT = 21, BIG_ORB = 22 };

			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_EXPLOSION = 0xb4;
			const uint8 SFX_CLANG = 0x96;
			const uint8 SFX_REV = 0xab;
			const uint8 SFX_DASH = 0xb6;
			const uint8 SFX_ROLL = 0x3c;
			const uint8 SFX_BOUNCE = 0x49;
			const uint8 SFX_POWER = 0xa4;
			const uint8 SFX_ZAP = 0x5c;
			const uint8 SFX_GOLD = 0x9f;
			const uint8 SFX_ORB = 0x54;
			const uint8 SFX_STAR = 0x98;
			const uint8 SFX_CRASH = 0x5f;
			const uint8 SFX_CLASH = 0x7b;
			const uint8 SFX_WARNING = 0x63;

			const uint16 QUEUE_EMERALD = 0x9b10;		// Behind the character
			const uint16 QUEUE = 0x9e11;
			const float FEET = 32.0f;					// From his middle down, standing
			const float RADIUS = 24.0f;					// Rolled up
			const float GRAVITY = 0.21875f;				// The game's own
			const int INTRO = 480;						// The song's intro takes eight seconds; that's when it has to begin
			const int SHORT_INTRO = 250;				// Nobody wants to wait each time
			const int BOSS_INTRO = 340;					// With Robotnik's song, it can begin at any time
			const uint8 MUSIC_BOSS = 0x19;
			const float CLAW_ABOVE = 22.0f;				// The emerald
			const float MOBILE_ABOVE = 58.0f;
			const float EMERALD_BOTTOM = 24.0f;			// From its middle
			const float EMERALD_TOP = 22.0f;
			const float BOMBS_APART = 58.0f;
			const int NUM_BOMBS = 7;					// To each side
			const int FIRST_HITS = 6;
			const int SECOND_HITS = 6;

			enum class Move : uint8
			{
				NONE,
				PASSES, RETURNS, DROPS, STARES,								// There he is
				RESTS, HOMING, BOUNCES, DROP_DASH, SPIN_DASH, SLIDES,		// The first part
				KNOCKED, REBOOTS, LEAPS, CHARGES,							// He's not done yet
				THINKS, JETS, ORBS, STAR, DIVES, FALLS, EXHAUSTED,			// The second part
				EXPLODES, GONE
			};

			struct Shot
			{
				enum class What : uint8 { ORB, STAR, WAVE, SCRAP, ZAP };
				What mWhat = What::ORB;
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
				int mKind = 0;
				bool mGone = false;
			};

			struct Mecha
			{
				Move mMove = Move::NONE;
				int mTicks = 0;
				int mStep = 0;				// Within the move
				int mCount = 0;
				int mAge = 0;
				int mSongAge = 0;
				Vec2f mPosition;
				Vec2f mSpeed;
				Vec2f mAim;
				bool mFacingRight = false;
				int mFrame = STAND;
				bool mIsVisible = true;
				bool mIsSuper = false;
				bool mIsSecond = false;		// Part
				int mHits = 0;
				int mMost = 0;
				int mFlash = 0;
				int mClash = 0;				// Frames until the next one
				int mTaken = 0;				// Hits since he sat down
				int mPower = 0;				// Of 100
				int mShownPower = 0;
				int mAttacks = 0;			// Since the last rest
				Move mLast = Move::NONE;
				bool mIsHigh = false;		// The way he comes through the picture
				Vec2f mTrail[6];
				int mTrailLength = 0;
			};

			struct Emerald
			{
				bool mIsThere = false;
				bool mLeaves = false;
				Vec2f mPosition;
				float mSpeed = 0.0f;
				int mShine = 0;
				int mAge = 0;
				enum class Place : uint8 { CLAW, FALLS, LIES };
				Place mPlace = Place::CLAW;
				Vec2f mClaw;				// Where it is, or would be, in the claw
				float mDropX = 0.0f;
				bool mIsWanted = false;
				int mUnwanted = 0;			// Frames since then
			};

			// Robotnik, who brings it
			struct Words
			{
				std::string mText;
				int mAge = 0;
				int mFrames = 0;
			};

			Mecha gMecha;
			Emerald gEmerald;
			Words gWords;
			uint8 gActSong = 0;
			int gRefills = 0;
			std::vector<Shot> gShots;
			uint32 gState = 1;
			bool gIsDuel = false;
			bool gWasSecond = false;			// Got that far already
			int gAttempts = 0;
			int gFrames = 0;					// In the fight, all together
			float gLeft = 0.0f, gRight = 0.0f;
			bool gKeepsSong = false;
			const char* gText = "";
			int gTextAge = 0, gTextFrames = 0;
			int gBanner = 0;					// Frames since it appeared
			float gWhite = 0.0f;
			uint64 gKeys[NUM_FRAMES] = {};
			uint64 gEffects[2][NUM_EFFECTS] = {};		// In both of his colors
			uint64 gEmeraldKeys[2] = {};
			uint64 gSpikeKey = 0;
			enum Claw { CLAW_OPEN, CLAW_OPEN_BACK, CLAW_SHUT, CLAW_SHUT_BACK, CHAIN, NUM_CLAWS };
			uint64 gClawKeys[NUM_CLAWS] = {};
			PaletteBase gPalette;
			bool gIsReady = false;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			int dice(int range)
			{
				gState ^= gState << 13;
				gState ^= gState >> 17;
				gState ^= gState << 5;
				return (range <= 0) ? 0 : (int)((gState >> 4) % (uint32)range);
			}

			Vec2f getCharacter()  { return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			bool isAlive()  { const uint8 state = emu().readMemory8(0xffffb005); return state == 0x02 || state == 0x04; }
			bool isMighty()  { return (emu().readMemory8(0xffffb02b) & 0x02) != 0 || emu().readMemory8(0xfffffe19) != 0; }		// Invincible, or super
			float getGround(float x)  { return (float)madezone::getGround(roundToInt(clamp(x, gLeft, gRight))); }
			float getMiddle()  { return (gLeft + gRight) * 0.5f; }
			bool isDesperate()  { return gMecha.mHits <= 2; }
			bool isAngry()  { return gMecha.mHits * 2 <= gMecha.mMost; }

			void tell(const char* text, int frames = 130)
			{
				gText = text;
				gTextAge = 0;
				gTextFrames = frames;
			}

			void say(const char* text, int frames = 130)
			{
				gWords.mText = text;
				gWords.mAge = 0;
				gWords.mFrames = frames;
			}

			// ----- Pictures -----

			void setPicture(uint64 key, Bitmap& bitmap, const Vec2i& origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap().swap(bitmap);
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			uint32 convert(uint16 md)
			{
				static const uint8 LEVELS[8] = { 0x00, 0x24, 0x49, 0x6d, 0x92, 0xb6, 0xdb, 0xff };
				return 0xff000000 | ((uint32)LEVELS[(md >> 9) & 7] << 16) | ((uint32)LEVELS[(md >> 5) & 7] << 8) | (uint32)LEVELS[(md >> 1) & 7];
			}

			// Lines: his colors, white from a hit, gold, bright gold
			void preparePalette()
			{
				if (gIsReady)
					return;
				gIsReady = true;
				uint32 colors[64] = { 0 };
				for (int k = 1; k < 16; ++k)
				{
					colors[k] = colors[16 + k] = convert(emu().readMemory16(PALETTE + k * 2));
					colors[32 + k] = colors[48 + k] = convert(emu().readMemory16(GOLD_PALETTE + k * 2));
				}
				static const uint8 BODY[5] = { 8, 9, 10, 11, 12 };
				static const uint16 WHITE[5] = { 0x0eee, 0x0eee, 0x0ecc, 0x0eaa, 0x0866 };
				static const uint16 BRIGHT[5] = { 0x0eee, 0x0aee, 0x06ee, 0x02ae, 0x026c };
				for (int k = 0; k < 5; ++k)
				{
					colors[16 + BODY[k]] = convert(WHITE[k]);
					colors[48 + BODY[k]] = convert(BRIGHT[k]);
				}
				gPalette.initPalette(0x6d656368u, 64, BitFlagSet<PaletteBase::Properties>(), "n3ds_mechaboss");
				gPalette.writeRawColors(colors, 64);
			}

			// One of the spikes on his back, made of gold by now. It points to the right
			void makeSpike()
			{
				static const char* const ROWS[9] =
				{
					"oooo..................",
					"obgyoooo..............",
					"obgyywygoooo..........",
					"obgyywwwwyyygoooo.....",
					"obgyyywwwwwwwwyyygggoo",
					"obgggyyyyyggggoooo....",
					"obbgggggoooo..........",
					"obbboooo..............",
					"oooo.................."
				};
				Bitmap bitmap;
				bitmap.create(22, 9, 0);
				for (int y = 0; y < 9; ++y)
				{
					for (int x = 0; x < 22; ++x)
					{
						const char c = ROWS[y][x];
						if (c != '.')
							bitmap.setPixel(x, y, (c == 'o') ? 0xff00204a : (c == 'b') ? 0xff0058a8 : (c == 'g') ? 0xff10a0f0 : (c == 'y') ? 0xff50e0ff : 0xfff0ffff);		// 0xAABBGGRR
					}
				}
				gSpikeKey = rmx::getMurmur2_64(String("n3ds_mechaboss_spike"));
				setPicture(gSpikeKey, bitmap, Vec2i(9, 4));
			}

			void preparePictures()
			{
				preparePalette();
				SpriteCollection& collection = SpriteCollection::instance();
				for (int k = 0; k < NUM_FRAMES; ++k)
				{
					if (gKeys[k] == 0 || !collection.hasSprite(gKeys[k]))
						gKeys[k] = eggrobos::createDplcSprite(ART, DPLC, MAPPINGS, k);
				}
				if (gEmeraldKeys[0] != 0 && collection.hasSprite(gEmeraldKeys[0]))
					return;
				makeSpike();
				using namespace romsprites;
				static uint8 frames[NUM_EFFECTS];
				for (int k = 0; k < NUM_EFFECTS; ++k)
					frames[k] = (uint8)k;
				for (int gold = 0; gold < 2; ++gold)
				{
					const RomSprite effects { { { ArtLoad::Type::KOSINSKI_MODULED, EFFECTS_ART, 0x8380 } }, (gold == 1) ? GOLD_PALETTE : PALETTE, { { EFFECTS_MAPPINGS, 0xa41c, 0, 0, 0, 0x200 } } };
					drawFrames(effects, frames, NUM_EFFECTS, [gold](int index, Bitmap& bitmap, const Vec2i& origin)
					{
						gEffects[gold][index] = rmx::getMurmur2_64(String(0, "n3ds_mechaboss_%d_%d", gold, index));
						setPicture(gEffects[gold][index], bitmap, origin);
					});
				}
				const RomSprite emerald { { { ArtLoad::Type::KOSINSKI_MODULED, EMERALD_ART, 0xa5c0 } }, PALETTE, { { EMERALD_MAPPINGS, 0x852e, 0, 0, 0, 0x300 } } };
				static const uint8 EMERALD_FRAMES[1] = { 2 };		// Without its stand
				drawFrames(emerald, EMERALD_FRAMES, 1, [](int, Bitmap& bitmap, const Vec2i& origin)
				{
					// The game changes some of the colors for it, and lets it glow by turns
					for (int glow = 1; glow >= 0; --glow)
					{
						Bitmap colored = bitmap;
						for (int k = 0; k < colored.getPixelCount(); ++k)
						{
							uint32& pixel = colored.getData()[k];
							if ((pixel >> 24) < 0x80)
								continue;
							const int red = pixel & 0xff, green = (pixel >> 8) & 0xff, blue = (pixel >> 16) & 0xff;
							const int light = (red * 3 + green * 5 + blue * 2) / 10;
							const int level = (light >= 200) ? 4 : (light >= 130) ? 3 : (light >= 85) ? 2 : (light >= 40) ? 1 : 0;
							static const uint32 GREENS[2][5] = { { 0xff183008, 0xff206020, 0xff38a028, 0xff70e060, 0xfff0fff0 }, { 0xff286018, 0xff40a040, 0xff68e058, 0xffb0ffa0, 0xffffffff } };
							pixel = GREENS[glow][level];
						}
						gEmeraldKeys[glow] = rmx::getMurmur2_64(String(0, "n3ds_mechaboss_emerald_%d", glow));
						setPicture(gEmeraldKeys[glow], colored, origin);
					}
				});
				const RomSprite claw { { { ArtLoad::Type::KOSINSKI_MODULED, CLAW_ART, 0x94e0 } }, CLAW_PALETTE, { { CLAW_MAPPINGS, 0x04a7, 0, 0, 0, 0x300 } } };
				drawFrames(claw, frames, NUM_CLAWS, [](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					gClawKeys[index] = rmx::getMurmur2_64(String(0, "n3ds_mechaboss_claw_%d", index));
					setPicture(gClawKeys[index], bitmap, origin);
				});
			}

			Vec2i toScreen(float x, float y)  { return Vec2i(roundToInt(x) - (int)emu().readMemory16(0xffffee80), roundToInt(y) - (int)(int16)emu().readMemory16(0xffffee84)); }

			void drawEffect(int effect, float x, float y, uint16 queue, bool flip = false, bool gold = false, const Color& color = Color::WHITE, float angle = 0.0f, float scale = 1.0f)
			{
				const uint64 key = gEffects[gold ? 1 : 0][effect];
				if (key != 0)
					RenderParts::instance().getSpriteManager().drawCustomSprite(key, toScreen(x, y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
			}

			// ----- What flies around -----

			Shot* shoot(Shot::What what, const Vec2f& position, const Vec2f& speed, int kind = 0)
			{
				if (gShots.size() >= 40)
					return nullptr;
				Shot shot;
				shot.mWhat = what;
				shot.mPosition = position;
				shot.mSpeed = speed;
				shot.mKind = kind;
				gShots.push_back(shot);
				return &gShots.back();
			}

			bool hurt(float fromX)
			{
				if (isUntouchable() || !isAlive() || emu().readMemory8(0xffffb005) != 0x02)
					return false;
				robotnikraid::hurtCharacter(fromX > getCharacter().x);
				static const char* const LINES[4] = { "HIT CONFIRMED", "TARGET DAMAGED", "ORGANIC ERROR", "TOO SLOW" };
				if (gTextFrames < 20)
					tell(LINES[dice(4)], 80);
				return true;
			}

			void updateShots()
			{
				const Vec2f character = getCharacter();
				const bool canHurt = (gMecha.mMove != Move::EXPLODES && gMecha.mMove != Move::KNOCKED);
				for (Shot& shot : gShots)
				{
					++shot.mAge;
					shot.mPosition += shot.mSpeed;
					float reach = 0.0f;
					switch (shot.mWhat)
					{
						case Shot::What::ORB:
							reach = 17.0f;
							shot.mGone = (shot.mAge > 240);
							if (shot.mPosition.y > getGround(shot.mPosition.x) - 6.0f)
							{
								shot.mGone = true;
								for (int k = 0; k < 4; ++k)
									shoot(Shot::What::ZAP, shot.mPosition, Vec2f((float)k * 0.9f - 1.35f, -1.6f - (float)(k & 1)));
								playSound(SFX_CRASH);
							}
							break;
						case Shot::What::STAR:
							reach = 14.0f;
							shot.mGone = (shot.mAge > 200 || shot.mPosition.y > getGround(shot.mPosition.x) - 7.0f);
							if (shot.mGone && shot.mPosition.x > gLeft && shot.mPosition.x < gRight)
								shoot(Shot::What::ZAP, shot.mPosition, Vec2f(0.0f, -1.5f));
							break;
						case Shot::What::WAVE:
							reach = 18.0f;
							shot.mPosition.y = getGround(shot.mPosition.x) - 14.0f;
							shot.mGone = (shot.mAge > 150);
							break;
						case Shot::What::SCRAP:
							shot.mSpeed.y += GRAVITY;
							shot.mGone = (shot.mAge > 130);
							break;
						case Shot::What::ZAP:
							shot.mSpeed.y += 0.1f;
							shot.mGone = (shot.mAge > 22);
							break;
					}
					if (shot.mPosition.x < gLeft - 90.0f || shot.mPosition.x > gRight + 90.0f)
						shot.mGone = true;
					if (reach > 0.0f && canHurt && !shot.mGone && std::fabs(character.x - shot.mPosition.x) < reach && std::fabs(character.y - shot.mPosition.y) < reach + 7.0f && !isMighty())
						hurt(shot.mPosition.x);
				}
				gShots.erase(std::remove_if(gShots.begin(), gShots.end(), [](const Shot& shot) { return shot.mGone; }), gShots.end());
			}

			// ----- Him -----

			void enter(Move move)
			{
				gMecha.mMove = move;
				gMecha.mTicks = 0;
				gMecha.mStep = 0;
				gMecha.mCount = 0;
			}

			void nextStep()
			{
				++gMecha.mStep;
				gMecha.mTicks = 0;
			}

			void lookAtCharacter()  { gMecha.mFacingRight = (getCharacter().x > gMecha.mPosition.x); }
			void spin(int speed = 2)  { gMecha.mFrame = BALL + (gMecha.mAge / speed) % 3; }
			bool isBall()  { return (gMecha.mFrame >= BALL && gMecha.mFrame < UNFOLD); }

			// Falls until there's ground. "isRolled": then his middle is lower there
			bool fallDown(bool isRolled)
			{
				Mecha& mecha = gMecha;
				mecha.mSpeed.y = std::min(mecha.mSpeed.y + GRAVITY, 12.0f);
				mecha.mPosition += mecha.mSpeed;
				const float floor = getGround(mecha.mPosition.x) - (isRolled ? RADIUS : FEET);
				if (mecha.mPosition.y < floor || mecha.mSpeed.y < 0.0f)
					return false;
				mecha.mPosition.y = floor;
				mecha.mSpeed.y = 0.0f;
				return true;
			}

			// Stays within the picture; true if that was needed
			bool keepInside(float margin = 30.0f)
			{
				const float x = clamp(gMecha.mPosition.x, gLeft + margin, gRight - margin);
				const bool wasOutside = (x != gMecha.mPosition.x);
				gMecha.mPosition.x = x;
				return wasOutside;
			}

			void flyTo(const Vec2f& goal, float fastest, float acceleration = 0.4f)
			{
				Mecha& mecha = gMecha;
				const Vec2f wanted(clamp((goal.x - mecha.mPosition.x) * 0.12f, -fastest, fastest), clamp((goal.y - mecha.mPosition.y) * 0.12f, -fastest, fastest));
				mecha.mSpeed.x += clamp(wanted.x - mecha.mSpeed.x, -acceleration, acceleration);
				mecha.mSpeed.y += clamp(wanted.y - mecha.mSpeed.y, -acceleration, acceleration);
				mecha.mPosition += mecha.mSpeed;
			}

			void makeDust(float strength = 1.0f)
			{
				// Behind him, on the ground
				const float side = gMecha.mFacingRight ? -1.0f : 1.0f;
				if (gMecha.mAge % 3 == 0)
					shoot(Shot::What::ZAP, Vec2f(gMecha.mPosition.x + side * 20.0f, getGround(gMecha.mPosition.x) - 5.0f), Vec2f(side * (1.0f + 1.5f * strength), -1.0f - 0.5f * (float)dice(3)), 1);
			}

			void startSong()
			{
				gKeepsSong = true;
				gMecha.mSongAge = 0;
				AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);		// The act's song: the game wouldn't start it again while it plays
				musiclock::onStop(0);
				musiclock::keepSong(AudioOut::instance().prepareMechaMusic());
				changeMusic(gActSong);		// This one takes its place
			}

			// Until he turns gold, it's just one of Robotnik's machines
			void startBossSong()
			{
				gKeepsSong = false;
				gMecha.mSongAge = 0;
				musiclock::nextFrame();
				changeMusic(MUSIC_BOSS);
			}

			void stopSong(float seconds)
			{
				gKeepsSong = false;
				musiclock::nextFrame();
				AudioOut::instance().fadeOutChannel(0, seconds);
			}

			void chooseFirstMove()
			{
				static const Move MOVES[5] = { Move::HOMING, Move::SPIN_DASH, Move::BOUNCES, Move::DROP_DASH, Move::SLIDES };
				Move move = Move::SPIN_DASH;
				if (gMecha.mLast != Move::NONE)
				{
					do
						move = MOVES[dice(5)];
					while (move == gMecha.mLast);
				}
				gMecha.mLast = move;
				lookAtCharacter();
				enter(move);
			}

			void rest()
			{
				gMecha.mSpeed = Vec2f(0.0f, 0.0f);
				gMecha.mFrame = STAND;
				gMecha.mPosition.y = getGround(gMecha.mPosition.x) - FEET;		// Rolled up, his middle was lower
				lookAtCharacter();
				enter(Move::RESTS);
			}

			// Where his middle is while he stands on it
			Vec2f getOntoEmerald()  { return gEmerald.mPosition - Vec2f(0.0f, EMERALD_TOP + FEET); }

			void chooseSuperMove()
			{
				Mecha& mecha = gMecha;
				const int most = isDesperate() ? 4 : 3;
				if (mecha.mAttacks >= most)
				{
					mecha.mPower = 0;
					mecha.mIsSuper = false;
					mecha.mSpeed = Vec2f(0.0f, -1.5f);
					tell("POWER: 0%", 120);
					playSound(SFX_CLANG);
					enter(Move::FALLS);
					return;
				}
				++mecha.mAttacks;
				mecha.mPower = 100 - mecha.mAttacks * 100 / (most + 1);
				static const Move MOVES[4] = { Move::JETS, Move::ORBS, Move::STAR, Move::DIVES };
				Move move = Move::JETS;
				if (mecha.mLast != Move::NONE)
				{
					do
						move = MOVES[dice(4)];
					while (move == mecha.mLast);
				}
				mecha.mLast = move;
				enter(move);
			}

			void think()  { enter(Move::THINKS); }

			void turnGold()
			{
				Mecha& mecha = gMecha;
				mecha.mIsSuper = true;
				mecha.mPower = 100;
				mecha.mAttacks = 0;
				mecha.mTaken = 0;
				playSound(SFX_GOLD);
				for (int k = 0; k < 14; ++k)
				{
					const float angle = (float)k * 0.4488f;
					shoot(Shot::What::ZAP, mecha.mPosition, Vec2f(std::cos(angle) * 4.0f, std::sin(angle) * 4.0f));
				}
			}

			void explodeSomewhere(int range)
			{
				robotnikraid::spawnExplosion(roundToInt(gMecha.mPosition.x) + dice(range) - range / 2, roundToInt(gMecha.mPosition.y) + dice(range) - range / 2);
				playSound(SFX_EXPLOSION);
			}

			void showBanner()
			{
				gBanner = 1;
				gWhite = 0.7f;
			}

			void updateMove()
			{
				Mecha& mecha = gMecha;
				const Vec2f character = getCharacter();
				const int ticks = ++mecha.mTicks;
				const float side = mecha.mFacingRight ? 1.0f : -1.0f;
				switch (mecha.mMove)
				{
					// ----- There he is -----

					case Move::PASSES:
					{
						// Right through the picture and gone
						const int WAITS = 46;
						if (ticks == 6 || ticks == 26)
							playSound(SFX_WARNING);
						if (ticks == 8)
							tell("SCANNING...", 90);
						if (ticks == WAITS)
							playSound(SFX_DASH);
						if (ticks < WAITS)
							break;
						mecha.mIsVisible = true;
						mecha.mFrame = LOW;
						mecha.mFacingRight = false;
						mecha.mPosition.x -= 9.0f;
						mecha.mPosition.y = getGround(mecha.mPosition.x) - FEET;
						makeDust();
						if (mecha.mPosition.x < gLeft - 60.0f)
							enter(Move::RETURNS);
						break;
					}

					case Move::RETURNS:
					{
						const int WAITS = 26;
						if (ticks < WAITS)
							break;
						if (ticks == WAITS)
							playSound(SFX_ROLL);
						mecha.mFacingRight = true;
						mecha.mPosition.x += 4.5f;
						mecha.mPosition.y = getGround(getMiddle()) - 118.0f + std::sin((float)ticks * 0.05f) * 5.0f;
						spin();
						if (mecha.mPosition.x >= gRight - 90.0f)
						{
							mecha.mSpeed = Vec2f(0.0f, 0.0f);
							enter(Move::DROPS);
						}
						break;
					}

					case Move::DROPS:
						if (mecha.mStep == 2)
							break;		// See below
						if (mecha.mStep == 0)
						{
							mecha.mFrame = UNFOLD + std::min(ticks / 6, 4);
							if (ticks > 14 && fallDown(false))
							{
								playSound(SFX_CLANG);
								robotnikraid::spawnExplosion(roundToInt(mecha.mPosition.x), roundToInt(mecha.mPosition.y + 26.0f));
								nextStep();
							}
							break;
						}
						mecha.mFrame = (ticks < 10) ? KNEEL : (ticks < 20) ? CROUCH : STAND;
						if (ticks > 26)
						{
							lookAtCharacter();
							if (gWasSecond)
								enter(Move::REBOOTS);
							else
								enter(Move::STARES);
						}
						break;

					case Move::STARES:
					{
						lookAtCharacter();
						const int until = ((gAttempts > 1) ? SHORT_INTRO : gIsDuel ? BOSS_INTRO : INTRO) - mecha.mSongAge;
						const uint8 who = emu().readMemory8(0xffffb038);
						if (ticks == 4)
							tell((who == 1) ? "TARGET: MILES PROWER" : (who == 2) ? "TARGET: KNUCKLES" : "TARGET: SONIC", 110);
						if (until < 90 && until > 0)
						{
							// Here it comes
							mecha.mFrame = CHARGE;
							if (until % 9 == 0)
								shoot(Shot::What::ZAP, mecha.mPosition + Vec2f((float)(dice(40) - 20), (float)(dice(50) - 25)), Vec2f((float)(dice(3) - 1), -1.0f));
							if (until % 30 == 0)
								playSound(SFX_ZAP);
							if (until == 80)
								tell("COPY > ORIGINAL", 90);
						}
						if (until <= 0)
						{
							showBanner();
							chooseFirstMove();
						}
						break;
					}

					// ----- The first part -----

					case Move::RESTS:
					{
						// The time to get him
						mecha.mFrame = STAND;
						if (ticks % 24 == 0)
							lookAtCharacter();
						const int length = (isAngry() ? 42 : 66) - ((mecha.mTaken > 0) ? 26 : 0);
						if (ticks > length)
						{
							mecha.mTaken = 0;
							chooseFirstMove();
						}
						break;
					}

					case Move::HOMING:
						if (mecha.mStep == 0)
						{
							mecha.mFrame = CROUCH;
							if (ticks > 16)
							{
								playSound(SFX_ROLL);
								mecha.mSpeed = Vec2f((character.x > mecha.mPosition.x) ? 1.6f : -1.6f, -7.2f);
								nextStep();
							}
						}
						else if (mecha.mStep == 1)
						{
							spin();
							fallDown(true);
							keepInside();
							if (mecha.mSpeed.y >= 0.0f)
							{
								playSound(SFX_REV);
								nextStep();
							}
						}
						else if (mecha.mStep == 2)
						{
							// He takes aim, and that's the place to get away from
							spin(1);
							mecha.mPosition.y += std::sin((float)ticks * 1.6f) * 0.8f;
							if (ticks == 10)
								mecha.mAim = character;
							if (ticks > (isAngry() ? 22 : 30))
							{
								Vec2f way = mecha.mAim - mecha.mPosition;
								way.y = std::max(way.y, 40.0f);
								const float length = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
								mecha.mSpeed = way * (8.0f / length);
								playSound(SFX_DASH);
								nextStep();
							}
						}
						else
						{
							spin();
							mecha.mPosition += mecha.mSpeed;
							const float floor = getGround(mecha.mPosition.x) - RADIUS;
							const bool isDown = (mecha.mPosition.y >= floor);
							if (isDown)
								mecha.mPosition.y = floor;
							if (keepInside() || (isDown && std::fabs(mecha.mSpeed.x) < 1.0f))
							{
								mecha.mSpeed = Vec2f((mecha.mSpeed.x > 0.0f) ? -1.5f : 1.5f, -3.5f);
								playSound(SFX_CLANG);
								enter(Move::DROPS);
								mecha.mStep = 2;		// Unrolls on the way down
							}
							else if (isDown)
							{
								mecha.mSpeed.y = 0.0f;
								mecha.mSpeed.x *= 0.965f;
								makeDust();
							}
						}
						break;

					case Move::BOUNCES:
						if (mecha.mStep == 0)
						{
							mecha.mFrame = CROUCH;
							if (ticks > 14)
							{
								// All the way to the other side, in three jumps
								const float to = (mecha.mPosition.x > getMiddle()) ? (gLeft + 40.0f) : (gRight - 40.0f);
								mecha.mSpeed = Vec2f((to - mecha.mPosition.x) / 176.0f, -6.4f);
								playSound(SFX_ROLL);
								nextStep();
							}
							break;
						}
						spin();
						keepInside();
						if (fallDown(true))
						{
							++mecha.mCount;
							if (mecha.mCount >= (isAngry() ? 4 : 3))
							{
								playSound(SFX_CLANG);
								rest();
							}
							else
							{
								playSound(SFX_BOUNCE);
								mecha.mSpeed.y = isAngry() ? -5.6f : -6.4f;
								if (isAngry())
									mecha.mSpeed.x = clamp((character.x - mecha.mPosition.x) / 50.0f, -3.4f, 3.4f);		// Now he jumps after the character
							}
						}
						break;

					case Move::DROP_DASH:
						if (mecha.mStep == 0)
						{
							mecha.mFrame = CROUCH;
							if (ticks > 14)
							{
								const float to = getMiddle() + ((character.x > getMiddle()) ? -90.0f : 90.0f);
								mecha.mSpeed = Vec2f((to - mecha.mPosition.x) / 62.0f, -6.8f);
								playSound(SFX_ROLL);
								nextStep();
							}
						}
						else if (mecha.mStep == 1)
						{
							spin();
							if (fallDown(true))
							{
								playSound(SFX_CLANG);
								playSound(SFX_REV);
								mecha.mSpeed.x = 0.0f;
								mecha.mFacingRight = (character.x > mecha.mPosition.x);
								nextStep();
							}
						}
						else if (mecha.mStep == 2)
						{
							spin(1);
							makeDust();
							if (ticks > (isAngry() ? 18 : 28))
							{
								playSound(SFX_DASH);
								mecha.mSpeed.x = side * 7.2f;
								nextStep();
							}
						}
						else
						{
							spin();
							makeDust();
							mecha.mPosition.x += mecha.mSpeed.x;
							mecha.mPosition.y = getGround(mecha.mPosition.x) - RADIUS;
							if (keepInside())
							{
								if (isAngry() && mecha.mCount == 0)
								{
									++mecha.mCount;			// And back again
									mecha.mFacingRight = !mecha.mFacingRight;
									playSound(SFX_REV);
									mecha.mStep = 2;
									mecha.mTicks = 0;
									break;
								}
								mecha.mSpeed = Vec2f((mecha.mSpeed.x > 0.0f) ? -1.2f : 1.2f, -4.0f);
								enter(Move::DROPS);
								mecha.mStep = 2;
							}
						}
						break;

					case Move::SPIN_DASH:
						if (mecha.mStep == 0)
						{
							lookAtCharacter();
							mecha.mFrame = (ticks < 8) ? CROUCH : KNEEL;
							if (ticks > 22)
								nextStep();
						}
						else if (mecha.mStep == 1)
						{
							spin(1);
							mecha.mPosition.y = getGround(mecha.mPosition.x) - RADIUS;
							makeDust(1.5f);
							if (ticks % 12 == 1)
								playSound(SFX_REV);
							if (ticks > (isAngry() ? 25 : 37))
							{
								mecha.mFacingRight = (character.x > mecha.mPosition.x);
								mecha.mSpeed = Vec2f(mecha.mFacingRight ? 9.0f : -9.0f, 0.0f);
								playSound(SFX_DASH);
								nextStep();
							}
						}
						else
						{
							spin();
							makeDust();
							mecha.mPosition.x += mecha.mSpeed.x;
							mecha.mPosition.y = getGround(mecha.mPosition.x) - RADIUS;
							if (keepInside())
							{
								playSound(SFX_CLANG);
								mecha.mSpeed = Vec2f((mecha.mSpeed.x > 0.0f) ? -1.8f : 1.8f, -5.6f);
								enter(Move::DROPS);
								mecha.mStep = 2;
							}
						}
						break;

					case Move::SLIDES:
						if (mecha.mStep == 0)
						{
							// On his feet: whoever jumps on his head gets him
							lookAtCharacter();
							mecha.mFrame = LEAN;
							makeDust();
							if (ticks % 10 == 1)
								playSound(SFX_ROLL);
							if (ticks > (isAngry() ? 34 : 46))
							{
								mecha.mSpeed = Vec2f(side * 8.0f, 0.0f);
								playSound(SFX_DASH);
								nextStep();
							}
							break;
						}
						mecha.mFrame = LOW;
						makeDust();
						mecha.mSpeed.x -= side * 0.03f;
						mecha.mPosition.x += mecha.mSpeed.x;
						mecha.mPosition.y = getGround(mecha.mPosition.x) - FEET;
						if (keepInside())
						{
							if (isAngry() && mecha.mCount == 0)
							{
								++mecha.mCount;
								mecha.mFacingRight = !mecha.mFacingRight;
								mecha.mStep = 0;
								mecha.mTicks = 14;
								playSound(SFX_CLANG);
								break;
							}
							playSound(SFX_CLANG);
							rest();
						}
						break;

					// ----- He's not done yet -----

					case Move::KNOCKED:
						mecha.mFrame = (mecha.mStep == 0) ? FALL : KNEEL;
						if (mecha.mStep == 0)
						{
							if (fallDown(false))
							{
								playSound(SFX_CLANG);
								nextStep();
							}
							keepInside(50.0f);
						}
						if (mecha.mStep == 0 || ticks < 70)
						{
							if (mecha.mAge % 9 == 0)
								explodeSomewhere(60);
						}
						else if (ticks == 90)
						{
							tell("SYSTEM FAILURE", 110);
						}
						if (mecha.mStep == 1 && ticks > 210)
							enter(Move::REBOOTS);
						break;

					case Move::REBOOTS:
					{
						// From here on, the song's intro runs again; at its end he's golden
						if (ticks == 1)
						{
							mecha.mIsSecond = true;
							mecha.mMost = mecha.mHits = SECOND_HITS;
							mecha.mLast = Move::NONE;
							gBanner = 0;
							gWasSecond = true;
							startSong();
							tell("REBOOTING...", 90);
							gEmerald = Emerald();
							gEmerald.mIsThere = true;
							gEmerald.mPosition = gEmerald.mClaw = Vec2f(getMiddle() + 130.0f, getGround(getMiddle()) - 300.0f);
							gRefills = 0;
						}
						mecha.mFrame = (ticks < 50) ? KNEEL : (ticks < 62) ? CROUCH : STAND;
						if (ticks % 14 == 0 && ticks < 60)
							shoot(Shot::What::ZAP, mecha.mPosition + Vec2f((float)(dice(30) - 15), 8.0f), Vec2f((float)(dice(3) - 1), -1.5f));
						if (ticks == 40)
							say("Hold on, Mecha! I brought you a SNACK!", 130);
						if (ticks == 80)
						{
							tell("ENERGY SOURCE FOUND", 110);
							playSound(SFX_WARNING);
						}
						if (ticks > 62)
							mecha.mFacingRight = (gEmerald.mPosition.x > mecha.mPosition.x);
						if (ticks > 110 && gEmerald.mPlace == Emerald::Place::LIES)
							enter(Move::LEAPS);
						break;
					}

					case Move::LEAPS:
						// Onto the emerald, in one jump
						if (ticks == 1)
						{
							mecha.mFacingRight = (gEmerald.mPosition.x > mecha.mPosition.x);
							mecha.mSpeed = Vec2f(0.0f, 0.0f);
						}
						if (ticks < 12)
						{
							mecha.mFrame = CROUCH;
							break;
						}
						if (ticks == 12)
						{
							const float LASTS = 42.0f;
							const Vec2f way = getOntoEmerald() - mecha.mPosition;
							mecha.mSpeed = Vec2f(way.x / LASTS, way.y / LASTS - GRAVITY * LASTS * 0.5f);
							playSound(SFX_ROLL);
						}
						mecha.mSpeed.y += GRAVITY;
						mecha.mPosition += mecha.mSpeed;
						mecha.mFrame = (mecha.mSpeed.y < 0.0f) ? RISE : FALL;
						if (mecha.mSpeed.y > 0.0f && mecha.mPosition.y >= getOntoEmerald().y)
						{
							mecha.mSpeed = Vec2f(0.0f, 0.0f);
							mecha.mPosition = getOntoEmerald();
							playSound(SFX_CLANG);
							enter(Move::CHARGES);
						}
						break;

					case Move::CHARGES:
					{
						const bool isFirst = (gBanner == 0);
						const int until = isFirst ? (((gAttempts > 1 && gWasSecond && mecha.mAge < 700) ? 330 : INTRO) - mecha.mSongAge) : (80 - ticks);
						mecha.mPosition = getOntoEmerald();
						mecha.mFrame = (ticks < 8) ? CROUCH : (POWER + ((ticks / 4) & 1));
						gEmerald.mShine = 4;
						if (ticks % 6 == 2)
							shoot(Shot::What::ZAP, gEmerald.mPosition + Vec2f((float)(dice(44) - 22), (float)(dice(16) - 8)), Vec2f(0.0f, -3.4f));		// Out of it, and up into him
						if (ticks % 10 == 1)
							playSound(SFX_POWER);
						if (ticks % 5 == 0)
						{
							// From all around into him
							const float angle = (float)dice(628) * 0.01f;
							const Vec2f way(std::cos(angle), std::sin(angle));
							shoot(Shot::What::ZAP, mecha.mPosition + way * 60.0f, way * -2.6f);
						}
						if (ticks == 20)
							tell("CHARGING...", 90);
						mecha.mPower = isFirst ? clamp(100 - until * 100 / 200, 0, 100) : clamp(ticks * 100 / 80, 0, 100);
						if (until > 0)
							break;
						turnGold();
						if (isFirst)
						{
							showBanner();
							tell("POWER: UNLIMITED", 120);
							say("HOHOHO! Eat EMERALD, hedgehog!", 120);
						}
						else
						{
							// A greeting for everyone who's too close
							playSound(SFX_STAR);
							for (int k = 0; k < 8; ++k)
								shoot(Shot::What::STAR, mecha.mPosition, Vec2f(std::cos((float)k * 0.7854f + 0.39f), std::sin((float)k * 0.7854f + 0.39f)) * 2.4f);
						}
						think();
						break;
					}

					// ----- The second part -----

					case Move::THINKS:
					{
						const float goal = getMiddle() + ((mecha.mAttacks & 1) ? 70.0f : -70.0f);
						flyTo(Vec2f(goal, getGround(goal) - 132.0f + std::sin((float)mecha.mAge * 0.09f) * 6.0f), 4.0f);
						lookAtCharacter();
						mecha.mFrame = CHARGE;
						if (ticks > (isDesperate() ? 18 : 30))
							chooseSuperMove();
						break;
					}

					case Move::JETS:
					{
						// Out of the picture, and then through it at the height where the character was
						const int PASSES = isDesperate() ? 4 : 3;
						if (mecha.mStep == 0)
						{
							mecha.mFrame = LOW;
							if (ticks == 1)
							{
								mecha.mFacingRight = (mecha.mPosition.x > getMiddle());
								mecha.mSpeed = Vec2f(0.0f, 0.0f);
								playSound(SFX_DASH);
							}
							mecha.mSpeed.x += (mecha.mFacingRight ? 0.5f : -0.5f);
							mecha.mPosition += mecha.mSpeed;
							if (mecha.mPosition.x < gLeft - 70.0f || mecha.mPosition.x > gRight + 70.0f)
								nextStep();
						}
						else if (mecha.mStep == 1)
						{
							// Low: to jump over. High: with bombs, one of them for exactly where the character is. So nobody can just stand there
							const int WARNS = isDesperate() ? 34 : 44;
							const int LOCKS = WARNS - 20;
							if (ticks == 1)
							{
								mecha.mIsVisible = false;
								mecha.mFacingRight = (mecha.mPosition.x < getMiddle());
								mecha.mIsHigh = (mecha.mCount > 0 && !mecha.mIsHigh && dice(100) < 65);
								playSound(SFX_WARNING);
							}
							if (ticks <= LOCKS)
							{
								mecha.mAim.x = character.x;
								mecha.mAim.y = getGround(character.x) - (mecha.mIsHigh ? 96.0f : 26.0f);
							}
							if (ticks > WARNS)
							{
								mecha.mIsVisible = true;
								mecha.mPosition = Vec2f(mecha.mFacingRight ? (gLeft - 60.0f) : (gRight + 60.0f), mecha.mAim.y);
								playSound(SFX_DASH);
								nextStep();
							}
						}
						else
						{
							mecha.mFrame = LOW;
							const float before = mecha.mPosition.x;
							mecha.mPosition.x += side * 11.5f;
							if (mecha.mIsHigh)
							{
								for (int k = -NUM_BOMBS; k <= NUM_BOMBS; ++k)
								{
									const float x = mecha.mAim.x + (float)k * BOMBS_APART;
									if (x > gLeft && x < gRight && (before - x) * (mecha.mPosition.x - x) <= 0.0f && before != x)
									{
										shoot(Shot::What::ORB, Vec2f(x, mecha.mPosition.y + 12.0f), Vec2f(0.0f, 3.2f));
										playSound(SFX_ORB);
									}
								}
							}
							if (mecha.mPosition.x < gLeft - 70.0f || mecha.mPosition.x > gRight + 70.0f)
							{
								if (++mecha.mCount >= PASSES)
								{
									mecha.mIsHigh = false;
									mecha.mPosition.y = getGround(getMiddle()) - 150.0f;
									mecha.mSpeed = Vec2f(-side * 3.0f, 0.0f);
									if (isAngry())
									{
										enter(Move::DIVES);			// And one from above right away
										mecha.mCount = isDesperate() ? 2 : 1;
										break;
									}
									think();
									break;
								}
								mecha.mStep = 1;
								mecha.mTicks = 0;
							}
						}
						break;
					}

					case Move::ORBS:
					{
						const int EVERY = isDesperate() ? 30 : 40;
						const int NUMBER = isDesperate() ? 6 : 4;
						const float goal = getMiddle() + std::sin((float)ticks * 0.024f) * (gRight - gLeft) * 0.32f;
						flyTo(Vec2f(goal, getGround(goal) - 136.0f + std::sin((float)mecha.mAge * 0.09f) * 6.0f), 3.2f);
						lookAtCharacter();
						mecha.mFrame = CHARGE;
						if (ticks % EVERY == 0)
						{
							const Vec2f from = mecha.mPosition + Vec2f(side * 12.0f, -8.0f);
							const Vec2f way = character - from;
							const float length = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
							shoot(Shot::What::ORB, from, way * ((isDesperate() ? 3.6f : 3.0f) / length));
							playSound(SFX_ORB);
							if (++mecha.mCount >= NUMBER)
								think();
						}
						break;
					}

					case Move::STAR:
					{
						const float goal = getMiddle();
						flyTo(Vec2f(goal, getGround(goal) - 104.0f), 4.0f);
						mecha.mFrame = (ticks % 56 > 26) ? (UNFOLD + 2 + ((ticks / 3) % 3)) : CHARGE;
						if (ticks % 56 == 28)
							playSound(SFX_POWER);
						if (ticks % 56 != 0)
							break;
						playSound(SFX_STAR);
						// Every second time, one of them goes right to the character
						const float first = (mecha.mCount & 1) ? std::atan2(character.y - mecha.mPosition.y, character.x - mecha.mPosition.x) : ((float)dice(100) * 0.0078f);
						for (int k = 0; k < 8; ++k)
						{
							const float angle = first + (float)k * 0.7854f;
							shoot(Shot::What::STAR, mecha.mPosition, Vec2f(std::cos(angle), std::sin(angle)) * (isDesperate() ? 2.8f : 2.3f));
						}
						if (++mecha.mCount >= (isDesperate() ? 4 : 3))
							think();
						break;
					}

					case Move::DIVES:
						if (mecha.mStep == 0)
						{
							// Over the character, until the mark on the ground stops
							mecha.mFrame = CURLED;
							const int AIMS = isDesperate() ? 34 : 46;
							if (ticks < AIMS)
							{
								flyTo(Vec2f(character.x, getGround(character.x) - 150.0f), 5.5f, 0.6f);
								keepInside();
								mecha.mAim.x = mecha.mPosition.x;
							}
							else
							{
								spin(1);
								if (ticks == AIMS)
									playSound(SFX_REV);
								if (ticks > AIMS + 16)
								{
									mecha.mSpeed = Vec2f(0.0f, 7.0f);
									playSound(SFX_DASH);
									nextStep();
								}
							}
						}
						else if (mecha.mStep == 1)
						{
							spin();
							if (fallDown(true))
							{
								playSound(SFX_CRASH);
								robotnikraid::spawnExplosion(roundToInt(mecha.mPosition.x), roundToInt(mecha.mPosition.y + 10.0f));
								for (int k = -1; k <= 1; k += 2)
									shoot(Shot::What::WAVE, mecha.mPosition + Vec2f((float)k * 14.0f, 0.0f), Vec2f((float)k * 3.2f, 0.0f));
								nextStep();
							}
						}
						else
						{
							spin();
							if (ticks > 14)
							{
								if (++mecha.mCount >= (isDesperate() ? 4 : 3))
								{
									think();
									break;
								}
								mecha.mStep = 0;
								mecha.mTicks = 0;
								mecha.mSpeed = Vec2f(0.0f, -6.0f);
							}
						}
						break;

					case Move::FALLS:
						mecha.mFrame = FALL;
						mecha.mSpeed.x *= 0.95f;
						keepInside(50.0f);
						if (fallDown(false))
						{
							playSound(SFX_CLANG);
							enter(Move::EXHAUSTED);
						}
						break;

					case Move::EXHAUSTED:
						// Now or never. Two hits, and he's up again
						mecha.mFrame = ((ticks / 20) & 1) ? CROUCH : KNEEL;
						if (ticks % 22 == 0)
							shoot(Shot::What::ZAP, mecha.mPosition + Vec2f((float)(dice(36) - 18), 0.0f), Vec2f((float)(dice(3) - 1), -1.6f));
						if (ticks % 44 == 20)
							playSound(SFX_ZAP);
						if (ticks == 50)
						{
							static const char* const LINES[4] = { "Empty ALREADY?! Here, a refill!", "Do you know what this thing COSTS?!", "Coming, coming! I'm not your WAITER!", "The LAST one! I mean it this time!" };
							say(LINES[std::min(gRefills, 3)], 120);
							++gRefills;
						}
						if (ticks > 210 || (mecha.mTaken >= 2 && mecha.mFlash < 14))
							enter(Move::LEAPS);
						break;

					// ----- And that's it -----

					case Move::EXPLODES:
						mecha.mFrame = (mecha.mStep == 0) ? FALL : KNEEL;
						if (mecha.mStep == 0)
						{
							keepInside(50.0f);
							if (fallDown(false))
								nextStep();
						}
						if (mecha.mAge % 7 == 0)
							explodeSomewhere(70);
						if (mecha.mStep == 1 && ticks == 24)
							tell("ERROR. ERROR. ERR", 120);
						if (mecha.mStep == 1 && ticks > 110)
						{
							// Into all of his parts
							gWhite = 1.0f;
							playSound(SFX_CRASH);
							for (int k = 0; k < 16; ++k)
								shoot(Shot::What::SCRAP, mecha.mPosition, Vec2f((float)(dice(80) - 40) * 0.1f, -2.5f - (float)dice(50) * 0.1f), k % 4);
							for (int k = 0; k < 4; ++k)
								explodeSomewhere(50);
							mecha.mIsVisible = false;
							enter(Move::GONE);
						}
						break;

					default:
						break;
				}

				// Unrolling in the air after bumping into the border
				if (mecha.mMove == Move::DROPS && mecha.mStep == 2)
				{
					mecha.mFrame = UNFOLD + std::min(mecha.mTicks / 6, 4);
					keepInside();
					if (fallDown(false))
					{
						playSound(SFX_CLANG);
						rest();
					}
				}
			}

			// ----- The two of them -----

			void bounceOff(float strength)
			{
				EmulatorInterface& emulatorInterface = emu();
				const float speedX = std::max(std::fabs((float)(int16)emulatorInterface.readMemory16(0xffffb018) / 256.0f), strength);
				const float speedY = std::fabs((float)(int16)emulatorInterface.readMemory16(0xffffb01a) / 256.0f);
				const Vec2f character = getCharacter();
				const bool below = (character.y > gMecha.mPosition.y + 22.0f);
				const int16 sideways = (int16)(((character.x < gMecha.mPosition.x) ? -speedX : speedX) * 256.0f);
				emulatorInterface.writeMemory16(0xffffb018, (uint16)sideways);
				if (isOnGround())
					emulatorInterface.writeMemory16(0xffffb01c, (uint16)sideways);
				else
					emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)((below ? std::max(speedY, 1.0f) : -std::max(speedY, 3.5f)) * 256.0f));
			}

			bool canBeHit()
			{
				const Mecha& mecha = gMecha;
				if (!mecha.mIsVisible || mecha.mFlash > 0 || isBall())
					return false;
				switch (mecha.mMove)
				{
					case Move::RESTS:
					case Move::HOMING:
					case Move::BOUNCES:
					case Move::DROP_DASH:
					case Move::SPIN_DASH:
					case Move::SLIDES:
					case Move::EXHAUSTED:
						return true;
					case Move::DROPS:
						return mecha.mStep == 2;
					case Move::FALLS:
						return true;
					default:
						return mecha.mIsSuper && isMighty();		// Gold against gold
				}
			}

			bool isDangerous()
			{
				const Mecha& mecha = gMecha;
				if (!mecha.mIsVisible || mecha.mFlash > 0)
					return false;
				switch (mecha.mMove)
				{
					case Move::PASSES:
					case Move::RETURNS:
					case Move::STARES:
					case Move::KNOCKED:
					case Move::REBOOTS:
					case Move::LEAPS:
					case Move::FALLS:
					case Move::EXPLODES:
					case Move::GONE:
						return false;
					case Move::DROPS:
						return mecha.mStep == 2;
					case Move::RESTS:
						return mecha.mTicks > 12;
					case Move::EXHAUSTED:
						return false;
					default:
						return true;
				}
			}

			void takeHit()
			{
				Mecha& mecha = gMecha;
				--mecha.mHits;
				++mecha.mTaken;
				mecha.mFlash = 34;
				playSound(SFX_HIT);
				bounceOff(2.0f);
				if (mecha.mHits > 0)
				{
					static const char* const LINES[5] = { "DAMAGE", "ARMOR: CRACKED", "RECALCULATING", "UNEXPECTED", "PAIN.EXE" };
					if (isDesperate() && mecha.mHits == 2)
						tell("LIMITS: OFF", 130);
					else if (gTextFrames < 30)
						tell(LINES[dice(5)], 80);
					if (mecha.mMove == Move::RESTS || mecha.mMove == Move::EXHAUSTED || mecha.mMove == Move::SLIDES)
						return;
					if (!mecha.mIsSuper && !mecha.mIsSecond)
					{
						mecha.mSpeed = Vec2f((getCharacter().x > mecha.mPosition.x) ? -2.0f : 2.0f, -3.0f);		// That was in time
						enter(Move::DROPS);
						mecha.mStep = 2;
					}
					return;
				}
				mecha.mSpeed = Vec2f((getCharacter().x > mecha.mPosition.x) ? -1.5f : 1.5f, -4.0f);
				gShots.clear();
				mecha.mTaken = 0;
				mecha.mIsSuper = false;
				mecha.mPower = 0;
				stopSong(0.6f);
				if (gIsDuel && !mecha.mIsSecond)
				{
					RMX_LOG_INFO("Mecha Sonic: the first part is over after " << gFrames / 60 << " seconds");
					enter(Move::KNOCKED);
				}
				else
				{
					RMX_LOG_INFO("Mecha Sonic: beaten after " << gFrames / 60 << " seconds and " << gAttempts << " attempts");
					gEmerald.mLeaves = true;
					gEmerald.mSpeed = 0.0f;
					if (gEmerald.mIsThere)
						say("MY MECHA! ...At least I still have the emerald. BYE!", 170);
					protect(200);
					enter(Move::EXPLODES);
				}
			}

			void updateContact()
			{
				Mecha& mecha = gMecha;
				if (!isAlive() || !mecha.mIsVisible)
					return;
				const Vec2f character = getCharacter();
				const bool low = (mecha.mFrame == LOW || mecha.mFrame == CROUCH || mecha.mFrame == KNEEL);
				const float dx = std::fabs(character.x - mecha.mPosition.x);
				const float dy = character.y - (mecha.mPosition.y + (low ? 14.0f : isBall() ? 0.0f : 3.0f));
				if (dx > 27.0f || std::fabs(dy) > (isBall() ? 31.0f : low ? 32.0f : 43.0f))
					return;
				const bool attacks = isRolling() || isMighty();
				if (attacks && canBeHit())
				{
					takeHit();
				}
				else if (isDangerous())
				{
					// Neither his spikes nor all that power care about somebody who's rolled up
					const bool isTooStrong = (isBall() || mecha.mIsSuper || mecha.mMove == Move::CHARGES);
					if (!attacks || (isTooStrong && !isMighty()))
					{
						hurt(mecha.mPosition.x);
					}
					else if (mecha.mClash == 0)
					{
						// Equally strong: nobody wins
						mecha.mClash = 16;
						playSound(SFX_CLASH);
						bounceOff(3.0f);
						for (int k = 0; k < 5; ++k)
							shoot(Shot::What::ZAP, (mecha.mPosition + character) * 0.5f, Vec2f((float)(dice(50) - 25) * 0.1f, (float)(dice(50) - 35) * 0.1f));
					}
				}
			}

			void moveClaw(const Vec2f& goal, float fastest)
			{
				gEmerald.mClaw.x += clamp((goal.x - gEmerald.mClaw.x) * 0.06f, -fastest, fastest);
				gEmerald.mClaw.y += clamp((goal.y - gEmerald.mClaw.y) * 0.06f, -fastest, fastest);
			}

			bool isClawAt(const Vec2f& goal, float distance)  { return std::fabs(gEmerald.mClaw.x - goal.x) < distance && std::fabs(gEmerald.mClaw.y - goal.y) < distance; }

			// Down to where it lies, and then it's his again
			void fetchEmerald(float fastest)
			{
				moveClaw(gEmerald.mPosition, fastest);
				if (!isClawAt(gEmerald.mPosition, 5.0f))
					return;
				gEmerald.mClaw = gEmerald.mPosition;
				gEmerald.mPlace = Emerald::Place::CLAW;
				playSound(SFX_CLANG);
			}

			void updateEmerald()
			{
				using Place = Emerald::Place;
				if (!gEmerald.mIsThere)
					return;
				gEmerald.mShine = std::max(gEmerald.mShine - 1, 0);
				++gEmerald.mAge;
				if (gEmerald.mPlace == Place::FALLS)
				{
					gEmerald.mSpeed += GRAVITY;
					gEmerald.mPosition.y += gEmerald.mSpeed;
					const float floor = getGround(gEmerald.mPosition.x) - EMERALD_BOTTOM;
					if (gEmerald.mPosition.y >= floor)
					{
						gEmerald.mPosition.y = floor;
						for (int k = -1; k <= 1; k += 2)
							shoot(Shot::What::ZAP, Vec2f(gEmerald.mPosition.x + (float)k * 24.0f, floor + EMERALD_BOTTOM - 6.0f), Vec2f((float)k * 1.4f, -0.8f), 1);		// Dust
						if (gEmerald.mSpeed > 2.0f)
						{
							// It's heavy, so that's only a tiny jump
							playSound(SFX_CRASH);
							gEmerald.mSpeed *= -0.3f;
							gEmerald.mShine = 30;
						}
						else
						{
							gEmerald.mSpeed = 0.0f;
							gEmerald.mPlace = Place::LIES;
						}
					}
				}
				if (gEmerald.mLeaves)
				{
					// He's a lot faster when it's about himself
					if (gMecha.mMove == Move::EXPLODES && gMecha.mStep == 0)
						return;
					if (gEmerald.mPlace != Place::CLAW)
					{
						if (gEmerald.mPlace == Place::LIES)
							fetchEmerald(7.0f);
						return;
					}
					gEmerald.mSpeed = std::max(gEmerald.mSpeed - 0.05f, -4.0f);
					gEmerald.mClaw.y += gEmerald.mSpeed;
					gEmerald.mClaw.x -= gEmerald.mSpeed * 0.8f;
					gEmerald.mPosition = gEmerald.mClaw;
					if (gEmerald.mPosition.y < getGround(getMiddle()) - 400.0f)
						gEmerald.mIsThere = false;
					return;
				}

				// Down when it's needed, and otherwise out of the way
				const Move move = gMecha.mMove;
				const bool isWanted = (move == Move::REBOOTS || move == Move::LEAPS || move == Move::CHARGES || (move == Move::EXHAUSTED && (gMecha.mTicks > 40 || gMecha.mTaken > 0)));
				if (isWanted && !gEmerald.mIsWanted && gEmerald.mPlace == Place::CLAW)
				{
					// Not on his head, and not in the middle: there, he'd be behind Robotnik afterwards
					gEmerald.mDropX = getMiddle() + ((gMecha.mPosition.x > getMiddle()) ? -84.0f : 84.0f);
				}
				gEmerald.mIsWanted = isWanted;
				gEmerald.mUnwanted = isWanted ? 0 : (gEmerald.mUnwanted + 1);
				const float sway = std::sin((float)gMecha.mAge * 0.04f) * 4.0f;
				if (gEmerald.mPlace == Place::CLAW && isWanted)
				{
					const Vec2f goal(gEmerald.mDropX, getGround(gEmerald.mDropX) - 116.0f);
					moveClaw(goal, 4.0f);
					if (isClawAt(goal, 4.0f))
					{
						gEmerald.mPlace = Place::FALLS;
						gEmerald.mSpeed = 0.0f;
						playSound(SFX_BOUNCE);
					}
				}
				else if (gEmerald.mPlace == Place::LIES && gEmerald.mUnwanted > 70)			// Not through Mecha Sonic, who just took off from it
				{
					fetchEmerald(4.0f);
				}
				else
				{
					moveClaw(Vec2f(getMiddle() + std::sin((float)gMecha.mAge * 0.008f) * 90.0f, getGround(getMiddle()) - 205.0f + sway), 3.4f);
				}
				if (gEmerald.mPlace == Place::CLAW)
					gEmerald.mPosition = gEmerald.mClaw;
			}
		}


		void plan(uint32 seed, bool isDuel)
		{
			gState = (seed ^ 0x6d656368u) | 1;
			for (int k = 0; k < 5; ++k)
				dice(2);
			gIsDuel = isDuel;
			gWasSecond = false;
			gAttempts = 0;
			gFrames = 0;
			clear();
			preparePictures();
			AudioOut::instance().prepareMechaMusic();
		}

		void begin(float left, float right)
		{
			clear();
			preparePictures();
			gShots.reserve(64);		// Some of them make new ones while they're updated
			++gAttempts;
			gLeft = left;
			gRight = right;
			gMecha.mMost = gMecha.mHits = FIRST_HITS;
			gMecha.mIsVisible = false;
			gMecha.mPosition = Vec2f(gRight + 60.0f, getGround(gRight) - FEET);
			gActSong = emu().readMemory8(0xffffff91);
			if (gIsDuel)
				startBossSong();
			else
				startSong();
			robotnikraid::prepareRobotnik();
			enter(Move::PASSES);
			RMX_LOG_INFO("Mecha Sonic: attempt " << gAttempts << (gWasSecond ? ", with the second part" : ""));
		}

		void clear()
		{
			gMecha = Mecha();
			gEmerald = Emerald();
			gWords = Words();
			gShots.clear();
			gKeepsSong = false;
			gTextFrames = 0;
			gBanner = 0;
			gWhite = 0.0f;
		}

		bool isRunning()	{ return gMecha.mMove != Move::NONE; }
		bool isBeaten()		{ return gMecha.mMove == Move::EXPLODES || gMecha.mMove == Move::GONE; }
		int getSeconds()	{ return gFrames / 60; }

		void update()
		{
			if (!isRunning())
				return;
			Mecha& mecha = gMecha;
			if (gKeepsSong)
				musiclock::keepSong(AudioOut::instance().prepareMechaMusic());
			++mecha.mAge;
			++mecha.mSongAge;
			if (!isBeaten())
				++gFrames;
			mecha.mFlash = std::max(mecha.mFlash - 1, 0);
			mecha.mClash = std::max(mecha.mClash - 1, 0);
			mecha.mShownPower += clamp(mecha.mPower - mecha.mShownPower, -2, 2);
			gTextFrames = std::max(gTextFrames - 1, 0);
			++gTextAge;
			gWords.mFrames = std::max(gWords.mFrames - 1, 0);
			++gWords.mAge;
			if (gBanner > 0)
				++gBanner;
			gWhite = std::max(gWhite - 0.035f, 0.0f);

			for (int k = 5; k > 0; --k)
				mecha.mTrail[k] = mecha.mTrail[k - 1];
			mecha.mTrail[0] = mecha.mPosition;
			mecha.mTrailLength = (mecha.mSpeed.x * mecha.mSpeed.x + mecha.mSpeed.y * mecha.mSpeed.y > 25.0f || (mecha.mMove == Move::JETS && mecha.mStep != 1)) ? std::min(mecha.mTrailLength + 1, 5) : 0;

			updateEmerald();
			if (mecha.mMove != Move::GONE)
			{
				updateMove();
				updateContact();
			}
			updateShots();
			if (mecha.mMove == Move::GONE && ++mecha.mTicks == 60)
				changeMusic(gActSong);		// The act's own song is back
		}

		void draw()
		{
			if (!isRunning())
				return;
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const Mecha& mecha = gMecha;
			if (gEmerald.mIsThere && gEmeraldKeys[0] != 0)
			{
				const bool glows = (gEmerald.mShine > 0) ? ((mecha.mAge / 3) & 1) : ((mecha.mAge / 20) % 4 == 0);
				spriteManager.drawCustomSprite(gEmeraldKeys[glows ? 1 : 0], toScreen(gEmerald.mPosition.x, gEmerald.mPosition.y), 0, 0x40, QUEUE_EMERALD);

				// It hangs in the claw of Robotnik's Egg Mobile
				robotnikraid::prepareRobotnik();
				const float swing = std::sin((float)gEmerald.mAge * 0.05f) * 1.5f;
				const bool isShut = (gEmerald.mPlace == Emerald::Place::CLAW);
				const float x = gEmerald.mClaw.x, y = gEmerald.mClaw.y - CLAW_ABOVE;
				const float top = gEmerald.mClaw.y - MOBILE_ABOVE;
				for (float bottom = y - 15.0f; bottom > top + 6.0f; bottom -= 32.0f)
					spriteManager.drawCustomSprite(gClawKeys[CHAIN], toScreen(x, bottom - 32.0f), 0, 0x40, QUEUE_EMERALD - 2);
				spriteManager.drawCustomSprite(gClawKeys[isShut ? CLAW_SHUT_BACK : CLAW_OPEN_BACK], toScreen(x, y), 0, 0x40, QUEUE_EMERALD - 1);
				spriteManager.drawCustomSprite(gClawKeys[isShut ? CLAW_SHUT : CLAW_OPEN], toScreen(x, y), 0, 0x40, QUEUE_EMERALD + 1);
				const Vec2i place = toScreen(x + swing, top);
				const bool isShocked = gEmerald.mLeaves && (mecha.mMove == Move::EXPLODES);
				robotnikraid::drawRobotnik(isShocked ? 2 : (gWords.mFrames > 10) ? ((mecha.mAge / 6) & 1) : 0, place.x, place.y, (getCharacter().x > x));
			}
			for (const Shot& shot : gShots)
			{
				const float x = shot.mPosition.x, y = shot.mPosition.y;
				switch (shot.mWhat)
				{
					case Shot::What::ORB:	drawEffect((shot.mAge < 6) ? ORB : (shot.mAge < 12) ? (ORB + 1) : (shot.mAge & 2) ? (ORB + 2) : (ORB + 3), x, y, QUEUE + 2, false, true);  break;
					case Shot::What::STAR:
						if (gSpikeKey != 0)
							spriteManager.drawCustomSprite(gSpikeKey, toScreen(x, y), 0, 0x40, QUEUE + 2, ((shot.mAge / 3) & 1) ? Color::WHITE : Color(1.0f, 0.7f, 0.5f), std::atan2(shot.mSpeed.y, shot.mSpeed.x), 1.25f);
						break;
					case Shot::What::SCRAP:	drawEffect(SCRAP + shot.mKind, x, y, QUEUE + 2, false, false, Color::WHITE, (float)shot.mAge * 0.3f, 1.6f);  break;
					case Shot::What::ZAP:	drawEffect((shot.mKind == 1) ? (DUST + std::min(shot.mAge / 5, 2)) : (SPARK + std::min(shot.mAge / 8, 2)), x, y, QUEUE + 2, false, false, Color::WHITE, 0.0f, (shot.mKind == 1) ? 1.0f : 1.8f);  break;
					case Shot::What::WAVE:	drawEffect(((shot.mAge / 3) & 1) ? JET : (JET + 1), x, y, QUEUE + 2, false, true, Color::WHITE, -1.5708f, 0.8f);  break;
				}
			}
			if (mecha.mMove == Move::JETS && mecha.mStep == 1 && (mecha.mTicks / 4) % 2 == 0)
			{
				// That's the way he's going to come: arrows, from where he is
				for (int k = 0; k < 7; ++k)
				{
					const float x = mecha.mFacingRight ? (gLeft + 14.0f + (float)k * 18.0f) : (gRight - 14.0f - (float)k * 18.0f);
					const float alpha = 1.0f - (float)k * 0.13f;
					for (int i = 0; i < 4; ++i)
					{
						const float inwards = mecha.mFacingRight ? (float)(-i * 2) : (float)(i * 2);
						drawBar(x + inwards, mecha.mAim.y - (float)i * 2.0f - 2.0f, 3.0f, 2.0f, Color(1.0f, 0.3f, 0.2f, alpha), 0xae14);
						drawBar(x + inwards, mecha.mAim.y + (float)i * 2.0f, 3.0f, 2.0f, Color(1.0f, 0.3f, 0.2f, alpha), 0xae14);
					}
				}
			}
			if (mecha.mMove == Move::JETS && mecha.mIsHigh && mecha.mStep == 1 && mecha.mTicks > 8)
			{
				// Where the bombs come down
				for (int k = -NUM_BOMBS; k <= NUM_BOMBS; ++k)
				{
					const float x = mecha.mAim.x + (float)k * BOMBS_APART;
					if (x > gLeft && x < gRight)
						drawBar(x - 12.0f, getGround(x) - 3.0f, 24.0f, 3.0f, ((mecha.mTicks / 3) & 1) ? Color(1.0f, 0.85f, 0.3f, 0.9f) : Color(1.0f, 0.3f, 0.15f, 0.9f), 0xae14);
				}
			}
			if (mecha.mMove == Move::DIVES && mecha.mStep == 0)
			{
				const float ground = getGround(mecha.mAim.x);
				const bool isLocked = (mecha.mFrame != CURLED);
				const float width = isLocked ? 26.0f : (26.0f + 14.0f * std::fabs(std::sin((float)mecha.mTicks * 0.15f)));
				const Color color = isLocked ? (((mecha.mTicks / 2) & 1) ? Color(1.0f, 1.0f, 1.0f, 0.9f) : Color(1.0f, 0.2f, 0.15f, 0.9f)) : Color(1.0f, 0.75f, 0.2f, 0.75f);
				drawBar(mecha.mAim.x - width, ground - 3.0f, width * 2.0f, 3.0f, color, 0xae14);
			}
			if (!mecha.mIsVisible || gKeys[mecha.mFrame] == 0)
				return;

			const int flags = mecha.mFacingRight ? 0x01 : 0x00;		// The ROM's Mecha Sonic faces left
			const bool isCharging = (mecha.mMove == Move::CHARGES && (mecha.mAge / 3) % 3 == 0);
			const int line = (mecha.mFlash > 0 && (mecha.mFlash & 2)) || (mecha.mMove == Move::EXPLODES && (mecha.mAge & 2)) ? 1 : (mecha.mIsSuper || isCharging) ? (((mecha.mAge / 4) & 1) ? 3 : 2) : 0;
			const float shakes = ((mecha.mMove == Move::SPIN_DASH || mecha.mMove == Move::DROP_DASH) && isBall() && (mecha.mAge & 2)) ? 1.0f : 0.0f;
			if (mecha.mFrame == LOW && (mecha.mIsSuper || mecha.mMove == Move::JETS))
				drawEffect(JET + ((mecha.mAge / 2) & 1), mecha.mPosition.x + (mecha.mFacingRight ? -30.0f : 30.0f), mecha.mPosition.y + 6.0f, QUEUE - 2, mecha.mFacingRight, true);
			spriteManager.setCustomSpritePaletteOverride(&gPalette, &gPalette);
			for (int k = std::min(mecha.mTrailLength, 5); k >= 2; k -= 2)
			{
				const Vec2i place = toScreen(mecha.mTrail[k].x, mecha.mTrail[k].y);
				spriteManager.drawCustomSprite(gKeys[mecha.mFrame], place, (uint16)(line * 0x10), flags, QUEUE - 1, Color(1.0f, 1.0f, 1.0f, (k >= 4) ? 0.25f : 0.45f));
			}
			spriteManager.drawCustomSprite(gKeys[mecha.mFrame], toScreen(mecha.mPosition.x + shakes, mecha.mPosition.y), (uint16)(line * 0x10), flags, QUEUE, Color::WHITE);
			spriteManager.setCustomSpritePaletteOverride(nullptr, nullptr);
			if (mecha.mMove == Move::CHARGES || (mecha.mMove == Move::EXHAUSTED && mecha.mTicks % 44 >= 20 && mecha.mTicks % 44 < 30) || (mecha.mMove == Move::STARES && mecha.mFrame == CHARGE && (mecha.mAge / 8) % 3 == 0))
				drawEffect(ZAP + (mecha.mAge / 3) % 4, mecha.mPosition.x, mecha.mPosition.y, QUEUE + 1, (mecha.mAge / 6) & 1);
		}

		void render(Drawer& drawer, int width, int height, int pictureTop)
		{
			if (!isRunning())
				return;
			const Mecha& mecha = gMecha;
			if (gWhite > 0.0f)
				drawer.drawRect(Recti(0, pictureTop, width, height - pictureTop * 2), Color(1.0f, 1.0f, 1.0f, gWhite));
			const Color red(1.0f, 0.3f, 0.25f), gold(1.0f, 0.85f, 0.25f), blue(0.55f, 0.65f, 1.0f);
			const bool isGold = (mecha.mIsSecond && gBanner > 0);		// Not before he is
			const Color main = isGold ? gold : blue;

			// His name, what's left of him, and later the power he still has
			const float shown = saturate((float)(mecha.mAge - 60) / 20.0f);
			if (mecha.mMove != Move::GONE && shown > 0.0f)
			{
				const int right = width - 8 + roundToInt((1.0f - shown) * 160.0f);
				const int y = pictureTop + 8;
				const String name = isGold ? "SUPER MECHA SONIC" : "MECHA SONIC";
				const int barWidth = mecha.mMost * 13 + 1;
				const int hits = (mecha.mIsSecond && !isGold) ? (mecha.mHits * mecha.mPower / 100) : mecha.mHits;		// They come back while he's charging
				const int boxWidth = std::max(barWidth, global::mOxyfontTiny.getWidth(name)) + 10;
				drawer.drawRect(Recti(right - boxWidth, y, boxWidth, mecha.mIsSecond ? 31 : 25), Color(0.0f, 0.0f, 0.0f, 0.55f));
				drawer.drawRect(Recti(right - boxWidth, y, boxWidth, 1), main);
				drawer.printText(global::mOxyfontTiny, Recti(right - 5, y + 2, 0, 10), name, 3, main);
				for (int k = 0; k < mecha.mMost; ++k)
				{
					const Recti rect(right - 5 - barWidth + k * 13, y + 14, 14, 7);
					const bool left = (k < hits);
					const bool justLost = (k == hits && mecha.mFlash > 0 && (mecha.mFlash / 3) % 2 == 0);
					drawer.drawRect(rect, Color(0.1f, 0.05f, 0.08f));
					drawer.drawRect(Recti(rect.x + 1, rect.y + 1, 12, 5), justLost ? Color::WHITE : !left ? Color(0.25f, 0.2f, 0.25f) : (mecha.mHits <= 2) ? red : main);
					if (left)
						drawer.drawRect(Recti(rect.x + 1, rect.y + 1, 12, 2), Color(1.0f, 1.0f, 1.0f, 0.35f));
				}
				if (mecha.mIsSecond)
				{
					const bool isEmpty = (mecha.mPower <= 0 && ((mecha.mAge / 8) & 1));
					drawer.drawRect(Recti(right - 5 - barWidth, y + 23, barWidth, 5), isEmpty ? red : Color(0.1f, 0.05f, 0.08f));
					drawer.drawRect(Recti(right - 4 - barWidth, y + 24, (barWidth - 2) * clamp(mecha.mShownPower, 0, 100) / 100, 3), Color(0.35f, 1.0f, 0.45f));
				}
			}

			if (gWords.mFrames > 0 && gEmerald.mIsThere)
			{
				const Vec2i place = toScreen(gEmerald.mClaw.x, gEmerald.mClaw.y - MOBILE_ABOVE);
				drawSpeech(drawer, width, height, gWords.mText, gWords.mAge, gWords.mFrames, Vec2i(place.x, place.y + pictureTop - 40));
			}

			// What goes on in his head, letter by letter
			if (gTextFrames > 0)
			{
				const String text(0, "> %s%s", std::string(gText).substr(0, (size_t)(gTextAge / 2)).c_str(), ((gTextAge / 10) & 1) ? "_" : "");
				const float alpha = saturate((float)gTextFrames / 12.0f);
				const int boxWidth = global::mOxyfontTiny.getWidth(String(0, "> %s_", gText)) + 10;
				const int x = width - 8 - boxWidth;
				const int y = pictureTop + (mecha.mIsSecond ? 42 : 36);
				drawer.drawRect(Recti(x, y, boxWidth, 12), Color(0.0f, 0.05f, 0.0f, 0.6f * alpha));
				drawer.printText(global::mOxyfontTiny, Recti(x + 5, y + 1, 0, 10), text, 1, Color(0.4f, 1.0f, 0.45f, alpha));
			}

			// The two names, big, when it all begins
			if (gBanner > 0 && gBanner < 110)
			{
				const float in = saturate((float)gBanner / 14.0f);
				const float out = saturate((float)(gBanner - 92) / 18.0f);
				const float alpha = in * (1.0f - out);
				const int y = height / 2 - 34;
				const int slide = roundToInt((1.0f - in) * (1.0f - in) * 260.0f - out * out * 260.0f);
				drawer.drawRect(Recti(0, y - 6, width, 32), Color(0.0f, 0.0f, 0.0f, 0.6f * alpha));
				drawer.drawRect(Recti(0, y - 7, width, 1), Color(main.r, main.g, main.b, alpha));
				drawer.drawRect(Recti(0, y + 26, width, 1), Color(main.r, main.g, main.b, alpha));
				drawer.printText(global::mSonicFontC, Recti(width / 2 + slide, y, 0, 18), mecha.mIsSecond ? "SUPER MECHA SONIC" : "MECHA SONIC", 5, Color(main.r, main.g, main.b, alpha));
			}
		}
	}
}

#endif
