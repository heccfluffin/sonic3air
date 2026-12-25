/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the characters of the "Extra Character Framework" mod (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSExtraCharacters.h"

#include "oxygen/application/Application.h"
#include "oxygen/rendering/sprite/PaletteSprite.h"
#include "oxygen/resources/PaletteCollection.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/LemonScriptRuntime.h"
#include "oxygen/simulation/Simulation.h"


namespace n3ds
{
	namespace extrachars
	{
		namespace
		{
			std::vector<ExtraCharacter> gAll;
			std::string gLastKey;

			LemonScriptRuntime& getRuntime()
			{
				return Application::instance().getSimulation().getCodeExec().getLemonScriptRuntime();
			}

			// The mod's own global arrays: for each player the name (as a hash) and the number in its list
			template<typename T>
			T* getArray(const char* name, size_t minimumCount)
			{
				size_t bytes = 0;
				uint8* memory = getRuntime().accessGlobalVariableMemory(name, bytes);
				return (nullptr != memory && bytes >= minimumCount * sizeof(T)) ? reinterpret_cast<T*>(memory) : nullptr;
			}
		}

		const std::vector<ExtraCharacter>& getAll()
		{
			// Its list gets filled as the game's scripts start. The first one has number 1
			static const size_t MAX_CHARACTERS = 20;
			std::vector<ExtraCharacter> found;
			const uint64* list = getArray<uint64>("ECF_charList", MAX_CHARACTERS);
			if (nullptr == list)
			{
				gAll.clear();		// The mod is off
				return gAll;
			}
			const size_t length = (size_t)getRuntime().getGlobalVariableValue<int64>("ECF_charList_length");
			for (size_t k = 1; k <= length && k < MAX_CHARACTERS; ++k)
			{
				const lemon::FlyweightString* string = getRuntime().getInternalLemonRuntime().resolveStringByKey(list[k]);		// Not "tryResolveStringHash", that one only works while a script is running
				const std::string_view* text = (nullptr == string) ? nullptr : &string->getStringRef();
				if (nullptr == text || text->empty())
					break;
				ExtraCharacter character;
				character.mKey = std::string(*text);
				// Without the author's initials before the name
				const size_t dash = character.mKey.rfind('-');
				String name = (dash == std::string::npos || dash + 1 >= character.mKey.length()) ? character.mKey.c_str() : character.mKey.substr(dash + 1).c_str();
				name.upperCase();
				character.mName = name.toStdString().substr(0, 16);
				found.push_back(character);
			}
			if (!found.empty())
			{
				if (found.size() != gAll.size())
					RMX_LOG_INFO("Extra characters: " << found.size() << ", the first one is " << found[0].mName);
				gAll.swap(found);
			}
			return gAll;
		}

		uint8 select(uint8 characters)
		{
			uint64* names = getArray<uint64>("global_ExChar_str", 4);
			uint16* numbers = getArray<uint16>("global_ExChar_num", 4);
			if (characters < FIRST)
			{
				gLastKey.clear();
				if (nullptr != names && nullptr != numbers)
					names[0] = names[1] = numbers[0] = numbers[1] = 0;
				return characters;
			}
			const size_t index = characters - FIRST;
			if (nullptr == names || nullptr == numbers || index >= gAll.size())
				return 1;
			names[0] = rmx::getMurmur2_64(gAll[index].mKey);
			numbers[0] = (uint16)(index + 1);
			names[1] = numbers[1] = 0;
			gLastKey = gAll[index].mKey;
			// The list was cleared together with everything else, and it's needed right away
			getRuntime().callFunctionByName("ECF_buildCharList", false);
			RMX_LOG_INFO("Extra characters: starting as " << gAll[index].mName);
			return 1;
		}

		int getPlaying()
		{
			if (gAll.empty())
				return -1;
			const uint64* names = getArray<uint64>("ExChar_str", 4);
			if (nullptr == names || names[0] == 0)
				return -1;
			for (size_t k = 0; k < gAll.size(); ++k)
			{
				if (rmx::getMurmur2_64(gAll[k].mKey) == names[0])
					return (int)k;
			}
			return -1;
		}

		uint64 getSpriteKey(int index, uint16 animationSprite)
		{
			if (index < 0 || index >= (int)gAll.size())
				return 0;
			const uint64 key = rmx::getMurmur2_64(String(0, "character_%s_0x%02x", gAll[index].mKey.c_str(), animationSprite));
			return SpriteCollection::instance().hasSprite(key) ? key : 0;
		}

		void update()
		{
			static int frames = 0;
			if ((++frames % 32) != 0)
				return;
			getAll();
			const int playing = getPlaying();
			gLastKey = (playing >= 0) ? gAll[playing].mKey : std::string();
		}

		std::string getLastKey()
		{
			// The mod may be off by now
			for (const ExtraCharacter& character : getAll())
			{
				if (character.mKey == gLastKey)
					return gLastKey;
			}
			return std::string();
		}

		void onSelected(uint8 characters)
		{
			gLastKey = (characters >= FIRST && characters - FIRST < (int)gAll.size()) ? gAll[characters - FIRST].mKey : std::string();
		}

		bool drawFrame(const std::string& key, uint16 animationSprite, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			const uint64 spriteKey = rmx::getMurmur2_64(String(0, "character_%s_0x%02x", key.c_str(), animationSprite));
			if (!SpriteCollection::instance().hasSprite(spriteKey))
				return false;
			const SpriteCollection::Item* item = SpriteCollection::instance().getSprite(spriteKey);
			const PaletteBase* palette = PaletteCollection::instance().getPalette(rmx::getMurmur2_64("character_palette_" + key), 0);
			if (nullptr == item || nullptr == item->mSprite || item->mUsesComponentSprite || nullptr == palette)
				return false;
			const PaletteBitmap& bitmap = static_cast<const PaletteSprite*>(item->mSprite)->getBitmap();
			if (bitmap.empty())
				return false;
			outBitmap.create(bitmap.getWidth(), bitmap.getHeight());
			for (int k = 0; k < bitmap.getPixelCount(); ++k)
			{
				const uint8 index = bitmap[k] & 0x1f;
				outBitmap.getData()[k] = ((index & 0x0f) == 0) ? 0 : (palette->getEntry(index) | 0xff000000);
			}
			outOrigin = Vec2i(-item->mSprite->mOffset.x, -item->mSprite->mOffset.y);
			return true;
		}
	}
}

#endif
