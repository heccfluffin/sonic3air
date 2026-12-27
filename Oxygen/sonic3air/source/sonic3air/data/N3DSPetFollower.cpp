/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pet comes along (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSPetFollower.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/Game.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSPetArt.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSPet.h"
#include "oxygen/platform/3ds/N3DSShop.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <deque>


namespace n3ds
{
	namespace petfollower
	{
		namespace
		{
			using gear::PetThing;

			const float DISTANCE = 32.0f;			// Behind the character, along the way it came
			const float DISTANCE_PARTNER = 56.0f;	// Tails is there already
			const int REST_AFTER = 14;				// Frames of standing around. Then it sits down next to the character
			const float FLYING_HEIGHT = 30.0f;		// Of its middle above the ground
			const float LARGE = 52.0f;				// Those get half as large: it's a pet, not a boss
			const size_t MAX_WAY = 160;
			const int NAP_AFTER = 12 * 60;
			const int HEART_AFTER = 5 * 60;
			const int SEARCH_EVERY[pet::MAX_LEVEL + 1] = { 0, 0, 50 * 60, 45 * 60, 40 * 60, 35 * 60 };		// By level
			const int FLIGHT = 50;					// Frames there, and as many back
			const int SAVED_RINGS = 10;
			const int BOP_EVERY[pet::MAX_LEVEL + 1] = { 0, 0, 0, 20 * 60, 14 * 60, 9 * 60 };
			const float BOP_REACH = 125.0f;
			const int LOW_AIR = 16;					// Seconds. The music starts at 12
			const int NOTHING_LEFT = 4 * 60;		// This long without rings and shield, then there's help

			gear::PetPicture gPicture;
			bool gIsLarge = false;
			bool gIsReady = false;
			uint64 gKeys[2 + (int)PetThing::_NUM] = { 0 };

			struct Bubble
			{
				PetThing mThing = PetThing::HEART;
				int mFrames = 0;
			};

			bool gActive = false;					// In a level, and it's there
			std::deque<Vec2f> gWay;					// Where the character's feet were, the latest first
			Vec2f gPosition;						// Its own feet
			bool gToRight = false;
			int gFrames = 0;
			int gSeconds = 0;						// Of the act so far
			int gIdle = 0;
			bool gIsMoving = false;
			bool gHasRest = false;
			Vec2f gRest;
			bool gInFront = false;					// Of the level's front parts, like the character
			Bubble gBubble;
			int gBubblePause = 0;

			int gSearch = 0;						// Counts up while running around
			int gFlight = 0;						// 0 for not looking for a ring right now
			Vec2f gFlightStart;
			float gFlightWay = 0.0f;
			bool gToldAboutRing = false;
			enum class Carry { RINGS, AIR, SHIELD };
			Carry gCarry = Carry::RINGS;
			bool gHasBroughtAir = false;			// Each once in an act, too
			bool gHasBroughtShield = false;
			int gNothingLeft = 0;

			uint32 gBopTarget = 0;					// The badnik's address in the game's memory, 0 for none
			uint32 gBopCode = 0;
			int gBopTime = 0;
			int gBopWait = 0;
			int gReturning = 0;						// Frames, not as fast as usual then
			bool gToldAboutBop = false;

			uint16 gAct = 0xffff;
			bool gHasSaved = false;					// Once in each act
			int gLastRings = 0;
			int gLost = 0;
			int gGiveBack = 0;
			uint32 gLastScore = 0;
			int gWalked = 0;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void show(PetThing thing, int frames = 50)
			{
				gBubble.mThing = thing;
				gBubble.mFrames = frames;
			}

			void setSprite(int index, const Bitmap& bitmap, const Vec2i& origin)
			{
				gKeys[index] = rmx::getMurmur2_64(String(0, "n3ds_pet_%d", index));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[index]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap() = bitmap;
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			// One thing for each frame of the game: the art has to be unpacked first
			void prepare()
			{
				const pet::Look look = pet::get().getLook();
				if (look != gPicture.getLook())
				{
					gPicture.set(look);
					gIsReady = false;
				}
				if (gIsReady && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				if (gPicture.prepare())
					return;
				if (!gPicture.isReady())
					return;
				gIsLarge = (float)std::max(gPicture.getBodySize().x, gPicture.getBodySize().y) > LARGE;
				for (int k = 0; k < 2; ++k)
				{
					// Its origin is on the ground here
					Vec2i origin = gPicture.getOrigin(k) + Vec2i(0, gPicture.getBottom());
					if (gIsLarge)
						setSprite(k, gear::makeHalfSize(gPicture.getFrame(k)), Vec2i(origin.x / 2, origin.y / 2));
					else
						setSprite(k, gPicture.getFrame(k), origin);
				}
				for (int k = 0; k < (int)PetThing::_NUM; ++k)
				{
					const Bitmap& bitmap = gear::getPetThing((PetThing)k);
					setSprite(2 + k, bitmap, Vec2i(bitmap.getWidth() / 2, bitmap.getHeight()));
				}
				gIsReady = true;
			}

			void addRings(int rings)
			{
				emu().writeMemory16(0xfffffe20, (uint16)std::min((int)emu().readMemory16(0xfffffe20) + rings, 999));
				emu().writeMemory8(0xfffffe1d, 1);
				AudioOut::instance().playAudioDirect(0x33, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
				gLastRings = emu().readMemory16(0xfffffe20);
			}

			std::string getName()	{ return badniks::getInfo(gPicture.getLook().mKind).mName; }

			void restart(const Vec2f& feet)
			{
				gWay.clear();
				gWay.push_front(feet);
				gPosition = feet;
				gFlight = 0;
				gBopTarget = 0;
				gReturning = 0;
				gIdle = 0;
				gHasRest = false;
				gBubble = Bubble();
			}

			float getDistance()		{ return (emu().readMemory32(0xffffb04a) != 0) ? DISTANCE_PARTNER : DISTANCE; }

			// A place next to the character, behind it if there's some ground
			bool findRest(const Vec2f& feet)
			{
				const bool toLeft = (emu().readMemory8(0xffffb02a) & 0x01) != 0;
				for (int side = 0; side < 2; ++side)
				{
					const int direction = (toLeft == (side == 0)) ? 1 : -1;
					const int x = roundToInt(feet.x) + direction * (int)getDistance();
					const int top = roundToInt(feet.y) - 26;
					if (x < 16 || robotnikraid::isSolid(x, top) || robotnikraid::isSolid((x + roundToInt(feet.x)) / 2, top))
						continue;			// A wall
					for (int y = top + 2; y < top + 54; y += 2)
					{
						if (!robotnikraid::isSolid(x, y))
							continue;
						gRest = Vec2f((float)x, (float)y);
						return true;
					}
				}
				return false;
			}

			// Where it wants to be: some way behind, wherever the character ran, jumped or looped
			Vec2f getGoal()
			{
				float left = getDistance();
				for (size_t k = 1; k < gWay.size(); ++k)
				{
					const Vec2f step = gWay[k] - gWay[k - 1];
					const float length = std::sqrt(step.x * step.x + step.y * step.y);
					if (length >= left && length > 0.0f)
						return gWay[k - 1] + step * (left / length);
					left -= length;
				}
				return gWay.back();
			}

			// ----- Bopping badniks -----

			// A badnik as the game sees it: one hit is enough, and it's on the screen. The game's own list of what can be touched
			// has them all; Tails' Super Flickies choose from it in the same way
			bool isBadnikAt(uint32 address)
			{
				const uint8 attributes = emu().readMemory8(address + 0x28);
				if (attributes == 0 || (attributes & 0xc0) != 0 || emu().readMemory8(address + 0x29) != 0 || (emu().readMemory8(address + 0x04) & 0x80) == 0)
					return false;
				static const uint32 NO_BADNIKS[] = { 0x076f46, 0x07f344, 0x07f4fa, 0x041d32, 0x031754, 0x032e7e, 0x032eaa, 0x02cfa8 };		// Parts of bosses, the sand cork, balloons, bumpers and star posts
				const uint32 code = emu().readMemory32(address);
				return code != 0 && std::find(std::begin(NO_BADNIKS), std::end(NO_BADNIKS), code) == std::end(NO_BADNIKS);
			}

			Vec2f getPlace(uint32 address)	{ return Vec2f((float)emu().readMemory16(address + 0x10), (float)emu().readMemory16(address + 0x14)); }

			uint32 findClosest(const Vec2f& feet, float reach)
			{
				uint32 best = 0;
				float bestDistance = reach;
				const int size = std::min((int)emu().readMemory16(0xffffe380), 0x7e);
				for (int k = 0; k < size; k += 2)
				{
					const uint32 address = 0xffff0000 + emu().readMemory16(0xffffe382 + k);
					if (address < 0xffffb094 || address >= 0xffffcfcb - 0x4a || !isBadnikAt(address))
						continue;
					const Vec2f way = getPlace(address) - feet + Vec2f(0.0f, 16.0f);
					const float distance = std::sqrt(way.x * way.x + way.y * way.y);
					if (distance < bestDistance)
					{
						best = address;
						bestDistance = distance;
					}
				}
				return best;
			}

			// Like the game does it when a character destroys one
			void bopIt(uint32 address)
			{
				const uint8 flags = emu().readMemory8(address + 0x2a);
				if (flags & 0x04)
				{
					const uint32 parent = 0xffff0000 + emu().readMemory16(address + 0x3c);
					emu().writeMemory8(parent, emu().readMemory8(parent) & ~(1 << (emu().readMemory8(address + 0x3b) & 0x07)));		// It stays away
				}
				emu().writeMemory8(address + 0x2a, flags | 0x80);
				emu().writeMemory16(address + 0x3e, 0);				// "100"
				emu().writeMemory32(address, 0x01e5e0);				// SmallExplosion.BaseUpdate
				emu().writeMemory8(address + 0x05, 0);
				emu().writeMemory32(0xfffffe26, emu().readMemory32(0xfffffe26) + 10);
				emu().writeMemory8(0xfffffe1f, 1);
			}

			void updateBop()
			{
				if (++gBopTime > 80 || emu().readMemory32(gBopTarget) != gBopCode || !isBadnikAt(gBopTarget))
				{
					gBopTarget = 0;				// It got away, or somebody was faster
					gBopWait = 3 * 60;
					gReturning = 30;
					return;
				}
				if (gBopTime < 14)				// "!"
					return;
				const Vec2f way = getPlace(gBopTarget) + Vec2f(0.0f, (float)gPicture.getBodySize().y * 0.5f) - gPosition;
				const float distance = std::sqrt(way.x * way.x + way.y * way.y);
				const float speed = std::min(2.0f + (float)(gBopTime - 14) * 0.8f, 11.0f);
				gToRight = (way.x > 0.0f);
				if (distance > speed + 6.0f)
				{
					gPosition = gPosition + way * (speed / distance);
					return;
				}
				bopIt(gBopTarget);
				RMX_LOG_INFO("Pet: " << getName() << " bopped a badnik (" << rmx::hexString(gBopCode, 6) << ")");
				gLastScore = emu().readMemory32(0xfffffe26);
				gBopTarget = 0;
				gBopWait = BOP_EVERY[gPicture.getLook().mLevel];
				gReturning = 40;
				show(PetThing::STAR, 50);
				if (!gToldAboutBop)
					gear::showNotice(getName(), "bopped a badnik for you! No hard feelings.");
				gToldAboutBop = true;
			}

			// ----- Bringing things -----

			bool isUnderwater()		{ return (emu().readMemory8(0xffffb02a) & 0x40) != 0; }
			bool hasShield()		{ return (emu().readMemory8(0xffffb02b) & 0x73) != 0 || emu().readMemory8(0xfffffe19) != 0; }		// Invincible or Super is even better

			void startFlight(Carry carry, float way)
			{
				gCarry = carry;
				gFlight = (carry == Carry::AIR) ? 20 : 1;		// That one's urgent
				gFlightStart = gPosition;
				gFlightWay = way;
				show(PetThing::SURPRISE, 26);
			}

			void deliver(int level)
			{
				show(PetThing::HEART);
				if (gCarry == Carry::AIR)
				{
					gHasBroughtAir = true;
					emu().writeMemory8(0xffffb02c, 30);
					AudioOut::instance().playAudioDirect(0x44, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
					gear::showNotice(getName(), "brought you some air!");
					RMX_LOG_INFO("Pet: " << getName() << " brought air");
					return;
				}
				if (gCarry == Carry::SHIELD)
				{
					gHasBroughtShield = true;
					if (!hasShield())
					{
						const bool given = !isUnderwater() && Game::instance().giveShield(shop::SHIELD_CLASSIC);
						if (!given && !Game::instance().giveShield(shop::SHIELD_BUBBLE))
							return;
						AudioOut::instance().playAudioDirect(given ? 0x3a : 0x3f, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
						gear::showNotice(getName(), "brought you a shield!");
						RMX_LOG_INFO("Pet: " << getName() << " brought a shield");
					}
					return;
				}
				const int rings = (level >= pet::MAX_LEVEL) ? 5 : (level >= pet::LEVEL_SAVES_RINGS) ? 3 : (level >= pet::LEVEL_KNOWS_TRICK) ? 2 : 1;
				addRings(rings);
				RMX_LOG_INFO("Pet: " << getName() << " found " << rings << " rings");
				if (!gToldAboutRing)
					gear::showNotice(getName(), "found " + ((rings == 1) ? std::string("a ring") : (std::to_string(rings) + " rings")) + " for you!");
				gToldAboutRing = true;
				gSearch = 0;
			}

			void updateFlight(const Vec2f& feet, int level)
			{
				++gFlight;
				if (gFlight <= 24)			// Something's over there!
					return;
				const int frame = gFlight - 24;
				const auto ease = [](float x)  { return x * x * (3.0f - 2.0f * x); };
				if (frame <= FLIGHT)
				{
					const float share = ease((float)frame / (float)FLIGHT);
					gPosition = gFlightStart + Vec2f(gFlightWay * share, -60.0f * share);
				}
				else if (frame <= FLIGHT * 2)
				{
					const float share = ease((float)(frame - FLIGHT) / (float)FLIGHT);
					const Vec2f far = gFlightStart + Vec2f(gFlightWay, -60.0f);
					gPosition = far + (feet - far) * share;
				}
				else
				{
					deliver(level);
					gFlight = 0;
				}
			}
		}


		bool isBadnik(uint32 address)								{ return isBadnikAt(address); }
		uint32 findBadnik(const Vec2f& position, float reach)		{ return findClosest(position, reach); }
		void bop(uint32 address)									{ bopIt(address); }

		void onControls(bool allowed, bool helps)
		{
			const bool wanted = allowed && pet::get().isFollowing() && pet::get().getCurrent() >= 0 && features::isOn(features::Feature::SONIC_GEAR) && (emu().readMemory8(0xfffff600) & 0x7f) == 0x0c;
			if (!wanted)
			{
				gActive = false;
				return;
			}
			prepare();
			if ((int8)emu().readMemory8(0xfffff711) <= 0 || !gIsReady)		// global.level_started
			{
				gActive = false;
				gAct = 0xffff;
				return;
			}
			if (emu().readMemory16(0xfffff63a) != 0)						// global.game.paused
				return;

			const uint8 state = emu().readMemory8(0xffffb005);
			const uint16 act = emu().readMemory16(0xfffffe10);
			const Vec2f feet((float)emu().readMemory16(0xffffb010), (float)(emu().readMemory16(0xffffb014) + emu().readMemory8(0xffffb01e)));
			const int rings = emu().readMemory16(0xfffffe20);
			const uint32 score = emu().readMemory32(0xfffffe26);
			const int level = gPicture.getLook().mLevel;
			gSeconds = emu().readMemory8(0xfffffe23) * 60 + emu().readMemory8(0xfffffe24);
			if (!gActive || act != gAct)
			{
				if (act != gAct)
				{
					gHasSaved = gHasBroughtAir = gHasBroughtShield = false;
					gGiveBack = 0;
					gBopWait = 5 * 60;
				}
				gAct = act;
				gActive = true;
				gLastRings = rings;
				gLastScore = score;
				restart(feet);
			}
			++gFrames;
			if (gBubble.mFrames > 0)
				--gBubble.mFrames;
			if (gBubblePause > 0)
				--gBubblePause;
			gInFront = (emu().readMemory8(0xffffb00a) & 0x80) != 0;

			if (state != 0x02 && state != 0x04)			// The character is gone. How sad
			{
				gFlight = 0;
				gBopTarget = 0;
				gGiveBack = 0;
				gIsMoving = false;
				if (gBubble.mFrames == 0)
					show(PetThing::SURPRISE, 60);
				return;
			}

			const Vec2f moved = feet - gWay.front();
			const float distance = std::sqrt(moved.x * moved.x + moved.y * moved.y);
			if (distance > 160.0f)						// Taken somewhere else
			{
				restart(feet);
			}
			else if (distance >= 1.0f)
			{
				gWay.push_front(feet);
				if (gWay.size() > MAX_WAY)
					gWay.pop_back();
				if (gIdle > NAP_AFTER)
					show(PetThing::SURPRISE, 30);		// Time to go!
				gIdle = 0;
				gHasRest = false;
			}
			else if (++gIdle == REST_AFTER)
			{
				gHasRest = (state == 0x02 && (emu().readMemory8(0xffffb02a) & 0x02) == 0 && findRest(feet));
			}

			const bool canHelp = helps && state == 0x02 && !isBossFight();
			if (gBopWait > 0)
				--gBopWait;
			const bool hasNothing = (rings == 0 && !hasShield() && gGiveBack == 0);
			gNothingLeft = hasNothing ? (gNothingLeft + 1) : 0;
			if (canHelp && gFlight == 0)
			{
				const float ahead = ((emu().readMemory8(0xffffb02a) & 0x01) != 0) ? -1.0f : 1.0f;
				const int air = emu().readMemory8(0xffffb02c);
				if (level >= pet::LEVEL_SAVES_RINGS && !gHasBroughtAir && isUnderwater() && air > 0 && air <= LOW_AIR)
				{
					gBopTarget = 0;
					startFlight(Carry::AIR, ahead * 50.0f);
				}
				else if (gBopTarget == 0 && level >= pet::LEVEL_BRINGS_SHIELD && !gHasBroughtShield && gNothingLeft >= NOTHING_LEFT && gSeconds >= 15)
				{
					startFlight(Carry::SHIELD, ahead * 230.0f);
				}
				else if (gBopTarget == 0 && gBopWait == 0 && level >= pet::LEVEL_BOPS_BADNIKS && (gFrames % 6) == 0)
				{
					gBopTarget = findClosest(feet, BOP_REACH);
					if (gBopTarget != 0)
					{
						gBopCode = emu().readMemory32(gBopTarget);
						gBopTime = 0;
						show(PetThing::SURPRISE, 24);
					}
				}
			}
			if (gBopTarget != 0 && !canHelp)
				gBopTarget = 0;

			if (gBopTarget != 0)
			{
				updateBop();
				gIsMoving = true;
			}
			else if (gFlight > 0)
			{
				const float before = gPosition.x;
				updateFlight(feet, level);
				if (gPosition.x != before)
					gToRight = (gPosition.x > before);
				gIsMoving = true;
				if (gFlight == 0)
				{
					gWay.clear();
					gWay.push_front(feet);
				}
			}
			else
			{
				Vec2f step = ((gHasRest ? gRest : getGoal()) - gPosition) * 0.3f;
				if (gReturning > 0)
				{
					--gReturning;
					step.x = clamp(step.x, -9.0f, 9.0f);
					step.y = clamp(step.y, -9.0f, 9.0f);
				}
				else if (gHasRest)
				{
					step.x = clamp(step.x, -2.5f, 2.5f);		// No hurry
					step.y = clamp(step.y, -3.0f, 3.0f);
				}
				gPosition = gPosition + step;
				gIsMoving = std::fabs(step.x) > 0.25f || std::fabs(step.y) > 0.5f;
				if (std::fabs(step.x) > 0.25f)
					gToRight = (step.x > 0.0f);
				else if (std::fabs(feet.x - gPosition.x) > 4.0f)
					gToRight = (feet.x > gPosition.x);		// It looks at its friend

				if (gIdle == HEART_AFTER)
					show(PetThing::HEART, 70);
				if (canHelp && level >= pet::LEVEL_FINDS_RINGS && gIdle < 30 && gGiveBack == 0 && ++gSearch >= SEARCH_EVERY[level] && gIsMoving)
				{
					startFlight(Carry::RINGS, ((emu().readMemory8(0xffffb02a) & 0x01) != 0) ? -230.0f : 230.0f);
				}
			}

			// Once in each act, it picks up some of the rings the character lost
			if (state == 0x04 && gLastRings > 0 && rings == 0)
			{
				show(PetThing::SURPRISE, 40);
				if (helps && !gHasSaved && level >= pet::LEVEL_SAVES_RINGS)
				{
					gHasSaved = true;
					gLost = std::min(gLastRings, SAVED_RINGS);
					gGiveBack = 150;
				}
			}
			if (gGiveBack > 0 && state == 0x02 && --gGiveBack == 0)
			{
				addRings(gLost);
				RMX_LOG_INFO("Pet: " << getName() << " saved " << gLost << " rings");
				show(PetThing::HEART, 70);
				gear::showNotice(getName(), "saved " + ((gLost == 1) ? std::string("one of your rings!") : (std::to_string(gLost) + " of your rings!")));
			}
			gLastRings = emu().readMemory16(0xfffffe20);

			// Another badnik popped? Awkward
			if (score != gLastScore)
			{
				const uint32 more = score - gLastScore;
				gLastScore = score;
				if (more >= 10 && more <= 1000 && gBubblePause == 0 && gBubble.mFrames == 0 && gFlight == 0)
				{
					show((gFrames & 1) ? PetThing::SURPRISE : PetThing::NOTE, 40);
					gBubblePause = 9 * 60;
				}
			}

			if (++gWalked >= 60 * 60)
			{
				gWalked = 0;
				const int before = pet::get().getLook().mLevel;
				pet::care(pet::Care::WALK);
				if (pet::get().getLook().mLevel > before)
					gear::showNotice(getName(), (before + 1 >= pet::MAX_LEVEL) ? ("is your BEST FRIEND now! " + pet::takeReward()) : ("is level " + std::to_string(before + 1) + " now! It " + pet::getSkill(before + 1) + "."));
			}
		}

		void onPostFrame()
		{
			if (!gActive || !gIsReady || eggrobos::isScreenFading())
				return;
			if ((emu().readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emu().readMemory8(0xfffff711) <= 0)
				return;
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const Vec2i camera(emu().readMemory16(0xffffee80), emu().readMemory16(0xffffee84));
			const int kind = gPicture.getLook().mKind;
			const bool flies = pet::canFly(kind);
			const bool sleeps = (gIdle > NAP_AFTER);
			float height = 0.0f;
			if (gFlight > 0 && !flies)
				height = 14.0f;						// They find a way
			else if (gBopTarget != 0 && gBopTime >= 14)
				height = 0.0f;						// Straight at it
			else if (flies && !sleeps)
				height = FLYING_HEIGHT - (float)gPicture.getBodySize().y * (gIsLarge ? 0.25f : 0.5f) + std::sin((float)gFrames * 0.07f) * 3.0f;
			else if (gIsMoving)
				height = std::fabs(std::sin((float)gFrames * 0.2f)) * 5.0f;		// Hop, hop, hop
			const int frame = sleeps ? 0 : flies ? ((gFrames / 7) & 1) : gIsMoving ? ((gFrames / 9) & 1) : 0;
			const Vec2i position(roundToInt(gPosition.x) - camera.x, roundToInt(gPosition.y - height) - camera.y);
			const uint8 flags = (gInFront ? 0x40 : 0) | (gToRight ? 0x01 : 0);
			const Vec2f scale(1.0f, sleeps ? (0.88f + std::sin((float)gFrames * 0.05f) * 0.04f) : 1.0f);
			spriteManager.drawCustomSprite(gKeys[frame], position, 0, flags, 0x9e00, Color::WHITE, 0.0f, scale);

			const int top = position.y - (gIsLarge ? (gPicture.getBodySize().y / 2) : gPicture.getBodySize().y) - 8;
			const int carrying = gFlight - 24 - FLIGHT;
			if (carrying > 0)
				spriteManager.drawCustomSprite(gKeys[2 + (int)((gCarry == Carry::AIR) ? PetThing::BUBBLE : (gCarry == Carry::SHIELD) ? PetThing::SHIELD : PetThing::RING)], Vec2i(position.x, position.y + 6), 0, flags & 0x40, 0x9e04, Color::WHITE);
			else if (gBubble.mFrames > 0)
				spriteManager.drawCustomSprite(gKeys[2 + (int)gBubble.mThing], Vec2i(position.x, top - ((gBubble.mFrames < 20) ? (20 - gBubble.mFrames) / 3 : 0)), 0, 0x40, 0x9e04, Color::WHITE);
			else if (sleeps)
			{
				const int phase = gFrames % 90;
				if (phase < 60)
					spriteManager.drawCustomSprite(gKeys[2 + (int)PetThing::SLEEP], Vec2i(position.x + 8 + phase / 8, top + 6 - phase / 4), 0, 0x40, 0x9e04, Color::WHITE);
			}
		}
	}
}

#endif
