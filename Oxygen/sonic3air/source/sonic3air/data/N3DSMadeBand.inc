/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the marching band of Chimewood (celi's idea), a part of "N3DSMadeLocals.cpp"
*
*	One with a baton, and three of nine little badniks that look a lot like somebody, in step behind it.
*	It sees somebody, up goes the baton, and then it points: one after another plays what it's got.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

namespace band
{
	enum Who { MAJOR = 0, TRUMPET, TUBA, CYMBALS, DRUM, FLUTE, CLARINET, TROMBONE, SAX, TRIANGLE };
	enum Extra { NOTE = 0, BEAMED, BIG_NOTE, RIPPLE, SMALL_RIPPLE, STAR, SMALL_STAR };
	enum Doing { MARCHING = 0, BATON_UP, COMMANDING, DESPAIR, ALONE };

	const int MEMBERS = 3;
	const int GAP = 42;						// From one to the next
	const int REACH = 110;
	enum Pose { STANDS = 3, PLAYS = 4, BATON = 4, POINTS = 5, DISMAYED = 6 };		// The pictures before that are the four steps of the march
	const int PLAYING = 44;					// Before it's the next one's turn
	const int BREATHER = 130;
	const float SHOCK = 84.0f;				// That's how far it gets from the cymbals
	const int STUNNED = 54;

	struct Note
	{
		int mPicture = NOTE;
		Vec2f mPosition, mSpeed;
		float mWave = 0.0f;					// How far up and down, and where in it
		float mPhase = 0.0f;
		bool mBounces = false;
		int mTicks = 0;
	};
	struct Member
	{
		int mWho = TRUMPET;
		Vec2f mPosition;
		bool mToRight = false;
		bool mGone = false;
		int mPlays = 0;						// That many ticks yet
		float mSpeed = 0.0f;				// Without anybody to follow
	};
	struct Shock { Vec2f mPosition; int mTicks; bool mHasHit; };
	struct Wave { Vec2f mPosition; bool mToRight; int mTicks; bool mHasHit; };
	struct Band
	{
		int mHome = 0;
		bool mLeaderGone = false;
		Member mMembers[MEMBERS];
		int mNext = 0;
		int mBreather = 60;
		int mLost = 0;						// So many ticks without the one with the baton
		float mStride = 0.0f;
		std::vector<Vec2f> mTrail;			// Each pixel of its way, the newest one comes last
		std::vector<Note> mNotes;
		std::vector<Shock> mShocks;
		std::vector<Wave> mWaves;

		bool isOver() const
		{
			return mLeaderGone && mMembers[0].mGone && mMembers[1].mGone && mMembers[2].mGone && mNotes.empty() && mShocks.empty() && mWaves.empty();
		}
		bool isAlone() const				{ return mMembers[0].mGone && mMembers[1].mGone && mMembers[2].mGone; }
	};
	std::vector<Band> gBands;
	uint64 gPictures[madeband::NUM_PEOPLE][madeband::MOST_FRAMES] = {};
	int gStunned = 0;

	Band& getBand(const Visitor& visitor)
	{
		for (Band& band : gBands)
		{
			if (band.mHome == visitor.mX)
				return band;
		}
		gBands.emplace_back();
		Band& band = gBands.back();
		band.mHome = visitor.mX;
		// Three of nine, and never two of the same. It's the same three each time in the same place
		uint32 number = (uint32)visitor.mX * 2654435761u + (uint32)visitor.mY;
		for (int k = 0; k < MEMBERS; ++k)
		{
			for (;;)
			{
				number = number * 1664525u + 1013904223u;
				const int who = 1 + (int)((number >> 16) % madeband::NUM_MUSICIANS);
				if (!std::any_of(band.mMembers, band.mMembers + k, [who](const Member& member)  { return member.mWho == who; }))
				{
					band.mMembers[k].mWho = who;
					break;
				}
			}
		}
		return band;
	}

	// Everybody's in line again, behind the one with the baton. Who's gone stays gone
	void lineUp(const Act& act, const Visitor& visitor, const State& state)
	{
		Band& band = getBand(visitor);
		band.mTrail.clear();
		band.mNotes.clear();
		band.mShocks.clear();
		band.mWaves.clear();
		band.mNext = 0;
		band.mBreather = 60;
		const int back = state.mToRight ? -1 : 1;
		float y = state.mPosition.y;
		for (int k = MEMBERS * GAP + 4; k >= 0; --k)
		{
			const int x = visitor.mX + back * k;
			const int ground = getGround(act, visitor, x);
			if (ground > 0 && std::abs((float)ground - state.mPosition.y) < 60.0f)
				y = (float)ground;
			band.mTrail.emplace_back((float)x, y);
		}
		for (int k = 0; k < MEMBERS; ++k)
		{
			Member& member = band.mMembers[k];
			member.mPlays = 0;
			member.mToRight = state.mToRight;
			if (!band.mLeaderGone)
				member.mPosition = band.mTrail[band.mTrail.size() - 1 - (size_t)((k + 1) * GAP)];
		}
	}

	void addNote(Band& band, int picture, const Vec2f& from, const Vec2f& speed, float wave = 0.0f, float phase = 0.0f, bool bounces = false)
	{
		Note note;
		note.mPicture = picture;
		note.mPosition = from;
		note.mSpeed = speed;
		note.mWave = wave;
		note.mPhase = phase;
		note.mBounces = bounces;
		if (band.mNotes.size() < 12)
			band.mNotes.push_back(note);
	}

	// It has been pointed at
	void play(Band& band, const Member& member, const Character& character)
	{
		const float side = member.mToRight ? 1.0f : -1.0f;
		const Vec2f bell(member.mPosition.x + side * 20.0f, member.mPosition.y - 24.0f);
		Vec2f aim(character.mX - bell.x, character.mY - bell.y);
		aim *= 1.0f / std::max(std::sqrt(aim.x * aim.x + aim.y * aim.y), 1.0f);
		if (aim.x * side < 0.35f)
			aim = Vec2f(side * 0.8f, (aim.y < 0.0f) ? -0.6f : 0.6f);
		switch (member.mWho)
		{
			case TRUMPET:
				addNote(band, NOTE, bell, aim * 2.5f);
				mademusic::playKey(4, 0.9f, -1.0f, -1.0f);
				break;
			case FLUTE:
				addNote(band, NOTE, bell, aim * 3.3f);
				mademusic::playKey(6, 0.9f, -1.0f, -1.0f);
				break;
			case CLARINET:
				// Two that swing around each other
				addNote(band, NOTE, bell, aim * 1.9f, 15.0f, 0.0f);
				addNote(band, NOTE, bell, aim * 1.9f, 15.0f, 3.14f);
				mademusic::playKey(3, 0.9f, -1.0f, -1.0f);
				break;
			case TROMBONE:
				addNote(band, BEAMED, bell, Vec2f(side * 2.1f, -0.9f));
				addNote(band, BEAMED, bell, Vec2f(side * 2.1f, 0.25f));
				mademusic::playKey(1, 1.0f, -1.0f, -1.0f);
				break;
			case SAX:
				for (int k = 0; k < 3; ++k)
					addNote(band, (k == 1) ? BEAMED : NOTE, bell + Vec2f(side * (float)k * -13.0f, 0.0f), aim * 1.7f, 11.0f, (float)k * 1.1f);
				mademusic::playKey(2, 1.0f, -1.0f, -1.0f);
				break;
			case TUBA:
				addNote(band, BIG_NOTE, Vec2f(member.mPosition.x + side * 22.0f, member.mPosition.y - 44.0f), Vec2f(side * 1.35f, -2.6f), 0.0f, 0.0f, true);
				mademusic::playToot();
				break;
			case CYMBALS:
				band.mShocks.push_back({ Vec2f(member.mPosition.x + side * 14.0f, member.mPosition.y - 16.0f), 0, false });
				mademusic::playCrash(member.mPosition.x + side * 14.0f, member.mPosition.y - 30.0f);
				break;
			case DRUM:
				band.mWaves.push_back({ Vec2f(member.mPosition.x + side * 18.0f, member.mPosition.y), member.mToRight, 0, false });
				mademusic::playThump(1.0f);
				break;
			default:
				// "Ting."
				mademusic::playKey(6, 0.35f, member.mPosition.x + side * 22.0f, member.mPosition.y - 30.0f);
				break;
		}
	}

	// What's in the air, and on the ground. It goes on even when nobody's left who has played it
	void updateSounds(const Act& act, const Visitor& visitor, Band& band, Character& character)
	{
		const auto touches = [&](const Vec2f& position, float halfWidth, float halfHeight)
		{
			return character.mIsAlive && std::fabs(character.mX - position.x) < halfWidth + 8.0f && std::fabs(character.mY - position.y) < halfHeight + 14.0f;
		};
		for (size_t k = 0; k < band.mNotes.size(); )
		{
			Note& note = band.mNotes[k];
			++note.mTicks;
			note.mPosition += note.mSpeed;
			if (note.mBounces)
			{
				note.mSpeed.y += 0.14f;
				const int ground = getGround(act, visitor, roundToInt(note.mPosition.x));
				if (ground > 0 && note.mSpeed.y > 0.0f && note.mPosition.y > (float)ground - 10.0f && note.mPosition.y < (float)ground + 24.0f)
				{
					note.mPosition.y = (float)ground - 10.0f;
					note.mSpeed.y = -3.1f;
					mademusic::playThump(0.5f);
				}
			}
			const Vec2f place(note.mPosition.x, note.mPosition.y + std::sin((float)note.mTicks * 0.16f + note.mPhase) * note.mWave * std::min((float)note.mTicks / 16.0f, 1.0f));
			const float size = (note.mPicture == BIG_NOTE) ? 8.0f : 4.0f;
			if (touches(place, size, size))
				hurt(character, place.x);
			if (note.mTicks > 190)
				band.mNotes.erase(band.mNotes.begin() + k);
			else
				++k;
		}
		for (size_t k = 0; k < band.mShocks.size(); )
		{
			Shock& shock = band.mShocks[k];
			const float radius = (float)(++shock.mTicks) * 3.5f;
			const float dx = character.mX - shock.mPosition.x, dy = character.mY - shock.mPosition.y;
			const float distance = std::sqrt(dx * dx + dy * dy);
			if (!shock.mHasHit && std::fabs(distance - radius) < 12.0f && character.mCanBePushed && character.mIsAlive && eggrobos::canCharacterBeHurt())
			{
				shock.mHasHit = true;
				gStunned = STUNNED;
				playSound(SFX_CLANK);
			}
			if (radius >= SHOCK)
				band.mShocks.erase(band.mShocks.begin() + k);
			else
				++k;
		}
		for (size_t k = 0; k < band.mWaves.size(); )
		{
			Wave& wave = band.mWaves[k];
			wave.mPosition.x += wave.mToRight ? 2.6f : -2.6f;
			const int ground = getGround(act, visitor, roundToInt(wave.mPosition.x));
			const bool goesOn = (++wave.mTicks <= 64 && ground > 0 && std::abs((float)ground - wave.mPosition.y) < 12.0f);
			if (goesOn)
			{
				wave.mPosition.y = (float)ground;
				const float feet = character.mY + 19.0f;
				if (!wave.mHasHit && !character.mIsInAir && character.mIsAlive && character.mCanBePushed && std::fabs(character.mX - wave.mPosition.x) < 15.0f && std::fabs(feet - wave.mPosition.y) < 14.0f)
				{
					wave.mHasHit = true;
					throwUp(character, 0x560);
					playSound(SFX_SPRING);
				}
				++k;
			}
			else
				band.mWaves.erase(band.mWaves.begin() + k);
		}
	}

	// Somebody runs into it
	bool isPopped(const Vec2f& position, bool toRight, const Character& character, float up, float halfWidth, float halfHeight)
	{
		State one;
		one.mPosition = position;
		one.mToRight = toRight;
		return fight(one, character, up, halfWidth, halfHeight);
	}

	void update(const Act& act, const Visitor& visitor, State& state, Character& character)
	{
		Band& band = getBand(visitor);
		if (band.mTrail.empty())
			lineUp(act, visitor, state);
		updateSounds(act, visitor, band, character);

		const float dx = character.mX - state.mPosition.x;
		const float dy = character.mY - state.mPosition.y;
		if (!band.mLeaderGone)
		{
			bool isWalking = false;
			switch (state.mState)
			{
				case MARCHING:
				{
					isWalking = true;
					if (!walk(act, visitor, state, forward(state, 0.7f), REACH))
						state.mToRight = !state.mToRight;
					if (band.isAlone())
						setState(state, ALONE);
					else if (band.mBreather > 0)
						--band.mBreather;
					else if (std::fabs(dx) < 156.0f && dy > -110.0f && dy < 60.0f)
					{
						setState(state, BATON_UP);
						band.mNext = 0;
						mademusic::playKey(5, 0.8f, -1.0f, -1.0f);
					}
					break;
				}
				case BATON_UP:
					state.mToRight = (dx > 0.0f);
					if (state.mSince == 14)
						mademusic::playKey(5, 0.8f, -1.0f, -1.0f);
					if (state.mSince > 30)
						setState(state, COMMANDING);
					break;

				case COMMANDING:
				{
					state.mToRight = (dx > 0.0f);
					while (band.mNext < MEMBERS && band.mMembers[band.mNext].mGone)
						++band.mNext;
					if (band.mNext >= MEMBERS)
					{
						setState(state, MARCHING);
						band.mBreather = BREATHER;
						break;
					}
					// It points, they get ready, they play
					Member& member = band.mMembers[band.mNext];
					if (state.mSince == 1)
						member.mToRight = (character.mX > member.mPosition.x);
					if (state.mSince == 14)
					{
						member.mPlays = 24;
						play(band, member, character);
					}
					if (state.mSince >= PLAYING)
					{
						++band.mNext;
						setState(state, (member.mWho == TRIANGLE) ? DESPAIR : COMMANDING);
					}
					break;
				}
				case DESPAIR:
					// "A triangle?!"
					if (state.mSince > 56)
						setState(state, COMMANDING);
					break;

				default:
					// Nobody's left, so it has to do it itself
					isWalking = (state.mSince > 50);
					if (state.mSince == 50)
						state.mToRight = (dx > 0.0f);
					if (isWalking && !walk(act, visitor, state, forward(state, 1.9f), REACH + 70))
					{
						state.mToRight = !state.mToRight;
						state.mSince = 30;
						isWalking = false;
					}
					break;
			}
			if (isWalking)
			{
				Vec2f last = band.mTrail.back();
				for (int guard = 0; guard < 4 && std::fabs(state.mPosition.x - last.x) >= 1.0f; ++guard)
				{
					last.x += (state.mPosition.x > last.x) ? 1.0f : -1.0f;
					last.y = state.mPosition.y;
					band.mTrail.push_back(last);
				}
				if (band.mTrail.size() > 400)
					band.mTrail.erase(band.mTrail.begin(), band.mTrail.begin() + 200);
				const int step = (int)(band.mStride / 11.0f);
				band.mStride += (state.mState == ALONE) ? 1.9f : 0.7f;
				// A few quiet notes in step: it's a march, after all
				if (state.mState == MARCHING && (int)(band.mStride / 11.0f) != step && std::fabs(dx) < 220.0f && std::fabs(dy) < 160.0f)
				{
					static const int MARCH[8] = { 0, 2, 4, 2, 0, 2, 4, 6 };
					if (step & 1)
						mademusic::playKey(MARCH[(step / 2) & 7], 0.22f, -1.0f, -1.0f);
					else
						mademusic::playThump(0.16f);
				}
			}
			if (isPopped(state.mPosition, state.mToRight, character, 30.0f, 9.0f, 26.0f))
			{
				band.mLeaderGone = true;
				for (int k = 0; k < MEMBERS; ++k)
				{
					Member& member = band.mMembers[k];
					member.mPlays = 0;
					member.mSpeed = ((character.mX > member.mPosition.x) ? -1.0f : 1.0f) * (1.5f + 0.22f * (float)((member.mWho * 5) % 4));
				}
			}
		}
		else
			++band.mLost;

		for (int k = 0; k < MEMBERS; ++k)
		{
			Member& member = band.mMembers[k];
			if (member.mGone)
				continue;
			if (member.mPlays > 0)
				--member.mPlays;
			if (!band.mLeaderGone)
			{
				const size_t back = (size_t)((k + 1) * GAP);
				if (back < band.mTrail.size())
				{
					const Vec2f place = band.mTrail[band.mTrail.size() - 1 - back];
					if (place.x != member.mPosition.x && state.mState == MARCHING)
						member.mToRight = (place.x > member.mPosition.x);
					member.mPosition = place;
				}
			}
			else if (band.mLost > 24)
			{
				// Nobody tells them what to do! They run in circles
				State one;
				one.mPosition = member.mPosition;
				if (!walk(act, visitor, one, member.mSpeed, REACH + 90))
					member.mSpeed = -member.mSpeed;
				member.mPosition = one.mPosition;
				member.mToRight = (member.mSpeed > 0.0f);
			}
			if (isPopped(member.mPosition, member.mToRight, character, 20.0f, 9.0f, 17.0f))
				member.mGone = true;
		}
		if (band.isOver())
			state.mGone = true;
	}

	void updateStunned(const Character& character)
	{
		if (gStunned <= 0)
			return;
		--gStunned;
		// Jumping shakes it off
		if (!character.mCanBePushed || (character.mIsInAir && character.mSpeedY < -0x300))
		{
			gStunned = 0;
			return;
		}
		emu().writeMemory16(0xffffb018, 0);
		emu().writeMemory16(0xffffb01c, 0);
		emu().writeMemory16(0xffffb032, 2);					// Left and right don't do anything
		if ((emu().readMemory8(0xffffb02a) & 0x04) && !character.mIsInAir)
			emu().writeMemory8(0xffffb020, 0x02);
	}

	void addPicture(int who, int frame, const Vec2f& position, uint16 queue, int cameraX, int cameraY, bool flip)
	{
		const uint64 key = gPictures[who][frame];
		if (key == 0)
			return;
		RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(roundToInt(position.x) - cameraX, roundToInt(position.y) - cameraY), 0, flip ? 0x01 : 0x00, queue);
	}

	void draw(const Visitor& visitor, const State& state, int cameraX, int cameraY)
	{
		Band& band = getBand(visitor);
		const int step = (int)(band.mStride / 8.0f) & 3;		// Everybody in step, it's a good band
		for (int k = MEMBERS - 1; k >= 0; --k)
		{
			const Member& member = band.mMembers[k];
			if (member.mGone)
				continue;
			int frame = (state.mState == MARCHING) ? step : STANDS;
			Vec2f position = member.mPosition;
			if (band.mLeaderGone)
			{
				// First they notice, then they run
				frame = (band.mLost > 24) ? ((gTicks / 3 + k) & 3) : STANDS;
				if (band.mLost < 14)
					position.y -= std::sin((float)band.mLost / 14.0f * 3.14f) * 12.0f;
			}
			else if (member.mPlays > 0)
				frame = PLAYS;
			else if (state.mState == COMMANDING && band.mNext == k && state.mSince < 14)
				position.y -= (float)((state.mSince / 3) & 1);			// It takes a deep breath
			addPicture(member.mWho, frame, position, NORMAL, cameraX, cameraY, member.mToRight);
		}
		if (!band.mLeaderGone)
		{
			int frame = (state.mState == MARCHING) ? step : STANDS;
			if (state.mState == BATON_UP)
				frame = BATON;
			else if (state.mState == COMMANDING)
				frame = (state.mSince < PLAYING - 10) ? POINTS : BATON;
			else if (state.mState == DESPAIR || (state.mState == ALONE && state.mSince < 50))
				frame = DISMAYED;
			addPicture(MAJOR, frame, state.mPosition, NORMAL, cameraX, cameraY, state.mToRight);
		}
		for (const Note& note : band.mNotes)
		{
			const Vec2f place(note.mPosition.x, note.mPosition.y + std::sin((float)note.mTicks * 0.16f + note.mPhase) * note.mWave * std::min((float)note.mTicks / 16.0f, 1.0f));
			if (note.mTicks < 176 || (note.mTicks & 2))
				addPicture(madeband::EXTRAS, note.mPicture, place, SHOTS, cameraX, cameraY, false);
		}
		for (const Shock& shock : band.mShocks)
		{
			// A ring of sparks that gets wider
			const float radius = (float)shock.mTicks * 3.5f;
			for (int k = 0; k < 14; ++k)
			{
				const float angle = (float)k * 0.4488f + (float)shock.mTicks * 0.03f;
				addPicture(madeband::EXTRAS, ((k + shock.mTicks / 3) & 1) ? STAR : SMALL_STAR, shock.mPosition + Vec2f(std::cos(angle), std::sin(angle)) * radius, SHOTS, cameraX, cameraY, false);
			}
		}
		for (const Wave& wave : band.mWaves)
			addPicture(madeband::EXTRAS, ((wave.mTicks / 4) & 1) ? SMALL_RIPPLE : RIPPLE, wave.mPosition, SHOTS, cameraX, cameraY, false);
	}

	void drawStunned(int cameraX, int cameraY)
	{
		if (gStunned <= 0)
			return;
		const float x = (float)emu().readMemory16(0xffffb010), y = (float)(int16)emu().readMemory16(0xffffb014);
		for (int k = 0; k < 4; ++k)
		{
			const float angle = (float)gTicks * 0.13f + (float)k * 1.571f;
			const float depth = std::sin(angle);
			addPicture(madeband::EXTRAS, (depth > 0.0f) ? STAR : SMALL_STAR, Vec2f(x + std::cos(angle) * 17.0f, y - 24.0f + depth * 4.0f), (depth > 0.0f) ? FRONT : BEHIND, cameraX, cameraY, false);
		}
	}

	void prepare()
	{
		for (int who = 0; who < madeband::NUM_PEOPLE; ++who)
		{
			for (int frame = 0; frame < madeband::getNumFrames(who); ++frame)
			{
				Bitmap bitmap;
				Vec2i origin;
				madeband::paint(who, frame, bitmap, origin);
				gPictures[who][frame] = rmx::getMurmur2_64(String(0, "n3ds_madeband_%d_%d", who, frame));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gPictures[who][frame]);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap() = bitmap;
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}
		}
	}

	void clear()
	{
		gBands.clear();
		gStunned = 0;
	}
}
