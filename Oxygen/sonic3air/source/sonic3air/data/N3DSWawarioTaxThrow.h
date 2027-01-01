/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how somebody leaves Wawario's tax office: through the window. Part of "N3DSWawarioTaxes.cpp", inside of its anonymous namespace.
*	It happens to whoever hasn't done enough forms, and to everybody else whenever he feels like it
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

			const int THROW_WARP = 92;			// To right next to them
			const int THROW_GRAB = 116;
			const int THROW_TOSS = 206;
			const int THROW_CRASH = 219;
			const int THROW_FOLLOW = 344;
			const int THROW_OUTSIDE = 366;		// From here on, it's seen from there
			const int OUT_STOPS = 46;
			const int OUT_WARP = 58;
			const int OUT_KICK = 150;
			const int OUT_FREEZE = 10;
			const int OUT_GONE = 186;
			const int OUT_FALLS = 204;
			const int THROW_END = THROW_OUTSIDE + 300;

			int getWindowX()
			{
				return (VideoOut::instance().getScreenWidth() >= 380) ? -150 : -116;
			}

			void warpLines(const Vec2i& feet, int since, uint16 queue)
			{
				// Out of nowhere, as he likes it
				if (since < 0 || since >= 14)
					return;
				const Vec2i camera((int)emu().readMemory16(0xffffee80), (int)emu().readMemory16(0xffffee84));
				const float strength = 1.0f - (float)since / 14.0f;
				for (int k = 0; k < 9; ++k)
				{
					const float height = 20.0f + 26.0f * std::fabs(std::sin((float)k * 2.3f + (float)since));
					drawBar((float)(camera.x + feet.x) - 26.0f + (float)k * 6.5f, (float)(camera.y + feet.y) - 32.0f - height * (0.6f + 0.6f * strength), 1.0f, height * 1.3f, Color(0.75f, 0.95f, 1.0f, strength * 0.8f), queue);
				}
			}

			void drawHim(props::Prop pose, const Vec2i& feet, bool toRight, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f))
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(wawarioprank::getPicture(pose), feet, 0, 0x40 | (toRight ? 0x00 : 0x01), queue, color, angle, scale);
			}

			void drawAppearing(props::Prop pose, const Vec2i& feet, bool toRight, int since, bool leaves, uint16 queue)
			{
				const float in = saturate((float)since / 9.0f);
				const float there = leaves ? (1.0f - in) : in;
				if (there > 0.02f)
					drawHim(pose, feet, toRight, queue, Color(1.0f, 1.0f, 1.0f, 0.3f + 0.7f * there), 0.0f, Vec2f(0.15f + 0.85f * there, 1.6f - 0.6f * there));
				warpLines(feet, since, (uint16)(queue + 1));
			}

			void updateThrow()
			{
				Show& show = gShow;
				const int ticks = ++show.mThrow;
				const bool isLazy = (show.mOffice.mEnding == Office::Ending::LAZY);
				static const char* const GRABS[4] = { "YOU NEED SOME FRESH AIR!", "UP YOU GO! MIND THE LAMP!", "THE DOOR IS SO FAR AWAY!", "LOOK! WHAT A NICE VIEW!" };
				static const char* const TOSSES[3] = { "WAWA THROOOW!!", "SEVERANCE PAAAY!!", "BYE-BYYYE!!" };
				static const char* const CRASHES[4] = { "OOPS! WAS THAT CLOSED?", "THAT'S A BUSINESS EXPENSE!", "NOW IT'S AN OPEN OFFICE!", "HEY! YOU FORGOT YOUR HAT!" };
				static const char* const MEETS[4] = { "GOING SOMEWHERE?", "HELLO AGAIN!", "SHORTCUT!", "YOU FORGOT TO SAY GOODBYE!" };
				if (ticks == 4)
				{
					if (isLazy)
						say(("ONLY " + std::to_string(show.mOffice.mSolved) + ((show.mOffice.mSolved == 1) ? " FORM" : " FORMS") + "?! YOU'RE FIRED!").c_str(), 84, props::WAWARIO_CLERK2);
					else
						sayAny(Talk::MOOD, 84, props::WAWARIO_CLERK3);
				}
				if (ticks == THROW_WARP || ticks == THROW_FOLLOW || ticks == THROW_OUTSIDE + OUT_WARP)
				{
					playSound(0x73);
					gearsounds::play(Sound::CATCH);
				}
				if (ticks == THROW_GRAB)
				{
					playSound(0x59);
					say(GRABS[show.mPick & 3], 84, props::WAWARIO_HEAVE);
				}
				if (ticks == THROW_TOSS)
				{
					gearsounds::play(Sound::TAKE_OFF);
					say(TOSSES[show.mPick % 3], 40, props::WAWARIO_HEAVE);
				}
				if (ticks == THROW_CRASH)
				{
					playSound(0x6e);
					gearsounds::play(Sound::KICK);
					show.mShake = 20;
				}
				if (ticks == THROW_CRASH + 5)
					playSound(0x6e);
				if (ticks == THROW_CRASH + 34)
					say(CRASHES[(show.mPick >> 2) & 3], 82, props::WAWARIO_CLERK3);
				const int out = ticks - THROW_OUTSIDE;
				if (out == OUT_WARP + 12)
					say(MEETS[(show.mPick >> 4) & 3], 66, props::WAWARIO_POINT);
				if (out == OUT_KICK)
				{
					playSound(0x5d);
					gearsounds::play(Sound::KICK);
					show.mLine = "SAY HI TO " + show.mDestination + "!!";
					show.mLineTicks = 62;
					show.mShake = 14;
				}
				if (out == OUT_KICK + OUT_FREEZE)
					playSound(0x3c);
				if (out == OUT_GONE)
					gearsounds::play(Sound::PING);
				if (out == OUT_FALLS + 12)
					say("OH. RIGHT. GRAVITY.", 60, props::WAWARIO_POINT);
				if (out == OUT_FALLS + 60)
					playSound(0x5f);
			}

			// Outside, high above Launch Base. And both of them without anything below
			void drawOutside(int out)
			{
				const Show& show = gShow;
				const int middle = (int)VideoOut::instance().getScreenWidth() / 2;
				const int shake = (show.mShake > 0) ? (((show.mShake / 2) & 1) ? 2 : -2) : 0;
				RenderParts::instance().getSpriteManager().drawCustomSprite(getPicture(OUTSIDE), Vec2i(middle + shake, 120 + shake), 0, 0x40, ROOM_QUEUE + 1, Color::WHITE);

				// Them: past the whole skyline, and then nothing moves anymore
				const Vec2f stop((float)middle + 14.0f, 104.0f), gone((float)middle + 148.0f, 46.0f);
				Vec2f at;
				float size = 1.0f;
				if (out < OUT_STOPS)
				{
					const float way = (float)out / (float)OUT_STOPS;
					at = Vec2f((float)middle + 236.0f + (stop.x - (float)middle - 236.0f) * way, 76.0f + 28.0f * way - std::sin(way * PI_FLOAT) * 20.0f);
				}
				else if (out < OUT_KICK + OUT_FREEZE)
				{
					at = stop + Vec2f((out >= OUT_KICK) ? (float)((out / 2) & 1) * 3.0f : 0.0f, std::sin((float)out * 0.2f) * 2.0f);
				}
				else
				{
					const float way = saturate((float)(out - OUT_KICK - OUT_FREEZE) / (float)(OUT_GONE - OUT_KICK - OUT_FREEZE));
					at = stop + (gone - stop) * way + Vec2f(0.0f, -std::sin(way * PI_FLOAT) * 16.0f);
					size = 1.0f - 0.9f * way;
				}
				if (out < OUT_GONE)
				{
					if (size < 1.0f)
						changeCharacter(Vec2f(size, size), nullptr);
					moveCharacter(Vec2i(roundToInt(at.x), roundToInt(at.y)), ROOM_QUEUE + 0x10);
				}
				else if (out < OUT_GONE + 26)
				{
					// *ping*
					const float age = (float)(out - OUT_GONE);
					const float length = 15.0f * std::sin(age / 26.0f * PI_FLOAT);
					const Vec2f camera((float)emu().readMemory16(0xffffee80), (float)emu().readMemory16(0xffffee84));
					drawBar(camera.x + gone.x - length, camera.y + gone.y, length * 2.0f + 1.0f, 1.0f, Color::WHITE, ROOM_QUEUE + 0x11);
					drawBar(camera.x + gone.x, camera.y + gone.y - length, 1.0f, length * 2.0f + 1.0f, Color::WHITE, ROOM_QUEUE + 0x11);
					drawBar(camera.x + gone.x - length * 0.35f, camera.y + gone.y - 1.0f, length * 0.7f + 1.0f, 3.0f, Color(1.0f, 1.0f, 0.6f), ROOM_QUEUE + 0x11);
				}
				if (out < 60)
					drawGlass(Vec2i(middle + 236 - out * 3, 84), out + 6, -1.0f, ROOM_QUEUE + 0x08);		// Some of it comes along

				// Him
				const Vec2i here(middle - 72, 128);
				if (out >= OUT_WARP && out < OUT_WARP + 10)
				{
					drawAppearing(props::WAWARIO_WARP, here, true, out - OUT_WARP, false, ROOM_QUEUE + 0x18);
				}
				else if (out >= OUT_WARP && out < OUT_KICK - 18)
				{
					warpLines(here, out - OUT_WARP, ROOM_QUEUE + 0x19);
					drawHim((show.mLineTicks > 0 && show.mPose == props::WAWARIO_POINT) ? props::WAWARIO_POINT : props::WAWARIO_WARP, here + Vec2i(0, roundToInt(std::sin((float)out * 0.16f) * 3.0f)), true, ROOM_QUEUE + 0x18);
				}
				else if (out >= OUT_KICK - 18 && out < OUT_FALLS)
				{
					// The same as always, just without a floor
					const float way = saturate((float)(out - OUT_KICK + 18) / 18.0f);
					const Vec2f feet(stop.x - 14.0f, stop.y + 2.0f);
					const Vec2f now = Vec2f(here) + (feet - Vec2f(here)) * (way * way);
					const float angle = -PI_FLOAT * 0.5f * saturate(way * 1.6f);
					for (int k = 1; k < 4 && way > 0.3f && way < 1.0f; ++k)
						drawHim(props::WAWARIO_DROPKICK, Vec2i(roundToInt(now.x) - 13 * k, roundToInt(now.y)), true, ROOM_QUEUE + 0x17, Color(1.0f, 0.9f, 0.6f, 0.45f - 0.12f * (float)k), angle);
					drawHim(props::WAWARIO_DROPKICK, Vec2i(roundToInt(now.x), roundToInt(now.y)), true, ROOM_QUEUE + 0x18, Color::WHITE, angle);
				}
				else if (out >= OUT_FALLS)
				{
					// He looks down first. That was a mistake
					const int fallen = std::max(out - OUT_FALLS - 44, 0);
					const int y = 128 + (fallen * fallen) / 9;
					if (y < 340)
						drawHim((fallen > 0) ? (((out / 4) & 1) ? props::WAWARIO_SIT0 : props::WAWARIO_SIT1) : props::WAWARIO_WARP, Vec2i(roundToInt(stop.x) - 14, y), true, ROOM_QUEUE + 0x18);
				}
				if (out >= OUT_KICK && out < OUT_KICK + OUT_FREEZE)
				{
					const Vec2f camera((float)emu().readMemory16(0xffffee80), (float)emu().readMemory16(0xffffee84));
					for (int k = 0; k < 16; ++k)
						drawBar(camera.x + (float)((k * 91 + out * 53) % 330), camera.y + 24.0f + (float)((k * 37 + out * 11) % 190), 60.0f + (float)((k * 29) % 70), 1.0f, Color(1.0f, 1.0f, 0.8f, 0.6f), ROOM_QUEUE + 0x09);
				}
			}
