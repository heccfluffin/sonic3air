/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the Sonic Gear is drawn with: neon panels and hexagons in the colors of a theme, small icons, and text
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>
#include <rmxmedia.h>


namespace n3ds
{
	namespace gear
	{
		// Colors in ABGR8888, like the bottom screen; written as RGB
		constexpr uint32 rgb(uint32 hex)  { return 0xff000000 | ((hex & 0xff) << 16) | (hex & 0xff00) | (hex >> 16 & 0xff); }

		inline uint32 mix(uint32 a, uint32 b, int share)		// Of 256, for b
		{
			const uint32 rb = (((a & 0xff00ff) * (uint32)(256 - share) + (b & 0xff00ff) * (uint32)share) >> 8) & 0xff00ff;
			const uint32 g = (((a & 0x00ff00) * (uint32)(256 - share) + (b & 0x00ff00) * (uint32)share) >> 8) & 0x00ff00;
			return 0xff000000 | rb | g;
		}

		struct Theme
		{
			const char* mName;
			uint32 mBack;			// Nearly black
			uint32 mLine;			// The case and most frames
			uint32 mFriends;		// One for each of the three parts of the Gear
			uint32 mRace;
			uint32 mLog;
		};
		static const int NUM_THEMES = 11;		// The last three are prizes of the Ring Bank
		const Theme& getTheme(int index);

		enum class Icon { FRIENDS, RACE, LOG, RINGS, SHIELD, PRANK, PRANK_BOX, PRANK_PIE, PRANK_FLIP, PRANK_WOBBLE, PRANK_SQUEAK, PRANK_VISIT, PRANK_RAIN, PRANK_GOLD, PRANK_WARP, PRANK_BANISH, PRANK_DISGUISE, PRANK_ALARM, PRANK_VINES, PRANK_BOUNCE, PRANK_SPRINGS, PRANK_WEIGHT, PRANK_SHRINK, PRANK_TIMBER, PRANK_STRIKE, PRANK_HAND, PRANK_SWAP, PRANK_KNUCKLES, PRANK_BANANA, PRANK_BADNIKS, PRANK_BUTTONS, PRANK_CRASH, PRANK_HICCUPS, PRANK_DARK, PRANK_BEES, PRANK_SCRIBBLES, PRANK_WAWARIO, PRANK_KICK, PRANK_WAWARIO_BOSS, PRANK_WAWARIO_TAXES, PRANK_WAWARIO_WINDOW, PRANK_WAWARIO_PIN, PRANK_NO_AIR, PRANK_WAWARIO_RING, PARTNER, LOCK, VOUCHER, UPGRADE_RADAR, UPGRADE_RADIO, UPGRADE_SAVINGS, UPGRADE_DISH, UPGRADE_LURE, UPGRADE_GOLD, GADGET_ZAPPER, GADGET_OIL, GADGET_FLICKY, GADGET_SHIELD,
						  PERK_FIRE, PERK_MAGNET, PERK_MEGA, PERK_BIRD, PERK_SHOES, PERK_GLASS, PERK_SPARE, PERK_SLOW, PERK_BOOM, PERK_HOLES, _NUM };		// The pranks, upgrades and power-ups as they're numbered

		class Canvas
		{
		public:
			static const int WIDTH = 320;
			static const int HEIGHT = 240;
			static const int ICON_SIZE = 16;

			// The corners of a panel that are cut
			enum Corner { TOP_LEFT = 1, TOP_RIGHT = 2, BOTTOM_LEFT = 4, BOTTOM_RIGHT = 8, SLANTED = TOP_LEFT | BOTTOM_RIGHT, ALL = 15 };

		public:
			void setPixels(uint32* pixels)  { mPixels = pixels; }
			void setClip(const Recti& rect)  { mClip = rect; }		// For what is drawn with "fill", "blend" and everything that uses them
			void resetClip()				 { mClip = Recti(0, 0, WIDTH, HEIGHT); }
			void makeBackground(const Theme& theme);
			void freeBackground();
			void drawBackground(const Recti& rect);

			void fill(const Recti& rect, uint32 color);
			void blend(int x, int y, uint32 color, int alpha);		// Alpha from 0 to 255
			void drawDisc(float centerX, float centerY, float radius, uint32 color, int strength = 255);
			void drawLine(const Vec2f& from, const Vec2f& to, float radius, uint32 color, int strength = 255);
			void drawPanel(const Recti& rect, uint32 neon, int lit, int cut = 6, int corners = SLANTED);		// "lit" from 0 (just the frame) to 256 (bright)
			void drawHexagon(float centerX, float centerY, float size, uint32 neon, int lit, bool glow);		// "size" from the center to a corner, on the left and the right
			void drawPicture(const uint32* pixels, int size, int x, int y, int strength = 256);
			void drawIcon(Icon icon, int x, int y, int strength = 256, int scale = 1);
			void drawText(Font& font, const Recti& rect, const std::string& text, int alignment, uint32 color);
			void drawLabel(const Recti& rect, const std::string& text, uint32 color);		// Blocky capitals, right in the middle
			void drawArrow(int centerX, int centerY, bool right, uint32 color);
			enum class Look { NORMAL, GOLD, SILHOUETTE };
			void drawBitmap(const Bitmap& bitmap, int x, int y, Look look = Look::NORMAL, uint32 color = 0);		// The color is for the silhouette's edge
			void drawRows(const Bitmap& bitmap, int firstRow, int rows, int x, int y, const Recti* clip = nullptr, bool flip = false);		// The plain pixels, as fast as possible
			void drawDigits(int right, int y, const std::string& text, uint32 color, bool ghosts = true);			// Like on an old LED display, 7x11 each; up to there

			inline uint32& access(int x, int y)  { return mPixels[x + y * WIDTH]; }

		private:
			uint32* mPixels = nullptr;
			Recti mClip = Recti(0, 0, WIDTH, HEIGHT);
			std::vector<uint32> mBackground;
			Bitmap mTextBitmap;
		};
	}
}

#endif
