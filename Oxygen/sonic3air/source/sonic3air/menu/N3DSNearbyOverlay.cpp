/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the box shown while two consoles exchange something (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSNearbyOverlay.h"
#include "sonic3air/menu/N3DSNearbyArt.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/helper/Utils.h"


namespace n3dsoverlay
{
	namespace
	{
		const constexpr float POP_SECONDS = 0.45f;		// The friend's console appearing
		const constexpr float RUN_SECONDS = 2.0f;		// From one console to the other
		const constexpr int NUM_WAVES = 4;
		const constexpr int NUM_RINGS = 6;
		const constexpr int NUM_SONIC_FRAMES = 9;
		const constexpr uint16 SONIC_FRAMES[NUM_SONIC_FRAMES] = { 0x21, 0x22, 0x23, 0x24,  0x96, 0x97, 0x98, 0x99, 0x9a };		// As in the game's animations for running and rolling
		const constexpr int NUM_ZONES = 4;
		const constexpr float ZONE_SECONDS = 5.0f;		// Until the next zone on the consoles' screens
		const int CONSOLE_Y = BOX.y + 24;
		const int GROUND_Y = CONSOLE_Y + n3dsart::CONSOLE_HEIGHT - 5;
		const int CONSOLE_CENTER[2] = { 100, 300 };		// The player's own on the left, the friend's on the right

		// Drawn once, when the box is opened for the first time
		struct Pictures
		{
			DrawerTexture mConsoles[3];					// The player's, the friend's, and the friend's not found yet
			DrawerTexture mWaves[2][NUM_WAVES];			// Going right, and going left
			int mWaveOrigin[2][NUM_WAVES];
			DrawerTexture mRing[8];						// The game's own ones, like in the levels
			bool mHasRing = false;
			DrawerTexture mFloor;						// Hydrocity's
			bool mHasFloor = false;
			DrawerTexture mZones[NUM_ZONES];			// Pictures of zones, tiny, for the consoles' top screens
			bool mHasZone[NUM_ZONES] = { false };
			DrawerTexture mReflection;
			DrawerTexture mSonic[2][NUM_SONIC_FRAMES];	// The game's own sprites, to the right and to the left: running, and as a ball
			Vec2i mSonicOrigin[2][NUM_SONIC_FRAMES];
			bool mHasSonic = true;

			Pictures()
			{
				set(mConsoles[0], n3dsart::drawConsole(0x2a6ee8, true));
				set(mConsoles[1], n3dsart::drawConsole(0xe03a3a, true));
				set(mConsoles[2], n3dsart::drawConsole(0x7a86a8, false));
				for (int k = 0; k < NUM_WAVES; ++k)
				{
					int origin = 0;
					n3dsart::Picture wave = n3dsart::drawWave(13.0f + (float)k * 8.5f, 2.6f, origin);
					set(mWaves[0][k], wave);
					mWaveOrigin[0][k] = origin;
					for (int y = 0; y < wave.mHeight; ++y)
						std::reverse(wave.mPixels.begin() + y * wave.mWidth, wave.mPixels.begin() + (y + 1) * wave.mWidth);
					set(mWaves[1][k], wave);
					mWaveOrigin[1][k] = wave.mWidth - origin;
				}
				set(mReflection, n3dsart::drawReflection());

				Bitmap rings;
				if (FileHelper::loadBitmap(rings, L"data/sprites/objects/rings.bmp", false) && rings.getWidth() >= 128 && rings.getHeight() >= 16)
				{
					mHasRing = true;
					for (int k = 0; k < 8; ++k)
						copyPart(mRing[k], rings, Recti(k * 16, 0, 16, 16), true);
				}

				static const wchar_t* const ZONES[NUM_ZONES] = { L"zone01_act1a", L"zone02_act1a", L"zone05_act1a", L"zone07_act1a" };		// Angel Island, Hydrocity, IceCap, Mushroom Hill
				for (int k = 0; k < NUM_ZONES; ++k)
				{
					Bitmap picture;
					if (!FileHelper::loadBitmap(picture, std::wstring(L"data/sprites/zone_preview/") + ZONES[k] + L".bmp", false) || picture.getWidth() < 480 || picture.getHeight() < 80)
						continue;
					if (k == 1)
					{
						mHasFloor = true;
						copyPart(mFloor, picture, Recti(0, 64, 160, 8), false);
					}
					shrink(mZones[k], picture, Recti(0, 5, 480, 75), 5);
					mHasZone[k] = true;
				}

				// Regular Sonic's art and mappings (Super Sonic has his own ones, see character_graphics.lemon)
				using n3ds::romsprites::ArtLoad;
				for (int k = 0; k < NUM_SONIC_FRAMES; ++k)
				{
					const uint16 frame = SONIC_FRAMES[k];
					const n3ds::romsprites::RomSprite sprite = { { { ArtLoad::Type::CHARACTER_FRAME, 0x148182, frame, 0x100000 } }, 0x0a8a3c, { { 0x146620, 0x0000, (uint8)frame, 0, 0, 0x100 } } };
					for (int side = 0; side < 2; ++side)
					{
						mHasSonic = mHasSonic && n3ds::romsprites::draw(sprite, side == 1, mSonic[side][k].accessBitmap(), &mSonicOrigin[side][k]);
						mSonic[side][k].bitmapUpdated();
					}
				}
			}

			static void copyPart(DrawerTexture& texture, const Bitmap& source, const Recti& part, bool blackIsClear)
			{
				Bitmap& bitmap = texture.accessBitmap();
				bitmap.create(part.width, part.height);
				for (int y = 0; y < part.height; ++y)
				{
					for (int x = 0; x < part.width; ++x)
					{
						const uint32 color = *source.getPixelPointer(part.x + x, part.y + y);
						*bitmap.getPixelPointer(x, y) = (blackIsClear && (color & 0x00ffffff) == 0) ? 0 : (color | 0xff000000);
					}
				}
				texture.bitmapUpdated();
			}

			static void shrink(DrawerTexture& texture, const Bitmap& source, const Recti& part, int factor)
			{
				// Each pixel is the average of a square
				Bitmap& bitmap = texture.accessBitmap();
				bitmap.create(part.width / factor, part.height / factor);
				for (int y = 0; y < bitmap.getHeight(); ++y)
				{
					for (int x = 0; x < bitmap.getWidth(); ++x)
					{
						uint32 sum[3] = { 0, 0, 0 };
						for (int k = 0; k < factor * factor; ++k)
						{
							const uint32 color = *source.getPixelPointer(part.x + x * factor + k % factor, part.y + y * factor + k / factor);
							for (int i = 0; i < 3; ++i)
								sum[i] += (color >> (i * 8)) & 0xff;
						}
						uint32 result = 0xff000000;
						for (int i = 0; i < 3; ++i)
							result |= (sum[i] / (uint32)(factor * factor)) << (i * 8);
						*bitmap.getPixelPointer(x, y) = result;
					}
				}
				texture.bitmapUpdated();
			}

			static void set(DrawerTexture& texture, const n3dsart::Picture& picture)
			{
				Bitmap& bitmap = texture.accessBitmap();
				bitmap.create(picture.mWidth, picture.mHeight);
				memcpy(bitmap.getData(), picture.mPixels.data(), picture.mPixels.size() * sizeof(uint32));
				texture.bitmapUpdated();
			}
		};
		Pictures* gPictures = nullptr;

		float gStartTime = 0.0f;
		float gLastUpdate = 0.0f;
		float gFoundTime = -1.0f;		// Negative: not yet
		float gArrivedTime = -1.0f;
		float gRun = 0.0f;				// How far the two Sonics are, 0.0 to 1.0
		bool gFoundNotice = false;

		void drawConsole(Drawer& drawer, int which, float time, float alpha)
		{
			const int side = std::min(which, 1);
			const float now = (float)FTX::getTime();
			float scale = 1.0f;
			float brightness = 1.0f;
			if (which == 1)
			{
				// Pops up bigger for a moment, with a flash
				const float t = saturate((now - gFoundTime) / POP_SECONDS);
				scale = 1.0f + 0.28f * std::sin(t * PI_FLOAT) * (1.0f - t * 0.5f);
				brightness = 1.0f + 0.8f * (1.0f - t);
			}
			if (gArrivedTime >= 0.0f)
				scale = 1.0f + 0.12f * std::sin(saturate((now - gArrivedTime) / 0.3f) * PI_FLOAT);		// Sonic landed in it
			const int bob = (gFoundTime >= 0.0f) ? 0 : roundToInt(std::sin(time * 2.4f + (float)side * 2.0f) * 1.4f);
			const int width = roundToInt((float)n3dsart::CONSOLE_WIDTH * scale);
			const int height = roundToInt((float)n3dsart::CONSOLE_HEIGHT * scale);
			const Recti rect(CONSOLE_CENTER[side] - width / 2, CONSOLE_Y + bob + n3dsart::CONSOLE_HEIGHT - height, width, height);
			drawer.drawRect(Recti(CONSOLE_CENTER[side] - 20, CONSOLE_Y + n3dsart::CONSOLE_HEIGHT + 2, 40, 2), Color(0.0f, 0.0f, 0.08f, 0.45f * alpha));		// Shadow
			drawer.drawRect(rect, gPictures->mConsoles[which], Color(brightness, brightness, brightness, alpha));
			if (which == 2)
				return;

			// The game on its top screen: moving through one zone after the other (the two consoles in different ones)
			const float position = time / ZONE_SECONDS + (float)side * 2.0f;
			const int zone = (int)position % NUM_ZONES;
			const float progress = std::fmod(position, 1.0f);
			const Recti screen(rect.x + roundToInt((float)n3dsart::SCREEN_X * scale), rect.y + roundToInt((float)n3dsart::SCREEN_Y * scale), roundToInt((float)n3dsart::SCREEN_WIDTH * scale), roundToInt((float)n3dsart::SCREEN_HEIGHT * scale));
			if (gPictures->mHasZone[zone])
			{
				DrawerTexture& texture = gPictures->mZones[zone];
				const int pictureWidth = roundToInt((float)texture.getWidth() * scale);
				const float fade = saturate(std::min(progress, 1.0f - progress) * ZONE_SECONDS / 0.3f);		// Through black in between, like in the game
				const float light = brightness * fade;
				drawer.pushScissor(screen);
				drawer.drawRect(Recti(screen.x - roundToInt((float)(pictureWidth - screen.width) * progress), screen.y, pictureWidth, screen.height), texture, Color(light, light, light, alpha));
				drawer.popScissor();

				// "SCORE" and "TIME" with their numbers, as small as it gets
				if (fade >= 1.0f)
				{
					for (int line = 0; line < 2; ++line)
					{
						drawer.drawRect(Recti(screen.x + 1, screen.y + 1 + line * 2, 4 - line, 1), Color(1.0f, 0.9f, 0.1f, alpha));
						drawer.drawRect(Recti(screen.x + 7, screen.y + 1 + line * 2, 3, 1), Color(1.0f, 1.0f, 1.0f, alpha));
					}
				}
			}
			drawer.drawRect(screen, gPictures->mReflection, Color(1.0f, 1.0f, 1.0f, 0.16f * alpha));
		}

		void drawWaves(Drawer& drawer, float time, float alpha)
		{
			// The consoles take turns: a pulse goes out over the waves, one after the other. The friend's is only a faint answer yet
			for (int side = 0; side < 2; ++side)
			{
				const float cycle = std::fmod(time + (side ? 1.1f : 2.2f), 2.2f);
				for (int k = 0; k < NUM_WAVES; ++k)
				{
					const float t = cycle - 0.1f - (float)k * 0.15f;
					const float pulse = (t < 0.0f) ? 0.0f : (t < 0.12f) ? (t / 0.12f) : std::max(1.0f - (t - 0.12f) / 0.6f, 0.0f);
					const float strength = (side == 0) ? 1.0f : 0.55f;
					const float fade = 1.0f - (float)k * 0.13f;
					const Color color(0.35f + 0.55f * pulse, 0.75f + 0.25f * pulse, 1.0f, alpha * fade * strength * (0.13f + 0.87f * pulse * pulse));
					DrawerTexture& texture = gPictures->mWaves[side][k];
					const int direction = (side == 0) ? 1 : -1;
					const int x = CONSOLE_CENTER[side] + direction * (n3dsart::CONSOLE_WIDTH / 2 - 5 + roundToInt(pulse * 2.0f)) - gPictures->mWaveOrigin[side][k];
					drawer.drawRect(Recti(x, CONSOLE_Y + n3dsart::CONSOLE_HEIGHT / 2 - texture.getHeight() / 2, texture.getWidth(), texture.getHeight()), texture, color);
				}
			}
		}

		void drawGround(Drawer& drawer, float grown, float alpha)
		{
			// A piece of Hydrocity's floor, growing from both consoles until it meets in the middle
			const int left = CONSOLE_CENTER[0] + n3dsart::CONSOLE_WIDTH / 2 + 1;
			const int right = CONSOLE_CENTER[1] - n3dsart::CONSOLE_WIDTH / 2 - 1;
			const int reach = roundToInt((float)(right - left) * 0.5f * grown);
			for (int side = 0; side < 2 && reach > 0; ++side)
			{
				const Recti part((side == 0) ? left : (right - reach), GROUND_Y, reach, 8);
				if (gPictures->mHasFloor)
				{
					drawer.pushScissor(part);
					drawer.drawRect(Recti(left, GROUND_Y, gPictures->mFloor.getWidth(), gPictures->mFloor.getHeight()), gPictures->mFloor, Color(1.0f, 1.0f, 1.0f, alpha));
					drawer.popScissor();
				}
				else
				{
					drawer.drawRect(part, Color(0.75f, 0.55f, 0.25f, alpha));
				}
			}
		}

		void drawRunners(Drawer& drawer, float now, float alpha)
		{
			const float distance = (float)(CONSOLE_CENTER[1] - CONSOLE_CENTER[0]);

			// Rings along the way: the first of the two to get there takes it, leaving a sparkle
			for (int k = 0; k < NUM_RINGS; ++k)
			{
				const float x = 0.5f + ((float)k - (float)(NUM_RINGS - 1) * 0.5f) * 0.115f;
				const float takenAt = std::min(x, 1.0f - x);
				const int px = CONSOLE_CENTER[0] + roundToInt(x * distance);
				const int py = GROUND_Y - 19;
				if (gRun < takenAt)
				{
					if (!gPictures->mHasRing)
						continue;
					const float grown = saturate((now - gFoundTime - POP_SECONDS) * 6.0f - (float)k * 0.3f);
					drawer.drawRect(Recti(px - 8, py - 8, 16, 16), gPictures->mRing[(int)(now * 14.0f) % 8], Color(1.0f, 1.0f, 1.0f, alpha * grown));
				}
				else if (gRun < takenAt + 0.14f)
				{
					const float t = (gRun - takenAt) / 0.14f;
					const Color color(1.0f, 0.95f, 0.55f, alpha * (1.0f - t));
					const int size = 2 + roundToInt(t * 5.0f);
					drawer.drawRect(Recti(px - size, py, size * 2 + 1, 1), color);
					drawer.drawRect(Recti(px, py - size, 1, size * 2 + 1), color);
				}
			}

			if (!gPictures->mHasSonic || gRun >= 1.0f)
				return;
			for (int side = 1; side >= 0; --side)		// The friend's Sonic runs a bit further back
			{
				for (int trail = 3; trail >= 0; --trail)
				{
					const float run = gRun - (float)trail * 0.035f;
					if (run <= 0.0f)
						continue;

					// Out of the console's top screen, curled up in a jump, then running along the ground, and into the other one's
					const float hop = std::max(1.0f - std::min(run, 1.0f - run) / 0.18f, 0.0f);		// 1 at the screen, 0 on the ground
					const bool ball = (hop > 0.0f);
					const float scale = 1.0f - 0.7f * hop * hop;
					const float height = hop * 18.0f + std::sin(hop * PI_FLOAT) * 13.0f - (ball ? 5.0f : 0.0f);		// The ball is less high
					static const int BALL_ORDER[8] = { 5, 4, 6, 4, 7, 4, 8, 4 };
					const int frame = ball ? BALL_ORDER[(int)(now * 30.0f - (float)trail + 8.0f) & 7] : ((int)(now * 20.0f - (float)trail + 8.0f) & 3);
					DrawerTexture& texture = gPictures->mSonic[side][frame];
					const Vec2i& origin = gPictures->mSonicOrigin[side][frame];
					const float x = (float)CONSOLE_CENTER[0] + ((side == 0) ? run : (1.0f - run)) * distance;
					const float y = (float)(GROUND_Y - 19 - side * 3) - height;
					const Recti rect(roundToInt(x - (float)origin.x * scale), roundToInt(y - (float)origin.y * scale), std::max(roundToInt((float)texture.getWidth() * scale), 1), std::max(roundToInt((float)texture.getHeight() * scale), 1));
					const float strength = (trail == 0) ? 1.0f : (0.34f - (float)trail * 0.08f);
					const Color color = (trail == 0) ? Color(1.0f, 1.0f, 1.0f, alpha) : (side == 0) ? Color(0.4f, 0.75f, 1.0f, alpha * strength) : Color(1.0f, 0.5f, 0.5f, alpha * strength);
					drawer.drawRect(rect, texture, color);
				}
			}
		}
	}

	void drawBox(Drawer& drawer, const std::string& title, float alpha)
	{
		drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.0f, 0.6f * alpha));
		drawer.drawRect(Recti(BOX.x - 2, BOX.y - 2, BOX.width + 4, BOX.height + 4), Color(0.6f, 0.8f, 1.0f, alpha));
		drawer.drawRect(BOX, Color(0.02f, 0.1f, 0.35f, alpha));
		drawer.printText(global::mSonicFontB, Recti(200, BOX.y + 8, 0, 10), title, 5, Color(1.0f, 1.0f, 1.0f, alpha));
	}

	void begin()
	{
		if (nullptr == gPictures)
			gPictures = new Pictures();
		gStartTime = gLastUpdate = (float)FTX::getTime();
		gFoundTime = -1.0f;
		gArrivedTime = -1.0f;
		gRun = 0.0f;
		gFoundNotice = false;
	}

	bool update(const n3ds::nearby::Status& status)
	{
		using n3ds::nearby::Phase;
		const float now = (float)FTX::getTime();
		const float elapsed = std::min(now - gLastUpdate, 0.1f);
		gLastUpdate = now;
		const bool done = (status.mPhase == Phase::DONE);
		if (done && !status.mSuccess)
			return true;
		if (status.mPhase != Phase::EXCHANGING && !done)
			return false;

		if (gFoundTime < 0.0f)
		{
			gFoundTime = now;
			gFoundNotice = true;
		}
		if (now > gFoundTime + POP_SECONDS)
		{
			// They run at their own pace, but don't arrive before the data does
			const float limit = done ? 1.0f : (0.1f + 0.7f * saturate(status.mProgress));
			gRun = std::max(std::min(gRun + elapsed / RUN_SECONDS, limit), gRun);
		}
		if (gRun >= 1.0f && gArrivedTime < 0.0f)
			gArrivedTime = now;
		return done && gArrivedTime >= 0.0f && now > gArrivedTime + 0.45f;
	}

	bool takeFoundNotice()
	{
		const bool notice = gFoundNotice;
		gFoundNotice = false;
		return notice;
	}

	void drawSearching(Drawer& drawer, const n3ds::nearby::Status& status, const std::string& hint, float alpha)
	{
		if (nullptr == gPictures)
			begin();
		const float now = (float)FTX::getTime();
		const float time = now - gStartTime;
		const bool found = (gFoundTime >= 0.0f);
		const std::string dots((size_t)((int)(time * 3.0f) % 4), '.');

		if (found)
			drawGround(drawer, saturate((now - gFoundTime) / POP_SECONDS), alpha);
		else
			drawWaves(drawer, time, alpha);
		drawConsole(drawer, 0, time, alpha);
		drawConsole(drawer, found ? 1 : 2, time, alpha);
		if (found && gRun > 0.0f)
			drawRunners(drawer, now, alpha);

		if (found)
		{
			const std::string text = (gArrivedTime >= 0.0f) ? std::string("Swapped!") : ("Found someone! Swapping" + dots);
			drawer.printText(global::mOxyfontRegular, Recti(200, BOX.y + 82, 0, 10), text, 5, Color(1.0f, 0.85f, 0.2f, alpha));
		}
		else
		{
			const Color soft(0.85f, 0.85f, 0.9f, alpha);
			drawer.printText(global::mOxyfontRegular, Recti(200, BOX.y + 82, 0, 10), "Looking for a friend nearby" + dots, 5, Color(1.0f, 0.85f, 0.2f, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(200, BOX.y + 99, 0, 10), hint, 5, soft);
			drawer.printText(global::mOxyfontTiny, Recti(200, BOX.y + 110, 0, 10), "Wireless on, consoles close together.", 5, soft);
			if (status.mSecondsLeft > 0)
				drawer.printText(global::mOxyfontTiny, Recti(200, BOX.y + 121, 0, 10), String(0, "%d seconds left", status.mSecondsLeft), 5, Color(0.6f, 0.9f, 1.0f, alpha));
		}
		if (status.mPhase != n3ds::nearby::Phase::DONE)
			drawer.printText(global::mOxyfontSmall, Recti(200, BOX.y + 142, 0, 10), "B: Cancel", 5, Color(1.0f, 1.0f, 1.0f, alpha));
	}

	void drawResult(Drawer& drawer, const std::string& headline, const std::string& text, bool success, float alpha)
	{
		const Color white(1.0f, 1.0f, 1.0f, alpha);
		int y = BOX.y + 40;
		if (!headline.empty())
		{
			drawer.printText(global::mOxyfontRegular, Recti(200, y, 0, 10), headline, 5, success ? Color(1.0f, 0.85f, 0.2f, alpha) : white);
			y += 22;
		}
		else
		{
			y += 14;
		}
		std::vector<std::string_view> lines;
		utils::splitTextIntoLines(lines, text, global::mOxyfontSmall, 290);
		for (size_t k = 0; k < lines.size() && k < 5; ++k)
			drawer.printText(global::mOxyfontSmall, Recti(200, y + (int)k * 14, 0, 10), lines[k], 5, white);
		drawer.printText(global::mOxyfontSmall, Recti(200, BOX.y + 140, 0, 10), "A: OK", 5, white);
	}
}

#endif
