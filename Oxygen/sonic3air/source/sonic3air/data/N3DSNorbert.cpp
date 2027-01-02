/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Norbert the Hedgehog (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSNorbert.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSCharacterSwap.h"
#include "sonic3air/data/N3DSExtraCharacters.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSNorbertArt.h"
#include "sonic3air/data/N3DSPetFollower.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearSounds.h"

#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/rendering/sprite/PaletteSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace norbert
	{
		namespace
		{
			using gearsounds::Sound;

			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_norbert.txt";

			// Sonic's frames he uses for things Sonic never does
			const uint8 FRAME_FLAT = 0xaa;			// Lies on his belly
			const uint8 FRAME_SNEEZE = 0xd5;
			const uint8 FRAME_TIRED = 0xb6;

			const int STITCH_AFTER = 7 * 60;		// Running fast
			const int STITCH_FRAMES = 70;
			const int LYING_FRAMES = 45;
			const int SNEEZE_FRAMES = 60;
			const int AUDIT_AFTER = 50;				// Crouching
			const int AUDIT_FRAMES = 60;
			const int AUDIT_WAIT = 240;
			const int AUDIT_RINGS = 5;
			const float AUDIT_REACH = 170.0f;

			Record gRecord;
			bool gLoaded = false;
			bool gTakesOver = false;		// Because of the prank
			bool gWaits = false;			// ... but the moment isn't right yet
			bool gPlaying = false;
			bool gLooksLikeHim = false;			// Longer than that: also while he loses a life, or where somebody has kicked him to
			bool gUnlockNotice = false;
			bool gActDone = false;
			uint16 gZoneAct = 0xffff;

			// Bonus stages, special stages, banishment: the act goes on afterwards, and it's still his
			bool gAway = false;
			bool gComesBack = false;		// He takes over again as soon as the moment is right
			bool gSwappedThere = false;		// In this bonus stage
			uint16 gAwayFrom = 0xffff;

			struct Now
			{
				int mFrames = 0;			// In this act
				int mRunning = 0;
				int mStitch = 0;			// Frames left
				int mToTrip = 1200;			// Frames of running until the shoelaces come loose
				bool mTripping = false;
				int mLying = 0;
				bool mFlopping = false;
				bool mWasInAir = false;
				bool mWasJumping = false;
				uint8 mLastSpindash = 0;
				int mRings = -1;
				int mAllergy = 0;			// Rings since the last sneeze
				int mAllergyLimit = 30;
				int mSneeze = 0;			// Frames left
				uint8 mStarPost = 0;
				uint32 mFees = 0;
				int mCrouch = 0;
				uint32 mTarget = 0;			// The badnik being audited
				uint32 mTargetCode = 0;
				Vec2f mTargetPlace;
				int mAudit = 0;				// Frames left
				int mAuditWait = 0;
				int mStanding = 0;
				bool mWasHurt = false;
				bool mWasInWater = false;
				bool mWasBoss = false;
				int mPoof = 0;
			};
			Now gNow;
			Now gBefore;					// The trip
			bool gHasBefore = false;

			struct Paper
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
			};
			std::vector<Paper> gPapers;

			std::string gText;
			int gTextAge = 0;
			int gTextLeft = 0;

			enum Picture { PAPER = 0, STAMP, PUFF, LIVES, NUM_PICTURES };
			uint64 gKeys[NUM_PICTURES] = { 0 };

			const uint64 LIVES_ICON = rmx::getMurmur2_64(std::string_view("hud_lives_icon_sonic"));

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }
			Vec2f getPlace()		{ return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			bool isFacingLeft()		{ return (emu().readMemory8(0xffffb02a) & 0x01) != 0; }
			float getSpeed()		{ return (float)(int16)emu().readMemory16(0xffffb01c) / 256.0f; }		// Along the ground
			void setSpeed(float speed)
			{
				emu().writeMemory16(0xffffb01c, (uint16)(int16)roundToInt(speed * 256.0f));
				emu().writeMemory16(0xffffb018, (uint16)(int16)roundToInt(speed * 256.0f));
			}
			void holdStill()		{ emu().writeMemory16(0xffffb032, 0x05); }		// char.hlock_countdown: no steering
			int roll(int minimum, int maximum)  { return minimum + (int)(pranktools::roll() * (float)(maximum - minimum)); }

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				if (FILE* file = fopen(FILE_PATH, "r"))
				{
					char line[64];
					while (nullptr != fgets(line, sizeof(line), file))
					{
						char* value = strchr(line, '=');
						if (nullptr == value)
							continue;
						*value = 0;
						const uint32 number = (uint32)strtoul(value + 1, nullptr, 10);
						const std::string name = line;
						if (name == "met")				gRecord.mMet = (number != 0);
						else if (name == "unlocked")	gRecord.mUnlocked = (number != 0);
						else if (name == "chosen")		gRecord.mChosen = (number != 0);
						else if (name == "acts")		gRecord.mActs = number;
						else if (name == "fees")		gRecord.mFees = number;
						else if (name == "audits")		gRecord.mAudits = number;
						else if (name == "trips")		gRecord.mTrips = number;
					}
					fclose(file);
				}
			}

			void save()
			{
				char text[192];
				snprintf(text, sizeof(text), "met=%d\nunlocked=%d\nchosen=%d\nacts=%u\nfees=%u\naudits=%u\ntrips=%u\n", gRecord.mMet ? 1 : 0, gRecord.mUnlocked ? 1 : 0, gRecord.mChosen ? 1 : 0,
						 (unsigned)gRecord.mActs, (unsigned)gRecord.mFees, (unsigned)gRecord.mAudits, (unsigned)gRecord.mTrips);
				filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text, text + strlen(text)), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Norbert: could not save " << FILE_PATH);
				});
			}

			void talk(const std::string& text, int frames = 150)
			{
				gText = text;
				gTextAge = 0;
				gTextLeft = frames;
			}
			template<size_t N>
			void talk(const char* const (&lines)[N], int frames = 150)
			{
				static size_t last = 0;
				size_t index = (size_t)(svcGetSystemTick() >> 8) % N;
				if (index == last && N > 1)			// Not the same number twice in a row
					index = (index + 1) % N;
				last = index;
				talk(std::string(lines[index]), frames);
			}

			void makePicture(int picture, Bitmap& bitmap)
			{
				static const char* const PAPER_ART[] =
				{
					"#######..",
					"#.....##.",
					"#.---..##",
					"#.......#",
					"#.-----.#",
					"#.......#",
					"#.---xx.#",
					"#....xx.#",
					"#########"
				};
				// DENIED
				static const char* const STAMP_ART[] =
				{
					"###############################",
					"#.............................#",
					"#.###..####.#..#.###.####.###.#",
					"#.#..#.#....##.#..#..#....#..##",
					"#.#..#.###..#.##..#..###..#..##",
					"#.#..#.#....#..#..#..#....#..##",
					"#.###..####.#..#.###.####.###.#",
					"#.............................#",
					"###############################"
				};
				if (picture == LIVES)
				{
					// Sonic's, with other colors and another name
					const SpriteCollection::Item* item = SpriteCollection::instance().hasSprite(LIVES_ICON) ? SpriteCollection::instance().getSprite(LIVES_ICON) : nullptr;
					if (nullptr == item || !item->mUsesComponentSprite)
						return;
					bitmap = static_cast<const ComponentSprite*>(item->mSprite)->getBitmap();
					const int width = bitmap.getWidth();
					for (int k = 0; k < bitmap.getPixelCount(); ++k)
					{
						uint32& pixel = bitmap.getData()[k];
						const int x = k % width;
						const int y = k / width;
						if (x >= 17)
						{
							if (y < 8)
								pixel = 0;
							continue;
						}
						const int red = (int)(pixel & 0xff);
						const int blue = (int)((pixel >> 16) & 0xff);
						if (blue > red + 60)
							pixel = (red > 80) ? 0xff84cce8 : (blue > 180) ? 0xff5098c0 : 0xff2c5478;
						if (x >= 7 && x <= 14 && y >= 5 && y <= 11 && (x == 7 || x == 14 || y == 5 || y == 11) && !((x == 7 || x == 14) && (y == 5 || y == 11)))
							pixel = 0xff221a22;			// The glasses
					}
					static const char* const LETTERS[5] = { "#..#.###.##..##..###.##..###", "##.#.#.#.#.#.#.#.#...#.#..#.", "####.#.#.##..##..##..##...#.", "#.##.#.#.#.#.#.#.#...#.#..#.", "#..#.###.#.#.##..###.#.#..#." };
					for (int pass = 0; pass < 2; ++pass)
					{
						for (int y = 0; y < 5; ++y)
						{
							for (int x = 0; x < 28; ++x)
							{
								if (LETTERS[y][x] != '#')
									continue;
								for (int k = 0; k < ((pass == 0) ? 9 : 1); ++k)
								{
									const Vec2i place = (pass == 0) ? Vec2i(18 + x + k % 3, 1 + y + k / 3 - 1) : Vec2i(19 + x, 1 + y);
									if (place.x < width && place.y >= 0 && place.y < bitmap.getHeight())
										bitmap.setPixel(place.x, place.y, (pass == 0) ? 0xff000000 : (y < 2) ? 0xff90fcfc : 0xff24d8fc);
								}
							}
						}
					}
					return;
				}
				if (picture == PUFF)
				{
					bitmap.create(9, 9, 0);
					for (int y = 0; y < 9; ++y)
					{
						for (int x = 0; x < 9; ++x)
						{
							const int distance = (x - 4) * (x - 4) + (y - 4) * (y - 4);
							if (distance <= 18)
								bitmap.setPixel(x, y, (x + y < 8) ? 0xffffffff : 0xffe0d0c8);
						}
					}
					return;
				}
				const char* const* art = (picture == PAPER) ? PAPER_ART : STAMP_ART;
				const int width = (int)strlen(art[0]);
				bitmap.create(width, 9, 0);
				for (int y = 0; y < 9; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const char pixel = art[y][x];
						uint32 color = 0;
						if (picture == STAMP)
							color = (pixel == '#') ? 0xff2020e0 : 0xb0ffffff;
						else
							color = (pixel == '#') ? 0xff80706c : (pixel == '-') ? 0xffb8a090 : (pixel == 'x') ? 0xff4040e0 : ((x > 6 && y == 0) || (x > 7 && y == 1)) ? 0 : 0xffffffff;
						bitmap.setPixel(x, y, color);
					}
				}
			}

			void preparePictures()
			{
				if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				for (int k = 0; k < NUM_PICTURES; ++k)
				{
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_norbert_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					makePicture(k, sprite.accessBitmap());
					sprite.mOffset = (k == LIVES) ? Vec2i() : Vec2i(-sprite.getBitmap().getWidth() / 2, -sprite.getBitmap().getHeight() / 2);
					++item.mChangeCounter;
				}
			}

			void draw(int picture, const Vec2f& place, float scale, float angle, float alpha = 1.0f)
			{
				const Vec2i position(roundToInt(place.x) - (int)emu().readMemory16(0xffffee80), roundToInt(place.y) - (int)emu().readMemory16(0xffffee84));
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], position, 0, 0x40, 0xaf10, Color(1.0f, 1.0f, 1.0f, alpha), angle, Vec2f(scale, scale));
			}

			void throwPapers(int count)
			{
				for (int k = 0; k < count && gPapers.size() < 24; ++k)
				{
					Paper paper;
					paper.mPosition = getPlace();
					paper.mSpeed = Vec2f((pranktools::roll() - 0.5f) * 5.0f, -2.0f - pranktools::roll() * 2.5f);
					gPapers.push_back(paper);
				}
			}

			void updatePapers()
			{
				for (Paper& paper : gPapers)
				{
					// They sail down from one side to the other
					++paper.mAge;
					paper.mSpeed.x *= 0.96f;
					paper.mSpeed.y = std::min(paper.mSpeed.y + 0.14f, 0.9f);
					paper.mPosition += paper.mSpeed + Vec2f(std::sin((float)paper.mAge * 0.12f + paper.mSpeed.x) * 1.1f, 0.0f);
				}
				gPapers.erase(std::remove_if(gPapers.begin(), gPapers.end(), [](const Paper& paper) { return paper.mAge > 130; }), gPapers.end());
			}

			// Everything within reach, one after the other
			int bopAround(const Vec2f& place, float reach, int direction)
			{
				int count = 0;
				for (int k = 0; k < 8; ++k)
				{
					const uint32 address = petfollower::findBadnik(place, reach);
					if (address == 0)
						break;
					const float side = (float)emu().readMemory16(address + 0x10) - getPlace().x;
					if (direction != 0 && side * (float)direction < -24.0f)
						break;
					petfollower::bop(address);
					++count;
				}
				return count;
			}

			void updateWalking(bool onGround, bool rolling, bool steady)
			{
				const float speed = std::fabs(getSpeed());

				// Out of breath
				if (gNow.mStitch > 0)
				{
					--gNow.mStitch;
					if (onGround && steady)
					{
						setSpeed(getSpeed() * 0.88f);
						holdStill();
					}
					if (gNow.mStitch == 0)
						gNow.mRunning = 0;
					return;
				}
				gNow.mRunning = (onGround && !rolling && speed > 5.5f) ? gNow.mRunning + 1 : std::max(gNow.mRunning - (onGround ? 2 : 0), 0);
				if (gNow.mRunning > STITCH_AFTER && steady && onGround)
				{
					static const char* const LINES[5] = { "Phew! My side! Just a moment...", "Is it... much... further?", "Can't we take the elevator?", "I have a doctor's note!", "My chair has wheels, you know!" };
					talk(LINES);
					gNow.mStitch = STITCH_FRAMES;
					pranktools::playSound(0x36);			// Skids
					return;
				}

				// The shoelaces
				if (onGround && !rolling && speed > 3.0f && --gNow.mToTrip <= 0 && steady && gNow.mLying == 0)
				{
					static const char* const LINES[5] = { "My SHOELACES!", "Not again!", "WHOOPS! My papers!", "Who put that ground there?!", "I meant to do that!" };
					talk(LINES);
					gNow.mToTrip = roll(900, 1900);
					gNow.mTripping = true;
					gNow.mFlopping = false;
					++gRecord.mTrips;
					throwPapers(7);
					pranktools::push(clamp(getSpeed(), -5.0f, 5.0f) * 0.7f, -3.6f, true);
					pranktools::protect(100);
					gearsounds::play(Sound::PRANK);
				}
			}

			// A in the air: no insta-shield, no drop dash. He throws himself on his belly, and that's surprisingly good against badniks
			void updateFlop(bool onGround, bool jumping, uint8 pressed)
			{
				if (jumping)
					emu().writeMemory8(0xffffb02f, 1);			// The game thinks the second jump has been used
				if (jumping && gNow.mWasJumping && !gNow.mFlopping && !onGround && (pressed & 0x70) != 0)
				{
					static const char* const LINES[4] = { "GERONIMO!", "Paperweight!", "Look out below!", "WAAAAAH!" };
					talk(LINES, 60);
					gNow.mFlopping = true;
					emu().writeMemory16(0xffffb018, (uint16)(int16)((int16)emu().readMemory16(0xffffb018) / 3));
					emu().writeMemory16(0xffffb01a, 0xfd00);	// Up a bit first
					pranktools::playSound(0x62);
				}
				if (gNow.mFlopping && !onGround)
				{
					const int speed = (int16)emu().readMemory16(0xffffb01a);
					if (!jumping || speed < -0x500)				// A spring, or a badnik on the way
						gNow.mFlopping = false;
					else if (speed > -0x80)
						emu().writeMemory16(0xffffb01a, (uint16)std::min(speed + 0x60, 0x0b00));
				}
				else if (onGround && (gNow.mFlopping || (gNow.mTripping && gNow.mWasInAir)))
				{
					// SPLAT
					const bool flop = gNow.mFlopping;
					gNow.mFlopping = false;
					gNow.mTripping = false;
					gNow.mLying = LYING_FRAMES;
					gNow.mPoof = 20;
					pranktools::playSound(0x96);
					if (flop)
					{
						static const char* const LINES[4] = { "Ow. My tie.", "Nailed it.", "Oof!", "Is anybody watching?" };
						const int count = bopAround(getPlace(), 72.0f, 0);
						if (count > 1)
							talk(std::to_string(count) + " cases closed!");
						else
							talk(LINES, 90);
						pranktools::protect(60);
					}
				}
			}

			void updateAllergy(bool onGround, bool steady)
			{
				const int rings = emu().readMemory16(0xfffffe20);
				if (gNow.mRings >= 0 && rings > gNow.mRings && rings - gNow.mRings <= 10)
					gNow.mAllergy += rings - gNow.mRings;
				gNow.mRings = rings;
				if (gNow.mSneeze == 0)
				{
					if (gNow.mAllergy < gNow.mAllergyLimit || !onGround || !steady || gNow.mLying > 0)
						return;
					gNow.mSneeze = SNEEZE_FRAMES;
					gNow.mAllergy = 0;
					gNow.mAllergyLimit = roll(25, 45);
					talk("Ah... ahh... AHHH...", SNEEZE_FRAMES);
					return;
				}
				if (--gNow.mSneeze != 12)
					return;
				if (!pranktools::isFree())
				{
					gNow.mSneeze = 13;			// Holds it back
					return;
				}
				const int direction = isFacingLeft() ? -1 : 1;
				const int count = bopAround(getPlace() + Vec2f((float)direction * 90.0f, 0.0f), 130.0f, direction);
				pranktools::push((float)direction * -5.5f, -3.2f, false);
				throwPapers(3);
				talk((count > 0) ? "CHOOOO!! ...Oh. Bless ME." : "CHOOOO!! I'm allergic to rings.", 130);
				gearsounds::play(Sound::TAKE_OFF);
			}

			// His one great talent. Whoever gets audited is finished
			void updateAudit(bool onGround)
			{
				gNow.mAuditWait = std::max(gNow.mAuditWait - 1, 0);
				if (gNow.mAudit > 0)
				{
					if (emu().readMemory32(gNow.mTarget) == gNow.mTargetCode && petfollower::isBadnik(gNow.mTarget))
						gNow.mTargetPlace = Vec2f((float)emu().readMemory16(gNow.mTarget + 0x10), (float)emu().readMemory16(gNow.mTarget + 0x14));
					else if (gNow.mAudit > 14)
						gNow.mAudit = 0;			// Got away
					if (--gNow.mAudit == 24)
						pranktools::playSound(0x5f);
					if (gNow.mAudit == 14)
					{
						static const char* const LINES[4] = { "And that's THAT.", "Case closed.", "You should've kept the receipt.", "Next, please!" };
						petfollower::bop(gNow.mTarget);
						pranktools::playSound(0x3d);
						pranktools::playSound(0x33);
						pranktools::changeRings(AUDIT_RINGS);
						gNow.mRings += AUDIT_RINGS;		// Money doesn't make him sneeze, if it's from a fine
						++gRecord.mAudits;
						talk(LINES);
					}
					return;
				}
				const bool crouching = onGround && emu().readMemory8(0xffffb020) == 0x08 && emu().readMemory8(0xffffb03d) == 0;
				gNow.mCrouch = crouching ? gNow.mCrouch + 1 : 0;
				if (gNow.mCrouch < AUDIT_AFTER || gNow.mAuditWait > 0)
					return;
				gNow.mTarget = petfollower::findBadnik(getPlace(), AUDIT_REACH);
				gNow.mCrouch = 0;
				if (gNow.mTarget == 0)
					return;
				static const char* const LINES[4] = { "You're being AUDITED.", "Papers, please.", "Do you have a permit for that?", "Let me check my files..." };
				talk(LINES);
				gNow.mTargetCode = emu().readMemory32(gNow.mTarget);
				gNow.mTargetPlace = Vec2f((float)emu().readMemory16(gNow.mTarget + 0x10), (float)emu().readMemory16(gNow.mTarget + 0x14));
				gNow.mAudit = AUDIT_FRAMES;
				gNow.mAuditWait = AUDIT_WAIT;
			}

			void updateRemarks(uint8 state, bool onGround)
			{
				// 10% at each star post. It all goes to the Ring Bank at the end of the act, and a bit more
				const bool isNew = (gNow.mFrames < 90);		// What was before doesn't matter to him
				const uint8 starPost = emu().readMemory8(0xfffffe2a);
				if (starPost > gNow.mStarPost && !isNew)
				{
					const int rings = emu().readMemory16(0xfffffe20);
					const int fee = rings / 10;
					if (fee > 0)
					{
						pranktools::changeRings(-fee);
						gNow.mRings = rings - fee;
						gNow.mFees += (uint32)fee;
						talk("10% handling fee: " + std::to_string(fee) + (fee == 1 ? " ring." : " rings.") + " It's the rules!", 170);
					}
					else
					{
						talk("Please fill in this form. In triplicate.");
					}
				}
				gNow.mStarPost = starPost;

				if (state == 0x04 && !gNow.mWasHurt)
				{
					static const char* const LINES[5] = { "I'll be filing a COMPLAINT!", "HEY! I'm on my lunch break!", "OW! Who's insured for this?!", "I should've stayed in the office!", "Not the glasses!" };
					talk(LINES);
					throwPapers(5);
				}
				gNow.mWasHurt = (state == 0x04);

				const bool inWater = (emu().readMemory8(0xffffb02a) & 0x40) != 0;
				if (inWater && !gNow.mWasInWater)
				{
					static const char* const LINES[3] = { "My suit isn't waterproof!", "The documents! They're getting WET!", "I can't swim! Neither can Sonic!" };
					talk(LINES);
				}
				gNow.mWasInWater = inWater;

				const bool boss = isBossFight();
				if (boss && !gNow.mWasBoss && !isNew)
				{
					static const char* const LINES[3] = { "Dr. Robotnik? You forgot to sign page 4.", "Hello! It's about your taxes.", "Is this machine registered?" };
					talk(LINES, 200);
					gear::showNotice("Robotnik", "Oh no. Not HIM again!");
				}
				gNow.mWasBoss = boss;

				const bool stands = (onGround && getSpeed() == 0.0f && state == 0x02 && gNow.mLying == 0 && gNow.mCrouch == 0);
				gNow.mStanding = stands ? gNow.mStanding + 1 : 0;
				if (gNow.mStanding % 900 == 420)
				{
					static const char* const LINES[6] = { "Finally. A break.", "Did you know? My desk is 40 miles from here.", "One moment, I'm finishing form 27-B.", "Sonic said this job was EASY.", "I miss my stapler.", "Is it five o'clock yet?" };
					talk(LINES, 200);
				}
			}

			void stop()
			{
				gPlaying = false;
				gNow = Now();
				gPapers.clear();
				gTextLeft = 0;
			}

			void endTakeOver()
			{
				gTakesOver = false;
				gWaits = false;
				gAway = false;
				gComesBack = false;
				stop();
			}

			bool isChosenHere()
			{
				if (!gRecord.mChosen || !gRecord.mUnlocked)
					return false;
				const uint16 characters = emu().readMemory16(0xffffff08);
				return characters <= 1 && emu().readMemory8(0xffffb038) == 0 && extrachars::getPlaying() < 0 && !extrachars::getNumberedLook(characters).isSet() && !characterswap::isSwapped();
			}
		}


		namespace
		{
			// What he has done in the act so far counts for the time after the trip, too
			void leaveForTrip()
			{
				gAway = true;
				gAwayFrom = gZoneAct;
				gBefore = gPlaying ? gNow : Now();
				if (gPlaying)
					stop();
				if (gTakesOver && !gWaits)
				{
					gWaits = true;
					gComesBack = true;
				}
			}

			// True if it's the same act as before
			bool returnFromTrip(uint16 zoneAct)
			{
				gAway = false;
				gSwappedThere = false;
				if (gPlaying)
					stop();
				if (zoneAct == gAwayFrom)
				{
					gHasBefore = true;
					return true;
				}
				if (gComesBack)
					endTakeOver();
				return false;
			}

			// The game's code there is the same or a simple one, so it's just his looks (and his opinion)
			void updateInBonusStage(uint8 zone)
			{
				if (gComesBack && !gSwappedThere)
				{
					if (!characterswap::canSwapInBonusStage())
						return;
					characterswap::swapTo(0);						// If it was somebody else's turn, before Norbert's
					gSwappedThere = true;
				}
				if (!gComesBack && !isChosenHere())
				{
					if (gPlaying)
						stop();
					return;
				}
				preparePictures();
				if (!gPlaying)
				{
					gPlaying = true;
					gNow = Now();
					static const char* const GUMBALLS[3] = { "Free gumballs? There's always a catch.", "I'm not allowed to chew at work.", "Is this a team-building exercise?" };
					static const char* const SPHERES[3] = { "Who left all the lights on?!", "Up? I'm more of a ground floor person.", "Is this thing up to code?" };
					static const char* const SLOTS[3] = { "Gambling? With COMPANY rings?!", "The odds are terrible. I did the math.", "I'm getting dizzy. Is there a form for that?" };
					talk((zone == 0x13) ? GUMBALLS : (zone == 0x14) ? SPHERES : SLOTS, 200);
				}
				if (gTextLeft > 0)
				{
					++gTextAge;
					--gTextLeft;
				}
			}
		}


		const Record& get()
		{
			load();
			return gRecord;
		}

		void setChosen(bool chosen)
		{
			load();
			if (gRecord.mChosen == chosen)
				return;
			gRecord.mChosen = chosen;
			save();
		}

		bool canTakeOver()
		{
			// The ways of the others can be too much for Sonic's legs. And characters from the frameworks with own slots can't be put aside
			const uint16 selected = emu().readMemory16(0xffffff08);
			return !gTakesOver && !gPlaying && emu().readMemory8(0xffffb038) == 0 && !extrachars::isFromFramework(selected);
		}

		void takeOver()
		{
			load();
			gTakesOver = true;
			gWaits = true;
			RMX_LOG_INFO("Norbert: is on his way");
		}

		bool isTakingOver()		{ return gTakesOver && (!gWaits || gComesBack); }

		void reset()
		{
			if (gTakesOver || gPlaying)
				endTakeOver();
			gAway = false;
			gHasBefore = false;
			gSwappedThere = false;
			gActDone = false;
			gZoneAct = 0xffff;
		}

		bool isPlaying()		{ return gPlaying; }

		const Look& getLook()
		{
			static Look look;
			if (!look.isSet())
			{
				look.setName("NORBERT");
				look.setColor(Look::FUR, 0xff5098c0);
				look.setColor(Look::SKIN, 0xffb0d4fa);
				look.setColor(Look::SHOES, 0xff305284);
				look.mHash = Look::makeHash(rmx::getMurmur2_64(std::string_view("n3ds_norbert")));
			}
			return look;
		}

		void onControls(bool allowed, bool tripsAllowed, bool banished)
		{
			load();
			const uint8 state = emu().readMemory8(0xffffb005);
			const uint16 zoneAct = emu().readMemory16(0xfffffe10);
			const bool inLevel = emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0;
			const uint8 gameMode = emu().readMemory8(0xfffff600) & 0x7f;
			if ((!allowed || !inLevel) && tripsAllowed && !gActDone && (gameMode == 0x0c || gameMode == 0x34 || gameMode == 0x48))		// The level, a special stage, its results
			{
				const bool leaves = (emu().readMemory8(0xffffff97) != 0 || banished);			// global.in_extra_stage
				if (!gAway && leaves && gZoneAct != 0xffff && (gPlaying || isTakingOver()))
					leaveForTrip();
				if (gAway)
				{
					const uint8 zone = (uint8)(zoneAct >> 8);
					if (inLevel && zone >= 0x13 && zone <= 0x15)
						updateInBonusStage(zone);
					else
					{
						if (gPlaying)
							stop();
						if (!inLevel)
							gSwappedThere = false;
					}
					gZoneAct = 0xffff;
					return;
				}
			}
			if (gAway)
				returnFromTrip(zoneAct);
			if (allowed && inLevel && zoneAct == gZoneAct && state >= 0x06 && gPlaying && !gTakesOver)
				return;											// He was chosen, so it's him who loses the life
			if (!allowed || !inLevel || zoneAct != gZoneAct || state >= 0x06)
			{
				if (gTakesOver && !gWaits)
				{
					if (state == 0x06 && !gActDone)
					{
						gear::showNotice("Norbert", "I TOLD you I'm more of a desk person!");
						RMX_LOG_INFO("Norbert: didn't make it");
					}
					endTakeOver();
				}
				else if (gPlaying)
				{
					stop();
				}
				if (!allowed || !inLevel || state >= 0x06)
				{
					if (!inLevel)
						gZoneAct = 0xffff;
					return;
				}
				gActDone = false;
			}
			gZoneAct = zoneAct;
			if (emu().readMemory16(0xfffff63a) != 0)			// global.game.paused
				return;

			bool cameBack = false;
			if (gWaits)
			{
				if (!characterswap::canSwap() || gActDone)
					return;
				characterswap::swapTo(0);						// Only does something if it's a mod's character
				gWaits = false;
				cameBack = gComesBack;
				gComesBack = false;
			}
			const bool isSuper = (emu().readMemory8(0xfffffe19) != 0);
			const bool wanted = (gTakesOver || isChosenHere()) && !isSuper && emu().readMemory8(0xffffb038) == 0;
			if (!wanted)
			{
				if (gPlaying)
					stop();
				return;
			}
			preparePictures();
			if (!gPlaying)
			{
				gPlaying = true;
				gNow = Now();
				if (gHasBefore)
				{
					gNow.mFrames = gBefore.mFrames;
					gNow.mFees = gBefore.mFees;
					gHasBefore = false;
				}
				gNow.mStarPost = emu().readMemory8(0xfffffe2a);
				gNow.mToTrip = roll(500, 1000);
				gNow.mPoof = gTakesOver ? 24 : 0;
				if (cameBack)
				{
					static const char* const LINES[4] = { "Back to work. Already?", "That was my lunch break. It was too short.", "Did anybody notice I was gone?", "I kept the receipt. For the trip." };
					pranktools::playSound(0xaf);
					talk(LINES, 200);
				}
				else if (gTakesOver)
				{
					pranktools::playSound(0xaf);
					talk(gRecord.mMet ? "Hi, it's me again. Norbert." : "Hi! Norbert, from accounting. Sonic's cousin.", 220);
				}
				else if (state == 0x02)
				{
					static const char* const LINES[4] = { "Norbert, reporting for... running? Really?", "I brought my own pencils.", "Let's get this over with.", "Safety first! Where's the handrail?" };
					talk(LINES, 170);
				}
				if (!gRecord.mMet)
				{
					gRecord.mMet = true;
					save();
				}
				RMX_LOG_INFO("Norbert: here he is" << (gTakesOver ? ", because of a prank" : ""));
			}

			++gNow.mFrames;
			gNow.mPoof = std::max(gNow.mPoof - 1, 0);
			updatePapers();
			if (gTextLeft > 0)
			{
				++gTextAge;
				--gTextLeft;
			}
			if (gActDone)
				return;

			const uint8 flags = emu().readMemory8(0xffffb02a);
			const bool onGround = (flags & 0x02) == 0;
			const bool rolling = (flags & 0x04) != 0;
			const bool jumping = !onGround && emu().readMemory8(0xffffb040) != 0;
			const bool isFree = pranktools::isFree() && state == 0x02;
			const uint8 angle = emu().readMemory8(0xffffb026);
			const bool steady = isFree && !fairplay::isWaiting() && (angle < 0x0c || angle > 0xf4);		// Flat ground, and nothing going on
			if (isFree)
			{
				updateWalking(onGround, rolling, steady);
				updateFlop(onGround, jumping, emu().readMemory8(0xfffff605));

				// The spin dash makes him dizzy
				const uint8 spindash = emu().readMemory8(0xffffb03d);
				if (gNow.mLastSpindash == 1 && spindash == 0 && onGround && rolling && std::fabs(getSpeed()) > 6.0f && pranktools::roll() < 0.35f && !isBossFight())
				{
					setSpeed(-getSpeed());
					emu().writeMemory8(0xffffb02a, emu().readMemory8(0xffffb02a) ^ 0x01);
					talk("WRONG WAY! WRONG WAAAY!");
				}
				gNow.mLastSpindash = spindash;
			}
			else
			{
				gNow.mFlopping = false;
				gNow.mTripping = false;
				gNow.mLastSpindash = 0;
			}
			if (gNow.mLying > 0)
			{
				--gNow.mLying;
				if (!onGround || !isFree)
					gNow.mLying = 0;
				else if (steady)
				{
					setSpeed(getSpeed() * 0.8f);
					holdStill();
				}
			}
			updateAllergy(onGround, steady);
			updateAudit(onGround);
			updateRemarks(state, onGround);
			gNow.mWasInAir = !onGround;
			gNow.mWasJumping = jumping;
		}

		void onPostFrame()
		{
			const uint8 gameMode = emu().readMemory8(0xfffff600) & 0x7f;
			if (gameMode == 0x34)
			{
				// A special stage: seen from behind
				if (!gRecord.mChosen || !gRecord.mUnlocked || emu().readMemory16(0xffffff08) > 1 || extrachars::getPlaying() >= 0 || characterswap::isSwapped())
					return;
				const PaletteBase* palette = norbertart::getStagePalette();
				const SpriteManager& sprites = RenderParts::instance().getSpriteManager();
				const auto paint = [&](RenderItem* item)
				{
					if (item->getType() != RenderItem::Type::PALETTE_SPRITE)
						return;
					renderitems::PaletteSpriteInfo& sprite = *static_cast<renderitems::PaletteSpriteInfo*>(item);
					if ((sprite.mAtex & 0x1f0) == 0 && norbertart::isSonicFromBehind(sprite.mKey))
						sprite.mPrimaryPalette = sprite.mSecondaryPalette = palette;
				};
				for (RenderItem* item : sprites.getAddedItems())
					paint(item);
				for (int context = 0; context < RenderItem::NUM_LIFETIME_CONTEXTS; ++context)
				{
					for (RenderItem* item : sprites.getRenderItems((RenderItem::LifetimeContext)context))
						paint(item);
				}
				return;
			}
			if (gPlaying)
				gLooksLikeHim = true;
			else if (gLooksLikeHim && (gameMode != 0x0c || (emu().readMemory8(0xffffb005) < 0x06 && !isChosenHere())))
				gLooksLikeHim = false;
			if (!gLooksLikeHim || gameMode != 0x0c)
				return;
			norbertart::updatePalettes();

			const Vec2f place = getPlace();
			const Vec2i position((int)place.x - (int)emu().readMemory16(0xffffee80), (int)place.y - (int)emu().readMemory16(0xffffee84));
			const uint8 state = emu().readMemory8(0xffffb005);
			const bool onGround = pranktools::isOnGround();
			uint8 ownFrame = 0;
			if (state == 0x02 && (gNow.mFlopping || gNow.mLying > 0))
				ownFrame = FRAME_FLAT;
			else if (state == 0x02 && onGround && gNow.mSneeze > 0 && gNow.mSneeze < 26 && std::fabs(getSpeed()) < 1.0f)
				ownFrame = FRAME_SNEEZE;
			else if (state == 0x02 && onGround && gNow.mStitch > 0 && std::fabs(getSpeed()) < 0.5f)
				ownFrame = FRAME_TIRED + (((gNow.mStitch / 8) & 1) ? 1 : 0);

			const bool inIntro = (emu().readMemory16(0xfffffe10) == 0 && emu().readMemory16(0xffffee78) < 0x1200);		// Flying in at Angel Island, that's an object of its own
			const SpriteManager& sprites = RenderParts::instance().getSpriteManager();
			const auto change = [&](RenderItem* item)
			{
				if (item->getType() == RenderItem::Type::COMPONENT_SPRITE)
				{
					// The one next to the number of lives
					renderitems::ComponentSpriteInfo& sprite = *static_cast<renderitems::ComponentSpriteInfo*>(item);
					if (sprite.mKey == LIVES_ICON && SpriteCollection::instance().hasSprite(gKeys[LIVES]))
					{
						sprite.mKey = gKeys[LIVES];
						sprite.mCacheItem = SpriteCollection::instance().getSprite(gKeys[LIVES]);
					}
					return;
				}
				if (item->getType() != RenderItem::Type::PALETTE_SPRITE)
					return;
				renderitems::PaletteSpriteInfo& sprite = *static_cast<renderitems::PaletteSpriteInfo*>(item);
				if ((sprite.mAtex & 0x1e0) != 0x40 || !norbertart::isSonic(sprite.mKey))
					return;
				// On steep ground, he's drawn up to 20 pixels away from his own place
				if (!inIntro && (std::abs(sprite.mPosition.x - position.x) > 26 || std::abs(((sprite.mPosition.y - position.y + 0x400) & 0x7ff) - 0x400) > 26))
					return;			// Somebody else. (Some acts go round and round, from top to bottom)
				const uint64 key = (ownFrame != 0) ? norbertart::getFrameKey(ownFrame) : norbertart::getKey(sprite.mKey);
				const SpriteCollection::Item* picture = (key != 0) ? SpriteCollection::instance().getSprite(key) : nullptr;
				if (nullptr == picture || nullptr == picture->mSprite)
					return;
				if (ownFrame == FRAME_FLAT)
				{
					sprite.mTransformation = Transform2D();
					if (isFacingLeft())
						sprite.mTransformation.flipX();
					sprite.mPosition = position + Vec2i(0, onGround ? 11 : 0);
					sprite.mUseUpscaledSprite = false;
				}
				sprite.mKey = key;
				sprite.mCacheItem = picture;
				sprite.mPivotOffset = picture->mSprite->mOffset;
				sprite.mSize = picture->mSprite->getSize() * (sprite.mUseUpscaledSprite ? 3 : 1);
				sprite.mPrimaryPalette = &norbertart::getPalettes()[0];
				sprite.mSecondaryPalette = &norbertart::getPalettes()[1];
			};
			for (RenderItem* item : sprites.getAddedItems())
				change(item);
			for (int context = 0; context < RenderItem::NUM_LIFETIME_CONTEXTS; ++context)
			{
				for (RenderItem* item : sprites.getRenderItems((RenderItem::LifetimeContext)context))
					change(item);
			}

			for (const Paper& paper : gPapers)
				draw(PAPER, paper.mPosition, 1.0f, std::sin((float)paper.mAge * 0.12f) * 0.6f, saturate((float)(130 - paper.mAge) / 25.0f));
			if (gNow.mPoof > 0)
			{
				const float age = (float)(24 - gNow.mPoof);
				for (int k = 0; k < 8; ++k)
				{
					const float angle = (float)k * 0.785f;
					const Vec2f way(std::cos(angle) * (8.0f + age * 1.3f), std::sin(angle) * (gNow.mLying > 0 ? 4.0f : (8.0f + age)) + (gNow.mLying > 0 ? 14.0f : 0.0f));
					draw(PUFF, place + way, 1.4f - age * 0.045f, 0.0f, 0.9f);
				}
			}
			if (gNow.mAudit > 0 && gNow.mAudit <= 34)
			{
				// Comes down with a bang
				const float share = saturate((float)(gNow.mAudit - 24) / 10.0f);
				draw(STAMP, gNow.mTargetPlace + Vec2f(0.0f, -4.0f), 1.0f + share * 2.0f, -0.22f, 1.0f - share * 0.6f);
			}
		}

		void render(Drawer& drawer, int width, int height, bool playing)
		{
			if (!playing || !gPlaying || gTextLeft <= 0 || gText.empty())
				return;
			const Vec2f place = getPlace();
			const Vec2i mouth(roundToInt(place.x) - (int)emu().readMemory16(0xffffee80), roundToInt(place.y) - (int)emu().readMemory16(0xffffee84) - 26);
			pranktools::drawSpeech(drawer, width, height, gText, gTextAge, gTextLeft, mouth);
		}

		void onActCompleted()
		{
			if (!gPlaying)
				return;
			gActDone = true;
			++gRecord.mActs;
			const bool wholeAct = (gNow.mFrames > 40 * 60);
			if (gNow.mFees > 0)
			{
				const uint32 rings = gNow.mFees * 3;
				gRecord.mFees += rings;
				ringbank::payBonus(rings);
				gear::showNotice("Norbert", "Your handling fees, with interest: +" + std::to_string(rings) + " rings for your vault");
				gNow.mFees = 0;
			}
			if (gTakesOver && !gRecord.mUnlocked)
			{
				if (wholeAct)
				{
					gRecord.mUnlocked = true;
					gUnlockNotice = true;
					talk("We made it?! WE MADE IT! Can I do that again?", 300);
				}
				else
				{
					talk("That was quick! Next time, let me do a bit more.", 300);
				}
			}
			else
			{
				static const char* const LINES[4] = { "Done! Do I get overtime for this?", "Signed, sealed, delivered.", "And only four minutes late!", "I need a nap. And a new tie." };
				talk(LINES, 300);
			}
			save();
			RMX_LOG_INFO("Norbert: made it to the goal, " << gRecord.mActs << " acts now" << (gRecord.mUnlocked ? "" : ", still locked"));
		}

		bool takeUnlockNotice()
		{
			const bool result = gUnlockNotice;
			gUnlockNotice = false;
			return result;
		}
	}
}

#endif
