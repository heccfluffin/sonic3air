/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario, and a window he's brought along. Part of "N3DSWawario.cpp", inside of its anonymous namespace.
*	Somebody gets thrown through it, and on the other side he's already waiting, to kick them into another zone
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

			// ----- Fresh air -----

			std::string gWindowPlace;			// Where they'll end up
			const int WINDOW_HERE = 46;
			const int WINDOW_FALLS = 178;
			const int WINDOW_LANDS = 194;
			const int WINDOW_BACK = 300;		// Behind them again
			const int WINDOW_LIFT = 330;
			const int WINDOW_TOSS = 424;
			const int WINDOW_CRASH = 438;
			const int WINDOW_STOP = 462;		// Nothing moves anymore, in the middle of the air
			const int WINDOW_MEET = 486;
			const int WINDOW_KICK = 586;
			const int WINDOW_FREEZE = 12;
			const int WINDOW_GONE = WINDOW_KICK + WINDOW_FREEZE + 26;
			const int WINDOW_DROPS = WINDOW_GONE + 30;
			const int WINDOW_OVER = WINDOW_GONE + 170;
			float gWindowFloor = 0.0f;			// Where he lands in the end
			const Vec2f WINDOW_MEETING(122.0f, -48.0f);		// Seen from where it began

			bool updateWindowTrip(int left)
			{
				TaxTrip& trip = gTaxTrip;
				const Vec2f character = getCharacter();
				if (!gKick.mHolds)
				{
					const bool isGood = isFree() && isOnGround() && !isUntouchable() && !isRolling() && (emu().readMemory8(0xffffb02a) & 0x48) == 0;
					if (left < WINDOW_OVER + 30)
						return false;
					if (!isGood)
						gTicks = 0;
					if (gTicks < 12)
						return true;
					gKick.mHolds = true;
					gKick.mFrom = character;
					trip = TaxTrip();
					gToRight = (emu().readMemory8(0xffffb02a) & 0x01) == 0;
					trip.mSide = gToRight ? 1.0f : -1.0f;
					gPosition = Vec2f(character.x, character.y + 19.0f);
					playSound(0xb3);
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					musiclock::onStop(0);
					place(character);
				}
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				emu().writeMemory8(0xffffb02e, 0x81);
				const int ticks = ++trip.mTicks;
				const Vec2f& from = gKick.mFrom;
				const Vec2f stop = from + Vec2f(trip.mSide * WINDOW_MEETING.x, WINDOW_MEETING.y);

				const auto appear = [&](float x, float y, bool toRight)
				{
					trip.mBefore = gPosition;
					++trip.mSpot;
					trip.mWarped = ticks;
					gPosition = Vec2f(from.x + trip.mSide * x, from.y + 19.0f + y);
					float ground = 0.0f;
					if (y == 0.0f && findGround(roundToInt(gPosition.x), roundToInt(gPosition.y) - 50, 120, ground))		// On a slope, too
						gPosition.y = ground;
					gToRight = toRight;
					gearsounds::play((trip.mSpot == 0) ? Sound::PRANK : Sound::CATCH);
					playSound(0x73);
				};
				const bool ahead = (trip.mSide > 0.0f);
				if (ticks == WINDOW_HERE)
				{
					appear(-40.0f, 0.0f, ahead);
					startSong();
				}
				else if (ticks == WINDOW_FALLS - 34)
					appear(128.0f, 0.0f, !ahead);
				else if (ticks == WINDOW_BACK)
					appear(-30.0f, 0.0f, ahead);
				else if (ticks == WINDOW_MEET)
					appear(WINDOW_MEETING.x + 62.0f, WINDOW_MEETING.y + 4.0f, !ahead);

				static const char* const QUIET[3] = { "...", "...HUH?", "...WHY SO QUIET?" };
				static const char* const HELLOS[4] = { "STUFFY IN HERE, ISN'T IT?", "PHEW! SOMEBODY OPEN A WINDOW!", "SNIFF... IS THAT YOU OR ME?", "BOO! WAWA SMELLS NO FRESH AIR!" };
				static const char* const BRINGS[4] = { "I BROUGHT MY OWN WINDOW!", "TA-DAAA! A WINDOW! MY FAVORITE!", "HANDMADE! COST ME A FORTUNE!", "LOOK HOW CLEAN! LIKED IT? PITY!" };
				static const char* const LIFTS[4] = { "TAKE A CLOSER LOOK!", "WANT TO SEE HOW IT WORKS?", "IT OPENS FROM THE OUTSIDE!", "FRESH AIR! COMING RIGHT UP!" };
				static const char* const TOSSES[3] = { "WAWA THROOOW!!", "OPEN WIIIDE!!", "AIR MAAAIL!!" };
				static const char* const MEETS[4] = { "GOING SOMEWHERE?", "HELLO AGAIN!", "WHAT TOOK YOU SO LONG?", "NICE WEATHER UP HERE!" };
				static const char* const AFTERS[4] = { "AND WHO PAYS FOR THE WINDOW?!", "MUCH BETTER! A NICE BREEZE!", "SEVEN YEARS OF BAD LUCK! NOT MINE!", "WAWA SHOULD HAVE OPENED IT FIRST!" };
				switch (ticks)
				{
					case 10:					shoutAny(QUIET, 32);					break;
					case WINDOW_HERE + 8:		shoutAny(HELLOS, 84, true);				break;
					case WINDOW_LANDS:			playSound(0x5f);	gearsounds::play(Sound::KICK);	break;
					case WINDOW_LANDS + 8:		shoutAny(BRINGS, 92, true);				break;
					case WINDOW_LIFT + 4:		shoutAny(LIFTS, 84, true);	playSound(0x59);	break;
					case WINDOW_TOSS:			shoutAny(TOSSES, 40, true); gearsounds::play(Sound::TAKE_OFF);	break;
					case WINDOW_CRASH:			playSound(0x6e);	gearsounds::play(Sound::KICK);	break;
					case WINDOW_CRASH + 5:		playSound(0x6e);		break;
					case WINDOW_MEET + 12:		shoutAny(MEETS, 70, true);	break;
					case WINDOW_KICK:			shout(("SAY HI TO " + gWindowPlace + "!!").c_str(), 64, true); playSound(0x5d); gearsounds::play(Sound::KICK);	break;
					case WINDOW_KICK + WINDOW_FREEZE:	playSound(0x3c);	break;
					case WINDOW_GONE:			gearsounds::play(Sound::PING);	break;
					case WINDOW_DROPS + 14:		playSound(0x5f);		break;
					case WINDOW_DROPS + 26:		shoutAny(AFTERS, 96);	break;
					default:					break;
				}

				// Them
				if (ticks < WINDOW_LIFT)
				{
					const bool looksBack = (ticks > 64 && ticks < WINDOW_FALLS - 34) || (ticks >= WINDOW_BACK + 4);
					emu().writeMemory8(0xffffb020, 0x05);
					const uint8 flags = emu().readMemory8(0xffffb02a);
					emu().writeMemory8(0xffffb02a, (ahead == looksBack) ? (flags | 0x01) : (flags & 0xfe));
					place(from);
				}
				else if (ticks < WINDOW_TOSS)
				{
					const float share = saturate((float)(ticks - WINDOW_LIFT) / 14.0f);
					const float shake = (ticks > WINDOW_LIFT + 20) ? std::sin((float)ticks * 1.3f) * 2.0f : 0.0f;
					emu().writeMemory8(0xffffb020, 0x0e);
					place(from + (Vec2f(gPosition.x + shake, gPosition.y - 74.0f) - from) * share);
				}
				else if (ticks < WINDOW_STOP)
				{
					// Right through the middle of it
					const Vec2f start(gPosition.x, gPosition.y - 74.0f), middle(from.x + trip.mSide * 72.0f, from.y - 26.0f);
					emu().writeMemory8(0xffffb020, 0x02);
					if (ticks < WINDOW_CRASH)
						place(start + (middle - start) * ((float)(ticks - WINDOW_TOSS) / (float)(WINDOW_CRASH - WINDOW_TOSS)));
					else
						place(middle + (stop - middle) * std::sin((float)(ticks - WINDOW_CRASH) / (float)(WINDOW_STOP - WINDOW_CRASH) * PI_FLOAT * 0.5f));
					trip.mFlight = stop;
				}
				else if (ticks < WINDOW_KICK + WINDOW_FREEZE)
				{
					emu().writeMemory8(0xffffb020, 0x0e);
					const uint8 flags = emu().readMemory8(0xffffb02a);
					emu().writeMemory8(0xffffb02a, (ahead == (ticks < WINDOW_MEET + 20)) ? (flags & 0xfe) : (flags | 0x01));
					place(stop + Vec2f(0.0f, std::sin((float)ticks * 0.2f) * 2.0f));
					if (ticks == WINDOW_KICK)
					{
						gStars = 1;
						gStarsAt = stop;
					}
				}
				else if (ticks < WINDOW_GONE)
				{
					const float share = (float)(ticks - WINDOW_KICK - WINDOW_FREEZE) / 26.0f;
					emu().writeMemory8(0xffffb020, 0x02);
					trip.mFlight = stop + Vec2f(-trip.mSide * 190.0f, -62.0f) * share;
					place(trip.mFlight);
				}
				else
				{
					gHappened = true;
					emu().writeMemory8(0xffffb020, 0x1c);
					if (ticks >= WINDOW_DROPS - 10)		// So that he's in the picture again
						place(trip.mFlight + (from + Vec2f(trip.mSide * 84.0f, 0.0f) - trip.mFlight) * saturate((float)(ticks - WINDOW_DROPS + 10) / 30.0f));
				}
				if (ticks == WINDOW_DROPS && !findGround(roundToInt(stop.x + trip.mSide * 14.0f), roundToInt(stop.y), 220, gWindowFloor))
					gWindowFloor = from.y + 19.0f;
				if (ticks >= WINDOW_DROPS)
				{
					const float fallen = (float)(ticks - WINDOW_DROPS);
					gPosition = Vec2f(stop.x + trip.mSide * 14.0f, std::min(stop.y + 20.0f + fallen * fallen * 0.3f, gWindowFloor));
				}
				if (ticks == WINDOW_OVER)
				{
					letGo();
					gHasSong = false;
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					musiclock::onStop(0);
					emu().writeMemory8(0xffffff91, gActSong);
					trip.mWantsTrip = true;
				}
				return true;
			}

			void drawWindowTrip()
			{
				const TaxTrip& trip = gTaxTrip;
				const int ticks = trip.mTicks;
				if (!gKick.mHolds || ticks == 0)
					return;
				const Vec2i camera = getCamera();
				const Vec2f& from = gKick.mFrom;
				const auto toScreen = [&](const Vec2f& position)  { return Vec2i(roundToInt(position.x) - camera.x, roundToInt(position.y) - camera.y); };

				if (ticks < WINDOW_HERE)
					drawBar((float)camera.x, (float)camera.y, 400.0f, 240.0f, Color(0.15f, 0.05f, 0.35f, saturate((float)ticks / 12.0f) * 0.28f), 0x9d00);
				if (ticks >= WINDOW_FALLS)
				{
					// It falls from wherever he keeps it, and wobbles for a moment
					const float fall = saturate((float)(ticks - WINDOW_FALLS) / (float)(WINDOW_LANDS - WINDOW_FALLS));
					const float since = (float)(ticks - WINDOW_LANDS);
					const float wobble = (since >= 0.0f) ? std::sin(since * 0.7f) * 0.06f * saturate(1.0f - since / 24.0f) : 0.0f;
					const Vec2f window(from.x + trip.mSide * 72.0f, from.y - 24.0f - (1.0f - fall * fall) * 190.0f);
					const bool isBroken = (ticks >= WINDOW_CRASH);

					// It hangs on two chains, from somewhere above the screen
					for (int side = -1; side < 2; side += 2)
					{
						const float x = window.x + (float)side * 34.0f - wobble * 44.0f;
						for (float y = window.y - 50.0f; y > (float)camera.y - 10.0f; y -= 9.0f)
						{
							drawBar(x - 2.0f, y, 5.0f, 7.0f, Color(0.0f, 0.0f, 0.14f), 0x9e02);
							drawBar(x - 1.0f, y + 1.0f, 3.0f, 5.0f, Color(0.86f, 0.86f, 0.14f), 0x9e03);
							drawBar(x - 1.0f, y + 1.0f, 1.0f, 2.0f, Color(1.0f, 1.0f, 0.57f), 0x9e03);
							drawBar(x, y + 2.0f, 1.0f, 3.0f, Color(0.0f, 0.0f, 0.14f), 0x9e03);
							drawBar(x, y - 3.0f, 1.0f, 4.0f, Color(0.72f, 0.57f, 0.0f), 0x9e03);
						}
					}
					RenderParts::instance().getSpriteManager().drawCustomSprite(wawariotaxes::getPicture(isBroken ? taxart::WINDOW_BROKEN : taxart::WINDOW), toScreen(window), 0, 0x40, 0x9e04, Color::WHITE, wobble);
					if (isBroken)
						wawariotaxes::drawGlass(toScreen(window), ticks - WINDOW_CRASH, trip.mSide * 1.2f, 0x9e28);
				}
				if (ticks >= WINDOW_KICK && ticks < WINDOW_KICK + WINDOW_FREEZE)
				{
					for (int k = 0; k < 16; ++k)
						drawBar((float)camera.x + (float)((k * 91 + ticks * 53) % 330), (float)camera.y + 6.0f + (float)((k * 37 + ticks * 11) % 216), 60.0f + (float)((k * 29) % 70), 1.0f, Color(1.0f, 1.0f, 0.8f, 0.55f), 0x9d10);
				}
				if (ticks >= WINDOW_KICK + WINDOW_FREEZE && ticks < WINDOW_GONE)
					changeCharacter(Vec2f(1.0f, 1.0f) * (1.0f - 0.9f * (float)(ticks - WINDOW_KICK - WINDOW_FREEZE) / 26.0f), nullptr);
				if (ticks >= WINDOW_GONE && ticks < WINDOW_GONE + 26)
				{
					const float length = 14.0f * std::sin((float)(ticks - WINDOW_GONE) / 26.0f * PI_FLOAT);
					drawBar(trip.mFlight.x - length, trip.mFlight.y, length * 2.0f + 1.0f, 1.0f, Color::WHITE, 0x9e30);
					drawBar(trip.mFlight.x, trip.mFlight.y - length, 1.0f, length * 2.0f + 1.0f, Color::WHITE, 0x9e30);
				}
				if (trip.mSpot < 0)
					return;

				// Him
				const int since = ticks - trip.mWarped;
				const float in = saturate((float)since / 9.0f);
				const auto drawLines = [&](const Vec2f& feet, float strength)
				{
					for (int k = 0; k < 9; ++k)
					{
						const float height = 20.0f + 26.0f * std::fabs(std::sin((float)k * 2.3f + (float)ticks));
						drawBar(feet.x - 26.0f + (float)k * 6.5f, feet.y - 32.0f - height * (0.6f + 0.6f * strength), 1.0f, height * 1.3f, Color(0.75f, 0.95f, 1.0f, strength * 0.8f), 0x9e30);
					}
				};
				if (trip.mSpot > 0 && since < 10)
				{
					drawTaxPose(props::WAWARIO_WARP, trip.mBefore, gToRight, Color(0.8f, 0.95f, 1.0f, 0.7f * (1.0f - in)), 0.0f, Vec2f(1.0f - 0.9f * in, 1.0f + 0.6f * in));
					drawLines(trip.mBefore, 1.0f - in);
				}
				if (since < 14)
					drawLines(gPosition, 1.0f - (float)since / 14.0f);

				props::Prop pose = props::WAWARIO_WARP;
				Vec2f position = gPosition, scale(1.0f, 1.0f);
				Color color = Color::WHITE;
				float angle = 0.0f;
				const bool laughs = ((ticks / 8) & 1) != 0;
				if (since < 9)
				{
					scale = Vec2f(0.15f + 0.85f * in, 1.6f - 0.6f * in);
					color.a = 0.3f + 0.7f * in;
				}
				else if (ticks < WINDOW_BACK)
				{
					if (trip.mSpot == 0)
						pose = (since > 46) ? props::WAWARIO_POINT : props::WAWARIO_WARP;
					else if (ticks > WINDOW_LANDS)
						pose = (ticks < WINDOW_LANDS + 50) ? props::WAWARIO_POINT : laughs ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
				}
				else if (ticks < WINDOW_TOSS + 10)
				{
					pose = (ticks < WINDOW_LIFT) ? props::WAWARIO_GRIP : props::WAWARIO_HEAVE;
				}
				else if (ticks < WINDOW_MEET)
				{
					pose = laughs ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
				}
				else if (ticks < WINDOW_KICK - 18)
				{
					pose = (since > 16 && since < 70) ? props::WAWARIO_POINT : props::WAWARIO_WARP;
					position.y += std::sin((float)ticks * 0.2f) * 2.0f;
				}
				else if (ticks < WINDOW_DROPS)
				{
					// The other way round this time
					const Vec2f stop = from + Vec2f(trip.mSide * WINDOW_MEETING.x, WINDOW_MEETING.y);
					const float share = saturate((float)(ticks - WINDOW_KICK + 18) / 18.0f);
					pose = props::WAWARIO_DROPKICK;
					angle = trip.mSide * PI_FLOAT * 0.5f * saturate(share * 1.6f);
					const Vec2f feet(stop.x + trip.mSide * 14.0f, stop.y + 2.0f);
					position = gPosition + (feet - gPosition) * (share * share);
					for (int k = 1; k < 4 && share > 0.3f && share < 1.0f; ++k)
						drawTaxPose(pose, position + Vec2f(trip.mSide * 13.0f * (float)k, 0.0f), gToRight, Color(1.0f, 0.9f, 0.6f, 0.45f - 0.12f * (float)k), angle, Vec2f(1.0f, 1.0f), 0x9e1f);
				}
				else
				{
					pose = ((ticks / 10) & 1) ? props::WAWARIO_SIT0 : props::WAWARIO_SIT1;
				}
				drawTaxPose(pose, position, gToRight, color, angle, scale);
			}
