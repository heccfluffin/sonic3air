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
#include "sonic3air/data/N3DSGuestSprites.h"
#include <lemon/program/Program.h>
#include "sonic3air/menu/N3DSEmotes.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/modding/Mod.h"
#include "oxygen/application/modding/ModManager.h"
#include "oxygen/helper/FileHelper.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/palette/PaletteManager.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/rendering/sprite/PaletteSprite.h"
#include "oxygen/resources/PaletteCollection.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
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
			int gChosen = -1;							// Of a race, a challenge and so on: with whom it has started
			std::map<std::string, Look> gLooks;
			Look gSkin;							// Sonic's, if a mod changed him
			uint64 gSkinSource = 0;
			struct NumberedCharacter
			{
				uint16 mNumber = 0;
				uint64 mName = 0;				// The mod's own one, as a hash
				Look mLook;
			};
			std::vector<NumberedCharacter> gNumbered;
			uint16 gNumberNow = 0;
			int gNumberWait = 0;				// Until it's looked up
			int gOwnLookWait = 0;				// Until it's looked up again

			const int SONIC_COLORS = 0x40;		// Where they are in the main palettes
			const uint16 BALL_FRAME = 0x96;
			const uint16 STANDING_FRAMES[2] = { 0xba, 0x07 };

			// With the colors from 32 entries of a palette; if it has its own, those aren't used
			bool drawSprite(uint64 key, const uint32* colors, Bitmap& outBitmap, Vec2i& outOrigin)
			{
				if (!SpriteCollection::instance().hasSprite(key))
					return false;
				const SpriteCollection::Item* item = SpriteCollection::instance().getSprite(key);
				if (nullptr == item || nullptr == item->mSprite)
					return false;
				outOrigin = Vec2i(-item->mSprite->mOffset.x, -item->mSprite->mOffset.y);
				if (item->mUsesComponentSprite)
				{
					outBitmap = static_cast<const ComponentSprite*>(item->mSprite)->getBitmap();
					return !outBitmap.empty();
				}
				const PaletteBitmap& bitmap = static_cast<const PaletteSprite*>(item->mSprite)->getBitmap();
				if (bitmap.empty() || nullptr == colors)
					return false;
				outBitmap.create(bitmap.getWidth(), bitmap.getHeight());
				for (int k = 0; k < bitmap.getPixelCount(); ++k)
				{
					const uint8 index = bitmap[k] & 0x1f;
					outBitmap.getData()[k] = ((index & 0x0f) == 0) ? 0 : (colors[index] | 0xff000000);
				}
				return true;
			}

			template<typename T>
			bool findColorsWith(T getKey, const uint32* colors, Look& outLook)
			{
				Bitmap ball, standing;
				Vec2i origin;
				for (const uint16 frame : STANDING_FRAMES)
				{
					if (drawSprite(getKey(frame), colors, standing, origin))
						break;
				}
				if (standing.empty())
					return false;
				drawSprite(getKey(BALL_FRAME), colors, ball, origin);
				outLook.findColors((const uint32_t*)ball.getData(), ball.getWidth(), ball.getHeight(), (const uint32_t*)standing.getData(), standing.getWidth(), standing.getHeight());
				return true;
			}

			bool findColors(const std::string& prefix, const uint32* colors, Look& outLook)
			{
				return findColorsWith([&](uint16 frame) { return rmx::getMurmur2_64(String(0, "%s_0x%02x", prefix.c_str(), frame)); }, colors, outLook);
			}

			// A mod can also just give Sonic himself other pictures. Those come without a name, but with colors
			void updateSkin()
			{
				EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
				if ((emulatorInterface.readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emulatorInterface.readMemory8(0xfffff711) <= 0 || emulatorInterface.readMemory8(0xfffffe19) != 0)
					return;		// Only in a level that's running, and not while he's golden
				uint64 source = 0;
				for (const uint16 frame : STANDING_FRAMES)
				{
					const uint64 key = rmx::getMurmur2_64(String(0, "character_sonic_0x%02x", frame));
					const SpriteCollection::Item* item = SpriteCollection::instance().hasSprite(key) ? SpriteCollection::instance().getSprite(key) : nullptr;
					if (nullptr != item && nullptr != item->mSourceInfo.mMod)
						source = rmx::getMurmur2_64(item->mSourceInfo.mMod->mUniqueID) | 1;
				}
				if (source == gSkinSource)
					return;
				if (source == 0)
				{
					gSkin = Look();
					gSkinSource = 0;
					return;
				}
				uint32 colors[0x20];
				bool bright = false;		// Not while the screen fades
				for (int k = 0; k < 0x20; ++k)
				{
					colors[k] = RenderParts::instance().getPaletteManager().getMainPalette(0).getEntry(SONIC_COLORS + k);
					bright |= ((colors[k] & 0xf0f0f0) == 0xf0f0f0);
				}
				Look look;
				if (!bright || !findColors("character_sonic", colors, look))
					return;
				gSkin = look;
				gSkinSource = source;
				const SpriteCollection::Item* item = SpriteCollection::instance().getSprite(rmx::getMurmur2_64(String(0, "character_sonic_0x%02x", STANDING_FRAMES[0])));
				if (nullptr != item && nullptr != item->mSourceInfo.mMod)
				{
					const emotes::Face face = emotes::findFace(item->mSourceInfo.mMod->mDisplayName);
					if (face != emotes::Face::SONIC)
						gSkin.setName(emotes::getName(face));
				}
				RMX_LOG_INFO("Extra characters: Sonic is from a mod, with the color " << rmx::hexString(look.getColor(Look::FUR) & 0xffffff, 6));
			}

			LemonScriptRuntime& getRuntime()
			{
				return Application::instance().getSimulation().getCodeExec().getLemonScriptRuntime();
			}

			// Runs one of the mods' functions that turn a character's number into something. Not found is fine
			uint64 callNumberFunction(const char* functionName, uint8 characters, bool hasParameter = true)
			{
				EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				CodeExec::FunctionExecData execData;
				if (hasParameter)
					execData.addParam(lemon::PredefinedDataTypes::UINT_8, characters);
				execData.mParams.mReturnType = &lemon::PredefinedDataTypes::STRING;
				const bool success = Application::instance().getSimulation().getCodeExec().executeScriptFunction(functionName, false, &execData);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
				return success ? execData.mReturnValueStorage : 0;
			}

			std::string getText(uint64 stringHash)
			{
				const lemon::FlyweightString* string = (stringHash == 0) ? nullptr : getRuntime().getInternalLemonRuntime().resolveStringByKey(stringHash);
				return (nullptr == string) ? std::string() : std::string(string->getStringRef());
			}

			// Other frameworks put their characters in the place of one of the game's own ones, so "global.characters" says nothing about them:
			//  - Standalone Characters Framework: a number for each of Sonic, Tails and Knuckles, chosen in a menu inside the acts
			//  - Extra slots in the data select: the number of the slot
			// They get numbers of their own here, with the framework in the upper byte
			enum : uint16 { STANDALONE_SONIC = 0x1000, STANDALONE_TAILS = 0x1100, STANDALONE_KNUCKLES = 0x1200, EXTRA_SLOT = 0x1300 };

			uint16 getNumber(uint16 characters)
			{
				if (characters > 3)
					return characters;

				size_t bytes = 0;
				const char* const VARIABLES[] = { "Sonic.StandaloneChar", "Tails.StandaloneChar", "Knuckles.StandaloneChar" };
				const int slot = std::max((int)characters - 1, 0);
				const uint8* standalone = getRuntime().accessGlobalVariableMemory(VARIABLES[slot], bytes);
				if (nullptr != standalone && bytes >= 1 && *standalone != 0)
					return (uint16)(STANDALONE_SONIC + slot * 0x100 + *standalone);

				static const uint64 EXTRA_SLOT_FUNCTION = rmx::getMurmur2_64(std::string_view("ExtraChar.getCharacterName"));
				const uint8 extraSlot = EmulatorInterface::instance().readMemory8(0xffffe654);
				if (extraSlot != 0 && !getRuntime().getInternalLemonRuntime().getProgram().getFunctionsByName(EXTRA_SLOT_FUNCTION).empty())
					return EXTRA_SLOT + extraSlot;
				return characters;
			}

			uint64 getNumberedName(uint16 number)
			{
				switch (number & 0xff00)
				{
					case STANDALONE_SONIC:		return callNumberFunction("SonicBase.CharSelectGetCharacterName", 0, false);
					case STANDALONE_TAILS:		return callNumberFunction("TailsBase.CharSelectGetCharacterName", 0, false);
					case STANDALONE_KNUCKLES:	return callNumberFunction("KnucklesBase.CharSelectGetCharacterName", 0, false);
					case EXTRA_SLOT:			return callNumberFunction("ExtraChar.getCharacterName", (uint8)number);
					default:					return callNumberFunction("MISC.GetStringFromChar", (uint8)number);
				}
			}

			// The MISC mods give each character a text like "CHARACTER_FANG"
			void updateNumbered()
			{
				EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
				const uint16 number = getNumber(emulatorInterface.readMemory16(0xffffff08));
				if (number != gNumberNow)
				{
					gNumberNow = number;
					gNumberWait = 2;
				}
				if (gNumberWait == 0 || number < 4 || number == 0xff)
					return;
				if ((emulatorInterface.readMemory8(0xfffff600) & 0x7f) != 0x0c || (int8)emulatorInterface.readMemory8(0xfffff711) <= 0 || emulatorInterface.readMemory8(0xfffffe19) != 0)
					return;
				if (--gNumberWait > 0)
					return;		// It gets a moment for its sprites
				for (size_t k = 0; k < gNumbered.size(); ++k)
				{
					if (gNumbered[k].mNumber == number)
						gNumbered.erase(gNumbered.begin() + k--);		// Other mods may be on by now
				}

				const bool isMisc = (number < 0x100);
				const uint64 nameHash = getNumberedName(number);
				std::string name = getText(nameHash);
				if (name.compare(0, 10, "CHARACTER_") == 0)
					name.erase(0, 10);
				if (name.empty() || name.compare(0, 5, "SONIC") == 0 || name.compare(0, 5, "TAILS") == 0 || name.compare(0, 8, "KNUCKLES") == 0 || name == "None")
					return;
				// Which mod it comes from: that's the one with the pictures of the character, or else of the icon next to the lives
				const Mod* mod = nullptr;
				const auto checkSprite = [&](uint64 key)
				{
					const SpriteCollection::Item* item = (nullptr == mod && key != 0 && SpriteCollection::instance().hasSprite(key)) ? SpriteCollection::instance().getSprite(key) : nullptr;
					if (nullptr != item)
						mod = item->mSourceInfo.mMod;
				};
				const auto getKey = [](uint16 frame) { return callNumberFunction("MISC.GetCharSpriteKey", (uint8)frame); };
				if (isMisc)
				{
					for (const uint16 frame : STANDING_FRAMES)
						checkSprite(getKey(frame));
					checkSprite(callNumberFunction("getCharacterLivesIcon", (uint8)number));
				}
				else
				{
					// They paint their characters all by themselves: then it's the one that's called after the character
					String wanted(name);
					wanted.lowerCase();
					for (const Mod* active : ModManager::instance().getActiveMods())
					{
						String title(active->mDisplayName);
						title.lowerCase();
						if (nullptr == mod && !wanted.empty() && title.includes(*wanted))
							mod = active;
					}
				}

				NumberedCharacter character;
				character.mNumber = number;
				character.mName = nameHash;
				const uint64 paletteKey = isMisc ? callNumberFunction("getMISCPaletteKey", (uint8)number) : 0;
				const PaletteBase* palette = (paletteKey != 0) ? PaletteCollection::instance().getPalette(paletteKey, 0) : nullptr;
				uint32 colors[0x20];
				for (int k = 0; k < 0x20; ++k)
					colors[k] = (nullptr != palette) ? palette->getEntry(k) : RenderParts::instance().getPaletteManager().getMainPalette(0).getEntry(SONIC_COLORS + k);
				Look& look = character.mLook;
				if (isMisc)
					findColorsWith(getKey, colors, look);
				emotes::Face face = emotes::findFace(name);
				if (face == emotes::Face::SONIC && nullptr != mod)
					face = emotes::findFace(mod->mDisplayName);
				if (face != emotes::Face::SONIC)
				{
					name = emotes::getName(face);
					look.setColor(Look::FUR, emotes::getMainColor(face));
				}
				if (!look.isSet())
					look.setColor(Look::FUR, 0xffe85828);
				for (const Look::Part part : { Look::SKIN, Look::SHOES })
				{
					if (look.mColors[part] == 0)
						look.setColor(part, (part == Look::SKIN) ? 0xff90c8ff : 0xff2020e0);
				}
				look.setName(name);
				look.mHash = (nullptr != mod) ? Look::makeHash(rmx::getMurmur2_64(mod->mUniqueID)) : 0;
				gNumbered.push_back(character);
				RMX_LOG_INFO("Extra characters: number " << number << " is " << look.mName << ", from " << ((nullptr != mod) ? mod->mDisplayName : std::string("nowhere")));
			}

			// The one that belongs to a character that has no face of its own here
			const Bitmap* getPortrait(const Look& look)
			{
				static std::map<uint32, Bitmap> portraits;
				if (look.mHash == 0)
					return nullptr;
				const auto it = portraits.find(look.mHash);
				if (it != portraits.end())
					return it->second.empty() ? nullptr : &it->second;

				const Mod* mod = nullptr;
				const int index = find(look);
				if (index >= 0)
				{
					for (const uint16 frame : STANDING_FRAMES)
					{
						const uint64 key = getSpriteKey(index, frame);
						const SpriteCollection::Item* item = (key != 0) ? SpriteCollection::instance().getSprite(key) : nullptr;
						if (nullptr == mod && nullptr != item)
							mod = item->mSourceInfo.mMod;
					}
				}
				else
				{
					for (const Mod* other : ModManager::instance().getAllMods())
					{
						if (Look::makeHash(rmx::getMurmur2_64(other->mUniqueID)) == look.mHash)
							mod = other;
					}
				}
				Bitmap& bitmap = portraits[look.mHash];
				if (nullptr == mod)
					return nullptr;
				if (!FileHelper::loadBitmap(bitmap, mod->mFullPath + L"icon-16px.png", false) || bitmap.getWidth() > 64 || bitmap.getHeight() > 64)
					bitmap.clear();
				return bitmap.empty() ? nullptr : &bitmap;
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

		static uint8 selectOne(uint8 characters)
		{
			gOwnLookWait = 0;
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

		uint8 select(uint8 characters)
		{
			gChosen = selectOne(characters);
			return (uint8)gChosen;
		}

		void forgetChoice()		{ gChosen = -1; }

		void onLoading()
		{
			if (gChosen < 0)
				return;
			// The game takes the character from here in a moment. Some mods look at what the last save slot remembers instead, so there's none
			EmulatorInterface& emulatorInterface = EmulatorInterface::instance();
			const uint16 characters = emulatorInterface.readMemory16(0xffffff0a);			// levelselect.characters
			const uint8 slot = emulatorInterface.readMemory8(0xffffef4b);					// dataselect.slot_selected
			if (characters != (uint16)gChosen || slot != 0)
				RMX_LOG_INFO("Extra characters: " << characters << " was about to be loaded instead of " << gChosen << ", save slot " << (int)slot);
			emulatorInterface.writeMemory16(0xffffff0a, (uint16)gChosen);
			emulatorInterface.writeMemory8(0xffffef4b, 0);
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

		void exchangePlaying(uint64& name, uint16& number)
		{
			uint64* names = gAll.empty() ? nullptr : getArray<uint64>("ExChar_str", 4);
			uint16* numbers = gAll.empty() ? nullptr : getArray<uint16>("ExChar_num", 4);
			if (nullptr != names && nullptr != numbers)
			{
				std::swap(names[0], name);
				std::swap(numbers[0], number);
			}
		}

		uint64 getSpriteKey(int index, uint16 animationSprite)
		{
			if (index < 0 || index >= (int)gAll.size())
				return 0;
			const uint64 key = rmx::getMurmur2_64(String(0, "character_%s_0x%02x", gAll[index].mKey.c_str(), animationSprite));
			return SpriteCollection::instance().hasSprite(key) ? key : 0;
		}

		uint64 getExtraSpriteKey(int index, uint16 animationSprite, uint32 time)
		{
			if (index < 0 || index >= (int)gAll.size())
				return 0;
			// In the mods it depends on what the character does, but that's not known here. The picture tells it as well
			const bool standing = (animationSprite >= 0xb6 && animationSprite <= 0xc4) || animationSprite == 0x9b || animationSprite == 0x9c;
			const bool balancing = (animationSprite >= 0xa1 && animationSprite <= 0xa6);
			const bool swinging = (animationSprite == 0xd0 || animationSprite == 0xd1);
			uint64 key = 0;
			if (standing || balancing)
				key = rmx::getMurmur2_64(String(0, "character_%s_tails_0x%02x", gAll[index].mKey.c_str(), (balancing ? 9 : 1) + (time / 8) % 4));
			else if (swinging)
				key = rmx::getMurmur2_64(String(0, "character_%s_hammer_0x%02x", gAll[index].mKey.c_str(), 9 + (time / 2) % 4));
			return (key != 0 && SpriteCollection::instance().hasSprite(key)) ? key : 0;
		}

		void update()
		{
			static int frames = 0;
			if ((++frames % 32) != 0)
				return;
			getAll();
			const int playing = getPlaying();
			gLastKey = (playing >= 0) ? gAll[playing].mKey : std::string();
			updateSkin();
			updateNumbered();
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
			gOwnLookWait = 0;
			gLastKey = (characters >= FIRST && characters - FIRST < (int)gAll.size()) ? gAll[characters - FIRST].mKey : std::string();
		}

		const Look& getLook(int index)
		{
			static const Look NONE;
			if (index < 0 || index >= (int)gAll.size())
				return NONE;
			const std::string& key = gAll[index].mKey;
			const auto it = gLooks.find(key);
			if (it != gLooks.end())
				return it->second;
			const PaletteBase* palette = PaletteCollection::instance().getPalette(rmx::getMurmur2_64("character_palette_" + key), 0);
			uint32 colors[0x20];
			for (int k = 0; k < 0x20; ++k)
				colors[k] = (nullptr != palette) ? palette->getEntry(k) : 0;
			Look look;
			if (!findColors("character_" + key, (nullptr != palette) ? colors : nullptr, look))
				return NONE;		// Not loaded yet
			const size_t dash = key.rfind('-');
			look.setName((dash == std::string::npos || dash + 1 >= key.length()) ? key : key.substr(dash + 1));
			look.mHash = Look::makeHash(rmx::getMurmur2_64(key));
			return gLooks[key] = look;
		}

		int find(const Look& look)
		{
			if (!look.isSet() || look.mHash == 0)
				return -1;
			for (size_t k = 0; k < gAll.size(); ++k)
			{
				if (Look::makeHash(rmx::getMurmur2_64(gAll[k].mKey)) == look.mHash)
					return (int)k;
			}
			return -1;
		}

		const Look& getOwnLook()
		{
			static Look look;
			if (--gOwnLookWait > 0)
				return look;
			gOwnLookWait = 60;
			const std::string key = getLastKey();
			look = gSkin;
			for (size_t k = 0; k < gAll.size() && !key.empty(); ++k)
			{
				if (gAll[k].mKey == key)
					look = getLook((int)k);
			}
			return look;
		}

		const Look& getSonicLook()
		{
			return gSkin;
		}

		bool isFromFramework(uint16 characters)
		{
			return getNumber(characters) >= STANDALONE_SONIC;
		}

		const Look& getNumberedLook(uint16 characters)
		{
			static const Look NONE;
			const uint16 number = getNumber(characters);
			for (const NumberedCharacter& character : gNumbered)
			{
				if (character.mNumber == number)
					return character.mLook;
			}
			return NONE;
		}

		void paintFace(uint32* outPixels, int size, uint8 characters, const Look& look, uint8 emote)
		{
			const bool needsPortrait = (look.isSet() && emotes::findFace(look.mName) == emotes::Face::SONIC);
			const Bitmap* portrait = needsPortrait ? getPortrait(look) : nullptr;
			Bitmap head;
			if (nullptr == portrait && needsPortrait && guestsprites::getPortrait(look, head))		// From the pictures for Eggspionage
				portrait = &head;
			if (nullptr != portrait)
				emotes::paintPortrait((uint32_t*)outPixels, size, (const uint32_t*)portrait->getData(), portrait->getWidth(), portrait->getHeight(), emote, look.getColor(Look::FUR));
			else
				emotes::paint((uint32_t*)outPixels, size, emotes::getFace(characters), emote, look);
		}

		std::string getLookName(uint8 characters, const Look& look)
		{
			static const char* const CHARACTERS[5] = { "Sonic & Tails", "Sonic", "Tails", "Knuckles", "Knuckles & Tails" };
			if (look.isSet() && !look.mName.empty())
				return look.mName;
			return (characters < 5) ? CHARACTERS[characters] : "";
		}

		void updatePalettes(PaletteBase (&outPalettes)[2], int index, const Look& look)
		{
			uint32 colors[SONIC_COLORS + 0x20] = { 0 };
			const PaletteBase* palette = (index >= 0 && index < (int)gAll.size()) ? PaletteCollection::instance().getPalette(rmx::getMurmur2_64("character_palette_" + gAll[index].mKey), 0) : nullptr;
			for (int k = 0; k < 0x20; ++k)
			{
				uint32 color = 0;
				if (nullptr != palette)
					color = palette->getEntry(k);
				else if (k < 0x10)
					color = look.recolor(PaletteManager::unpackColor(EmulatorInterface::instance().readMemory16(0x0a8a3c + k * 2)).getABGR32() | 0xff000000);		// Sonic's in the ROM
				colors[SONIC_COLORS + k] = ((k & 0x0f) == 0) ? 0 : (color | 0xff000000);		// The first one is see-through
			}
			for (int water = 0; water < 2; ++water)
			{
				// White shows how the water, or a fading screen, changes each color
				const PaletteBase& current = RenderParts::instance().getPaletteManager().getMainPalette(water);
				uint32 white[3] = { 0 };
				for (int k = 1; k < 0x10; ++k)
				{
					for (int channel = 0; channel < 3; ++channel)
						white[channel] = std::max(white[channel], (current.getEntry(SONIC_COLORS + k) >> (channel * 8)) & 0xff);
				}
				uint32 changed[SONIC_COLORS + 0x20] = { 0 };
				for (int k = SONIC_COLORS; k < SONIC_COLORS + 0x20; ++k)
				{
					changed[k] = colors[k] & 0xff000000;
					for (int channel = 0; channel < 3; ++channel)
						changed[k] |= std::min<uint32>(((colors[k] >> (channel * 8)) & 0xff) * white[channel] / 0xfc, 0xff) << (channel * 8);
				}
				if (outPalettes[water].getSize() != SONIC_COLORS + 0x20)
					outPalettes[water].initPalette(rmx::getMurmur2_64("n3ds_extra_character") + water, SONIC_COLORS + 0x20, BitFlagSet<PaletteBase::Properties>(), "n3ds_extra_character");
				outPalettes[water].writeRawColors(changed, SONIC_COLORS + 0x20);
			}
		}

		bool drawFrame(const std::string& key, uint16 animationSprite, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			const PaletteBase* palette = PaletteCollection::instance().getPalette(rmx::getMurmur2_64("character_palette_" + key), 0);
			if (nullptr == palette)
				return false;
			uint32 colors[0x20];
			for (int k = 0; k < 0x20; ++k)
				colors[k] = palette->getEntry(k);
			return drawSprite(rmx::getMurmur2_64(String(0, "character_%s_0x%02x", key.c_str(), animationSprite)), colors, outBitmap, outOrigin);
		}
	}
}

#endif
