/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a script between two kinds of character mods (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSModBridge.h"
#include "oxygen/application/Configuration.h"

#include <lemon/program/Module.h>
#include <lemon/program/function/ScriptFunction.h>


namespace n3ds
{
	namespace modbridge
	{
		namespace
		{
			// "MISC.actSelectWorkaroundForECF" is something the MISC mods bring along for exactly this
			const char* const CHARACTER_LISTS = R"(
global bool N3DSBridge.showsECF

function bool MISC.actSelectWorkaroundForECF()
{
	return N3DSBridge.showsECF
}

function void ActSelect.Menu(u8 fadeInMethod)
{
	N3DSBridge.showsECF = false
	base.ActSelect.Menu(fadeInMethod)
}

function void EntryFunctions.actSelect()
{
	if (global_ExChar_num[0] == 0)
		N3DSBridge.showsECF = false
	base.EntryFunctions.actSelect()
}

function u8 ActSelect.GetNumCharacterCombinations()
{
	return N3DSBridge.showsECF ? (CHARS_KNUCKLES_AND_TAILS + 1) : 255
}

function u16 N3DSBridge.getHighestOther()
{
	u16 highest = getHighestValidChar()
	if (highest <= CHARS_KNUCKLES_AND_TAILS)
		highest = Game.isSecretUnlocked(SECRET_KNUX_AND_TAILS) ? CHARS_KNUCKLES_AND_TAILS : CHARS_KNUCKLES_ALONE
	return highest
}

function string ActSelect.GetCharacterCombinationName(u8 index)
{
	if (index > CHARS_KNUCKLES_AND_TAILS)
	{
		if (N3DSBridge.showsECF)
			return ECF_getCharDisplayName(getECFCharNameAtId(index - CHARS_KNUCKLES_AND_TAILS))
		return MISC.GetCharName(index - 1)
	}
	return base.ActSelect.GetCharacterCombinationName(index)
}

function void ActSelect.DrawMenu(u8 selectedEntry, u8 selectedZone, u8 selectedAct, s16 anchorX)
{
	u16 highest = N3DSBridge.getHighestOther()
	if (selectedEntry == 2)
	{
		if (N3DSBridge.showsECF)
		{
			if (levelselect.characters <= CHARS_KNUCKLES_AND_TAILS)
			{
				N3DSBridge.showsECF = false
				levelselect.characters = highest
			}
		}
		else if (levelselect.characters > highest)
		{
			if (ECF_charList_length != 0 && ECF_firstSelectableId != 0)
			{
				N3DSBridge.showsECF = true
				levelselect.characters = CHARS_KNUCKLES_AND_TAILS + ECF_firstSelectableId
			}
			else
			{
				levelselect.characters = highest
			}
		}
		else
		{
			// There can be gaps between them
			s8 change = Input.buttonDown(BUTTON_LEFT) ? -1 : 1
			while (!isValidChar(levelselect.characters) || (levelselect.characters == CHARS_KNUCKLES_AND_TAILS && !Game.isSecretUnlocked(SECRET_KNUX_AND_TAILS)))
				levelselect.characters = clamp(s16(levelselect.characters) + change, 0, highest)
		}
	}

	// The rest is like in the game itself
	Renderer.drawText(ActSelect.TITLE_FONT, anchorX, 12, "ACT SELECT", 0xffffffff, 5, 0, 0xf010, false, true)
	{
		s16 px = max(anchorX - 125, 52)
		Renderer.drawSprite("charselectionbox", px + 3, 159, 0, 0x00, 0xf002)
		if (levelselect.characters <= CHARS_KNUCKLES_AND_TAILS)
		{
			Renderer.drawSprite(ActSelect.GetCharacterCombinationSprite(levelselect.characters), px, 156, 0, 0x00, 0xf004)
		}
		else if (!N3DSBridge.showsECF)
		{
			MISC.drawActSelCharSprite(px, levelselect.characters)
		}
		else
		{
			string name = getECFCharNameAtId(levelselect.characters - CHARS_KNUCKLES_AND_TAILS)
			string key = stringformat("charselect_%s", name)
			if (Renderer.hasCustomSprite(key))
			{
				SpriteHandle spr = Renderer.addSpriteHandle(key, px, 156, 0xf004)
				spr.setFlags(0)
				string palette = getECFCharacterPaletteKey(name)
				if (System.hasExternalPaletteData(palette, 0))
					spr.setPalette(palette, 0)
				else
					spr.setPalette(key, 0)
			}
		}
	}

	constant array<s16> N3DSBridge.LINE_Y = { 121, 143, 165, 203 }
	for (u32 entryIndex = 0; entryIndex < 4; ++entryIndex)
	{
		bool isSelected = (entryIndex == selectedEntry)
		u32 color = isSelected ? 0xffff00ff : 0xffffffe8
		bool canGoLeft = false
		bool canGoRight = false
		string text
		if (entryIndex == 0)
		{
			text = ActSelect.GetZoneName(selectedZone)
			canGoLeft = (selectedZone > 0)
			canGoRight = (selectedZone < ActSelect.GetNumZones() - 1)
		}
		else if (entryIndex == 1)
		{
			if (ActSelect.GetNumActs(selectedZone) == 1)
				text = "Single Act"
			else
				text = stringformat("Act %d", selectedAct + 1)
			canGoLeft = (selectedZone > 0 || selectedAct > 0)
			canGoRight = (selectedZone < ActSelect.GetNumZones() - 1 || selectedAct < ActSelect.GetNumActs(selectedZone) - 1)
		}
		else if (entryIndex == 2)
		{
			text = ActSelect.GetCharacterCombinationName(levelselect.characters)
			canGoLeft = (levelselect.characters > 0)
			if (N3DSBridge.showsECF)
				canGoRight = (levelselect.characters < CHARS_KNUCKLES_AND_TAILS + ECF_lastSelectableId)
			else
				canGoRight = (levelselect.characters < highest || ECF_firstSelectableId != 0)
		}
		else
		{
			text = "Back"
		}

		s16 py = N3DSBridge.LINE_Y[entryIndex]
		s16 arrowOffset = 0
		if (isSelected)
		{
			float seconds = global.framecounter / 60.0f
			arrowOffset = Math.roundToInt(seconds * 6.0f) % 6
			arrowOffset = (arrowOffset > 3) ? (6 - arrowOffset) : arrowOffset
		}
		if (canGoLeft)
			Renderer.drawText(ActSelect.MENU_FONT, anchorX - 50 - arrowOffset, py, "<", color, 5, 0, 0xf000, false, true)
		if (canGoRight)
			Renderer.drawText(ActSelect.MENU_FONT, anchorX + 110 + arrowOffset, py, ">", color, 5, 0, 0xf000, false, true)
		Renderer.drawText(ActSelect.MENU_FONT, anchorX + 29, py, text, color, 5, 0, 0xf000, false, true)
	}
}

function void N3DSBridge.chooseInDataSelect(u16 id, u8 character)
{
	playSound(SFX_CLICK)
	if (objA0.update_address == 0x00d42c)
	{
		u8 slot = (A0.u16 - 0xb128) / 0x4a
		ECF_Save_str[slot] = getECFCharNameAtId(id)
		ECF_Save_num[slot] = id
	}
	else
	{
		ECF_NoSave_num = id
	}
	D0 = character
}

//# address-hook(0x00d6d0) end(0x00d70a)
function void fn00d6d0()
{
	// Up and down in Data Select
	if (ECF_charList_length != 0 && ECF_firstSelectableId != 0 && u16[0xffffb07a] == 0)
	{
		u16 id = ECF_dataselect_getNum()
		s16 change = 0
		if (control.pad1.pressed & CONTROL_UP)
			change = 1
		else if (control.pad1.pressed & CONTROL_DOWN)
			change = -1

		if (id != 0)
		{
			if (change == 0)
				return
			u8 character = 5
			while (true)
			{
				id = (id + change + ECF_charList_length + 1) % (ECF_charList_length + 1)
				if (id == 0)
				{
					character = (change < 0) ? N3DSBridge.getHighestOther() : 0
					break
				}
				if (!ECF_isSelectionHidden(getECFCharNameAtId(id)))
					break
			}
			N3DSBridge.chooseInDataSelect(id, character)
			return
		}
		if (change > 0 && D0.u8 >= N3DSBridge.getHighestOther())
		{
			N3DSBridge.chooseInDataSelect(ECF_firstSelectableId, 5)
			return
		}
		if (change < 0 && D0.u8 == 0)
		{
			N3DSBridge.chooseInDataSelect(ECF_lastSelectableId, 5)
			return
		}
	}
	base.fn00d6d0()
}
)";

			// The Standalone Characters Framework has 25 more places for each of Sonic, Tails and Knuckles. Those without a character make them invisible
			const char* const STANDALONE_PLACES = R"(
function bool N3DSBridge.isEmptyPlace(u8 character)
{
	if (character == 0)
		return Sonic.StandaloneChar != 0 && SonicBase.CharSelectGetCharacterName() == "None"
	if (character == 1)
		return Tails.StandaloneChar != 0 && TailsBase.CharSelectGetCharacterName() == "None"
	return Knuckles.StandaloneChar != 0 && KnucklesBase.CharSelectGetCharacterName() == "None"
}

function void CharSelectControls()
{
	bool wasChanged = Input.buttonPressed(BUTTON_DOWN) || Input.buttonPressed(BUTTON_UP)
	u8 change = Input.buttonPressed(BUTTON_DOWN) ? 1 : 25
	base.CharSelectControls()
	if (wasChanged && N3DSBridge.isEmptyPlace(BaseCharacter))
	{
		// On to the next character. The first place always has one
		while (N3DSBridge.isEmptyPlace(BaseCharacter))
		{
			if (BaseCharacter == 0)
				Sonic.StandaloneChar = (Sonic.StandaloneChar + change) % 26
			else if (BaseCharacter == 1)
				Tails.StandaloneChar = (Tails.StandaloneChar + change) % 26
			else
				Knuckles.StandaloneChar = (Knuckles.StandaloneChar + change) % 26
		}
		u8[0xfffff0] = Sonic.StandaloneChar
		u8[0xfffff2] = Tails.StandaloneChar
		u8[0xfffff4] = Knuckles.StandaloneChar
		System.savePersistentData(0xfffff0, 1, "SCF", "SCF.SonicSlot", false)
		System.savePersistentData(0xfffff2, 1, "SCF", "SCF.TailsSlot", false)
		System.savePersistentData(0xfffff4, 1, "SCF", "SCF.KnucklesSlot", false)
		CharSelectLoadPalettes()
	}
}

//# post-update-hook
function void PostFrameUpdate()
{
	base.PostFrameUpdate()

	// The mod of a chosen character can be off by now. Not saved, so the choice is still there if it's on again
	if (N3DSBridge.isEmptyPlace(0))
		Sonic.StandaloneChar = 0
	if (N3DSBridge.isEmptyPlace(1))
		Tails.StandaloneChar = 0
	if (N3DSBridge.isEmptyPlace(2))
		Knuckles.StandaloneChar = 0
}
)";

			// "Extra Slots Unlimited" asks for one of its characters after Act Select, also if somebody else's was already chosen there. The MISC mods
			// know that, but only for themselves, and only if they're above it
			const char* const EXTRA_SLOTS = R"(
function bool N3DSBridge.hasOtherCharacter()
{
	return %s
}

function u8 ExtraChar.getHighestSlot()
{
	if (global.game_mode == 0 && N3DSBridge.hasOtherCharacter())
	{
		u8[0xffffe654] = 0		// The one from the last time
		return 0
	}
	return base.ExtraChar.getHighestSlot()
}
)";
		}

		std::string getScript(const std::vector<lemon::Module*>& modules)
		{
			bool hasMisc = false;
			bool hasFramework = false;
			bool hasStandalone = false;
			bool hasExtraSlots = false;
			for (const lemon::Module* module : modules)
			{
				for (const lemon::ScriptFunction* function : module->getScriptFunctions())
				{
					const std::string_view name = function->getName().getString();
					hasMisc |= (name == "MISC.actSelectWorkaroundForECF");
					hasFramework |= (name == "ECF_isSelectionHidden");
					hasExtraSlots |= (name == "ExtraChar.startupWithExtraChar");
					hasStandalone |= (name == "SonicBase.CharSelectGetCharacterName");
				}
			}
			std::string script;
			if (hasMisc && hasFramework)
				script += CHARACTER_LISTS;
			if (hasStandalone)
				script += STANDALONE_PLACES;
			if (hasExtraSlots)
			{
				std::string part = EXTRA_SLOTS;
				part.replace(part.find("%s"), 2, hasFramework ? "levelselect.characters > CHARS_KNUCKLES_AND_TAILS || global_ExChar_num[0] != 0" : "levelselect.characters > CHARS_KNUCKLES_AND_TAILS");
				script += part;
			}
			return script;
		}

		bool fixSource(const std::string& modID, bool hasNewFramework, std::string& content)
		{
			if (hasNewFramework && content.find("noSave_ExChar_P1_id") != std::string::npos)
			{
				static const char* const NAMES[][2] = { { "noSave_ExChar_P1_id", "ECF_NoSave_num" }, { "global_ExChar_P1_id", "global_ExChar_num[0]" }, { "global_ExChar_P1 ", "global_ExChar_str[0] " } };
				for (const auto& names : NAMES)
				{
					const std::string oldName(names[0]);
					const std::string newName(names[1]);
					for (size_t position = content.find(oldName); position != std::string::npos; position = content.find(oldName, position + newName.length()))
						content.replace(position, oldName.length(), newName);
				}
				// That one's part of "levelselect.characters" now, so it's always 0
				if (content.find("global u8 levelselect_ExChar_P1_id") == std::string::npos)
					content += "\n\nglobal u8 levelselect_ExChar_P1_id\n";
				return true;
			}

			// It's meant for Hydrocity, but that's where Marble Garden's moving tiles are. And there's no base function with that name, so the call
			// does nothing at all, and the mud keeps the numbers that are in its place in the ROM
			if (modID.find("Metal Sonic Race") != std::string::npos)
			{
				const size_t name = content.find("function void LevelTilesAnim.HCZ()");
				const size_t hook = (name == std::string::npos) ? name : content.rfind("//# address-hook(0x027c2c)", name);
				if (hook == std::string::npos || name - hook > 60)
					return false;
				content.replace(hook, 3, "// ");
				return true;
			}

			if (modID != "AmyGalorePlus")
				return false;

			// Asked for the pictures of anybody else (like Rouge, if she's below), it has no name for them and doesn't ask the next mod either. So
			// those get drawn from any place in the ROM
			size_t position = content.find("function string MISC.GetCharSpritePrefix(u8 character)");
			if (position == std::string::npos)
				return false;
			const std::string CALL = "return MISC.GetCharSpritePrefix(character, ";
			const size_t end = content.find("\nfunction ", position);
			position = content.find(CALL, position);
			if (position == std::string::npos || position > end)
				return false;
			const size_t lineEnd = content.find_first_of("\r\n", position);
			if (lineEnd == std::string::npos || content.substr(position, lineEnd - position).find("//") != std::string::npos)
				return false;
			content.insert(lineEnd, " : base.MISC.GetCharSpritePrefix(character)");		// In the same line, so the numbers in error messages stay right
			content.insert(position + 7, "(character == CHARACTER_AMY || character == CHARACTER_AMY_TAILS) ? ");
			return true;
		}

		std::wstring writeScript(const std::string& script)
		{
			const std::wstring filename = Configuration::instance().mAppDataPath + L"3ds_modbridge.lemon";
			std::vector<uint8> existing;
			if (FTX::FileSystem->readFile(filename, existing) && existing.size() == script.size() && memcmp(existing.data(), script.data(), script.size()) == 0)
				return filename;
			return FTX::FileSystem->saveFile(filename, script.data(), script.size()) ? filename : std::wstring();
		}
	}
}

#endif
