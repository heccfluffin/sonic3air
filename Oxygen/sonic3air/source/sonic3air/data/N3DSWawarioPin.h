/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario goes bowling, and he's only got one pin. Part of "N3DSWawario.cpp", inside of its anonymous namespace.
*	He pulls somebody long, they pop into a pin with their own head on it, and may hop away from his ball. Slowly
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

			// ----- The human pin -----

			struct Pin
			{
				int mTicks = 0;				// Since nobody moves
				int mHit = 0;				// Since the ball met them
				float mX = 0.0f;			// How far they've hopped
				float mGround = 0.0f;		// Where the pin stands
				float mHopFrom = 0.0f;
				float mHopTo = 0.0f;
				int mHop = 0;
				int mHops = 0;
				float mBall = 0.0f;
				float mBallSpeed = 0.0f;
				Vec2f mHitAt;
				bool mIsOver = false;		// They have themselves back
			};
			Pin gPin;
			const int PIN_HERE = 46;
			const int PIN_GRIP = 138;
			const int PIN_PULL = 170;
			const int PIN_TUGS = 3;
			const int PIN_TUG = 28;
			const int PIN_POP = PIN_PULL + PIN_TUGS * PIN_TUG + 10;
			const int PIN_FAR = PIN_POP + 96;			// He goes to the other end of the lane
			const int PIN_AIM = PIN_FAR + 34;
			const int PIN_SWING = PIN_AIM + 290;
			const int PIN_THROW = PIN_SWING + 30;
			const int PIN_FREEZE = 10;
			const int PIN_FLIGHT = 84;
			const int PIN_TROPHY = 112;					// The last ones count from the hit
			const int PIN_RUNS = 262;
			const float PIN_RAISED = 27.0f;				// Their own feet don't reach the ground in there
			const float PIN_LANE = 150.0f;
			const float PIN_REACH = 84.0f;
			const int PIN_HOP = 24;
			const int PIN_REST = 15;

			float getPinLength(int ticks)
			{
				// Three tugs, and each of them wobbles a bit afterwards
				float length = 1.0f;
				for (int k = 0; k < PIN_TUGS; ++k)
				{
					const int since = ticks - PIN_PULL - k * PIN_TUG;
					if (since > 0)
						length += 0.27f * (1.0f - std::exp(-(float)since * 0.22f) * std::cos((float)since * 0.5f));
				}
				return length;
			}

			bool isPin()  { return gPin.mTicks >= PIN_POP && gPin.mHit < PIN_FREEZE; }

			void updateHops(uint16 input)
			{
				Pin& pin = gPin;
				const float ground = gKick.mFrom.y + 19.0f;
				if (pin.mHop > 0)
				{
					++pin.mHop;
					pin.mX = pin.mHopFrom + (pin.mHopTo - pin.mHopFrom) * saturate((float)pin.mHop / (float)PIN_HOP);
					if (pin.mHop == PIN_HOP)
						gearsounds::play(Sound::SQUEAK_STEP);
					if (pin.mHop >= PIN_HOP + PIN_REST)
						pin.mHop = 0;
				}
				else if (pin.mTicks > PIN_POP + 24 && pin.mHit == 0)
				{
					const bool left = (input & (uint16)ControlsIn::Button::LEFT) != 0;
					const bool right = (input & (uint16)ControlsIn::Button::RIGHT) != 0;
					if (left != right)
					{
						const float to = pin.mX + (left ? -8.0f : 8.0f);
						float there = 0.0f;
						// Not off a ledge, and not into a wall
						if (std::fabs(to) <= PIN_REACH && findGround(roundToInt(gKick.mFrom.x + to), roundToInt(pin.mGround) - 24, 40, there) && std::fabs(there - pin.mGround) < 13.0f)
						{
							pin.mHopFrom = pin.mX;
							pin.mHopTo = to;
							pin.mHop = 1;
							++pin.mHops;
						}
					}
				}
				float there = ground;
				if (findGround(roundToInt(gKick.mFrom.x + pin.mX), roundToInt(pin.mGround) - 24, 48, there))
					pin.mGround = there;
			}

			bool updatePin(int left)
			{
				Pin& pin = gPin;
				if (!gKick.mHolds && !pin.mIsOver)
				{
					const bool isGood = isFree() && isOnGround() && !isUntouchable() && !isRolling() && (emu().readMemory8(0xffffb02a) & 0x48) == 0;
					if (left < 1180)
						return false;
					if (!isGood)
						gTicks = 0;
					if (gTicks < 12)
						return true;
					const Vec2f character = getCharacter();
					gKick.mHolds = true;
					gKick.mFrom = character;
					pin = Pin();
					pin.mGround = character.y + 19.0f;
					gTaxTrip = TaxTrip();
					gToRight = (emu().readMemory8(0xffffb02a) & 0x01) == 0;
					gTaxTrip.mSide = gToRight ? 1.0f : -1.0f;
					gPosition = Vec2f(character.x, character.y + 19.0f);
					playSound(0xb3);
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					musiclock::onStop(0);
					place(character);
				}
				const uint16 input = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const int ticks = ++pin.mTicks;
				const Vec2f& from = gKick.mFrom;
				const float side = gTaxTrip.mSide;
				if (!pin.mIsOver)
				{
					ControlsIn::instance().removeInputFlags(0, 0x007f);
					emu().writeMemory8(0xffffb02e, 0x81);
				}

				const auto appear = [&](float x)
				{
					gTaxTrip.mBefore = gPosition;
					++gTaxTrip.mSpot;
					gTaxTrip.mWarped = ticks;
					gPosition = Vec2f(from.x + side * x, from.y + 19.0f);
					float ground = 0.0f;
					if (findGround(roundToInt(gPosition.x), roundToInt(gPosition.y) - 50, 120, ground))
						gPosition.y = ground;
					gToRight = (side > 0.0f);
					gearsounds::play((gTaxTrip.mSpot == 0) ? Sound::PRANK : Sound::CATCH);
					playSound(0x73);
				};
				if (ticks == PIN_HERE)
				{
					appear(-36.0f);
					startSong();
				}
				else if (ticks == PIN_FAR)
					appear(-PIN_LANE);

				static const char* const QUIET[3] = { "...", "...HUH?", "...OH NO." };
				static const char* const HELLOS[4] = { "YOU! YES, YOU! NICE SHAPE!", "WAWA'S MISSING ONE PIN!", "TALL, ROUND, HOLLOW... PERFECT!", "HOW DO YOU FEEL ABOUT SPORTS?" };
				static const char* const GRIPS[4] = { "A BIT SHORT, THOUGH...", "STAND UP STRAIGHT! STRAIGHTER!", "THIS WON'T HURT ME AT ALL!", "GROWING UP IS HARD! HEHEHE!" };
				static const char* const TADAS[4] = { "TA-DAAA! A PIN!", "LOOKS GOOD ON YOU!", "WHITE SUITS YOU! WAHAHA!", "AND THE HEAD COMES FREE!" };
				static const char* const AIMS[4] = { "NOW DON'T MOVE! WAWA'S AIMING!", "LITTLE TO THE LEFT... YOUR LEFT!", "WAWA'S BEST SPORT! AFTER EATING!", "THE TRICK IS TO CLOSE BOTH EYES!" };
				static const char* const CALMS[4] = { "SHHH! CONCENTRATING!", "WAIT, THE THUMB IS STUCK...", "AND... NO, NOT YET! AND...", "THE WIND IS WRONG! ...NOW IT'S FINE!" };
				static const char* const HOPS[4] = { "HEY! PINS DON'T HOP!", "WHERE DO YOU THINK YOU'RE GOING?", "OH, THAT'S CUTE! HOP HOP HOP!", "STAND STILL, YOU CHEATER!" };
				static const char* const SWINGS[3] = { "WAWAAAAA...", "HERE COMES THE BIG ONE!", "SAY GOODNIGHT!" };
				switch (ticks)
				{
					case 10:				shoutAny(QUIET, 32);			break;
					case PIN_HERE + 10:		shoutAny(HELLOS, 78, true);		break;
					case PIN_GRIP + 4:		shoutAny(GRIPS, 78, true);	playSound(0x59);	break;
					case PIN_POP:			gearsounds::play(Sound::PRANK);	playSound(0xb3);	break;
					case PIN_POP + 14:		shoutAny(TADAS, 76, true);		break;
					case PIN_FAR + 16:		shoutAny(AIMS, 96);				break;
					case PIN_AIM + 168:		shoutAny(CALMS, 84);			break;
					case PIN_SWING - 2:		shoutAny(SWINGS, 46, true);		break;
					default:				break;
				}
				for (int k = 0; k < PIN_TUGS; ++k)
				{
					if (ticks == PIN_PULL + k * PIN_TUG)
						gearsounds::play(Sound::SQUEAK);
				}

				// Them
				const uint8 flags = emu().readMemory8(0xffffb02a);
				if (ticks < PIN_POP)
				{
					const float longer = getPinLength(ticks);
					const bool looksBack = (ticks > 64 && ticks < PIN_GRIP);
					emu().writeMemory8(0xffffb020, 0x05);
					emu().writeMemory8(0xffffb02a, ((side > 0.0f) == looksBack) ? (flags | 0x01) : (flags & 0xfe));
					place(from + Vec2f(0.0f, -19.0f * (longer - 1.0f)));
				}
				else if (pin.mHit == 0)
				{
					const int hopsBefore = pin.mHops;
					updateHops(input);
					if (pin.mHops == 3 && hopsBefore == 2 && ticks > PIN_AIM && ticks < PIN_SWING - 90)
						shoutAny(HOPS, 84, true);
					const float jump = (pin.mHop > 0 && pin.mHop < PIN_HOP) ? std::sin((float)pin.mHop / (float)PIN_HOP * PI_FLOAT) * 7.0f : 0.0f;
					emu().writeMemory8(0xffffb020, 0x05);
					// Always an eye on him
					emu().writeMemory8(0xffffb02a, (from.x + pin.mX > gPosition.x) ? (flags | 0x01) : (flags & 0xfe));
					place(Vec2f(from.x + pin.mX, pin.mGround - 19.0f - PIN_RAISED - jump));
				}
				if (ticks == PIN_THROW)
				{
					pin.mBall = gPosition.x + side * 30.0f;
					pin.mBallSpeed = 2.6f;
					playSound(0x5f);
					gearsounds::play(Sound::TAKE_OFF);
				}
				if (ticks > PIN_THROW && pin.mHit == 0)
				{
					// Faster and faster. Hopping was a nice try
					pin.mBallSpeed = std::min(pin.mBallSpeed + 0.07f, 6.5f);
					pin.mBall += side * pin.mBallSpeed;
					if ((ticks - PIN_THROW) % 9 == 0)
						playSound(0x5f);
					if ((from.x + pin.mX - pin.mBall) * side < 24.0f)
					{
						pin.mHit = 1;
						pin.mHitAt = Vec2f(from.x + pin.mX, pin.mGround);
						gStars = 1;
						gStarsAt = pin.mHitAt + Vec2f(0.0f, -26.0f);
						gearsounds::play(Sound::KICK);
						playSound(0x5d);
						static const char* const STRIKES[4] = { "STRIIIIKE!!", "WAWAAA-STRIKE!!", "ALL PINS DOWN! ALL ONE OF THEM!", "BOOM! STRIKE!!" };
						shoutAny(STRIKES, 92, true);
					}
				}
				else if (pin.mHit > 0)
				{
					const int since = ++pin.mHit;
					if (since > PIN_FREEZE)
						pin.mBall += side * pin.mBallSpeed;
					if (since == PIN_FREEZE)
						playSound(0x3c);
					if (since >= PIN_FREEZE && since < PIN_FREEZE + PIN_FLIGHT)
					{
						gHappened = true;
						const float share = (float)(since - PIN_FREEZE) / (float)PIN_FLIGHT;
						const Vec2f start = pin.mHitAt + Vec2f(0.0f, -19.0f - PIN_RAISED);
						emu().writeMemory8(0xffffb020, 0x02);
						place(start + (from - start) * share + Vec2f(0.0f, -std::sin(share * PI_FLOAT) * 96.0f));
					}
					else if (since == PIN_FREEZE + PIN_FLIGHT)
					{
						letGo();
						pin.mIsOver = true;
						protect(120);
						gearsounds::play(Sound::SQUEAK);
					}
					if (since == PIN_TROPHY + 22)
						gearsounds::play(Sound::WIN);
					if (since == PIN_TROPHY + 30)
					{
						static const char* const WINS[5] = { "ONE PIN, ONE STRIKE! NEW RECORD!", "WORLD CHAMPION! AGAIN!", "I'D LIKE TO THANK... ME! WAHAHA!", "REAL GOLD! ...PAINTED! WAHAHA!", "AND THE CROWD GOES WILD! WAWA!" };
						shoutAny(WINS, 104, true);
					}
					if (since == PIN_RUNS)
					{
						static const char* const BYES[3] = { "GOTTA RUN! INTERVIEWS!", "KEEP THE SHOES! THEY SMELL!", "SAME LANE NEXT WEEK! BYE!" };
						shoutAny(BYES, 90, true);
						gToRight = (side < 0.0f);
						gSpeed = 0.0f;
					}
					if (since >= PIN_RUNS)
					{
						gSpeed += ((gToRight ? 5.5f : -5.5f) - gSpeed) * 0.12f;
						gPosition.x += gSpeed;
						findFeet(gPosition.y - 19.0f);
						if (since % 10 == 0)
							playSound(0x5f);
						const int x = roundToInt(gPosition.x) - getCamera().x;
						if (x < -50 || x > VideoOut::instance().getScreenWidth() + 50 || since > PIN_RUNS + 200)
						{
							stopSong();
							return false;
						}
					}
				}
				return true;
			}

			void drawPin()
			{
				const Pin& pin = gPin;
				const int ticks = pin.mTicks;
				if (ticks == 0)
					return;
				const Vec2i camera = getCamera();
				const Vec2f& from = gKick.mFrom;
				const float side = gTaxTrip.mSide;

				if (ticks < PIN_HERE)
					drawBar((float)camera.x, (float)camera.y, 400.0f, 240.0f, Color(0.15f, 0.05f, 0.35f, saturate((float)ticks / 12.0f) * 0.28f), 0x9d00);

				// Longer, and longer
				if (ticks >= PIN_PULL && ticks < PIN_POP)
				{
					const float longer = getPinLength(ticks);
					changeCharacter(Vec2f(1.0f / std::sqrt(longer), longer), nullptr);
				}
				if (ticks >= PIN_POP && ticks < PIN_POP + 22)
				{
					const int age = ticks - PIN_POP;
					for (int k = 0; k < 10; ++k)
					{
						const float angle = (float)k * 0.628f + 0.2f;
						const float way = 16.0f + (float)age * 1.5f, size = std::max(9.0f - (float)age * 0.4f, 1.0f);
						drawBar(from.x + pin.mX + std::cos(angle) * way - size * 0.5f, pin.mGround - 28.0f + std::sin(angle) * way - size * 0.5f, size, size, Color(1.0f, 1.0f, 1.0f, 0.9f - (float)age * 0.035f), 0x9e31);
					}
				}

				// The pin. Their head is the real one, it's drawn behind it
				if (isPin())
				{
					moveCharacter(Vec2i((int)emu().readMemory16(0xffffb010) - camera.x, (int)emu().readMemory16(0xffffb014) - camera.y), 0xb100);		// In front of Tails, and behind the pin
					const float jump = (pin.mHop > 0 && pin.mHop < PIN_HOP) ? std::sin((float)pin.mHop / (float)PIN_HOP * PI_FLOAT) * 7.0f : 0.0f;
					const int landed = (pin.mHop >= PIN_HOP) ? (pin.mHop - PIN_HOP) : (ticks - PIN_POP < 14) ? (ticks - PIN_POP) : 99;
					const float squash = (landed < 14) ? std::sin((float)landed * 0.9f) * 0.09f * (1.0f - (float)landed / 14.0f) : 0.0f;
					const float shiver = (ticks > PIN_THROW && ((ticks / 2) & 1)) ? 1.0f : 0.0f;
					drawKey(getThing(Thing::PIN), Vec2f(from.x + pin.mX + shiver, pin.mGround - 23.0f * (1.0f - squash) - jump), false, 0.0f, Vec2f(1.0f + squash, 1.0f - squash), 0xb104);
				}
				else if (pin.mHit >= PIN_FREEZE && pin.mHit < PIN_FREEZE + 70)
				{
					// Empty now
					const float since = (float)(pin.mHit - PIN_FREEZE);
					drawKey(getThing(Thing::PIN), pin.mHitAt + Vec2f(side * since * 3.1f, -23.0f - since * 4.4f + since * since * 0.13f), false, side * since * 0.27f, Vec2f(1.0f, 1.0f), 0xb104);
				}
				if (pin.mHit > 0 && pin.mHit < PIN_FREEZE)
				{
					for (int k = 0; k < 16; ++k)
						drawBar((float)camera.x + (float)((k * 91 + ticks * 53) % 330), (float)camera.y + 6.0f + (float)((k * 37 + ticks * 11) % 216), 60.0f + (float)((k * 29) % 70), 1.0f, Color(1.0f, 1.0f, 0.85f, 0.8f), 0x9e29);
				}
				if (gTaxTrip.mSpot < 0)
					return;

				// His ball, and where he thinks it will go
				const bool isLaughing = ((ticks / 8) & 1) != 0;
				const float sway = (ticks >= PIN_AIM && ticks < PIN_SWING) ? std::sin((float)(ticks - PIN_AIM) * 0.085f) : 0.0f;
				if (ticks >= PIN_FAR + 9 && ticks < PIN_THROW)
				{
					const float back = saturate((float)(ticks - PIN_SWING) / 14.0f), forth = saturate((float)(ticks - PIN_SWING - 18) / 10.0f);
					const Vec2f held(gPosition.x + side * (27.0f + sway * 5.0f - back * 52.0f * (1.0f - forth)), gPosition.y - 30.0f + std::fabs(sway) * 3.0f + back * 8.0f);
					drawKey(getThing(Thing::BOWLING_BALL), held, side < 0.0f, sway * 0.2f, Vec2f(1.0f, 1.0f), 0xb106);
					if (ticks >= PIN_AIM && ticks < PIN_SWING)
					{
						for (int k = 0; k < 6; ++k)
						{
							const float way = 22.0f + (float)k * 15.0f + (float)((ticks / 3) % 15);
							const float size = 3.0f + (float)(k & 1);
							drawBar(gPosition.x + side * (30.0f + way) - size * 0.5f, gPosition.y - 24.0f + sway * way * 0.22f, size, size, Color(1.0f, 0.85f, 0.2f, 0.8f - (float)k * 0.1f), 0x9e25);
						}
					}
				}
				if (ticks >= PIN_THROW && std::fabs(pin.mBall - gPosition.x) < 420.0f)
				{
					float ground = pin.mGround;
					findGround(roundToInt(pin.mBall), roundToInt(pin.mGround) - 40, 90, ground);
					drawKey(getThing(Thing::BOWLING_BALL), Vec2f(pin.mBall, ground - 23.0f), false, (pin.mBall - gPosition.x) / 23.0f, Vec2f(1.0f, 1.0f), 0xb106);
				}

				// Him
				const int since = ticks - gTaxTrip.mWarped;
				const float in = saturate((float)since / 9.0f);
				const auto drawLines = [&](const Vec2f& feet, float strength)
				{
					for (int k = 0; k < 9; ++k)
					{
						const float height = 20.0f + 26.0f * std::fabs(std::sin((float)k * 2.3f + (float)ticks));
						drawBar(feet.x - 26.0f + (float)k * 6.5f, feet.y - 32.0f - height * (0.6f + 0.6f * strength), 1.0f, height * 1.3f, Color(0.75f, 0.95f, 1.0f, strength * 0.8f), 0x9e30);
					}
				};
				if (gTaxTrip.mSpot > 0 && since < 10)
				{
					drawTaxPose(props::WAWARIO_WARP, gTaxTrip.mBefore, gToRight, Color(0.8f, 0.95f, 1.0f, 0.7f * (1.0f - in)), 0.0f, Vec2f(1.0f - 0.9f * in, 1.0f + 0.6f * in));
					drawLines(gTaxTrip.mBefore, 1.0f - in);
				}
				if (since < 14)
					drawLines(gPosition, 1.0f - (float)since / 14.0f);

				props::Prop pose = props::WAWARIO_WARP;
				Vec2f position = gPosition, scale(1.0f, 1.0f);
				Color color = Color::WHITE;
				if (since < 9)
				{
					scale = Vec2f(0.15f + 0.85f * in, 1.6f - 0.6f * in);
					color.a = 0.3f + 0.7f * in;
				}
				else if (ticks < PIN_GRIP)
					pose = (since > 24) ? props::WAWARIO_POINT : props::WAWARIO_WARP;
				else if (ticks < PIN_PULL)
					pose = props::WAWARIO_GRIP;
				else if (ticks < PIN_POP)
				{
					pose = props::WAWARIO_PULL;
					position.x += ((ticks / 2) & 1) ? 1.0f : 0.0f;
				}
				else if (ticks < PIN_FAR)
					pose = isLaughing ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
				else if (ticks < PIN_SWING)
				{
					pose = props::WAWARIO_HOLD;
					position.x += side * sway * 5.0f;
				}
				else if (ticks < PIN_THROW)
					pose = props::WAWARIO_BOWL0;
				else if (ticks < PIN_THROW + 34 && pin.mHit < 20)
					pose = props::WAWARIO_BOWL1;
				else if (pin.mHit < PIN_TROPHY)
				{
					pose = (pin.mHit == 0) ? props::WAWARIO_POINT : ((ticks / 9) & 1) ? props::WAWARIO_FLEX : props::WAWARIO_JUMP;
				}
				else if (pin.mHit < PIN_RUNS)
				{
					pose = props::WAWARIO_HEAVE;
					position.y -= (pin.mHit > PIN_TROPHY + 24) ? std::fabs(std::sin((float)pin.mHit * 0.16f)) * 5.0f : 0.0f;
				}
				else
				{
					static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
					pose = STEPS[(ticks / 5) & 3];
				}
				if (pin.mHit >= PIN_TROPHY)
				{
					// It comes from above, and he catches it
					const float fall = 1.0f - saturate((float)(pin.mHit - PIN_TROPHY) / 22.0f);
					const Vec2f trophy(position.x + ((pin.mHit >= PIN_RUNS) ? std::sin((float)ticks * 0.4f) * 2.0f : 0.0f), position.y - 82.0f - fall * fall * 190.0f);
					drawKey(getThing(Thing::TROPHY), trophy, false, (pin.mHit >= PIN_RUNS) ? std::sin((float)ticks * 0.3f) * 0.12f : 0.0f, Vec2f(1.0f, 1.0f), 0x9e24);
					if (fall == 0.0f && pin.mHit < PIN_RUNS)
					{
						for (int k = 0; k < 4; ++k)
						{
							const int age = (pin.mHit * 2 + k * 23) % 60;
							const float length = std::sin((float)age / 60.0f * PI_FLOAT) * 5.0f;
							const float x = trophy.x - 18.0f + (float)((k * 29) % 37), y = trophy.y - 20.0f + (float)((k * 17) % 31);
							drawBar(x - length, y, length * 2.0f + 1.0f, 1.0f, Color(1.0f, 1.0f, 0.75f), 0x9e28);
							drawBar(x, y - length, 1.0f, length * 2.0f + 1.0f, Color(1.0f, 1.0f, 0.75f), 0x9e28);
						}
					}
				}
				drawTaxPose(pose, position, gToRight, color, 0.0f, scale);
			}
