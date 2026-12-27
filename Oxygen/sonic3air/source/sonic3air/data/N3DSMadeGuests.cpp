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

			enum class Habit : uint8
			{
				PATROL,		// Walks to and fro
				DASH,		// The same, but it's in a hurry as soon as somebody's there
				HOP,
				THROW,		// Stays where it is and shoots
				DRIFT,		// Up and down in the air
				SWOOP		// Comes after the character, slowly
			};
			Habit getHabit(int badnik)
			{
				switch (badnik)
				{
					case 1:  case 18:				return Habit::DASH;		// Rhinobot, Penguinator
					case 12: case 22: case 26:		return Habit::HOP;		// Mantis, Ribot, Mushmeanie
					case 0:  case 2:  case 13:
					case 17: case 25:				return Habit::THROW;	// Bloominator, Monkey Dude, Clamer, Blaster, Madmole
					case 11: case 19: case 21:
					case 28: case 37:				return Habit::DRIFT;	// Bubbles, Star Pointer, Orbinaut, Dragonfly, Spikebonker
					case 5:  case 15: case 24:
					case 27:						return Habit::SWOOP;	// Buggernaut, Batbot, Flybot767, Butterdroid
					default:						return Habit::PATROL;
				}
			}

			struct Kind
			{
				bool mIsReady = false;
				Habit mHabit = Habit::PATROL;
				uint64 mKeys[2] = { 0, 0 };
				int mWidth = 0, mHeight = 0;
				bool mFlies = false;
			};
			Kind gKinds[Act::NUM_GUEST_KINDS];

			struct Guest
			{
				bool mGone = false;
				bool mAwake = false;
				Vec2f mPosition;			// Its feet
				float mSpeedY = 0.0f;
				bool mToRight = false;
				int mTicks = 0;
				int mWait = 0;
			};
			std::vector<Guest> gGuests;		// In the same order as in the act

			struct Shot
			{
				bool mActive = false;
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
			};
			Shot gShots[8];
			uint64 gShotKeys[2] = { 0, 0 };

			void prepareShots()
			{
				static const char* const PICTURE[8] = { "..####..", ".#oooo#.", "#oOOooo#", "#oOWOoo#", "#ooOOoo#", "#oooooo#", ".#oooo#.", "..####.." };
				static const uint32 COLORS[2][4] = { { 0xff102878, 0xff2070f0, 0xff50c0ff, 0xffffffff }, { 0xff102090, 0xff3890ff, 0xff90e8ff, 0xffffffff } };
				for (int k = 0; k < 2; ++k)
				{
					Bitmap bitmap;
					bitmap.create(8, 8, 0);
					for (int i = 0; i < 64; ++i)
					{
						const char c = PICTURE[i / 8][i % 8];
						if (c != '.')
							bitmap.setPixel(i % 8, i / 8, COLORS[k][(c == '#') ? 0 : (c == 'o') ? 1 : (c == 'O') ? 2 : 3]);
					}
					gShotKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_shot_%d", k));
					setSprite(gShotKeys[k], bitmap, Vec2i(4, 4));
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

			void shoot(const Vec2f& from, const Vec2f& target, bool arc)
			{
				for (Shot& shot : gShots)
				{
					if (shot.mActive)
						continue;
					const Vec2f way = target - from;
					const float length = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
					shot = Shot();
					shot.mActive = true;
					shot.mPosition = from;
					shot.mSpeed = arc ? Vec2f(clamp(way.x / 50.0f, -3.0f, 3.0f), -3.6f) : way * (2.2f / length);
					AudioOut::instance().playAudioDirect(0x4d, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
					return;
				}
			}

			void move(const Act& act, const madeact::Guest& home, const Kind& kind, Guest& guest, const Vec2f& character, bool isOnScreen)
			{
				const Vec2f way = character - guest.mPosition;
				const float direction = guest.mToRight ? 1.0f : -1.0f;
				float speed = 0.0f;
				int reach = 90;
				switch (kind.mHabit)
				{
					case Habit::PATROL:
						speed = 0.6f;
						break;

					case Habit::DASH:
						// It takes a moment to get going, and looks where it's going
						reach = 150;
						if (guest.mWait > 0)
							--guest.mWait;
						else if (std::fabs(way.x) < 160.0f && std::fabs(way.y) < 60.0f && (way.x > 0.0f) != guest.mToRight && canGo(act, home, guest.mPosition.x + ((way.x > 0.0f) ? 4.0f : -4.0f), guest.mPosition.y, reach))
						{
							guest.mToRight = (way.x > 0.0f);
							guest.mWait = 24;
						}
						else
							speed = (std::fabs(way.x) < 200.0f && std::fabs(way.y) < 60.0f) ? 2.6f : 0.9f;
						break;

					case Habit::HOP:
					{
						const float ground = (float)getGround(act, home, roundToInt(guest.mPosition.x));
						if (guest.mWait > 0)
						{
							if (--guest.mWait == 0)
							{
								guest.mSpeedY = -4.4f;
								guest.mPosition.y -= 1.0f;
							}
							break;
						}
						guest.mSpeedY += 0.21f;
						guest.mPosition.y += guest.mSpeedY;
						if (guest.mSpeedY > 0.0f && guest.mPosition.y >= ground)
						{
							guest.mPosition.y = ground;
							guest.mWait = 32;
							if (std::fabs(way.x) < 200.0f)
								guest.mToRight = (way.x > 0.0f);
							break;
						}
						const float x = guest.mPosition.x + direction * 1.1f;
						const int next = getGround(act, home, roundToInt(x));
						if (std::abs(roundToInt(x) - home.mX) <= reach && next > 0 && std::fabs((float)next - ground) < 14.0f)
							guest.mPosition.x = x;
						else
							guest.mToRight = !guest.mToRight;
						return;
					}

					case Habit::THROW:
						guest.mToRight = (way.x > 0.0f);
						if (isOnScreen && std::fabs(way.x) < 190.0f && std::fabs(way.y) < 130.0f)
						{
							if (++guest.mWait >= 130)
							{
								guest.mWait = 0;
								const Vec2f from(guest.mPosition.x + (guest.mToRight ? 1.0f : -1.0f) * (float)kind.mWidth * 0.35f, guest.mPosition.y - (float)kind.mHeight * 0.7f);
								shoot(from, character, (home.mX / 16) % 2 == 0);
							}
						}
						else
							guest.mWait = 70;
						return;

					case Habit::DRIFT:
						speed = 0.45f;
						guest.mPosition.x += direction * speed;
						if (std::fabs(guest.mPosition.x - (float)home.mX) > 60.0f)
							guest.mToRight = (guest.mPosition.x < (float)home.mX);
						guest.mPosition.y = (float)home.mY - 38.0f - 26.0f * std::sin((float)guest.mTicks * 0.045f);
						return;

					case Habit::SWOOP:
					{
						// Never into the ground, and it doesn't leave its place for long
						const bool sees = std::fabs(way.x) < 170.0f && std::fabs(way.y) < 120.0f && std::fabs(character.x - (float)home.mX) < 260.0f;
						const Vec2f goal = sees ? Vec2f(character.x, character.y + (float)kind.mHeight * 0.5f) : Vec2f((float)home.mX, (float)home.mY - 56.0f);
						const Vec2f there = goal - guest.mPosition;
						const float length = std::sqrt(there.x * there.x + there.y * there.y);
						if (length > 2.0f)
							guest.mPosition = guest.mPosition + there * (std::min(sees ? 1.15f : 0.8f, length) / length);
						if (std::fabs(there.x) > 6.0f)
							guest.mToRight = (there.x > 0.0f);
						const int ground = getGround(act, home, roundToInt(guest.mPosition.x));
						if (ground > 0)
							guest.mPosition.y = std::min(guest.mPosition.y, (float)ground - 6.0f);
						return;
					}
				}
				if (speed > 0.0f)
				{
					const float x = guest.mPosition.x + direction * speed;
					if (canGo(act, home, x + direction * 6.0f, guest.mPosition.y, reach))
						guest.mPosition.x = x;
					else
						guest.mToRight = !guest.mToRight;
				}
				const int ground = getGround(act, home, roundToInt(guest.mPosition.x));
				if (ground > 0)
					guest.mPosition.y = (float)ground;
			}

			void updateShots(const Vec2f& character, int cameraX, int cameraY)
			{
				for (Shot& shot : gShots)
				{
					if (!shot.mActive)
						continue;
					const bool arc = (shot.mSpeed.y < -3.0f || shot.mAge < 0);
					if (arc && shot.mAge >= 0)
						shot.mAge = -1000;
					++shot.mAge;
					if (shot.mAge < 0)
						shot.mSpeed.y += 0.11f;
					shot.mPosition = shot.mPosition + shot.mSpeed;
					const int x = roundToInt(shot.mPosition.x);
					const int y = roundToInt(shot.mPosition.y);
					if (x < cameraX - 40 || x > cameraX + VideoOut::instance().getScreenWidth() + 40 || y < cameraY - 80 || y > cameraY + 280 || shot.mAge == 400 || robotnikraid::isSolid(x, y))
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
							if (backing.mSecret >= 0)			// Only down to the floor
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
			prepareShots();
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
				picture.set(look);
				for (int i = 0; i < 12 && picture.prepare(); ++i) {}
				if (!picture.isReady())
					continue;
				for (int i = 0; i < 2; ++i)
				{
					kind.mKeys[i] = rmx::getMurmur2_64(String(0, "n3ds_madeguests_%d_%d", k, i));
					setSprite(kind.mKeys[i], picture.getFrame(i), picture.getOrigin(i) + Vec2i(0, picture.getBottom()));
				}
				kind.mHabit = getHabit(badnik);
				kind.mFlies = (kind.mHabit == Habit::DRIFT || kind.mHabit == Habit::SWOOP);
				kind.mWidth = picture.getBodySize().x;
				kind.mHeight = picture.getBodySize().y;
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
						guest.mPosition = Vec2f((float)home.mX, (float)home.mY - (kind.mFlies ? 40.0f : 0.0f));
						guest.mToRight = (character.x > (float)home.mX);
						guest.mWait = (kind.mHabit == Habit::HOP) ? (10 + home.mX % 30) : 0;
						guest.mTicks = home.mX % 100;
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

				if (!isOnScreen || state >= 0x06)
					continue;
				const float distanceX = std::fabs(character.x - guest.mPosition.x);
				const float distanceY = std::fabs(character.y - (guest.mPosition.y - (float)kind.mHeight * 0.5f));
				const float reachX = std::min((float)kind.mWidth, 52.0f) * 0.42f;
				const float reachY = std::min((float)kind.mHeight, 52.0f) * 0.42f;
				if (distanceX >= reachX + 9.0f || distanceY >= reachY + 15.0f)
					continue;
				if (eggrobos::isCharacterAttacking())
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
				const bool isMoving = (kind.mHabit != Habit::THROW) ? (guest.mWait == 0) : (guest.mWait > 105);
				const int frame = isMoving ? ((guest.mTicks / (kind.mFlies ? 4 : 7)) % 2) : 0;
				spriteManager.drawCustomSprite(kind.mKeys[frame], Vec2i(x, y), 0, guest.mToRight ? 0x01 : 0x00, 0x9d00, Color::WHITE);
			}
			for (const Shot& shot : gShots)
			{
				if (shot.mActive)
					spriteManager.drawCustomSprite(gShotKeys[(gTicks / 3) % 2], Vec2i(roundToInt(shot.mPosition.x) - cameraX, roundToInt(shot.mPosition.y) - cameraY), 0, 0, 0x9d08, Color::WHITE);
			}
		}
	}
}

#endif
