/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the big numbers of Wawario's prank. They can't move, and he does what he thinks an audience wants. This is a part of
*	"N3DSWawario.cpp", right in the middle of it
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

			// ----- What he brings along -----

			uint64 gThingKeys[(int)Thing::_NUM] = { 0 };

			uint64 getThing(Thing thing)
			{
				uint64& key = gThingKeys[(int)thing];
				if (key != 0 && SpriteCollection::instance().hasSprite(key))
					return key;
				key = rmx::getMurmur2_64(String(0, "n3ds_wawario_thing_%d", (int)thing));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				paintThing(sprite.accessBitmap(), thing);
				sprite.mOffset = Vec2i(-sprite.accessBitmap().getWidth() / 2, -sprite.accessBitmap().getHeight() + 2);		// Its position is where it stands
				if (thing >= Thing::PIN)
					sprite.mOffset.y = -sprite.accessBitmap().getHeight() / 2;			// These turn around their middle
				++item.mChangeCounter;
				return key;
			}

			void forgetThings()
			{
				for (uint64& key : gThingKeys)
				{
					if (key != 0 && SpriteCollection::instance().hasSprite(key))
					{
						SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
						static_cast<ComponentSprite*>(item.mSprite)->accessBitmap().create(1, 1, 0);
						++item.mChangeCounter;
					}
					key = 0;
				}
			}

			void drawKey(uint64 key, const Vec2f& position, bool flip, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f), uint16 queue = 0x9e20, const Color& color = Color::WHITE)
			{
				const Vec2i camera = getCamera();
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(roundToInt(position.x) - camera.x, roundToInt(position.y) - camera.y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
			}

			void drawPuffs(const Vec2f& center, int age)
			{
				if (age < 0 || age > 30)
					return;
				for (int k = 0; k < 14; ++k)
				{
					const float angle = (float)k * 0.449f;
					const float way = 1.0f - (1.0f - (float)age / 30.0f) * (1.0f - (float)age / 30.0f);
					const float size = (float)(10 + (k * 5) % 7) * (1.0f - (float)age / 36.0f);
					const float x = center.x + std::cos(angle) * way * (float)(24 + (k & 3) * 7), y = center.y + std::sin(angle) * way * (float)(18 + (k & 1) * 9);
					const Color color = (k & 1) ? Color(1.0f, 1.0f, 1.0f, 0.95f) : Color(0.78f, 0.82f, 0.95f, 0.95f);
					drawBar(x - size * 0.5f, y - size * 0.35f, size, size * 0.7f, color, 0x9e34);
					drawBar(x - size * 0.35f, y - size * 0.5f, size * 0.7f, size, color, 0x9e34);
				}
			}

			// ----- The program -----

			struct Show
			{
				bool mIsOn = false;
				int mPresses = 0;			// To wake him up
				int mWakes = 0;
				bool mHides = false;		// Nobody to be seen
				Vec2f mScale = Vec2f(1.0f, 1.0f);
				float mFrom = 0.0f;			// He stands here
				bool mWasPressed = false;
				int mEnd = 0;
			};
			Show gShow;
			int gTiny = 0;
			const int TINY_TICKS = 480;

			bool isShow(Gag gag)  { return gag >= Gag::PARCEL && gag < Gag::_NUM; }

			// Nobody can fall or stand on something that moves while he's at it
			bool isStageReady()
			{
				static Vec2f before;
				const Vec2f moved = getCharacter() - before;
				before = getCharacter();
				if (std::fabs(moved.x) + std::fabs(moved.y) > 0.6f)
					return false;
				return isFree() && isOnGround() && !isUntouchable() && !isRolling() && gTiny == 0 && gFlat == 0;
			}

			void beginShow(const Vec2f& character)
			{
				gShow = Show();
				gShow.mIsOn = true;
				gKick.mHolds = true;
				gKick.mFrom = character;
				place(character);
				emu().writeMemory8(0xffffb02e, 0x81);
				emu().writeMemory8(0xffffb020, 0x05);
				gHappened = true;
			}

			void endShow()
			{
				gShow.mIsOn = false;
				gShow.mHides = false;
				letGo();
				protect(100);
				setPhase(Phase::LAUGHS);
			}

			void shake(int frames)  { emu().writeMemory16(0xffffeecc, (uint16)frames); }

			// The one they're watching. Only what happens, and what he says; the rest is in "drawShow"
			void updateShow()
			{
				Show& show = gShow;
				ControlsIn::Gamepad& gamepad = ControlsIn::instance().getGamepad(0);
				const bool isPressed = (gamepad.mCurrentInput & 0x0070) != 0;
				const bool newPress = isPressed && !show.mWasPressed;
				show.mWasPressed = isPressed;
				ControlsIn::instance().removeInputFlags(0, 0x007f);
				emu().writeMemory8(0xffffb02e, 0x81);
				if ((emu().readMemory8(0xffffb02a) & 0x40) != 0)
					emu().writeMemory8(0xffffb02c, 0x1e);		// He holds his breath for both of them
				const Vec2f from = gKick.mFrom;
				const float side = gToRight ? 1.0f : -1.0f;
				Vec2f where = from;
				uint8 animation = 0x05;
				const int t = gTicks;
				float distance = 52.0f;
				show.mHides = false;
				show.mScale = Vec2f(1.0f, 1.0f);
				switch (gGag)
				{
					case Gag::PARCEL:
						if (t == 2)			shout("YOU'VE GOT MAIL! NO, WAIT... YOU ARE MAIL!", 72, true);
						if (t == 76)		{ playSound(0x5f); shake(8); gStars = 1; gStarsAt = from; }
						if (t == 90)		shout("HOLD STILL! WAWA IS WRAPPING!", 66);
						if (t > 90 && t < 156 && t % 11 == 0)	playSound(0x5b);
						if (t == 160)		{ shout("NOW THE STAMP... *LIIICK* ...BLEEH!", 70); playSound(0xb9); }
						if (t == 236)		shout("DESTINATION? THE MOON!", 60, true);
						if (t == 300)		shout("3... 2... 2... WHERE'S THE 1?!", 64);
						if (t > 300 && t < 372 && t % 12 == 0)	gearsounds::play(Sound::COUNT);
						if (t == 372)		{ shout("BYE BYE! SEND A POSTCARD!", 70, true); playSound(0xb3); gearsounds::play(Sound::TAKE_OFF); shake(20); }
						if (t == 470)		shout("...what's that whistling?", 66);
						if (t == 556)
						{
							// Not enough stamps
							playSound(0x5f); playSound(0xb4); gearsounds::play(Sound::KICK); shake(16);
							gStars = 1; gStarsAt = Vec2f(from.x - side * distance, from.y);
							shout("\"RETURN TO SENDER\"?!", 80, true);
						}
						show.mHides = (t >= 76 && t < 640);
						if (t == 640)		{ playSound(0x3d); gearsounds::play(Sound::PRANK); }
						if (t >= 640)		animation = 0x02;
						if (t >= 640)		where = Vec2f(from.x - side * distance * (1.0f - (float)(t - 640) / 30.0f), from.y - 26.0f - std::sin((float)(t - 640) / 30.0f * PI_FLOAT) * 40.0f + 26.0f * (float)(t - 640) / 30.0f);
						show.mEnd = 670;
						break;

					case Gag::CREDITS:
						if (t == 2)			{ shout("CONGRATULATIONS! YOU WIN!", 70, true); gearsounds::play(Sound::WIN); }
						if (t == 76)		shout("NO, REALLY! THE GAME IS OVER! GO HOME!", 74);
						animation = (t < 150) ? 0x13 : 0x05;		// Hooray?
						if (t == 700)		{ playSound(0xb4); shout("JUST KIDDING! BACK TO WORK!", 70, true); }
						show.mEnd = 760;
						break;

					case Gag::MAGIC:
						distance = 62.0f;
						if (t == 2)			{ shout("WAWARIO THE MAGNIFICENT! TA-DAAA!", 70, true); gearsounds::play(Sound::ARRIVED); }
						if (t == 78)		shout("PICK A CARD! ANY CARD!", 56);
						if (t == 136)		{ shout("WRONG!!", 40, true); playSound(0xb9); }
						if (t == 184)		shout("AND NOW I'LL MAKE YOU DISAPPEAR!", 70);
						if (t == 258)		shout("ABRACA... GARLIC!!", 50, true);
						if (t == 282)		{ playSound(0xb3); gearsounds::play(Sound::PRANK); }
						if (t == 310)		{ shout("TA-DAAAAAA!!", 60, true); gearsounds::play(Sound::WIN); }
						if (t == 384)		shout("...okay. You can come back now.", 66);
						if (t == 456)		shout("...HELLO? ...THIS HAS NEVER HAPPENED BEFORE.", 80);
						if (t == 540)		shout("ABRACA... ONION?", 44);
						if (t == 580)		{ playSound(0xb3); gearsounds::play(Sound::SQUEAK); shout("THERE! GOOD AS NEW! ...ALMOST!", 80, true); gTiny = 1; }
						show.mHides = (t >= 282 && t < 580);
						show.mEnd = 640;
						break;

					case Gag::DUCK:
						if (t == 2)			shout("HEY! LOOK UP THERE!", 56);
						if (t >= 20 && t < 70)	animation = 0x07;
						if (t == 62)		{ shout("DUUUUUUUCK!!!", 56, true); playSound(0xb4); }
						if (t >= 74 && t < 142)	animation = 0x08;		// Good reflexes. That won't help
						if (t == 126)		shout("NO... A DUCK!", 60, true);
						if (t == 142)
						{
							gearsounds::play(Sound::SQUEAK);
							playSound(0x5f);
							shake(18);
							gStars = 1;
							gStarsAt = from;
						}
						if (t > 142 && t < 176)	show.mScale = Vec2f(2.2f, 0.22f);
						if (t >= 176 && (t - 176) % 26 == 0 && t < 300)	gearsounds::play(Sound::SQUEAK);
						if (t == 196)		shout("COME BACK, GERTRUDE! BATH TIME!", 80, true);
						if (t >= 176)		show.mScale = Vec2f(2.2f, 0.22f);
						show.mEnd = 290;
						break;

					case Gag::NAP:
						if (t == 2)			shout("*YAAAAWN* ...long day of pranking...", 74);
						if (t == 80)		shout("OH! A PILLOW!", 34, true);
						if (t == 114)		{ playSound(0x5f); shake(10); gearsounds::play(Sound::SQUEAK); gStars = 1; gStarsAt = from; }
						if (t >= 114)
						{
							show.mScale = Vec2f(2.2f, 0.22f);
							if (show.mWakes == 0)
							{
								if (t == 150)	shout("zzZZzz... five more garlics...", 96);
								if (t == 270)	shout("zzZZzz... no, mama... it's MY castle...", 100);
								if (t == 400)	shout("zzZZzz... the moustache is REAL...", 100);
								if (t == 530)	shout("zzZZzz... WAWA... wa... wa...", 90);
								if (t % 60 == 0)	playSound(0x5b);
								if (newPress && t > 150)
								{
									++show.mPresses;
									gearsounds::play(Sound::SQUEAK_STEP);
								}
								if (show.mPresses >= 14 || t > 640)
								{
									show.mWakes = t;
									playSound(0xb4);
									gearsounds::play(Sound::CATCH);
									shout((show.mPresses >= 14) ? "WHA?! THE PILLOW MOVED!" : "WHAT A NAP! THE BED HAD FEET!", 70, true);
								}
							}
						}
						show.mEnd = (show.mWakes > 0) ? (show.mWakes + 60) : 100000;
						break;

					case Gag::TICKET:
						if (t < 80 && t % 26 == 2)	playSound(((t / 26) & 1) ? 0x4d : 0x4e);
						if (t == 2)			shout("WEEOO! WEEOO! PULL OVER!", 70, true);
						if (t == 80)		shout("DO YOU KNOW HOW FAST YOU WERE GOING?!", 80);
						if (t == 166)		{ shout("ZERO! IN A RUNNING ZONE!!", 70, true); playSound(0xb4); }
						if (t == 242)		shout("LICENSE? REGISTRATION? SANDWICH?", 76);
						if (t == 324)
						{
							shout("THAT'S A TICKET! WAWA'S FIRST ONE!", 80, true);
							gearsounds::play(Sound::BUY);
							gTaken = std::min((int)emu().readMemory16(0xfffffe20) / 2, 25);
							if (gTaken > 0)
								changeRings(-gTaken);
						}
						if (t == 520)
						{
							shout((gTaken > 0) ? "BRIBE ACCEPTED! KEEP THE CHANGE!" : "NO RINGS?! HERE, THIS IS JUST SAD!", 76);
							if (gTaken > 0)
								giveBack(10);
							else
								changeRings(10);
							playSound(0x33);
						}
						show.mEnd = 600;
						break;

					case Gag::OPERA:
						distance = 70.0f;
						if (t == 2)			shout("SILENCE! THE MAESTRO SINGS!", 70);
						if (t == 84)		{ shout("WAAAAAAA...", 60, true); gearsounds::play(Sound::ARRIVED); }
						if (t == 150)		{ shout("WAAA-WAAAA-WAAAAAAA!", 70, true); gearsounds::play(Sound::WIN); }
						if (t == 224)		{ shout("WAWAAAAAAAAAAAAAAAAAAA!!!!!", 90, true); playSound(0xb4); }
						if (t >= 224 && t < 314 && t % 18 == 8)	{ playSound(0x59); shake(6); }
						if (t >= 150 && t < 330)	animation = 0x08;
						if (t == 330)		shout("...thank you. THANK YOU! ...hello?", 64);
						if (t > 390 && t < 470 && t % 13 == 0)	gearsounds::play(Sound::SQUEAK_STEP);
						if (t == 420)		shout("OH! FRUIT! FOR ME?!", 60, true);
						if (t == 490)		{ shout("THE CRITICS LOVE WAWARIO! *CHOMP*", 76); playSound(0xb9); }
						show.mEnd = 570;
						break;

					case Gag::SUMO:
						distance = 84.0f;
						if (t == 2)			shout("SUMO! LOSER IS WHOEVER ISN'T WAWARIO!", 74, true);
						if (t == 104 || t == 150 || t == 196)
						{
							playSound(0x5f);
							shake(12);
						}
						if (t == 110)		shout("ONE!", 34, true);
						if (t == 156)		shout("ELEVEN!", 34, true);
						if (t == 202)		shout("BANANA!", 34, true);
						for (int begin : { 104, 150, 196 })
						{
							// Whoever is lighter doesn't stay on the ground
							if (t > begin && t < begin + 30)
								where.y -= std::sin((float)(t - begin) / 30.0f * PI_FLOAT) * 30.0f;
						}
						if (t == 246)		shout("READY... SET... BELLYYYYY!", 60, true);
						if (t > 262)		distance = std::max(84.0f - (float)(t - 262) * 3.4f, 20.0f);
						if (t == 284)
						{
							gearsounds::play(Sound::KICK);
							gearsounds::play(Sound::PRANK);
							playSound(0x5d);
							endShow();
							push(side * 7.0f, -6.5f, true);
							gStars = 1;
							gStarsAt = from;
							shout("57 TO NOTHING! WAWA WINS!", 80, true);
							return;
						}
						show.mEnd = 100000;
						break;

					case Gag::BOWLING:
						if (t == 2)			shout("ANYONE SEEN WAWA'S BALL? ...ROUND... BLUE OR SO...", 84);
						if (t == 92)		{ shout("AH! THERE IT IS!", 46, true); gearsounds::play(Sound::CATCH); }
						if (t == 146)		shout("DUCKS IN POSITION!", 60);
						if (t == 150 || t == 158 || t == 166)	gearsounds::play(Sound::SQUEAK);
						if (t == 228)		{ playSound(0x3c); shout("WAWAAA...", 36, true); }
						if (t >= 92)		animation = 0x02;
						if (t >= 92 && t < 228)
						{
							const float up = saturate((float)(t - 92) / 16.0f);
							where = Vec2f(from.x - side * 14.0f * up, from.y - 14.0f * up);
						}
						else if (t >= 228 && t < 268)
							where = Vec2f(from.x + side * 4.0f * (float)(t - 228), from.y + 5.0f);
						else if (t >= 268 && t < 360)
						{
							where = Vec2f(from.x + side * 260.0f, from.y);
							show.mHides = true;
						}
						else if (t >= 360)
							where = Vec2f(from.x + side * std::max(260.0f - (float)(t - 360) * 6.0f, 0.0f), from.y + 5.0f);
						if (t == 262)		{ playSound(0x5f); shake(10); for (int k = 0; k < 3; ++k) gearsounds::play(Sound::SQUEAK); shout("STRIIIIIIIKE!!!", 74, true); }
						if (t == 348)		{ shout("OH LOOK, IT COMES BACK BY ITSELF!", 76); playSound(0x3e); }
						if (where != from && t >= 228 && !show.mHides)
						{
							float ground = 0.0f;
							if (findGround(roundToInt(where.x), roundToInt(from.y) - 30, 80, ground))
								where.y = ground - 14.0f;
						}
						show.mEnd = 430;
						break;

					case Gag::TRAPDOOR:
						distance = 58.0f;
						if (t == 2)			shout("WHATEVER YOU DO, DON'T STAND THERE!", 80);
						if (t == 90)		{ playSound(0x5b); shout("...TOO LATE!", 46, true); }
						if (t >= 100 && t < 134)	animation = 0x06;
						if (t >= 134 && t < 164)
						{
							const float fallen = (float)(t - 134) / 30.0f;
							where.y += fallen * fallen * 34.0f;
							show.mScale = Vec2f(1.0f - fallen, 1.0f - fallen);
							animation = 0x02;
						}
						if (t == 134)		playSound(0x59);
						show.mHides = (t >= 164 && t < 392);
						if (t == 180)		shout("WAHAHA! ...HOW DEEP IS IT, ANYWAY?", 80);
						if (t >= 262)		distance = 24.0f;
						if (t == 280)		shout("HELLOOOO? ...ECHOOOOO?", 40);
						if (t == 322)		{ shout("WAAAAAAAAaaaaaaaaaaaaa...", 66, true); playSound(0x59); }
						if (t >= 392 && t < 420)
						{
							const float left = 1.0f - (float)(t - 392) / 28.0f;
							where.y -= left * (float)VideoOut::instance().getScreenHeight();
							animation = 0x10;
						}
						if (t == 392)		playSound(0x3d);
						if (t == 420)		playSound(0x5f);
						if (t == 456)		{ playSound(0x5f); playSound(0xb4); shake(18); gStars = 1; gStarsAt = Vec2f(from.x - side * 58.0f, from.y); }
						if (t >= 440)		distance = 58.0f;
						if (t == 470)		shout("AGAIN! AGAIN!! WAHAHA!", 70, true);
						show.mEnd = 520;
						break;

					case Gag::PHOTO:
						distance = 74.0f;
						if (t == 2)			shout("PHOTO TIME! SAY \"GARLIC\"!", 66);
						if (t == 76)		shout("NO, UGLIER! LIKE THAT! PERFECT!", 64);
						if (t >= 60 && t < 150)	animation = 0x13;
						if (t == 146)		gearsounds::play(Sound::CAMERA);
						if (t == 190)		shout("LET'S SEE...", 40);
						if (t == 236)		gearsounds::play(Sound::PAGE);
						if (t == 440)		shout("THE BEST PHOTO OF YOU SO FAR! WAHAHA!", 80, true);
						show.mEnd = 500;
						break;

					default:
						show.mEnd = 1;
						break;
				}
				const float target = from.x - side * distance;
				gPosition.x += clamp(target - gPosition.x, -4.0f, 4.0f);
				findFeet(from.y);
				if (t >= show.mEnd)
				{
					endShow();
					if (gGag == Gag::DUCK || gGag == Gag::NAP)
						gFlat = FLAT_TICKS - 30;
					return;
				}
				place(where);
				emu().writeMemory8(0xffffb020, show.mHides ? 0x1c : animation);
			}

			void drawFlames(const Vec2f& at, float strength)
			{
				static const props::Prop FLAMES[3] = { props::THROWN_FLAME0, props::THROWN_FLAME1, props::THROWN_FLAME2 };
				for (int k = -1; k <= 1; ++k)
					drawKey(getPicture(FLAMES[(gClock / 3 + k + 3) % 3]), at + Vec2f((float)k * 15.0f, -6.0f), false, PI_FLOAT, Vec2f(strength, strength), 0x9e1e);
			}

			// The hole is black, and it's right there. What else does anybody need to know?
			void drawHole(const Vec2f& at, float open)
			{
				static const int WIDTHS[7] = { 16, 26, 32, 35, 32, 26, 16 };
				for (int k = 0; k < 7; ++k)
				{
					const float half = (float)WIDTHS[k] * open;
					if (half >= 1.0f)
						drawBar(at.x - half, at.y - 6.0f + (float)k * 2.0f, half * 2.0f, 2.0f, (k == 0) ? Color(0.25f, 0.2f, 0.3f) : Color(0.0f, 0.0f, 0.0f), 0x6000);
				}
			}

			void drawShow()
			{
				const Show& show = gShow;
				const int t = gTicks;
				const Vec2f from = gKick.mFrom;
				const Vec2f floor(from.x, from.y + 19.0f);
				const float side = gToRight ? 1.0f : -1.0f;
				const auto blink = [&](props::Prop a, props::Prop b, int ticks)  { return ((t / ticks) & 1) ? b : a; };
				const auto laugh = [&]()  { return blink(props::WAWARIO_LAUGH0, props::WAWARIO_LAUGH1, 7); };
				props::Prop picture = laugh();
				Vec2f at = gPosition;
				float angle = 0.0f;
				Vec2f scale(1.0f, 1.0f);
				bool isVisible = true;
				if (show.mScale != Vec2f(1.0f, 1.0f))
					changeCharacter(show.mScale, nullptr);

				switch (gGag)
				{
					case Gag::PARCEL:
					{
						const float begins = (float)(t - 64) / 12.0f;
						picture = (t < 64) ? props::WAWARIO_POINT : (t < 90) ? props::WAWARIO_CARRY0 : (t < 156) ? blink(props::WAWARIO_GRAB0, props::WAWARIO_GRAB1, 6) : (t < 230) ? ((t < 186) ? props::WAWARIO_BURP1 : props::WAWARIO_PUNCH1) :
								  (t < 300) ? props::WAWARIO_POINT : (t < 372) ? props::WAWARIO_HAY0 : (t < 440) ? blink(props::WAWARIO_FLAP0, props::WAWARIO_FLAP1, 8) : (t < 540) ? props::WAWARIO_SNEAK0 : (t < 556) ? props::WAWARIO_OUCH : props::WAWARIO_SUMO0;
						Vec2f parcel = floor + Vec2f(0.0f, 2.0f);
						float turned = 0.0f;
						bool isThere = (t >= 64 && t < 640);
						if (t < 76)
							parcel.y -= (1.0f - saturate(begins)) * 170.0f;
						else if (t < 156)
							turned = std::sin((float)t * 0.9f) * 0.05f;
						else if (t >= 300 && t < 372)
							parcel += Vec2f((float)((t / 2) & 1) * 2.0f - 1.0f, 0.0f);
						else if (t >= 372 && t < 470)
							parcel.y -= (float)((t - 372) * (t - 372)) * 0.11f;
						else if (t >= 470)
						{
							// Fragile? Not anymore
							const float left = saturate((float)(556 - t) / 40.0f);
							parcel = gPosition + Vec2f(0.0f, -44.0f - left * 320.0f);
							turned = left * 5.0f;
							isThere = isThere && (t >= 516);
							if (t >= 556)
								parcel.y += 22.0f * saturate((float)(t - 556) / 6.0f);
						}
						if (isThere)
						{
							drawKey(getThing(Thing::PARCEL), parcel, !gToRight, turned, Vec2f(1.0f, 1.0f), 0x9e24);
							if (t > 300 && t < 470)
								drawFlames(parcel, saturate((float)(t - 300) / 40.0f));
							if (t >= 372 && t < 400)
								drawPuffs(floor, t - 372);
						}
						if (t >= 556)
							scale = Vec2f(1.35f, 0.55f + 0.45f * saturate((float)(t - 610) / 30.0f));
						drawPuffs(gPosition + Vec2f(0.0f, -30.0f), t - 640);
						break;
					}

					case Gag::CREDITS:
						picture = (t < 76) ? blink(props::WAWARIO_FLEX, props::WAWARIO_FLAP0, 10) : (t < 150) ? props::WAWARIO_POINT : laugh();
						if (t < 130)
						{
							// Confetti. He has thrown it himself
							static const Color COLORS[5] = { Color(1.0f, 0.3f, 0.3f), Color(1.0f, 0.9f, 0.2f), Color(0.3f, 0.9f, 0.4f), Color(0.3f, 0.6f, 1.0f), Color(1.0f, 0.5f, 0.9f) };
							for (int k = 0; k < 26; ++k)
							{
								const float x = from.x + (float)((k * 67) % 320) - 160.0f + std::sin((float)t * 0.1f + (float)k) * 5.0f;
								const float y = from.y - 130.0f + (float)((k * 41) % 100) + (float)t * (1.0f + (float)(k % 3) * 0.3f);
								if (y < floor.y)
									drawBar(x, y, ((t / 5 + k) & 1) ? 4.0f : 2.0f, 3.0f, COLORS[k % 5], 0x9e30);
							}
						}
						break;

					case Gag::MAGIC:
						picture = (t < 70) ? props::WAWARIO_OPERA1 : (t < 136) ? props::WAWARIO_POINT : (t < 184) ? laugh() : (t < 258) ? blink(props::WAWARIO_FLAP0, props::WAWARIO_FLAP1, 7) : (t < 290) ? props::WAWARIO_ZOMBIE1 :
								  (t < 384) ? props::WAWARIO_FLEX : (t < 456) ? props::WAWARIO_CROSS : (t < 540) ? blink(props::WAWARIO_SNEAK0, props::WAWARIO_SNEAK1, 9) : (t < 590) ? props::WAWARIO_ZOMBIE1 : props::WAWARIO_FLEX;
						if (t >= 456 && t < 540)
							at.x += std::sin((float)(t - 456) * 0.112f) * 34.0f;
						if (t >= 78 && t < 180)
						{
							// All of them are the same one
							for (int k = 0; k < 5; ++k)
							{
								const Vec2f card(gPosition.x + side * (44.0f + (float)k * 9.0f) - 6.0f, gPosition.y - 62.0f - std::sin((float)k / 4.0f * PI_FLOAT) * 7.0f);
								drawBar(card.x, card.y, 13.0f, 18.0f, Color(0.0f, 0.0f, 0.0f), (uint16)(0x9e30 + k * 3));
								drawBar(card.x + 1.0f, card.y + 1.0f, 11.0f, 16.0f, Color(1.0f, 1.0f, 1.0f), (uint16)(0x9e31 + k * 3));
								drawBar(card.x + 3.0f, card.y + 4.0f, 7.0f, 5.0f, Color(1.0f, 0.57f, 0.14f), (uint16)(0x9e32 + k * 3));
								drawBar(card.x + 3.0f, card.y + 9.0f, 7.0f, 2.0f, Color(0.25f, 0.0f, 0.1f), (uint16)(0x9e32 + k * 3));
							}
						}
						drawKey(getThing(Thing::TOPHAT), at + Vec2f(side * ((picture == props::WAWARIO_SNEAK0 || picture == props::WAWARIO_SNEAK1) ? 12.0f : 1.0f), -63.0f + (float)((t / 8) & 1)), !gToRight, 0.12f * side, Vec2f(1.0f, 1.0f), 0x9e24);
						drawPuffs(from, t - 282);
						drawPuffs(from, t - 580);
						break;

					case Gag::DUCK:
					{
						picture = (t < 62) ? props::WAWARIO_POINT : (t < 126) ? blink(props::WAWARIO_SHOUT0, props::WAWARIO_SHOUT1, 200) : (t < 142) ? props::WAWARIO_SHOUT1 : (t < 190) ? laugh() : blink(props::WAWARIO_FLAP0, props::WAWARIO_FLAP1, 6);
						if (t >= 62 && t < 126)
							picture = props::WAWARIO_SHOUT1;
						const float near = saturate((float)(t - 62) / 80.0f);
						if (t >= 62 && t < 142)
							drawBar(from.x - 46.0f * near, floor.y - 2.0f, 92.0f * near, 4.0f, Color(0.0f, 0.0f, 0.0f, 0.35f), 0x9e10);
						if (t >= 112)
						{
							Vec2f duck(from.x, floor.y);
							Vec2f size(1.0f, 1.0f);
							float turned = 0.0f;
							if (t < 142)
							{
								const float left = (float)(142 - t) / 30.0f;
								duck.y -= left * 330.0f;
								size = Vec2f(0.9f, 1.12f);
							}
							else if (t < 176)
							{
								const float wobble = std::exp(-(float)(t - 142) * 0.10f);
								size = Vec2f(1.0f + 0.45f * wobble * std::cos((float)(t - 142) * 0.55f), 1.0f - 0.45f * wobble * std::cos((float)(t - 142) * 0.55f));
							}
							else
							{
								const float hop = std::fmod((float)(t - 176), 26.0f) / 26.0f;
								duck.x += side * (float)(t - 176) * 3.6f;
								duck.y -= std::sin(hop * PI_FLOAT) * 46.0f;
								size = (hop < 0.12f) ? Vec2f(1.2f, 0.8f) : Vec2f(0.96f, 1.04f);
								turned = side * std::sin(hop * PI_FLOAT * 2.0f) * 0.12f;
							}
							drawKey(getThing(Thing::GIANT_DUCK), duck, !gToRight, turned, size, 0x9e28);
						}
						break;
					}

					case Gag::NAP:
					{
						picture = (t < 80) ? props::WAWARIO_INHALE : (t < 96) ? props::WAWARIO_FLEX : props::WAWARIO_OUCH;
						if (t >= 96)
						{
							// Face up, and across all of them
							const float over = saturate((float)(t - 96) / 18.0f);
							const float breath = std::sin((float)t * 0.07f);
							const bool isAwake = (show.mWakes > 0);
							picture = isAwake ? props::WAWARIO_OUCH : props::WAWARIO_NAP0;
							angle = isAwake ? 0.0f : (-side * over * PI_FLOAT * 0.5f);
							at = isAwake ? Vec2f(gPosition.x, gPosition.y - std::sin(saturate((float)(t - show.mWakes) / 24.0f) * PI_FLOAT) * 36.0f)
										 : Vec2f(gPosition.x + (from.x + side * 34.0f - gPosition.x) * over, gPosition.y - 24.0f * over - std::sin(over * PI_FLOAT) * 40.0f);
							if (!isAwake && t >= 114)
							{
								scale = Vec2f(1.0f + breath * 0.05f, 1.0f);
								const float size = 0.7f + 0.7f * (0.5f + 0.5f * breath);
								drawKey(getPicture(props::GEAR_BUBBLE), Vec2f(from.x - side * 30.0f, floor.y - 50.0f), false, 0.0f, Vec2f(size, size), 0x9e26);
								for (int k = 0; k < 3; ++k)
								{
									// Zzz
									const float way = std::fmod((float)t * 0.008f + (float)k * 0.333f, 1.0f);
									const float width = 5.0f + way * 5.0f;
									const Vec2f z(from.x - side * (34.0f + way * 30.0f) + std::sin(way * 9.0f) * 5.0f, floor.y - 58.0f - way * 60.0f);
									const Color color(1.0f, 1.0f, 1.0f, 1.0f - way);
									drawBar(z.x, z.y, width, 2.0f, color, 0x9e2a);
									for (int n = 1; n < 4; ++n)
										drawBar(z.x + width - 2.0f - (width - 2.0f) * (float)n / 4.0f, z.y + width * (float)n / 4.0f, 2.0f, 2.0f, color, 0x9e2a);
									drawBar(z.x, z.y + width, width, 2.0f, color, 0x9e2a);
								}
							}
							if (isAwake)
								drawPuffs(Vec2f(from.x - side * 30.0f, floor.y - 60.0f), (t - show.mWakes) * 2);
						}
						break;
					}

					case Gag::TICKET:
						picture = (t < 80) ? blink(props::WAWARIO_SHOUT1, props::WAWARIO_FLAP0, 13) : (t < 166) ? props::WAWARIO_CROSS : (t < 236) ? props::WAWARIO_SHOUT1 : (t < 324) ? props::WAWARIO_HOLD : (t < 520) ? props::WAWARIO_POINT : laugh();
						if (t < 236 && (t < 80 || t >= 166))
						{
							// He's his own siren
							const bool isRed = ((t / 9) & 1) != 0;
							drawBar(gPosition.x - 9.0f, gPosition.y - 75.0f, 8.0f, 6.0f, isRed ? Color(1.0f, 0.2f, 0.2f) : Color(0.4f, 0.05f, 0.1f), 0x9e26);
							drawBar(gPosition.x + 1.0f, gPosition.y - 75.0f, 8.0f, 6.0f, isRed ? Color(0.05f, 0.1f, 0.4f) : Color(0.3f, 0.5f, 1.0f), 0x9e26);
						}
						break;

					case Gag::OPERA:
					{
						picture = (t < 84) ? props::WAWARIO_OPERA0 : (t < 330) ? (((t / 14) & 1) ? props::WAWARIO_OPERA1 : props::WAWARIO_SHOUT1) : (t < 400) ? props::WAWARIO_FLEX : (t < 430) ? props::WAWARIO_OUCH : (t < 490) ? props::WAWARIO_JUMP : blink(props::WAWARIO_GRAB0, props::WAWARIO_GRAB1, 6);
						at.x += (t >= 224 && t < 314) ? (float)((t / 2) & 1) * 3.0f : 0.0f;
						for (int k = 0; k < 7 && t >= 84 && t < 330; ++k)
						{
							const float way = std::fmod((float)(t - 84) * 0.011f + (float)k * 0.143f, 1.0f);
							if ((float)(t - 84) * 0.011f + (float)k * 0.143f < 1.0f)
								continue;
							drawKey(getPicture((k & 1) ? props::GEAR_NOTE1 : props::GEAR_NOTE0), Vec2f(gPosition.x + side * (22.0f + way * 190.0f), gPosition.y - 46.0f - way * 30.0f + std::sin(way * 14.0f + (float)k) * 14.0f), false, std::sin(way * 8.0f) * 0.4f, Vec2f(1.0f, 1.0f) * (1.0f + ((t >= 224) ? 0.8f : 0.0f) * way), 0x9e2a);
						}
						for (int k = 0; k < 6; ++k)
						{
							// From the audience, with love
							const int begin = 376 + k * 13;
							const float way = (float)(t - begin) / 26.0f;
							const Vec2f hits(gPosition.x + (float)((k * 13) % 34) - 17.0f, gPosition.y - 18.0f - (float)((k * 19) % 40));
							if (way >= 0.0f && way < 1.0f)
								drawKey(getPicture(props::TOMATO), Vec2f(hits.x + side * (1.0f - way) * 260.0f, hits.y - std::sin(way * PI_FLOAT) * 60.0f), false, way * 9.0f, Vec2f(1.0f, 1.0f), 0x9e2c);
							else if (way >= 1.0f && t < 500 + k * 9)
								drawKey(getPicture(props::TOMATO_SPLAT), hits + Vec2f(0.0f, saturate(way * 0.1f) * 6.0f), false, 0.0f, Vec2f(1.0f, 1.0f), 0x9e2c);
						}
						break;
					}

					case Gag::SUMO:
						picture = (t < 74) ? props::WAWARIO_SUMO0 : (t < 246) ? ((((t - 74) % 46) < 30) ? ((((t - 74) / 46) & 1) ? props::WAWARIO_SUMO2 : props::WAWARIO_SUMO1) : props::WAWARIO_SUMO0) : (t < 262) ? props::WAWARIO_BELLY0 : props::WAWARIO_BELLY1;
						for (int begin : { 104, 150, 196 })
							drawPuffs(gPosition + Vec2f(0.0f, -4.0f), (t - begin) * 2);
						break;

					case Gag::BOWLING:
						picture = (t < 92) ? blink(props::WAWARIO_SNEAK0, props::WAWARIO_SNEAK1, 10) : (t < 146) ? props::WAWARIO_HOLD : (t < 200) ? props::WAWARIO_POINT : (t < 228) ? props::WAWARIO_BOWL0 : (t < 262) ? props::WAWARIO_BOWL1 : (t < 340) ? blink(props::WAWARIO_FLEX, props::WAWARIO_JUMP, 9) : props::WAWARIO_CROSS;
						if (t < 92)
							at.x += std::sin((float)t * 0.07f) * 18.0f;
						for (int k = 0; k < 6 && t >= 150; ++k)
						{
							// One, two, three. They're professionals
							const int row = (k == 0) ? 0 : (k < 3) ? 1 : 2;
							Vec2f duck(from.x + side * (142.0f + (float)row * 17.0f), from.y);
							const float lane = (float)(k - row * (row + 1) / 2) - (float)row * 0.5f;
							float ground = 0.0f;
							duck.y = findGround(roundToInt(duck.x), roundToInt(from.y) - 30, 80, ground) ? ground : floor.y;
							duck.y += lane * 7.0f;
							const float land = saturate((float)(t - 150 - row * 8) / 10.0f);
							duck.y -= (1.0f - land) * 140.0f;
							float turned = 0.0f;
							if (t >= 262)
							{
								const float since = (float)(t - 262);
								duck.x += side * (2.0f + (float)(k % 3)) * since * 1.3f;
								duck.y += -(5.0f + (float)((k * 5) % 4)) * since + 0.16f * since * since;
								turned = since * (0.15f + (float)k * 0.05f);
							}
							if (land > 0.0f)
								drawKey(getThing(Thing::DUCKLING), duck, gToRight, turned, Vec2f(1.0f, 1.0f), (uint16)(0x9e14 + k));
						}
						if (t >= 262)
							drawPuffs(from + Vec2f(side * 150.0f, 0.0f), t - 262);
						break;

					case Gag::TRAPDOOR:
					{
						const float open = saturate((float)(t - 90) / 8.0f) * saturate((float)(446 - t) / 12.0f);
						drawHole(floor, open);
						picture = (t < 90) ? props::WAWARIO_POINT : (t < 180) ? laugh() : (t < 262) ? props::WAWARIO_CROSS : (t < 322) ? props::WAWARIO_SNEAK1 : props::WAWARIO_OUCH;
						if (t >= 322 && t < 362)
						{
							// He just wanted to have a look
							const float fallen = (float)(t - 322) / 40.0f;
							at = Vec2f(gPosition.x + (from.x - gPosition.x) * saturate(fallen * 3.0f), gPosition.y - std::sin(saturate(fallen * 2.5f) * PI_FLOAT) * 24.0f + fallen * 14.0f);
							scale = Vec2f(1.0f - fallen, 1.0f - fallen);
							angle = side * fallen * 5.0f;
						}
						isVisible = (t < 362 || t >= 428);
						if (t >= 428 && t < 456)
							at.y -= (1.0f - (float)(t - 428) / 28.0f) * 270.0f;
						if (t >= 456)
						{
							picture = blink(props::WAWARIO_FLAP0, props::WAWARIO_FLAP1, 7);
							const float flat = std::exp(-(float)(t - 456) * 0.09f);
							scale = Vec2f(1.0f + 0.7f * flat, 1.0f - 0.7f * flat);
							drawPuffs(gPosition, t - 456);
						}
						break;
					}

					case Gag::PHOTO:
						picture = (t < 170) ? props::WAWARIO_HOLD : (t < 236) ? props::WAWARIO_PULL : laugh();
						if (t < 170)
							drawKey(getThing(Thing::CAMERA), gPosition + Vec2f(side * 32.0f, -22.0f), !gToRight, 0.0f, Vec2f(1.0f, 1.0f), 0x9e24);
						break;

					default:
						break;
				}
				if (!isVisible)
					return;
				static props::Smoother gSmoother;
				drawKey(getPicture(gSmoother.update(picture)), at, !gToRight, angle, scale);
			}

			// ----- In front of everything -----

			void printBig(Drawer& drawer, Font& font, const Recti& rect, const std::string& text, int alignment, const Color& color)
			{
				for (int k = 0; k < 4; ++k)
					drawer.printText(font, rect + Vec2i((k & 1) ? 1 : -1, (k & 2) ? 1 : -1), text, alignment, Color(0.0f, 0.0f, 0.0f, color.a));
				drawer.printText(font, rect, text, alignment, color);
			}

			void renderShow(Drawer& drawer, int width, int height)
			{
				const Show& show = gShow;
				const int t = gTicks;
				const auto fill = [&](float left, float top, float w, float h, const Color& color)  { drawer.drawRect(Rectf(left, top, w, h), color); };
				switch (gGag)
				{
					case Gag::CREDITS:
					{
						const float dark = saturate((float)(t - 136) / 20.0f) * saturate((float)(708 - t) / 10.0f);
						if (dark <= 0.0f)
							break;
						fill(0.0f, 0.0f, (float)width, (float)height, Color(0.0f, 0.0f, 0.0f, dark));
						struct Row { const char* mSmall; const char* mBig; };
						static const Row ROWS[17] =
						{
							{ "a game by", "WAWARIO" }, { "starring", "WAWARIO" }, { "also starring", "WAWARIO'S MOUSTACHE" }, { "somebody small", "YOU" }, { "directed by", "WAWARIO" },
							{ "good ideas", "WAWARIO" }, { "bad ideas", "ROBOTNIK" }, { "level design", "WHO CARES, RUN!" }, { "music", "WAWARIO, HUMMING" }, { "stunts", "GERTRUDE THE DUCK" },
							{ "catering", "40 GARLICS" }, { "hair", "NONE" }, { "accounting", "MINE! ALL MINE!" }, { "flickies annoyed during production", "ALL OF THEM" }, { "special thanks", "NOBODY" },
							{ "no, really", "NOBODY" }, { "", "THE END" }
						};
						const float scroll = (float)(t - 150) * 1.45f;
						for (int k = 0; k < 17; ++k)
						{
							const int y = height + k * 34 - roundToInt(scroll);
							if (y < -34 || y > height)
								continue;
							drawer.printText(global::mOxyfontSmall, Recti(width / 2 - 30, y, width / 2 + 10, 12), ROWS[k].mSmall, 5, Color(0.65f, 0.72f, 1.0f, dark));
							drawer.printText(global::mOxyfontRegular, Recti(width / 2 - 30, y + 11, width / 2 + 10, 16), ROWS[k].mBig, 5, Color(1.0f, 0.9f, 0.4f, dark));
						}
						// He's dancing to it
						static const props::Prop DANCE[8] = { props::WAWARIO_DISCO0, props::WAWARIO_DISCO1, props::WAWARIO_DISCO0, props::WAWARIO_DISCO1, props::WAWARIO_EGYPT0, props::WAWARIO_EGYPT1, props::WAWARIO_BUTT0, props::WAWARIO_BUTT1 };
						drawer.drawSprite(Vec2i(width / 4 - 12, height / 2 + 62), getPicture(DANCE[((t / 14) & 1) + ((t / 112) & 3) * 2]), Color(1.0f, 1.0f, 1.0f, dark), Vec2f(1.6f, 1.6f));
						break;
					}

					case Gag::OPERA:
					{
						// The light goes out, and one of them comes on
						const float dark = 0.72f * saturate((float)(t - 20) / 30.0f) * saturate((float)(330 - t) / 12.0f);
						if (dark > 0.0f)
						{
							const int x = roundToInt(gPosition.x) - getCamera().x;
							for (int y = 0; y < height; y += 6)
							{
								const float half = 14.0f + (float)y * 0.24f;
								fill(0.0f, (float)y, std::max((float)x - half, 0.0f), 6.0f, Color(0.0f, 0.0f, 0.08f, dark));
								fill((float)x + half, (float)y, std::max((float)width - (float)x - half, 0.0f), 6.0f, Color(0.0f, 0.0f, 0.08f, dark));
							}
						}
						if (t >= 236 && t < 480)
						{
							// That was the glass. The cracks go outwards, a bit further with each second
							const float grown = saturate((float)(t - 236) / 80.0f);
							const float alpha = saturate((float)(480 - t) / 30.0f);
							for (int ray = 0; ray < 9; ++ray)
							{
								Vec2f point((float)width * 0.62f, (float)height * 0.42f);
								float angle = (float)ray * 0.698f + 0.2f;
								const int steps = roundToInt(grown * 46.0f);
								for (int k = 0; k < steps; ++k)
								{
									if (k % 7 == 0)
										angle += (((ray * 7 + k * 3) % 5) - 2) * 0.17f;
									point += Vec2f(std::cos(angle), std::sin(angle)) * 4.0f;
									fill(point.x, point.y, 3.0f, 2.0f, Color(1.0f, 1.0f, 1.0f, 0.85f * alpha));
									fill(point.x + 1.0f, point.y + 2.0f, 3.0f, 1.0f, Color(0.0f, 0.0f, 0.1f, 0.5f * alpha));
								}
							}
						}
						break;
					}

					case Gag::TICKET:
						if (t < 80 || (t >= 166 && t < 236))
							fill(0.0f, 0.0f, (float)width, (float)height, ((t / 9) & 1) ? Color(1.0f, 0.1f, 0.1f, 0.16f) : Color(0.1f, 0.2f, 1.0f, 0.16f));
						if (t >= 346 && t < 520)
						{
							const float in = saturate((float)(t - 346) / 14.0f) * saturate((float)(520 - t) / 10.0f);
							const float x = (float)width * 0.5f - 92.0f, y = (float)height - (float)(height - 70) * (1.0f - (1.0f - in) * (1.0f - in));
							fill(x - 2.0f, y - 2.0f, 188.0f, 142.0f, Color(0.0f, 0.0f, 0.0f));
							fill(x, y, 184.0f, 138.0f, Color(0.45f, 0.12f, 0.2f));
							fill(x + 4.0f, y + 23.0f, 176.0f, 111.0f, Color(0.55f, 0.18f, 0.26f));
							fill(x, y, 184.0f, 20.0f, Color(0.15f, 0.25f, 0.6f));
							const Color ink(1.0f, 0.95f, 0.8f);
							drawer.printText(global::mOxyfontRegular, Recti(roundToInt(x), roundToInt(y) + 1, 184, 20), "WAWA POLICE", 5, Color::WHITE);
							static const char* const LINES[6] = { "Crime:  Standing around", "Also:  Being too small", "Speed:  0. ZERO!", "Limit:  as fast as you can", "Witness:  a duck", "Fine:  half a sandwich" };
							for (int k = 0; k < 6 && t > 356 + k * 14; ++k)
								drawer.printText(global::mOxyfontSmall, Recti(roundToInt(x) + 10, roundToInt(y) + 26 + k * 14, 170, 14), LINES[k], 4, ink);
							if (t > 450)
								drawer.printText(global::mOxyfontRegular, Recti(roundToInt(x), roundToInt(y) + 114, 178, 20), "GUILTY!!", 6, Color(1.0f, 0.85f, 0.2f));
						}
						break;

					case Gag::PHOTO:
					{
						const float flash = (t >= 146) ? saturate(1.0f - (float)(t - 150) / 26.0f) : 0.0f;
						if (flash > 0.0f)
							fill(0.0f, 0.0f, (float)width, (float)height, Color(1.0f, 1.0f, 1.0f, flash));
						if (t < 236 || t >= 440)
							break;
						const float in = saturate((float)(t - 236) / 16.0f) * saturate((float)(440 - t) / 10.0f);
						const float x = (float)width * 0.5f - 84.0f, y = (float)height - (float)(height - 44) * (1.0f - (1.0f - in) * (1.0f - in));
						fill(x - 2.0f, y - 2.0f, 172.0f, 172.0f, Color(0.0f, 0.0f, 0.0f));
						fill(x, y, 168.0f, 168.0f, Color(0.97f, 0.96f, 0.92f));
						fill(x + 9.0f, y + 9.0f, 150.0f, 118.0f, Color(0.35f, 0.65f, 1.0f));
						fill(x + 9.0f, y + 97.0f, 150.0f, 30.0f, Color(0.25f, 0.7f, 0.25f));
						// It develops slowly. And then there's only one of them in it
						drawer.drawSprite(Vec2i(roundToInt(x) + 72, roundToInt(y) + 125), getPicture(props::WAWARIO_LAUGH1), Color::WHITE, Vec2f(1.6f, 1.6f));
						fill(x + 144.0f, y + 112.0f, 8.0f, 8.0f, Color(0.9f, 0.12f, 0.1f));
						fill(x + 148.0f, y + 116.0f, 11.0f, 4.0f, Color(0.9f, 0.12f, 0.1f));
						const float develops = saturate((float)(t - 252) / 70.0f);
						if (develops < 1.0f)
							fill(x + 9.0f, y + 9.0f, 150.0f, 118.0f, Color(0.14f, 0.12f, 0.12f, 1.0f - develops));
						drawer.printText(global::mOxyfontRegular, Recti(roundToInt(x), roundToInt(y) + 129, 168, 18), "BEST FRIENDS 4EVER!", 5, Color(1.0f, 0.6f, 0.85f));
						if (t > 340)
							drawer.printText(global::mOxyfontSmall, Recti(roundToInt(x), roundToInt(y) + 148, 164, 14), "(your shoe ^ )", 6, Color(1.0f, 0.85f, 0.4f));
						break;
					}

					case Gag::NAP:
						if (t > 170 && show.mWakes == 0)
						{
							const int x = width / 2 - 60, y = height - 34;
							printBig(drawer, global::mOxyfontRegular, Recti(x - 40, y - 20, 200, 18), ((t / 12) & 1) ? "PRESS A! A! A! A!" : "WAKE HIM UP!", 5, Color(1.0f, 0.95f, 0.5f));
							fill((float)x - 1.0f, (float)y - 1.0f, 122.0f, 10.0f, Color(0.0f, 0.0f, 0.0f));
							fill((float)x, (float)y, 120.0f * saturate((float)show.mPresses / 14.0f), 8.0f, Color(0.3f, 0.95f, 0.4f));
						}
						break;

					default:
						break;
				}
			}
