/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Norbert's pictures (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSNorbertArt.h"
#include "sonic3air/data/SharedDatabase.h"

#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/palette/PaletteManager.h"
#include "oxygen/rendering/sprite/PaletteSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace norbertart
	{
		namespace
		{
			const uint32 SNOWBOARD_TABLE = 0x347f8a;	// The same for him on the snowboard (Ice Cap 1)
			const uint32 STAGE_TABLE = 0x0abe14;		// And in the special stages
			const uint32 SONIC_TABLE = 0x148182;		// Which patterns each of his frames needs
			const int FIRST_COLOR = 0x40;				// Of Sonic's in the main palettes

			// What Sonic's colors are for: 1 and 12 to 15 are the eyes, gloves and dark outlines
			inline bool isFur(uint8 color)	{ return color >= 2 && color <= 4; }
			inline bool isSkin(uint8 color)	{ return color >= 8 && color <= 11; }
			inline bool isEye(uint8 color)	{ return color == 1 || (color >= 12 && color <= 15); }

			enum OwnColor : uint8 { RIM = 0x11, LENS, SHIRT, SHIRT_SHADE, TIE, TIE_SHADE };		// In the second row, which Sonic doesn't use
			const uint32 COLORS[0x20] =					// ABGR; 0 for those that stay Sonic's
			{
				0, 0, 0xff84cce8, 0xff5098c0, 0xff2c5478, 0, 0xff305284, 0xff1e3254, 0, 0, 0xffb0d4fa, 0xff6c92c4, 0, 0, 0, 0,
				0, 0xff221a22, 0xfffaf0d6, 0xfffcf3f0, 0xffd0b0a6, 0xff3024dc, 0xff241096, 0, 0, 0, 0, 0, 0, 0, 0, 0
			};

			// Where the eyes are too close to a glove, or closed, they can't be found
			struct Hint
			{
				uint8 mFrame;
				int8 mX, mY;
				uint8 mFrom;			// Has the same pose with open eyes, 0 for none
			};
			const Hint HINTS[] =
			{
				{ 0x09, -3, -9, 0 }, { 0x0c, -1, -9, 0 }, { 0x19, -9, 3, 0 }, { 0x1c, -9, 3, 0 }, { 0x81, 3, -8, 0 }, { 0x8f, -4, -5, 0 }, { 0xa5, -7, -7, 0 },
				{ 0xbb, 0, 0, 0xba }, { 0xbf, 0, 0, 0xba }, { 0xc0, 0, 0, 0xba }, { 0xc5, 2, -8, 0 }, { 0xc6, 1, -8, 0 }
			};

			struct Picture
			{
				int mWidth = 0;
				int mHeight = 0;
				Vec2i mOffset;
				std::vector<uint8> mPixels;

				inline uint8 get(int x, int y) const  { return (x >= 0 && y >= 0 && x < mWidth && y < mHeight) ? mPixels[x + y * mWidth] : 0; }
			};
			struct Region
			{
				std::vector<Vec2i> mPoints;
				Vec2f getMiddle() const
				{
					Vec2f sum;
					for (const Vec2i& point : mPoints)
						sum += Vec2f((float)point.x, (float)point.y);
					return mPoints.empty() ? sum : (sum / (float)mPoints.size());
				}
			};
			const Vec2i AROUND[8] = { Vec2i(1, 0), Vec2i(-1, 0), Vec2i(0, 1), Vec2i(0, -1), Vec2i(1, 1), Vec2i(-1, 1), Vec2i(1, -1), Vec2i(-1, -1) };		// The first four share an edge

			PaletteBase gPalettes[2];
			PaletteBase gStagePalette;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			bool load(uint64 key, Picture& picture, int* outFrame = nullptr)
			{
				const SpriteCollection::Item* item = (key != 0 && SpriteCollection::instance().hasSprite(key)) ? SpriteCollection::instance().getSprite(key) : nullptr;
				if (nullptr == item || nullptr == item->mSprite || item->mUsesComponentSprite)
					return false;
				const PaletteSprite& sprite = *static_cast<const PaletteSprite*>(item->mSprite);
				const PaletteBitmap& bitmap = sprite.getBitmap();
				if (bitmap.empty())
					return false;
				picture.mWidth = bitmap.getWidth();
				picture.mHeight = bitmap.getHeight();
				picture.mOffset = sprite.mOffset;
				picture.mPixels.resize((size_t)bitmap.getPixelCount());
				for (int k = 0; k < bitmap.getPixelCount(); ++k)
					picture.mPixels[k] = bitmap[k] & 0x0f;
				if (nullptr != outFrame)
					*outFrame = (item->mSourceInfo.mType == SpriteCollection::SourceInfo::Type::ROM_DATA && item->mSourceInfo.mROMSpriteData.mTableAddress == SONIC_TABLE) ? item->mSourceInfo.mROMSpriteData.mAnimationSprite : -1;
				return true;
			}

			// Everything that's connected with this point
			template<typename T>
			Region fill(const Picture& picture, std::vector<bool>& done, int x, int y, T belongs)
			{
				Region region;
				region.mPoints.push_back(Vec2i(x, y));
				done[x + y * picture.mWidth] = true;
				for (size_t k = 0; k < region.mPoints.size(); ++k)
				{
					for (int i = 0; i < 4; ++i)
					{
						const Vec2i next = region.mPoints[k] + AROUND[i];
						const uint8 color = picture.get(next.x, next.y);
						if (color == 0 || done[next.x + next.y * picture.mWidth] || !belongs(next, color))
							continue;
						done[next.x + next.y * picture.mWidth] = true;
						region.mPoints.push_back(next);
					}
				}
				return region;
			}

			// How much it looks like the eyes: white with dark pupils, fur on one side and the muzzle on the other
			int rateEye(const Picture& picture, const Region& region)
			{
				if (region.mPoints.size() < 8 || region.mPoints.size() > 75)
					return 0;
				int whites = 0;
				int fur = 0;
				int skin = 0;
				int outside = 0;
				int red = 0;
				bool pupil = false;
				bool black = false;
				for (const Vec2i& point : region.mPoints)
				{
					const uint8 color = picture.get(point.x, point.y);
					whites += (color == 1) ? 1 : 0;
					for (int k = 0; k < 8; ++k)
					{
						const uint8 other = picture.get(point.x + AROUND[k].x, point.y + AROUND[k].y);
						if (color >= 14 && other == 1)
						{
							pupil = true;
							black |= (color == 15);
						}
						if (k < 4)
						{
							fur += isFur(other) ? 1 : 0;
							skin += isSkin(other) ? 1 : 0;
							red += (other == 6 || other == 7) ? 1 : 0;
							outside += (other == 0) ? 1 : 0;
						}
					}
				}
				if (whites < 5 || !pupil || fur < 6 || skin < 1 || red > 1)
					return 0;
				return std::max((fur + skin + (black ? 4 : 0) - red * 3) * 2 - outside * 3, 0);
			}

			Region findEyeAt(const Picture& picture, const Vec2i& middle, int radius)
			{
				std::vector<bool> done(picture.mPixels.size(), false);
				Region best;
				for (int y = middle.y - 2; y <= middle.y + 2; ++y)
				{
					for (int x = middle.x - 2; x <= middle.x + 2; ++x)
					{
						const uint8 start = picture.get(x, y);
						if ((start != 1 && start != 13) || done[x + y * picture.mWidth])
							continue;
						const Region region = fill(picture, done, x, y, [&](const Vec2i& point, uint8 color) { return isEye(color) && (point - middle).sqrLen() <= radius * radius; });
						if (region.mPoints.size() > best.mPoints.size())
							best = region;
					}
				}
				return best;
			}

			Region findEye(const Picture& picture, int frame)
			{
				for (const Hint& hint : HINTS)
				{
					if (hint.mFrame == frame && hint.mFrom == 0)
						return findEyeAt(picture, Vec2i(hint.mX, hint.mY) - picture.mOffset, 5);
				}

				Region best;
				int bestRating = 0;
				std::vector<bool> done(picture.mPixels.size(), false);
				for (int y = 0; y < picture.mHeight; ++y)
				{
					for (int x = 0; x < picture.mWidth; ++x)
					{
						if (!isEye(picture.get(x, y)) || done[x + y * picture.mWidth])
							continue;
						const Region region = fill(picture, done, x, y, [](const Vec2i&, uint8 color) { return isEye(color); });
						const int rating = rateEye(picture, region);
						if (rating > bestRating)
						{
							bestRating = rating;
							best = region;
						}
					}
				}
				if (bestRating > 0)
					return best;

				// Connected with a glove, for example: only what's around the pupils then
				for (int y = 0; y < picture.mHeight; ++y)
				{
					for (int x = 0; x < picture.mWidth; ++x)
					{
						if (picture.get(x, y) != 15)
							continue;
						const Region region = findEyeAt(picture, Vec2i(x, y), 5);
						const int rating = rateEye(picture, region) - (int)region.mPoints.size() / 3;
						if (rating > std::max(bestRating, 14))
						{
							bestRating = rating;
							best = region;
						}
					}
				}
				return best;
			}

			uint64 getSonicKey(uint8 frame)
			{
				// Mods can have other pictures for him
				const uint64 key = rmx::getMurmur2_64(String(0, "character_sonic_0x%02x", frame));
				return SpriteCollection::instance().hasSprite(key) ? key : SharedDatabase::setupCharacterSprite(emu(), 0, frame);
			}

			void dressUp(Picture& picture, int frame)
			{
				const Picture sonic = picture;
				Region eye = findEye(sonic, frame);
				for (const Hint& hint : HINTS)
				{
					Picture other;
					if (hint.mFrame != frame || hint.mFrom == 0 || !load(getSonicKey(hint.mFrom), other))
						continue;
					eye = findEye(other, hint.mFrom);
					for (Vec2i& point : eye.mPoints)
						point += other.mOffset - sonic.mOffset;
				}
				if (eye.mPoints.empty())
					return;					// Seen from behind, or rolled up

				const auto paint = [&picture](const Vec2i& point, uint8 color)
				{
					if (picture.get(point.x, point.y) != 0)
						picture.mPixels[point.x + point.y * picture.mWidth] = color;
				};
				Region whites;
				for (const Vec2i& point : eye.mPoints)
				{
					if (sonic.get(point.x, point.y) == 1)
						whites.mPoints.push_back(point);
				}
				const Vec2f middle = whites.mPoints.empty() ? eye.getMiddle() : whites.getMiddle();

				// The muzzle is right next to the eyes. From there it's the way down to the shirt, however the frame is turned
				std::vector<bool> done(sonic.mPixels.size(), false);
				std::vector<Region> skins;
				size_t muzzle = 0;
				size_t muzzleSize = 0;
				for (int y = 0; y < sonic.mHeight; ++y)
				{
					for (int x = 0; x < sonic.mWidth; ++x)
					{
						if (!isSkin(sonic.get(x, y)) || done[x + y * sonic.mWidth])
							continue;
						skins.push_back(fill(sonic, done, x, y, [](const Vec2i&, uint8 color) { return isSkin(color); }));
						const Region& region = skins.back();
						bool touches = false;
						for (const Vec2i& point : region.mPoints)
						{
							for (const Vec2i& other : eye.mPoints)
								touches |= (std::abs(point.x - other.x) <= 1 && std::abs(point.y - other.y) <= 1);
						}
						if (touches && region.mPoints.size() > muzzleSize)
						{
							muzzle = skins.size() - 1;
							muzzleSize = region.mPoints.size();
						}
					}
				}
				if (muzzleSize > 0)
				{
					Vec2f down = skins[muzzle].getMiddle() - middle;
					down.normalize();
					for (size_t k = 0; k < skins.size(); ++k)
					{
						const Vec2f place = skins[k].getMiddle();
						if (k == muzzle || (place - middle).dot(down) < 5.0f)		// The ears stay as they are
							continue;
						float lowest = 0.0f;
						for (const Vec2i& point : skins[k].mPoints)
							lowest = std::max(lowest, (Vec2f((float)point.x, (float)point.y) - place).dot(down));
						for (const Vec2i& point : skins[k].mPoints)
						{
							const Vec2f relative = Vec2f((float)point.x, (float)point.y) - place;
							const float side = relative.x * down.y - relative.y * down.x;
							const bool tie = (skins[k].mPoints.size() >= 12 && std::fabs(side) <= 0.9f && relative.dot(down) < lowest - 1.0f);		// Not on the arms
							paint(point, tie ? ((side < 0.2f) ? TIE : TIE_SHADE) : (sonic.get(point.x, point.y) == 11) ? SHIRT_SHADE : SHIRT);
						}
					}
				}

				std::vector<bool> isInside(sonic.mPixels.size(), false);
				for (const Vec2i& point : eye.mPoints)
				{
					if (sonic.get(point.x, point.y) != 0)
						isInside[point.x + point.y * sonic.mWidth] = true;
				}
				for (const Vec2i& point : eye.mPoints)
				{
					const uint8 color = sonic.get(point.x, point.y);
					if ((Vec2f((float)point.x, (float)point.y) - middle).length() >= 7.0f)
						continue;
					for (const Vec2i& step : AROUND)
					{
						const Vec2i next = point + step;
						const uint8 other = sonic.get(next.x, next.y);
						if (other != 0 && !isInside[next.x + next.y * sonic.mWidth] && (isFur(other) || (isSkin(other) && (color == 1 || color == 13))))
							paint(next, RIM);
					}
					if (color == 12 || color == 13)
						paint(point, LENS);
				}
			}
		}


		bool isSonic(uint64 key)
		{
			const SpriteCollection::Item* item = SpriteCollection::instance().hasSprite(key) ? SpriteCollection::instance().getSprite(key) : nullptr;
			if (nullptr == item || nullptr == item->mSprite || item->mUsesComponentSprite)
				return false;
			if (item->mSourceInfo.mType == SpriteCollection::SourceInfo::Type::ROM_DATA)
				return item->mSourceInfo.mROMSpriteData.mTableAddress == SONIC_TABLE || item->mSourceInfo.mROMSpriteData.mTableAddress == SNOWBOARD_TABLE;

			static std::unordered_set<uint64> keys;
			if (keys.empty())
			{
				for (int k = 0; k < 0x100; ++k)
					keys.insert(rmx::getMurmur2_64(String(0, "character_sonic_0x%02x", k)));
				for (int k = 0; k < 16; ++k)
				{
					keys.insert(rmx::getMurmur2_64(String(0, "character_sonic_snowboarding_0x%02x", k)));
					keys.insert(rmx::getMurmur2_64(String(0, "sonic_peelout_%d", k)));
					keys.insert(rmx::getMurmur2_64(String(0, "sonic_dropdash_%d", k)));
				}
			}
			return keys.count(key) != 0;
		}

		uint64 getKey(uint64 sonicKey)
		{
			const uint64 key = sonicKey ^ 0x4e6f726265727421ull;
			if (SpriteCollection::instance().hasSprite(key))
				return key;
			Picture picture;
			int frame = -1;
			if (!load(sonicKey, picture, &frame))
				return 0;
			dressUp(picture, frame);
			SpriteCollection::Item& item = SpriteCollection::instance().getOrCreatePaletteSprite(key);
			PaletteSprite& sprite = *static_cast<PaletteSprite*>(item.mSprite);
			sprite.create(Vec2i(picture.mWidth, picture.mHeight), picture.mOffset);
			memcpy(sprite.accessBitmap().getData(), picture.mPixels.data(), picture.mPixels.size());
			++item.mChangeCounter;
			return key;
		}

		uint64 getFrameKey(uint8 frame)
		{
			const uint64 key = getSonicKey(frame);
			return (key == 0) ? 0 : getKey(key);
		}

		bool isSonicFromBehind(uint64 key)
		{
			const SpriteCollection::Item* item = SpriteCollection::instance().hasSprite(key) ? SpriteCollection::instance().getSprite(key) : nullptr;
			return (nullptr != item && item->mSourceInfo.mType == SpriteCollection::SourceInfo::Type::ROM_DATA && item->mSourceInfo.mROMSpriteData.mTableAddress == STAGE_TABLE);
		}

		const PaletteBase* getStagePalette()
		{
			// The blue is somewhere else there: 8 to 11, and the shoes are 3, 4, 7 and 12
			static const uint32 STAGE_COLORS[0x10] = { 0, 0, 0, 0xff305284, 0xff1e3254, 0, 0, 0xff305284, 0xff84cce8, 0xff5098c0, 0xff3c6e9e, 0xff203e5c, 0xff305284, 0, 0, 0 };
			const PaletteBase& current = RenderParts::instance().getPaletteManager().getMainPalette(0);
			const uint32 white = current.getEntry(1);
			uint32 colors[0x10] = { 0 };
			for (int k = 1; k < 0x10; ++k)
			{
				uint32 color = current.getEntry(k);
				if (STAGE_COLORS[k] != 0)
				{
					color = 0;
					for (int channel = 0; channel < 24; channel += 8)
						color |= std::min<uint32>(((STAGE_COLORS[k] >> channel) & 0xff) * ((white >> channel) & 0xff) / 0xfc, 0xff) << channel;
				}
				colors[k] = color | 0xff000000;
			}
			if (gStagePalette.getSize() != 0x10)
				gStagePalette.initPalette(rmx::getMurmur2_64("n3ds_norbert_stage"), 0x10, BitFlagSet<PaletteBase::Properties>(), "n3ds_norbert_stage");
			gStagePalette.writeRawColors(colors, 0x10);
			return &gStagePalette;
		}

		const PaletteBase* getPalettes()
		{
			return gPalettes;
		}

		void updatePalettes()
		{
			for (int water = 0; water < 2; ++water)
			{
				// White shows how the water, or a fading screen, changes each color
				const PaletteBase& current = RenderParts::instance().getPaletteManager().getMainPalette(water);
				const uint32 white = current.getEntry(FIRST_COLOR + 1);
				uint32 colors[FIRST_COLOR + 0x20] = { 0 };
				for (int k = 1; k < 0x20; ++k)
				{
					uint32 color = (k < 0x10) ? current.getEntry(FIRST_COLOR + k) : 0;
					if (COLORS[k] != 0)
					{
						color = 0;
						for (int channel = 0; channel < 24; channel += 8)
							color |= std::min<uint32>(((COLORS[k] >> channel) & 0xff) * ((white >> channel) & 0xff) / 0xfc, 0xff) << channel;
					}
					colors[FIRST_COLOR + k] = color | 0xff000000;
				}
				if (gPalettes[water].getSize() != FIRST_COLOR + 0x20)
					gPalettes[water].initPalette(rmx::getMurmur2_64("n3ds_norbert") + water, FIRST_COLOR + 0x20, BitFlagSet<PaletteBase::Properties>(), "n3ds_norbert");
				gPalettes[water].writeRawColors(colors, FIRST_COLOR + 0x20);
			}
		}

		bool drawFrame(uint8 frame, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			Picture picture;
			if (!load(getSonicKey(frame), picture))
				return false;
			dressUp(picture, frame);
			outBitmap.create(picture.mWidth, picture.mHeight, 0);
			outOrigin = Vec2i(-picture.mOffset.x, -picture.mOffset.y);
			for (size_t k = 0; k < picture.mPixels.size(); ++k)
			{
				const uint8 color = picture.mPixels[k];
				if (color != 0)
					outBitmap.getData()[k] = (COLORS[color & 0x1f] != 0) ? COLORS[color & 0x1f] : (PaletteManager::unpackColor(emu().readMemory16(0x0a8a3c + color * 2)).getABGR32() | 0xff000000);
			}
			return true;
		}
	}
}

#endif
