/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: two of the Chaos Challenge's dangers (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSChaosToys.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace chaostoys
	{
		namespace
		{
			const int MAX_BUMPERS = 3;
			const int BUMPER_EVERY = 80;			// Frames, and up to as many again
			const float BUMPER_RADIUS = 15.0f;
			const int BUMPER_PUSH = 0x700;
			const int HOT_WARNING = 45;				// Standing still for so long, it starts to smoke...
			const int HOT_FRAMES = 170;				// ...and then it hurts
			const uint8 SFX_BUMPER = 0xaa;
			const uint8 SFX_SIZZLE = 0x3e;

			// In the shared picture (see "chaosmode")
			const Recti BUMPER_RECT(244, 190, 40, 40);
			const Recti BUMPER_HIT_RECT(288, 190, 40, 40);
			const Recti FLAME_RECT(332, 190, 16, 24);
			const Recti SMOKE_RECT(352, 190, 16, 16);

			struct Bumper
			{
				bool mActive = false;
				float mX = 0.0f, mY = 0.0f;
				float mSpeed = 0.0f;
				int mAge = 0;
				int mHit = 0;					// Frames since it was hit, for its flash
			};

			Bumper gBumpers[MAX_BUMPERS];
			int gBumperTimer = BUMPER_EVERY;
			int gHeat = 0;
			int gAnimation = 0;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			// The game's own function for getting hurt (with rings, shields and all), called between frames
			void hurtCharacter()
			{
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				emulatorInterface.getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
				emulatorInterface.getRegister(EmulatorInterface::Register::A2) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction("Character.GettingHurt", false);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
			}

			void push(Bumper& bumper, float dx, float dy)
			{
				// Straight away from it, like from Carnival Night's bumpers, but always a bit upwards for somebody on the ground
				EmulatorInterface& emulatorInterface = emu();
				const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
				const float distance = std::max(std::sqrt(dx * dx + dy * dy), 1.0f);
				const int velocityX = roundToInt(dx / distance * (float)BUMPER_PUSH);
				int velocityY = roundToInt(dy / distance * (float)BUMPER_PUSH);
				if ((flags & 0x02) == 0)
					velocityY = std::min(velocityY, -0x300);
				emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)velocityX);
				emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)velocityY);
				emulatorInterface.writeMemory8(0xffffb02a, (flags | 0x02) & ~0x38);		// In the air; not rolling-jumping, pushing or on an object
				emulatorInterface.writeMemory8(0xffffb040, 0);							// Not jumping, so letting go of the button doesn't cut it short
				bumper.mHit = 1;
				playSound(SFX_BUMPER);
			}

			void addPart(const Recti& source, float x, float y, float width, float height, float alpha)
			{
				gpu::ImagePart part;
				part.mSourceX = (float)source.x;
				part.mSourceY = (float)source.y;
				part.mSourceWidth = (float)source.width;
				part.mSourceHeight = (float)source.height;
				part.mX = x;
				part.mY = y;
				part.mWidth = width;
				part.mHeight = height;
				part.mAlpha = alpha;
				part.mInWorld = true;
				gpu::addImagePart(part);
			}

			// A star in a ring, lit from the upper left. Returns false outside of it.
			bool getBumperPixel(float x, float y, float radius, bool lit, uint32& outColor)
			{
				const float distance = std::sqrt(x * x + y * y) / radius;
				if (distance > 1.0f)
					return false;
				const float light = clamp(0.5f - (x + y) / radius * 0.35f, 0.0f, 1.0f);
				float r, g, b;
				if (distance > 0.92f)
				{
					r = 0.12f;  g = 0.05f;  b = 0.2f;
				}
				else if (distance > 0.7f)
				{
					// The rubber ring, lighter in its middle
					const float bulge = 1.0f - std::fabs(distance - 0.81f) / 0.11f;
					const float s = 0.45f + 0.35f * light + 0.25f * bulge;
					r = 1.1f * s;  g = 0.22f * s;  b = 0.5f * s;
				}
				else
				{
					// Five points
					const float angle = std::atan2(x, -y);
					const float sector = 1.2566371f;
					const float inSector = std::fabs(angle - std::floor(angle / sector + 0.5f) * sector) / (sector * 0.5f);
					const float edge = 0.62f - 0.38f * inSector;
					if (distance < edge)
					{
						r = 1.0f;  g = 0.75f + 0.25f * light;  b = 0.25f + 0.4f * light;
					}
					else
					{
						const float s = 0.45f + 0.5f * light;
						r = 0.2f * s;  g = 0.45f * s;  b = 1.0f * s;
					}
				}
				if (lit)
				{
					r = r * 0.5f + 0.55f;
					g = g * 0.5f + 0.55f;
					b = b * 0.5f + 0.5f;
				}
				outColor = 0xff000000 | ((uint32)roundToInt(saturate(b) * 255.0f) << 16) | ((uint32)roundToInt(saturate(g) * 255.0f) << 8) | (uint32)roundToInt(saturate(r) * 255.0f);
				return true;
			}
		}

		void clear()
		{
			for (Bumper& bumper : gBumpers)
				bumper.mActive = false;
			gBumperTimer = BUMPER_EVERY;
			gHeat = 0;
		}

		void updateBumpers(bool quiet)
		{
			EmulatorInterface& emulatorInterface = emu();
			const int characterX = emulatorInterface.readMemory16(0xffffb010);
			const int characterY = emulatorInterface.readMemory16(0xffffb014);
			const int cameraX = emulatorInterface.readMemory16(0xffffee80);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			if (quiet)
			{
				gBumperTimer = std::max(gBumperTimer, 60);
			}
			else if (--gBumperTimer <= 0)
			{
				gBumperTimer = BUMPER_EVERY + (int)random((uint32)BUMPER_EVERY);
				for (Bumper& bumper : gBumpers)
				{
					if (bumper.mActive)
						continue;
					// In from outside of the screen, mostly from where they're heading, and across it
					const bool facingLeft = (emulatorInterface.readMemory8(0xffffb02a) & 0x01) != 0;
					const bool fromRight = (random(10) < 7) != facingLeft;
					bumper = Bumper();
					bumper.mActive = true;
					bumper.mX = (float)(fromRight ? (cameraX + screenWidth + 24) : (cameraX - 24));
					bumper.mY = (float)(characterY + 4 - (int)random(76));
					bumper.mSpeed = (0.7f + (float)random(100) * 0.01f) * (fromRight ? -1.0f : 1.0f);
					break;
				}
			}

			const bool canBePushed = emulatorInterface.readMemory8(0xffffb005) == 0x02 && emulatorInterface.readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop() && !fairplay::isWaiting();
			for (Bumper& bumper : gBumpers)
			{
				if (!bumper.mActive)
					continue;
				++bumper.mAge;
				if (bumper.mHit > 0 && ++bumper.mHit > 12)
					bumper.mHit = 0;
				bumper.mX += quiet ? bumper.mSpeed * 4.0f : bumper.mSpeed;
				const float x = bumper.mX;
				const float y = bumper.mY + 14.0f * std::sin((float)bumper.mAge * 0.045f);
				if (x < (float)(cameraX - 200) || x > (float)(cameraX + screenWidth + 200))
				{
					bumper.mActive = false;
					continue;
				}
				const float dx = (float)characterX - x;
				const float dy = (float)characterY - y;
				if (bumper.mHit == 0 && canBePushed && !quiet && dx * dx + dy * dy < (BUMPER_RADIUS + 13.0f) * (BUMPER_RADIUS + 13.0f))
					push(bumper, dx, dy);
			}
		}

		void updateHotFloor(bool quiet)
		{
			EmulatorInterface& emulatorInterface = emu();
			++gAnimation;
			const uint8 flags = emulatorInterface.readMemory8(0xffffb02a);
			const bool standing = (flags & 0x02) == 0 && emulatorInterface.readMemory8(0xffffb005) == 0x02 && std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb01c)) < 0x80;
			if (quiet || fairplay::isWaiting())
			{
				gHeat = std::max(gHeat - 4, 0);
			}
			else if (!standing)
			{
				gHeat = std::max(gHeat - 2, 0);
			}
			else
			{
				++gHeat;
				if (gHeat == HOT_WARNING || (gHeat > HOT_WARNING && (gHeat - HOT_WARNING) % 42 == 0))
					playSound(SFX_SIZZLE);
				if (gHeat >= HOT_FRAMES)
				{
					gHeat = 0;
					const bool unbeatable = emulatorInterface.readMemory8(0xffffb034) != 0 || (emulatorInterface.readMemory8(0xffffb02b) & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;		// Blinking, invincible, super
					if (!unbeatable)
					{
						RMX_LOG_INFO("Chaos Challenge: the floor was too hot");
						hurtCharacter();
					}
				}
			}
		}

		void render(int pictureTop)
		{
			EmulatorInterface& emulatorInterface = emu();
			const float cameraX = (float)emulatorInterface.readMemory16(0xffffee80);
			const float cameraY = (float)emulatorInterface.readMemory16(0xffffee84) - (float)pictureTop;
			for (const Bumper& bumper : gBumpers)
			{
				if (!bumper.mActive)
					continue;
				const float size = 40.0f + ((bumper.mHit > 0) ? 8.0f * std::sin((float)bumper.mHit * 0.26f) : 0.0f);
				const float x = std::floor(bumper.mX - cameraX - size * 0.5f);
				const float y = std::floor(bumper.mY + 14.0f * std::sin((float)bumper.mAge * 0.045f) - cameraY - size * 0.5f);
				addPart((bumper.mHit > 0 && (bumper.mHit & 4) == 0) ? BUMPER_HIT_RECT : BUMPER_RECT, x, y, size, size, 1.0f);
			}
			if (gHeat >= HOT_WARNING)
			{
				// Smoke at first, then flames around the feet, higher and higher
				const float x = (float)emulatorInterface.readMemory16(0xffffb010) - cameraX;
				const float y = (float)emulatorInterface.readMemory16(0xffffb014) + (float)emulatorInterface.readMemory8(0xffffb01e) - cameraY;
				const float heat = (float)(gHeat - HOT_WARNING) / (float)(HOT_FRAMES - HOT_WARNING);
				for (int k = 0; k < 4; ++k)
				{
					const int age = (gAnimation + k * 11) % 44;
					const float size = 8.0f + (float)age * 0.2f;
					addPart(SMOKE_RECT, std::floor(x + (float)((k * 13) % 25 - 12) + std::sin((float)age * 0.15f) * 3.0f - size * 0.5f), std::floor(y - (float)age * 0.9f - size * 0.5f), size, size, (0.4f + 0.4f * heat) * (1.0f - (float)age / 44.0f));
				}
				for (int k = 0; k < 5; ++k)
				{
					const float flicker = 0.8f + 0.2f * std::sin((float)gAnimation * 0.55f + (float)k * 2.3f);
					const float height = std::floor((4.0f + 20.0f * heat) * flicker);
					addPart(FLAME_RECT, x - 22.0f + (float)k * 7.0f, y + 1.0f - height, 16.0f, height, saturate(heat * 3.0f));
				}
			}
		}

		void paintPixels(uint32* pixels, int width, int height)
		{
			if (width < gpu::IMAGE_WIDTH || height < gpu::IMAGE_HEIGHT)
				return;
			const auto fill = [&](const Recti& rect, auto function)
			{
				for (int y = 0; y < rect.height; ++y)
					for (int x = 0; x < rect.width; ++x)
						pixels[rect.x + x + (rect.y + y) * width] = function((float)x + 0.5f - (float)rect.width * 0.5f, (float)y + 0.5f - (float)rect.height * 0.5f);
			};
			const auto toPixel = [](float r, float g, float b, float a)
			{
				return ((uint32)roundToInt(saturate(a) * 255.0f) << 24) | ((uint32)roundToInt(saturate(b) * 255.0f) << 16) | ((uint32)roundToInt(saturate(g) * 255.0f) << 8) | (uint32)roundToInt(saturate(r) * 255.0f);
			};
			fill(BUMPER_RECT, [](float x, float y)		{ uint32 color = 0;  getBumperPixel(x, y, 17.0f, false, color);  return color; });
			fill(BUMPER_HIT_RECT, [](float x, float y)	{ uint32 color = 0;  getBumperPixel(x, y, 17.0f, true, color);  return color; });
			fill(FLAME_RECT, [&](float x, float y)
			{
				// Pointed at the top, yellow inside; it adds its light
				const float up = 0.5f - y / 24.0f;
				const float s = saturate(1.0f - std::fabs(x) / (8.0f * std::pow(1.0f - up, 0.7f) + 0.01f));
				return toPixel(s * 2.2f, s * s * 1.6f, s * s * s * 0.7f, s * 0.6f);
			});
			fill(SMOKE_RECT, [&](float x, float y)
			{
				const float s = saturate(1.2f - std::sqrt(x * x + y * y) / 7.0f);
				return toPixel(s * 0.85f, s * 0.85f, s * 0.9f, s);
			});
		}

		void paintBumper(uint32* pixels, int width, int height, int centerX, int centerY, float radius)
		{
			for (int y = 0; y < height; ++y)
				for (int x = 0; x < width; ++x)
					getBumperPixel((float)(x - centerX) + 0.5f, (float)(y - centerY) + 0.5f, radius, false, pixels[x + y * width]);
		}
	}
}

#endif
