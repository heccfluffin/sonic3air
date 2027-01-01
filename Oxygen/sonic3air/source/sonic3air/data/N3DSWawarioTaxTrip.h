/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how Wawario gets somebody to do his taxes. Part of "N3DSWawario.cpp", inside of its anonymous namespace.
*	They can't move, he's suddenly behind them, lifts them up and drop kicks them through a portal
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

			// ----- Tax day -----

			struct TaxTrip
			{
				bool mIsSaid = false;
				int mTicks = 0;				// Since nobody moves
				bool mWantsTrip = false;
				float mSide = 1.0f;			// Where the portal is
				Vec2f mPortal;
				int mSpot = -1;				// See below
				int mWarped = 0;			// Since when he's there. Only with the window
				Vec2f mBefore;				// Where he was before that
				Vec2f mFlight;				// Where they got kicked
			};
			TaxTrip gTaxTrip;
			bool gIsForRing = false;			// He wants a fight today, not an accountant

			// He isn't walking today. Where he is, seen from them (x to where they're looking), and from when on
			struct TaxSpot { int mFrom; float mX, mY; };
			const TaxSpot TAX_SPOTS[] = { { 46, -40.0f, 0.0f }, { 128, 44.0f, 0.0f }, { 176, 0.0f, -46.0f }, { 216, 118.0f, 0.0f }, { 250, -112.0f, -30.0f }, { 276, -30.0f, 0.0f } };
			const int NUM_TAX_SPOTS = (int)(sizeof(TAX_SPOTS) / sizeof(TAX_SPOTS[0]));
			const int TAX_LIFT = 330;
			const int TAX_PORTAL = 400;
			const int TAX_TOSS = 500;
			const int TAX_KICK = 534;			// That's when it hurts
			const int TAX_FREEZE = 12;			// And everybody gets a good look at it
			const int TAX_FLIGHT = 22;
			const int TAX_GONE = TAX_KICK + TAX_FREEZE + TAX_FLIGHT;
			const int TAX_UP = TAX_GONE + 74;	// He sits there for a while
			const int TAX_JUMP = TAX_UP + 52;
			const int TAX_CLOSED = TAX_JUMP + 50;

			Vec2f getLifted(int ticks)
			{
				// Above his head, and he shakes them a bit, to see whether there's money in there
				const float shake = (ticks > TAX_LIFT + 20 && ticks < TAX_PORTAL - 8) ? std::sin((float)ticks * 1.3f) * 3.0f : 0.0f;
				return Vec2f(gPosition.x + shake, gPosition.y - 74.0f + std::sin((float)ticks * 0.15f));
			}

			bool updateTaxTrip(int left)
			{
				TaxTrip& trip = gTaxTrip;
				const Vec2f character = getCharacter();
				if (!gKick.mHolds)
				{
					const bool isGood = isFree() && isOnGround() && !isUntouchable() && !isRolling() && (emu().readMemory8(0xffffb02a) & 0x48) == 0;
					if (left < TAX_CLOSED + 30)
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
					trip.mPortal = Vec2f(character.x + trip.mSide * 132.0f, character.y - 22.0f);
					gPosition = Vec2f(character.x, character.y + 19.0f);
					playSound(0xb3);
					AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);		// It gets awfully quiet
					musiclock::onStop(0);
					place(character);
				}
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				emu().writeMemory8(0xffffb02e, 0x81);
				const int ticks = ++trip.mTicks;
				const Vec2f& from = gKick.mFrom;

				// Where he is
				for (int k = 0; k < NUM_TAX_SPOTS; ++k)
				{
					const TaxSpot& spot = TAX_SPOTS[k];
					if (ticks != spot.mFrom)
						continue;
					trip.mBefore = gPosition;
					trip.mSpot = k;
					gPosition = Vec2f(from.x + trip.mSide * spot.mX, from.y + 19.0f + spot.mY);
					gToRight = (gPosition.x == from.x) ? (trip.mSide > 0.0f) : (from.x > gPosition.x);
					gearsounds::play((k == 0) ? Sound::PRANK : Sound::CATCH);
					playSound(0x73);
					if (k == 0)
						startSong();
				}
				if (ticks >= TAX_LIFT)
					gToRight = (trip.mSide > 0.0f);

				static const char* const QUIET[3] = { "...", "...HUH?", "...WHY SO QUIET?" };
				static const char* const HELLOS[4] = { "PSSST! BEHIND YOU!", "BOO! IT'S TAX DAY!", "NOTHING PERSONAL, KID!", "WAWA INSTANT TRANSMISSION!" };
				static const char* const BUSY[3] = { "ARE YOU BUSY? NO? PERFECT!", "YOU LOOK LIKE YOU CAN COUNT!", "GOT A MINUTE? NOW YOU DO!" };
				static const char* const LIFTS[3] = { "UP YOU GO! MY NEW ACCOUNTANT!", "HEY! YOU'RE LIGHT! LIKE MY WALLET!", "ANY COINS IN THERE? SHAKE, SHAKE!" };
				static const char* const PORTALS[4] = { "SEE THAT? THAT'S MY OFFICE!", "WAWARIO HAS TAXES! LOTS OF TAXES!", "400 YEARS OF TAXES! ALL YOURS!", "THE DOOR WAS TOO EXPENSIVE!" };
				static const char* const KICKS[4] = { "WAWA DROP KIIICK!!", "YOU'RE HIRED!!", "CLOCK IIIIN!!", "BUSINESS CLAAASS!!" };
				static const char* const SITS[3] = { "OW! MY BUTT! ...WORTH IT!", "OOF! THAT'S TAX DEDUCTIBLE!", "OWWW! ...SEND THEM THE BILL!" };
				static const char* const RECEIPTS[3] = { "WAIT! YOU FORGOT THE RECEIPTS!", "HEY! WAIT! I HAVE THE PEN!", "NO PEEKING AT MY INCOME! WAIT!" };
				static const char* const RING_HELLOS[4] = { "PSSST! BEHIND YOU!", "DING DING DING!", "FLOAT LIKE A BRICK, STING LIKE ME!", "ARE YOU READY TO WAWAAA?!" };
				static const char* const RING_BUSY[3] = { "YOU! ME! RING! NOW!", "I NEED SOMEBODY TO HIT! GUESS WHO?", "SO SMALL! PERFECT FOR THE CHAMP!" };
				static const char* const RING_LIFTS[3] = { "LET ME WEIGH YOU! ...FEATHERWEIGHT!", "AND IN THE OTHER CORNER: THIS!", "NICE ARMS! WHERE ARE THEY?" };
				static const char* const RING_PORTALS[4] = { "SEE THAT? THAT'S MY RING!", "ALL THE TICKETS ARE SOLD! TO ME!", "NINETY SECONDS! YOU WON'T NEED THEM!", "THE CROWD WANTS A FIGHT! I AM THE CROWD!" };
				static const char* const RING_KICKS[4] = { "WAWA DROP KIIICK!!", "ROUND ZEROOO!!", "SECONDS OUUUT!!", "TO YOUR CORNERRR!!" };
				static const char* const RING_SITS[3] = { "OW! MY BUTT! ...WORTH IT!", "OOF! THAT ROUND GOES TO THE FLOOR!", "OWWW! ...THAT WAS MY WARM-UP!" };
				static const char* const RING_LAST[3] = { "WAIT! YOU FORGOT YOUR TOOTHGUARD!", "HEY! WAIT FOR THE CHAMP!", "DON'T START WITHOUT ME!" };
				if (gIsForRing)
				{
					// The same trip, but with other things on his mind
					bool isHis = true;
					switch (ticks)
					{
						case 52:			shoutAny(RING_HELLOS, 72, true);				break;
						case 282:			shoutAny(RING_BUSY, 62);						break;
						case TAX_LIFT + 4:	shoutAny(RING_LIFTS, 64, true);	playSound(0x59);	break;
						case TAX_PORTAL:	shoutAny(RING_PORTALS, 92);		gearsounds::play(Sound::ARRIVED);	playSound(0xaf);	break;
						case TAX_KICK:		shoutAny(RING_KICKS, TAX_FREEZE + TAX_FLIGHT + 24, true); playSound(0x5d); gearsounds::play(Sound::KICK);	break;
						case TAX_GONE + 20:	shoutAny(RING_SITS, 52);		break;
						case TAX_UP:		shoutAny(RING_LAST, 60, true);	break;
						default:			isHis = false;					break;
					}
					trip.mIsSaid = isHis;
				}
				else
					trip.mIsSaid = false;
				switch (trip.mIsSaid ? -1 : ticks)
				{
					case 10:			shoutAny(QUIET, 32);					break;
					case 52:			shoutAny(HELLOS, 72, true);						break;
					case 132:			shout("NO, HERE!", 40, true);					break;
					case 180:			shout("UP HERE!", 34, true);					break;
					case 220:			shout("TOO SLOW!", 28, true);					break;
					case 282:			shoutAny(BUSY, 62);								break;
					case TAX_LIFT + 4:	shoutAny(LIFTS, 64, true);	playSound(0x59);	break;
					case TAX_PORTAL:	shoutAny(PORTALS, 92);		gearsounds::play(Sound::ARRIVED);	playSound(0xaf);	break;
					case TAX_TOSS:		shout("HEY-HUP!", 30, true); gearsounds::play(Sound::TAKE_OFF);	break;
					case TAX_KICK:		shoutAny(KICKS, TAX_FREEZE + TAX_FLIGHT + 24, true); playSound(0x5d); gearsounds::play(Sound::KICK);	break;
					case TAX_KICK + TAX_FREEZE:		playSound(0x3c);	break;
					case TAX_GONE:		playSound(0xb3);		break;
					case TAX_GONE + 6:	playSound(0x5f);		break;
					case TAX_GONE + 20:	shoutAny(SITS, 52);		break;
					case TAX_UP:		shoutAny(RECEIPTS, 60, true);	break;
					case TAX_JUMP + 16:	playSound(0xb3);		break;
					default:			break;
				}

				// And where they are
				if (ticks < TAX_LIFT)
				{
					// All they can do is look around
					const bool looksBack = (ticks > 60 && ticks < 128) || (ticks >= 252);
					emu().writeMemory8(0xffffb020, (ticks >= 176 && ticks < 216) ? 0x07 : 0x05);
					const uint8 flags = emu().readMemory8(0xffffb02a);
					emu().writeMemory8(0xffffb02a, ((trip.mSide > 0.0f) == looksBack) ? (flags | 0x01) : (flags & 0xfe));
					place(from);
				}
				else if (ticks < TAX_TOSS)
				{
					const float share = saturate((float)(ticks - TAX_LIFT) / 14.0f);
					emu().writeMemory8(0xffffb020, 0x0e);
					place(from + (getLifted(ticks) - from) * share);
				}
				else if (ticks < TAX_KICK)
				{
					// Up, and down again. Right in front of his feet
					const float share = (float)(ticks - TAX_TOSS) / (float)(TAX_KICK - TAX_TOSS);
					const Vec2f up = getLifted(TAX_TOSS), down(from.x + trip.mSide * 30.0f, from.y - 20.0f);
					emu().writeMemory8(0xffffb020, 0x02);
					place(up + (down - up) * share + Vec2f(0.0f, -std::sin(share * PI_FLOAT) * 46.0f));
					trip.mFlight = down;
				}
				else if (ticks < TAX_GONE)
				{
					const float share = saturate((float)(ticks - TAX_KICK - TAX_FREEZE) / (float)TAX_FLIGHT);
					emu().writeMemory8(0xffffb020, 0x02);
					place(trip.mFlight + (trip.mPortal - trip.mFlight) * share);
					if (ticks == TAX_KICK)
					{
						gStars = 1;
						gStarsAt = trip.mFlight;
					}
				}
				else
				{
					gHappened = true;
					emu().writeMemory8(0xffffb020, 0x1c);		// Not there anymore
				}
				if (ticks == TAX_CLOSED)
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

			void drawTaxPose(props::Prop prop, const Vec2f& position, bool toRight, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f), uint16 queue = 0x9e20)
			{
				const Vec2i camera = getCamera();
				RenderParts::instance().getSpriteManager().drawCustomSprite(getPicture(prop), Vec2i(roundToInt(position.x) - camera.x, roundToInt(position.y) - camera.y), 0, 0x40 | (toRight ? 0x00 : 0x01), queue, color, angle, scale);
			}

			void drawTaxTrip()
			{
				const TaxTrip& trip = gTaxTrip;
				const int ticks = trip.mTicks;
				if (!gKick.mHolds || ticks == 0)
					return;
				const Vec2i camera = getCamera();
				const Vec2f& from = gKick.mFrom;

				if (ticks < 46)
				{
					// Something's wrong. The world holds its breath
					const float alpha = saturate((float)ticks / 12.0f) * 0.28f;
					drawBar((float)camera.x, (float)camera.y, 400.0f, 240.0f, Color(0.15f, 0.05f, 0.35f, alpha), 0x9d00);
				}
				if (ticks >= TAX_PORTAL && ticks < TAX_CLOSED)
				{
					const float open = saturate((float)(ticks - TAX_PORTAL) / 20.0f), closes = saturate((float)(TAX_CLOSED - 4 - ticks) / 18.0f);
					const float size = std::min(open + std::sin(open * PI_FLOAT) * 0.3f, closes + std::sin(closes * PI_FLOAT) * 0.2f);
					if (size > 0.03f)
					{
						const Vec2i place(roundToInt(trip.mPortal.x) - camera.x, roundToInt(trip.mPortal.y) - camera.y);
						RenderParts::instance().getSpriteManager().drawCustomSprite(wawariotaxes::getPicture(taxart::PORTAL + (ticks / 5) % 6), place, 0, 0x40, 0x9e02, Color::WHITE, 0.0f, size);
						for (int k = 0; k < 10; ++k)
						{
							// It swallows whatever is light enough
							const float way = std::fmod((float)ticks * 0.021f + (float)k * 0.1f, 1.0f);
							const float angle = (float)k * 2.4f + way * 2.0f, distance = (1.0f - way) * 62.0f * size;
							drawBar(trip.mPortal.x + std::cos(angle) * distance * 0.8f, trip.mPortal.y + std::sin(angle) * distance, 2.0f, 2.0f, (k & 1) ? Color(0.7f, 1.0f, 0.7f, way) : Color(0.9f, 0.6f, 1.0f, way), 0x9e03);
						}
					}
				}

				// Coming out of nowhere, and back to it: thin, tall, and white
				const int since = (trip.mSpot >= 0) ? (ticks - TAX_SPOTS[trip.mSpot].mFrom) : 1000;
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
				if (trip.mSpot < 0 || ticks >= TAX_JUMP + 18)
					return;
				if (since < 14)
					drawLines(gPosition, 1.0f - (float)since / 14.0f);

				Vec2f position = gPosition;
				props::Prop pose = props::WAWARIO_WARP;
				float angle = 0.0f;
				Vec2f scale(1.0f, 1.0f);
				Color color = Color::WHITE;
				if (since < 9)
				{
					scale = Vec2f(0.15f + 0.85f * in, 1.6f - 0.6f * in);
					color.a = 0.3f + 0.7f * in;
				}
				if (ticks < TAX_LIFT)
				{
					if (trip.mSpot == NUM_TAX_SPOTS - 1 && since > 12)
						pose = (ticks >= TAX_LIFT - 16) ? props::WAWARIO_GRIP : ((ticks / 8) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1;
					else if (trip.mSpot == 0 && since > 50)
						pose = props::WAWARIO_POINT;
					if (TAX_SPOTS[trip.mSpot].mY < 0.0f)
						position.y += std::sin((float)ticks * 0.2f) * 2.0f;		// Gravity is for poor people
				}
				else if (ticks < TAX_TOSS + 8)
				{
					pose = props::WAWARIO_HEAVE;
					if (ticks >= TAX_LIFT + 20 && ticks < TAX_PORTAL - 8)
						position.x += std::sin((float)ticks * 1.3f) * 2.0f;
				}
				else if (ticks < TAX_KICK + TAX_FREEZE + 10)
				{
					// Sideways through the air, both feet first
					const float share = saturate((float)(ticks - TAX_TOSS - 8) / (float)(TAX_KICK - TAX_TOSS - 8));
					pose = props::WAWARIO_DROPKICK;
					angle = -trip.mSide * PI_FLOAT * 0.5f * saturate(share * 1.6f);
					const Vec2f feet(from.x + trip.mSide * 18.0f, from.y - 18.0f);
					position = gPosition + (feet - gPosition) * (share * share) + Vec2f(0.0f, -std::sin(share * PI_FLOAT) * 22.0f);
					if (ticks >= TAX_KICK && ticks < TAX_KICK + TAX_FREEZE)
						position.x += (float)((ticks / 2) & 1) * 3.0f;
					if (share > 0.3f && share < 1.0f)
					{
						for (int k = 1; k < 4; ++k)
							drawTaxPose(pose, position - Vec2f(trip.mSide * 13.0f * (float)k, 0.0f), gToRight, Color(1.0f, 0.9f, 0.6f, 0.45f - 0.12f * (float)k), angle, Vec2f(1.0f, 1.0f), 0x9e1f);
					}
					if (ticks >= TAX_KICK && ticks < TAX_KICK + TAX_FREEZE)
					{
						// Just like in those cartoons
						for (int k = 0; k < 16; ++k)
						{
							const float y = (float)camera.y + 6.0f + (float)((k * 37 + ticks * 11) % 216);
							drawBar((float)camera.x + (float)((k * 91 + ticks * 53) % 330), y, 60.0f + (float)((k * 29) % 70), 1.0f, Color(1.0f, 1.0f, 0.8f, 0.55f), 0x9d10);
						}
					}
				}
				else if (ticks < TAX_UP)
				{
					// Nobody caught him
					const int fallen = ticks - TAX_KICK - TAX_FREEZE - 10;
					pose = ((ticks / 10) & 1) ? props::WAWARIO_SIT0 : props::WAWARIO_SIT1;
					position = Vec2f(from.x + trip.mSide * 2.0f, std::min(from.y - 18.0f + (float)(fallen * fallen) * 0.5f, from.y + 19.0f));
				}
				else
				{
					// With all the papers he could find
					static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
					const float share = saturate((float)(ticks - TAX_UP) / (float)(TAX_JUMP - TAX_UP));
					const float in2 = saturate((float)(ticks - TAX_JUMP) / 16.0f);
					pose = STEPS[(ticks / 3) & 3];
					position = Vec2f(from.x + trip.mSide * (2.0f + 92.0f * share + 38.0f * in2), from.y + 19.0f - std::sin(in2 * PI_FLOAT * 0.6f) * 34.0f);
					scale = Vec2f(1.0f, 1.0f) * (1.0f - in2 * 0.75f);
					for (int k = 0; k < 14; ++k)
					{
						const float age = (float)(ticks - TAX_UP) - (float)k * 4.5f;
						if (age < 0.0f || age > 50.0f)
							continue;
						const float start = from.x + trip.mSide * 92.0f * (float)k * 4.5f / (float)(TAX_JUMP - TAX_UP);
						drawBar(start - trip.mSide * age * 0.7f + std::sin(age * 0.2f + (float)k) * 7.0f, from.y - 46.0f + age * 1.2f - std::sin(saturate(age / 16.0f) * PI_FLOAT) * 12.0f, 7.0f - 3.0f * std::fabs(std::sin(age * 0.2f)), 8.0f, Color(1.0f, 1.0f, 0.95f), 0x9e24);
					}
				}
				drawTaxPose(pose, position, gToRight, color, angle, scale);

				if (ticks >= TAX_KICK + TAX_FREEZE && ticks < TAX_GONE)
				{
					// Smaller and smaller
					const float share = (float)(ticks - TAX_KICK - TAX_FREEZE) / (float)TAX_FLIGHT;
					changeCharacter(Vec2f(1.0f, 1.0f) * (1.0f - 0.75f * share * share), nullptr);
				}
			}
