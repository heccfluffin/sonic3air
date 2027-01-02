// Host test for the 3DS port's bottom screen, 3DS menu data, profile and background file writer.
// Runs the real 3DS code against a fake 3DS (fake3ds.cpp) and saves what the bottom screen shows as pictures.
// Usage: hosttest <scenario> <output folder>   (run.sh runs all scenarios, each in its own empty folder as the "SD card")

#include "fake/3ds.h"
#include "fake/oxygen/pch.h"
#include "fake3ds.h"

#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSOnline.h"
#include "oxygen/platform/3ds/N3DSGameBanana.h"
#include "oxygen/platform/3ds/N3DSModsElsewhere.h"
#include "oxygen/platform/3ds/N3DSExtraSlots.h"
#include "oxygen/platform/3ds/N3DSGhostSwap.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSModServer.h"
#include "oxygen/platform/3ds/N3DSNearby.h"
#include "oxygen/platform/3ds/N3DSPassersby.h"
#include "oxygen/platform/3ds/N3DSRingBank.h"
#include "oxygen/platform/3ds/N3DSHeists.h"
#include "oxygen/platform/3ds/N3DSGoldVault.h"
#include "oxygen/platform/3ds/N3DSGoalHunt.h"
#include "oxygen/platform/3ds/N3DSRaidCrew.h"
#include "oxygen/platform/3ds/N3DSRingRush.h"
#include "oxygen/platform/3ds/N3DSBadniks.h"
#include "oxygen/platform/3ds/N3DSFlickbook.h"
#include "oxygen/platform/3ds/N3DSFlickbookTexts.h"
#include "oxygen/platform/3ds/N3DSPet.h"
#include "oxygen/platform/3ds/N3DSPostcardSwap.h"
#include "oxygen/platform/3ds/N3DSQRCode.h"
#include "oxygen/platform/3ds/N3DSBugReport.h"
#include "oxygen/platform/3ds/N3DSCrashNote.h"
#include "oxygen/platform/3ds/N3DSLog.h"
#include "oxygen/platform/3ds/N3DSMelon.h"
#include "oxygen/platform/3ds/N3DSBoxing.h"
#include "oxygen/platform/3ds/N3DSQuiz.h"
#include "oxygen/platform/3ds/N3DSTaxForms.h"
#include <sstream>
#include "oxygen/platform/3ds/N3DSFlickbookItems.h"
#include "oxygen/platform/3ds/N3DSSongLayers.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"
#include "oxygen/platform/3ds/N3DSWawaRaps.h"
#include "oxygen/platform/3ds/N3DSSpyHats.h"
#include "oxygen/platform/3ds/N3DSSpyNet.h"
#include "oxygen/platform/3ds/N3DSZoneHunt.h"
#include "oxygen/platform/3ds/N3DSMachine.h"
#include "oxygen/platform/3ds/N3DSCapsules.h"
#include "oxygen/platform/3ds/N3DSProfile.h"
#include "oxygen/platform/3ds/N3DSRace.h"
#include "oxygen/platform/3ds/N3DSRaceTalk.h"
#include "oxygen/platform/3ds/N3DSMemoryPool.h"
#include "oxygen/platform/3ds/N3DSPackedPicture.h"
#include "oxygen/platform/3ds/N3DSModRemover.h"
#include "oxygen/platform/3ds/N3DSHttp.h"
#include "oxygen/platform/3ds/N3DSShop.h"
#include "oxygen/platform/3ds/N3DSUnlocks.h"
#include "oxygen/platform/3ds/N3DSUpdater.h"
#include "oxygen/platform/3ds/N3DSTeam.h"
#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/platform/3ds/N3DSEscapeMaps.h"
#include "../../../source/sonic3air/menu/N3DSEmotes.h"

#include <functional>
#include <random>
#include <csignal>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <zlib.h>
#include <sys/stat.h>
#include <thread>
#include <map>
#include <set>
#include <memory>
#include <unistd.h>
#include <arpa/inet.h>

using Request = n3ds::bottomscreen::Request;

namespace
{
	std::string gOut;
	int gFailures = 0;
	int gChecks = 0;

	static bool hasDownloadedFiles(const std::string& directory)
{
	return system(("ls " + directory + "gamebanana_download*.bin > /dev/null 2>&1").c_str()) == 0;
}

void check(bool condition, const std::string& what)
	{
		++gChecks;
		printf("  %s  %s\n", condition ? "ok  " : "FAIL", what.c_str());
		if (!condition)
			++gFailures;
	}

	struct Level { bool mSaveStatesAllowed = true; int mSlot = 1; bool mSlotHasState = true; } gLevel;

	// One frame of the game: what GameApp does on the 3DS each frame
	Request frame()
	{
		hidScanInput();
		const Request request = n3ds::bottomscreen::update(gLevel.mSaveStatesAllowed, gLevel.mSlot, gLevel.mSlotHasState);
		n3ds::filewriter::update();
		fake::advanceSeconds(1.0 / 60.0);
		return request;
	}

	void frames(int count)
	{
		for (int i = 0; i < count; ++i)
			frame();
	}

	void shot(const std::string& name)
	{
		fake::saveScreenshot(gOut + "/" + name + ".ppm");
		printf("  shot %s\n", name.c_str());
	}

	// Touch and release, a few frames each, like a quick tap; returns any request the bottom screen made
	Request tap(int x, int y)
	{
		Request result = Request::NONE;
		fake::setTouch(true, x, y);
		for (int i = 0; i < 3; ++i) { const Request r = frame(); if (r != Request::NONE) result = r; }
		fake::setTouch(false);
		for (int i = 0; i < 3; ++i) { const Request r = frame(); if (r != Request::NONE) result = r; }
		return result;
	}

	void ownAllThemes()
	{
		n3ds::shop::get().mOwnedThemes = (1u << n3ds::shop::_NUM_THEMES) - 1;
	}

	// --- Scenarios ---

	void clock24()
	{
		fake::setRegion(CFG_REGION_EUR);
		fake::setTime(2026, 11, 21, 9, 41);
		fake::setBattery(4, false);
		frames(5);
		shot("clock_24h_0941_battery4");
		fake::setTime(2026, 11, 21, 23, 59);
		fake::advanceSeconds(1.0);
		frames(40);
		shot("clock_24h_2359");
	}

	void clock12()
	{
		fake::setRegion(CFG_REGION_USA);
		fake::setTime(2026, 11, 21, 21, 5);
		fake::setBattery(1, true);
		frames(5);
		shot("clock_12h_0905pm_battery1_charging");
		fake::setTime(2026, 11, 21, 0, 7);
		fake::setBattery(0, false);
		fake::advanceSeconds(6.0);
		frames(40);
		shot("clock_12h_1207am_battery0");
		fake::setTime(2026, 11, 21, 12, 30);
		fake::setBattery(5, false);
		fake::advanceSeconds(6.0);
		frames(40);
		shot("clock_12h_1230pm_battery5");
		check(n3ds::profile::formatTime(20 * 60) == "8:00 PM" && n3ds::profile::formatTime(30) == "12:30 AM" && n3ds::profile::formatTime(12 * 60) == "12:00 PM",
			  "times shown as 8:00 PM / 12:30 AM / 12:00 PM on an American 3DS");
	}

	void idleRedraws()
	{
		// Ten minutes of playing without touching anything: the bottom screen should only be redrawn when the minute changes
		fake::setTime(2026, 11, 21, 15, 0);
		frames(5);
		const int before = fake::getSwapCount();
		const auto start = std::chrono::steady_clock::now();
		frames(60 * 60 * 10);
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		const int redraws = fake::getSwapCount() - before;
		check(redraws >= 9 && redraws <= 11, "10 minutes idle: " + std::to_string(redraws) + " bottom screen redraws (expected about 10, one per minute)");
		printf("  info  36000 frames of bottom screen updates took %.1f ms on this PC (%.2f us per frame)\n", ms, ms * 1000.0 / 36000);

		fake::setBattery(2, false);
		const int beforeBattery = fake::getSwapCount();
		frames(6 * 60);
		check(fake::getSwapCount() > beforeBattery, "battery change shows up within 6 seconds");
		shot("battery2_yellow");
	}

	void timeOfDay()
	{
		ownAllThemes();
		n3ds::shop::get().mSelectedTheme = n3ds::shop::THEME_AUTO;
		const struct { int mHour; int mMinute; const char* mName; int mExpected; } TIMES[] =
		{
			{ 7, 0, "0700_morning", n3ds::shop::THEME_AURORA },
			{ 12, 0, "1200_day", n3ds::shop::THEME_BLUE },
			{ 18, 0, "1800_evening", n3ds::shop::THEME_SUNSET },
			{ 23, 0, "2300_night", n3ds::shop::THEME_NIGHT },
			{ 3, 0, "0300_night", n3ds::shop::THEME_NIGHT },
		};
		bool first = true;
		for (const auto& t : TIMES)
		{
			fake::setTime(2026, 11, 21, t.mHour, t.mMinute);
			check(n3ds::shop::resolveTheme(n3ds::shop::THEME_AUTO) == t.mExpected, std::string("Time of Day at ") + t.mName + " picks theme " + std::to_string(t.mExpected));
			if (first)
			{
				frames(5);		// Starts with the theme for the time
				first = false;
			}
			fake::advanceSeconds(1.0);
			frames(40);
			shot(std::string("timeofday_") + t.mName);
		}

		// Switching by itself while playing: 16:59:50 -> 17:00
		fake::setTime(2026, 11, 21, 16, 59);
		fake::advanceSeconds(50);
		frames(40);
		shot("timeofday_1659_before_switch");
		frames(60 * 15);
		shot("timeofday_1700_after_switch");

		// Owning none of the extra themes: always Blue
		n3ds::shop::get().mOwnedThemes = (1u << n3ds::shop::THEME_BLUE);
		bool allBlue = true;
		for (int hour = 0; hour < 24; ++hour)
		{
			fake::setTime(2026, 11, 21, hour, 30);
			allBlue = allBlue && (n3ds::shop::resolveTheme(n3ds::shop::THEME_AUTO) == n3ds::shop::THEME_BLUE);
		}
		check(allBlue, "Time of Day without any bought themes stays Blue all day");

		// Only Sunset owned: used in the evening and at night
		n3ds::shop::get().mOwnedThemes = (1u << n3ds::shop::THEME_BLUE) | (1u << n3ds::shop::THEME_SUNSET);
		fake::setTime(2026, 11, 21, 23, 0);
		check(n3ds::shop::resolveTheme(n3ds::shop::THEME_AUTO) == n3ds::shop::THEME_SUNSET, "Time of Day with only Sunset owned uses it at night too");
		fake::setTime(2026, 11, 21, 7, 0);
		check(n3ds::shop::resolveTheme(n3ds::shop::THEME_AUTO) == n3ds::shop::THEME_BLUE, "... and Blue in the morning (Aurora not owned)");
	}

	void nightMode()
	{
		ownAllThemes();
		n3ds::shop::get().mSelectedTheme = n3ds::shop::THEME_SEA;
		fake::setTime(2026, 11, 21, 19, 59);
		frames(5);
		shot("nightmode_off_sea");
		check(fake::getTopScreenTint() == 0xffffff, "night mode off: the top screen has no tint");
		n3ds::shop::get().mNightMode = n3ds::shop::NIGHT_MODE_ALWAYS;
		frames(40);
		shot("nightmode_always_sea");
		check(fake::getTopScreenTint() != 0xffffff, "night mode on: the top screen gets the warm tint");

		n3ds::shop::get().mNightMode = n3ds::shop::NIGHT_MODE_AFTER_DARK;
		frames(40);
		check(!n3ds::shop::isNightModeActive(), "after dark: not active at 19:59");
		fake::advanceSeconds(61);
		frames(40);
		check(n3ds::shop::isNightModeActive(), "after dark: active at 20:00");
		check(fake::getTopScreenTint() != 0xffffff, "... with the warm tint on the top screen too");
		shot("nightmode_afterdark_2000_sea");
		fake::setTime(2026, 11, 21, 6, 0);
		check(!n3ds::shop::isNightModeActive(), "after dark: off again at 6:00");
		fake::setTime(2026, 11, 21, 5, 59);
		check(n3ds::shop::isNightModeActive(), "after dark: still on at 5:59");

		// Own times: a night owl, 22:30 to 7:00 (over midnight)
		n3ds::shop::get().mNightStart = 22 * 60 + 30;
		n3ds::shop::get().mNightEnd = 7 * 60;
		fake::setTime(2026, 11, 21, 22, 29);
		check(!n3ds::shop::isNightModeActive(), "own times 22:30 - 7:00: off at 22:29");
		fake::setTime(2026, 11, 21, 22, 30);
		check(n3ds::shop::isNightModeActive(), "own times 22:30 - 7:00: on at 22:30");
		fake::setTime(2026, 11, 21, 6, 59);
		check(n3ds::shop::isNightModeActive(), "own times 22:30 - 7:00: still on at 6:59");
		fake::setTime(2026, 11, 21, 7, 0);
		check(!n3ds::shop::isNightModeActive(), "own times 22:30 - 7:00: off at 7:00");

		// Not over midnight: 1:00 to 5:30
		n3ds::shop::get().mNightStart = 1 * 60;
		n3ds::shop::get().mNightEnd = 5 * 60 + 30;
		fake::setTime(2026, 11, 21, 0, 59);
		const bool before = n3ds::shop::isNightModeActive();
		fake::setTime(2026, 11, 21, 3, 0);
		const bool during = n3ds::shop::isNightModeActive();
		fake::setTime(2026, 11, 21, 5, 30);
		const bool after = n3ds::shop::isNightModeActive();
		check(!before && during && !after, "own times 1:00 - 5:30: off at 0:59, on at 3:00, off at 5:30");

		n3ds::shop::get().mNightStart = n3ds::shop::get().mNightEnd = 9 * 60;
		check(!n3ds::shop::isNightModeActive(), "start = end: never on (instead of always)");
	}

	// A page of the game on the bottom screen, like the Sonic Gear
	void gearPage()
	{
		struct TestPage : public n3ds::bottomscreen::Page
		{
			int mCalls = 0, mFull = 0, mDown = 0, mReleased = 0, mX = 0, mY = 0;
			virtual Area updatePage(const Touch& touch, uint32_t* canvas, bool everything) override
			{
				++mCalls;
				mFull += everything ? 1 : 0;
				mDown += touch.mDown ? 1 : 0;
				if (touch.mReleased)
				{
					++mReleased;
					mX = touch.mX;
					mY = touch.mY;
				}
				Area area;
				if (everything)
				{
					for (int k = 0; k < 320 * 240; ++k)
						canvas[k] = 0xff000000 | (uint32_t)((k % 320) * 255 / 319) | ((uint32_t)((k / 320) * 255 / 239) << 8);
					area.mWidth = 320;
					area.mHeight = 240;
				}
				return area;
			}
		} page;
		using n3ds::bottomscreen::GearLight;
		for (GearLight light : { GearLight::ON, GearLight::FRIENDS, GearLight::NEWS, GearLight::OFF })
		{
			n3ds::bottomscreen::setGearLight(light);
			frames(2);
			if (light != GearLight::NEWS)
				shot("gear_button_" + std::to_string((int)light));
		}
		check(n3ds::bottomscreen::showPage(&page) && n3ds::bottomscreen::isShowingPage(), "a page opens");
		frames(3);
		shot("page");
		tap(200, 100);
		check(page.mCalls >= 4 && page.mFull == 1 && page.mDown == 1 && page.mReleased == 1 && page.mX == 200 && page.mY == 100, "it's drawn completely once, and gets the taps, where they were");
		n3ds::bottomscreen::showPage(nullptr);
		const int calls = page.mCalls;
		frames(3);
		shot("page_closed");
		check(page.mCalls == calls && !n3ds::bottomscreen::isShowingPage() && tap(110, 15) == Request::OPEN_GEAR, "back to the controls");
	}

	void taps()
	{
		fake::setTime(2026, 11, 21, 14, 20);
		frames(5);

		// Tap everywhere (every 8 pixels) and see where the profiler opens
		int openedInside = 0, openedOutside = 0, requests = 0, gearInside = 0, gearOutside = 0;
		std::string outsidePoints;
		gLevel.mSaveStatesAllowed = false;		// So SAVE / LOAD don't start anything
		for (int y = 1; y < 240; y += 8)
		{
			for (int x = 1; x < 320; x += 8)
			{
				const Request tapped = tap(x, y);
				if (tapped == Request::OPEN_GEAR)
					((x < 130 && y < 36) ? gearInside : gearOutside)++;
				else if (tapped != Request::NONE)
					++requests;
				if (n3ds::bottomscreen::isShowingStats())
				{
					const bool inside = (x >= 252 && x < 318 && y >= 2 && y < 32);
					(inside ? openedInside : openedOutside)++;
					if (!inside)
						outsidePoints += " (" + std::to_string(x) + "," + std::to_string(y) + ")";
					tap(160, 120);		// Back to the controls
					check(!n3ds::bottomscreen::isShowingStats(), "tapping again closes the statistics") ;
				}
			}
		}
		check(openedInside > 0, "STATS button opens the statistics (" + std::to_string(openedInside) + " tap points)");
		check(openedOutside == 0, "no tap outside the STATS button opens them" + (outsidePoints.empty() ? std::string() : (": " + outsidePoints)));
		check(gearInside > 0 && gearOutside == 0, "tapping the title opens the Sonic Gear, nothing else does");
		check(requests == 0, "outside of levels, no tap starts a save or load");
		gearPage();

		// In a level: SAVE and LOAD
		gLevel.mSaveStatesAllowed = true;
		gLevel.mSlotHasState = false;
		frames(5);
		shot("level_slot1_no_state");
		fake::setTouch(true, 260, 70);
		frames(3);
		shot("save_pressed");
		fake::setTouch(false);
		Request request = frame();
		shot("saving");
		if (request == Request::NONE)
			request = frame();
		check(request == Request::SAVE_STATE, "tapping SAVE asks for a save state (after showing 'Saving...')");
		n3ds::bottomscreen::showResult(n3ds::bottomscreen::Result::SAVED);
		gLevel.mSlotHasState = true;
		frames(5);
		shot("state_saved");
		frames(60 * 3);
		shot("level_slot1_has_state");
		check(tap(260, 150) == Request::LOAD_STATE, "tapping LOAD asks to load the state");

		// Screenshot (L + R): its message on the bottom screen
		n3ds::bottomscreen::showResult(n3ds::bottomscreen::Result::SCREENSHOT_SAVED);
		frames(5);
		shot("screenshot_saved");

		// Sliding off a button cancels
		fake::setTouch(true, 260, 70);
		frames(3);
		fake::setTouch(true, 100, 70);
		frames(3);
		fake::setTouch(false);
		const Request slid = frame();
		check(slid == Request::NONE && frame() == Request::NONE, "sliding off SAVE before letting go does nothing");
	}

	void greeting()
	{
		const struct { int mHour; const char* mExpected; } TIMES[] =
		{
			{ 4, "Playing late, Tester? Don't forget to rest!" },
			{ 5, "Good morning, Tester!" },
			{ 11, "Good morning, Tester!" },
			{ 12, "Good afternoon, Tester!" },
			{ 17, "Good evening, Tester!" },
			{ 21, "Good evening, Tester!" },
			{ 22, "Playing late, Tester? Don't forget to rest!" },
		};
		for (const auto& t : TIMES)
		{
			fake::setTime(2026, 11, 21, t.mHour, 15);
			const std::string greeting = n3ds::profile::getGreeting();
			check(greeting == t.mExpected, std::to_string(t.mHour) + ":15 -> \"" + greeting + "\"");
		}
	}

	void greetingBirthday()
	{
		fake::setBirthday(11, 21);
		fake::setTime(2026, 11, 21, 15, 0);
		check(n3ds::profile::getGreeting() == "Happy birthday, Tester!", "on the birthday: \"" + n3ds::profile::getGreeting() + "\"");
		fake::setTime(2026, 11, 22, 15, 0);
		check(n3ds::profile::getGreeting() == "Good afternoon, Tester!", "the day after: \"" + n3ds::profile::getGreeting() + "\"");
	}

	void greetingUnusualName()
	{
		fake::setNickname(u"Zoë");		// "Zoë": the game's fonts can't show the "ë"
		fake::setTime(2026, 11, 21, 9, 0);
		check(n3ds::profile::getGreeting() == "Good morning!", "name the fonts can't show is left out: \"" + n3ds::profile::getGreeting() + "\"");
	}

	std::string readFile(const std::string& path);

	void nickname()
	{
		using namespace n3ds::profile;
		const std::string path = "sdmc:/3ds/sonic3air/savedata/3ds_profile.txt";
		check(getNickname() == "Tester" && !hasCustomNickname(), "without a nickname: the console's name");
		setCustomNickname("  Blue Blur  ");
		n3ds::filewriter::waitUntilDone();
		check(getNickname() == "Blue Blur" && hasCustomNickname() && readFile(path) == "nickname=Blue Blur\n", "a nickname is used and saved, without spaces around it");
		setCustomNickname("Much Too Long A Name");
		check(getNickname() == "Much Too Lon", "a long one is cut (\"" + getNickname() + "\")");
		setCustomNickname("Zo\xc3\xab\n");
		check(getNickname() == "Zo", "characters the fonts don't have are left out");
		setCustomNickname("\xe3\x82\xbd");
		check(getNickname() == "Tester" && !hasCustomNickname(), "with nothing left, it's the console's name again");
		setCustomNickname("Miles=Tails");
		n3ds::filewriter::waitUntilDone();
	}

	void nicknameReload()
	{
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_profile.txt") << "nickname=Miles=Tails\n";
		check(n3ds::profile::getNickname() == "Miles=Tails", "the nickname is still there after a restart");
		n3ds::profile::setCustomNickname("");
		n3ds::filewriter::waitUntilDone();
		check(n3ds::profile::getNickname() == "Tester", "empty goes back to the console's name");
	}

	std::string readFile(const std::string& path)
	{
		std::ifstream file(path, std::ios::binary);
		return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	}

	// A photo like those N3DSScreenshot.cpp saves: 400x480, RGB, no filters, in several pieces
	std::vector<uint8_t> makePhoto(int shade)
	{
		std::vector<uint8_t> raw;
		for (int y = 0; y < 480; ++y)
		{
			raw.push_back(0);
			for (int x = 0; x < 400; ++x)
				raw.insert(raw.end(), { (uint8_t)(x / 4 * 2), (uint8_t)(y / 4 * 2), (uint8_t)shade });
		}
		uLongf size = compressBound((uLong)raw.size());
		std::vector<uint8_t> packed(size);
		compress2(packed.data(), &size, raw.data(), (uLong)raw.size(), 6);
		packed.resize(size);

		std::vector<uint8_t> png = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
		const auto add32 = [&](size_t value) { for (int k = 24; k >= 0; k -= 8) png.push_back((uint8_t)(value >> k)); };
		const auto addChunk = [&](const char* type, const std::vector<uint8_t>& data)
		{
			add32(data.size());
			const size_t start = png.size();
			png.insert(png.end(), type, type + 4);
			png.insert(png.end(), data.begin(), data.end());
			add32(crc32(0, &png[start], (uInt)(png.size() - start)));
		};
		addChunk("IHDR", { 0, 0, 1, 0x90, 0, 0, 1, 0xe0, 8, 2, 0, 0, 0 });
		for (size_t k = 0; k < packed.size(); k += 777)
			addChunk("IDAT", std::vector<uint8_t>(packed.begin() + k, packed.begin() + std::min(k + 777, packed.size())));
		addChunk("IEND", {});
		return png;
	}

	void bugReport()
	{
		using namespace n3ds::bugreport;
		const auto finish = []()
		{
			for (int k = 0; k < 2000 && (n3ds::filewriter::isBusy() || getState() == State::PACKING || getState() == State::SENDING); ++k)
			{
				n3ds::filewriter::update();
				n3ds::bugreport::update(true);
				svcSleepThread(5 * 1000 * 1000);
			}
			n3ds::filewriter::update();
			n3ds::bugreport::update(true);
			n3ds::filewriter::waitUntilDone();
			n3ds::filewriter::update();
		};
		const auto writeFile = [](const std::string& path, const std::vector<uint8_t>& data) { n3ds::filewriter::writeFile(path, std::vector<uint8_t>(data)); };
		const auto readFile = [](const std::string& path)
		{
			std::ifstream stream(path, std::ios::binary);
			return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
		};
		const auto toText = [](const Data& data) { return std::string(data.begin(), data.end()); };

		// The file itself
		Data file = makeFile();
		addChunk(file, "TEXT", "Sonic fell off", 14);
		addChunk(file, "LOG", "abc", 3);
		addChunk(file, "CLIP", nullptr, 0);
		Data data;
		check(getChunk(file, "TEXT", data) && toText(data) == "Sonic fell off" && getChunk(file, "LOG", data) && toText(data) == "abc" && getChunk(file, "CLIP", data) && data.empty() && !getChunk(file, "SHOT", data), "what goes into a report's file comes out again");
		file.resize(file.size() - 9);
		check(!getChunk(file, "CLIP", data) && !getChunk(Data(), "TEXT", data), "a damaged one doesn't do any harm");

		// Nothing about friends leaves the 3DS
		const std::string log = "Application version: 26.03.28.0\r\nMods over Wi-Fi: open at http://192.168.178.34:8080/\r\nFriends: Mia is nearby\r\nOnline: code ABCD-EF1H-JKMN\r\nheap 17.3, 1.2.3, 2027-01-02 12:00:00\r\nMiami, no end";
		const std::string cleaned = cleanLog(log, { "Mia", "", "x" });
		check(cleaned == "Application version: 26.03.28.0\r\nMods over Wi-Fi: open at http://(address):8080/\r\nFriends: (friend) is nearby\r\nOnline: code (code)\r\nheap 17.3, 1.2.3, 2027-01-02 12:00:00\r\n(friend)mi, no end", "the log goes without friends' names, addresses and codes");

		// A crash file as Luma3DS writes it: where it happened, and only those numbers on the stack that are places in the program
		const auto makeDump = [](uint64_t titleId)
		{
			std::vector<uint32_t> words = { 0xdeadc0de, 0xdeadcafe, 0x10003, 11, 3, 0, 0x5c, 8, 16, 16 };
			words[5] = (uint32_t)(40 + 0x5c + 8 + 16 + 16);
			for (uint32_t k = 0; k < 0x5c / 4; ++k)
				words.push_back(k == 15 ? 0x200dac : k);
			words.insert(words.end(), { 1, 2, 0x204414, 7, 0x8fe500, 0x300000, 0x49413353, 0x52 });
			Data dump((const uint8_t*)words.data(), (const uint8_t*)(words.data() + words.size()));
			dump.insert(dump.end(), (const uint8_t*)&titleId, (const uint8_t*)&titleId + 8);
			return dump;
		};
		const Data dump = makeDump(0x4000005a3a100ull);
		const std::string crash = n3ds::crashnote::describe(dump, 0x4000005a3a100ull, 0x100000, 0x700000);
		check(crash.find("data abort") == 0 && crash.find("pc=00200dac") != std::string::npos && crash.find("stack: 204414 300000\n") != std::string::npos, "a crash file turns into a few lines for the report");
		check(n3ds::crashnote::describe(dump, 1, 0x100000, 0x700000).empty() && n3ds::crashnote::describe(Data(dump.begin(), dump.end() - 1), 0x4000005a3a100ull, 0x100000, 0x700000).empty() && n3ds::crashnote::describe(Data(), 1, 0, 1).empty(), "another program's or a damaged one doesn't");

		// Recording: a moving pattern, more of it than fits
		setDescriber([]() { return std::string("build=b179\nzone and act=0100\n"); });
		std::vector<uint32_t> picture(408 * 240);
		const auto paint = [&](int time)
		{
			for (int y = 0; y < 240; ++y)
			{
				for (int x = 0; x < 408; ++x)
					picture[(size_t)(y * 408 + x)] = 0xff000000 | (uint32_t)((x + time * 2) & 0xff) | (uint32_t)((y * 2 & 0xff) << 8) | (uint32_t)((time * 3 & 0xff) << 16);
			}
		};
		const int STEPS = 130;
		for (int time = 0; time < STEPS; ++time)
		{
			paint(time);
			for (int k = 0; k < 6; ++k)
			{
				onPresent(picture.data(), 400, 240, 408 * 4);
				svcSleepThread(1000 * 1000);
			}
		}
		const std::string PHOTOS = n3ds::screenshot::FOLDER;
		for (int k = 1; k <= 5; ++k)
		{
			writeFile(PHOTOS + "s3air_2027-01-0" + std::to_string(k) + "_12-00.png", makePhoto(0));
			writeFile(PHOTOS + "s3air_2027-01-0" + std::to_string(k) + "_12-00_both.png", makePhoto(k * 20));
		}
		finish();
		onPhotoSaved(PHOTOS + "s3air_2027-01-05_12-00.png");
		finish();
		const std::string MOMENT = std::string(FOLDER) + "s3air_2027-01-05_12-00.moment";
		const Data moment = readFile(MOMENT);
		Data clip;
		const bool hasClip = getChunk(moment, "CLIP", clip);
		check(getChunk(moment, "INFO", data) && toText(data) == "build=b179\nzone and act=0100\n" && hasClip, "a photo gets its moment: where it was, and the clip (" + std::to_string(clip.size() / 1024) + " KB)");

		const size_t count = (clip.size() > 6) ? (size_t)(clip[4] | clip[5] << 8) : 0;
		const size_t FRAME = 200 * 120;
		std::vector<uint16_t> pixels(FRAME * count);
		uLongf size = (uLongf)(pixels.size() * 2);
		const bool unpacked = (count > 0 && uncompress((Bytef*)pixels.data(), &size, &clip[6 + count * 2], (uLong)(clip.size() - 6 - count * 2)) == Z_OK && size == pixels.size() * 2);
		bool same = unpacked;
		for (size_t k = 0; k < count && same; ++k)
		{
			const int time = STEPS - (int)count + (int)k;
			for (size_t i = 0; i < FRAME && same; ++i)
			{
				if (k > 0)
					pixels[k * FRAME + i] ^= pixels[(k - 1) * FRAME + i];
				const int x = (int)(i % 200) * 2;
				const int y = (int)(i / 200) * 2;
				same = (pixels[k * FRAME + i] == ((((x + time * 2) & 0xff) >> 3) << 11 | ((y * 2 & 0xff) >> 2) << 5 | (time * 3 & 0xff) >> 3));
			}
		}
		check(count == 99 && same, "the clip has the last " + std::to_string(count) + " pictures, in the right order and colors");
		check(getClipMilliseconds(clip) >= 99 * 5 && getClipMilliseconds(clip) < 99 * 40, "... and how long each was there (" + std::to_string(getClipMilliseconds(clip)) + " ms)");

		for (int k = 1; k <= 4; ++k)
		{
			onPhotoSaved(PHOTOS + "s3air_2027-01-0" + std::to_string(k) + "_12-00.png");
			finish();
		}
		check(readFile(std::string(FOLDER) + "s3air_2027-01-01_12-00.moment").empty() && readFile(std::string(FOLDER) + "s3air_2027-01-02_12-00.moment").empty() && !readFile(MOMENT).empty(), "only the newest clips stay on the SD card");

		// The page
		openPage();
		finish();
		const Page& page = getPage();
		check(page.mIsReady && page.mPhotos.size() == 5 && page.mPhotos[0] == "s3air_2027-01-05_12-00_both.png" && page.mNumWaiting == 0 && page.mClipMilliseconds == getClipMilliseconds(clip), "the page shows the newest photo first, and that it has a clip");
		const auto isRight = [&](int shade) { return page.mSmall.mWidth == 100 && page.mSmall.mHeight == 120 && page.mSmall.mPixels[100 * 30 + 50] == (uint32_t)(100 << 16 | 60 << 8 | shade); };
		check(isRight(100), "... small, with the right colors");
		choose(1);
		choose(2);
		finish();
		check(page.mIndex == 2 && isRight(60) && page.mClipMilliseconds == 0, "older ones can be chosen, also quickly");
		choose(99);
		finish();
		check(page.mIndex == 5 && page.mSmall.mWidth == 0, "... or none at all");
		choose(0);
		finish();

		// Sending. Nobody's at that address, so it's kept
		writeFile(n3ds::log::getFilePath(), std::vector<uint8_t>(log.begin(), log.end()));
		finish();
		Wishes wishes;
		wishes.mText = "Sonic fell through the floor";
		wishes.mNames = { "Mia" };
		setServer("http://127.0.0.1:9");
		check(send(wishes) && !send(wishes), "a report gets sent, but only one at a time");
		finish();
		check(getState() == State::FAILED && !getMessage().empty() && getPage().mNumWaiting == 1, "without a connection it's kept: \"" + getMessage() + "\"");
		check(readFile(MOMENT).empty() && getPage().mClipMilliseconds == 0, "... and the clip is only in there now");
		std::string path;
		for (const auto& entry : std::filesystem::directory_iterator(FOLDER))
		{
			if (entry.path().extension() == ".s3r")
				path = entry.path().string();
		}
		const Data report = readFile(path);
		const bool hasText = getChunk(report, "TEXT", data) && toText(data) == wishes.mText;
		const bool hasInfo = getChunk(report, "INFO", data) && toText(data).find("zone and act=0100") != std::string::npos && toText(data).find("photo=s3air_2027-01-05_12-00_both.png") != std::string::npos;
		const bool hasLog = getChunk(report, "LOG", data) && toText(data) == cleanLog(log, { "Mia" });
		const bool hasPhoto = getChunk(report, "SHOT", data) && data == makePhoto(100);
		check(hasText && hasInfo && hasLog && hasPhoto && getChunk(report, "CLIP", data) && data == clip, "everything is in it: text, place, log, photo and clip (" + std::to_string(report.size() / 1024) + " KB)");

		// A phone can fetch it from the page with the photos, and nothing else
		check(n3ds::modserver::startPhotos(PHOTOS, inet_addr("127.0.0.1")), "the page for the phone starts");
		for (int k = 0; k < 200 && n3ds::modserver::getStatus().mState != n3ds::modserver::Status::State::READY; ++k)
			svcSleepThread(10 * 1000 * 1000);
		const std::string address = n3ds::modserver::getStatus().mAddress;
		const std::string fileName = std::filesystem::path(path).filename().string();
		std::string answer;
		n3ds::http::get(address + "reports", answer, nullptr);
		check(answer == "[\"" + fileName + "\"]", "... and lists the one that waits: " + answer);
		answer.clear();
		n3ds::http::get(address + "report/" + fileName, answer, nullptr, 4 * 1024 * 1024);
		check(answer == toText(report), "... which comes out the same");
		bool isSafe = true;
		for (const char* name : { "", "report_x.s3r", "../savedata/logfile.txt", "%2e%2e/savedata/logfile.txt", "s3air_2027-01-05_12-00.moment" })
		{
			answer.clear();
			isSafe &= (n3ds::http::get(address + "report/" + name, answer, nullptr).mStatusCode == 404);
		}
		check(isSafe, "... but no other files");
		n3ds::modserver::stop();

		// With a server (see online/README.md): N3DS_TEST_REPORTS is its address
		if (const char* server = getenv("N3DS_TEST_REPORTS"))
		{
			setServer(server);
			sendWaiting();
			finish();
			check(getState() == State::SENT && getPage().mNumWaiting == 0 && readFile(path).empty(), "the next time it gets through, and it's gone from the SD card: \"" + getMessage() + "\"");
			check(isAskingAboutPhoto(), "... and asks whether the photo may go, too");
			answerAboutPhoto(true);
			finish();
			check(!isAskingAboutPhoto() && getPage().mPhotos.size() == 4 && readFile(PHOTOS + "s3air_2027-01-05_12-00_both.png").empty() && readFile(PHOTOS + "s3air_2027-01-05_12-00.png").empty() && !readFile(PHOTOS + "s3air_2027-01-04_12-00.png").empty(), "... both of its pictures, and no others");
		}
		closePage();
		check(getState() == State::IDLE, "closing the page ends it");
		stop();
	}

	void fileWriter()
	{
		fake::setSDCardDelay(1500);		// Like the slow SD card seen in the log: 1.5 s per write
		const std::string path = "sdmc:/3ds/sonic3air/savedata/test_save.bin";

		auto start = std::chrono::steady_clock::now();
		bool firstDone = false;
		n3ds::filewriter::writeFile(path, std::vector<uint8_t>(100 * 1024, 'A'), [&](bool success, uint32_t) { firstDone = success; });
		double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		check(ms < 50, "queuing a 100 KB write returns right away (" + std::to_string((int)ms) + " ms) while the SD card takes 1.5 s");
		check(n3ds::filewriter::isBusy(), "... and the writer is busy in the background");

		// While the first write is running: two more of another file, the second replaces the first
		svcSleepThread(100 * 1000 * 1000);
		int secondCallbacks = 0, thirdCallbacks = 0;
		const std::string path2 = "sdmc:/3ds/sonic3air/savedata/other.txt";
		n3ds::filewriter::writeFile(path2, std::vector<uint8_t>{ 'o', 'l', 'd' }, [&](bool, uint32_t) { ++secondCallbacks; });
		n3ds::filewriter::writeFile(path2, std::vector<uint8_t>{ 'n', 'e', 'w' }, [&](bool, uint32_t) { ++thirdCallbacks; });

		// The game keeps running at 60 fps meanwhile
		start = std::chrono::steady_clock::now();
		int framesRun = 0;
		while (n3ds::filewriter::isBusy() && framesRun < 600)
		{
			n3ds::filewriter::update();
			svcSleepThread(16 * 1000 * 1000);
			++framesRun;
		}
		ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		printf("  info  game ran %d frames during %.0f ms of background writing\n", framesRun, ms);
		n3ds::filewriter::waitUntilDone();
		check(firstDone, "first write finished successfully");
		check(readFile(path).size() == 100 * 1024, "first file has all 100 KB");
		check(readFile(path2) == "new", "replaced write: the file has the newest content ('" + readFile(path2) + "')");
		check(secondCallbacks == 0 && thirdCallbacks == 1, "only the newest write reports back (" + std::to_string(secondCallbacks) + " / " + std::to_string(thirdCallbacks) + ")");
		bool slowLogged = false;
		for (const std::string& line : fake::getLog())
			slowLogged = slowLogged || (line.find("slow SD card") != std::string::npos);
		check(slowLogged, "the slow write is noted in the log");

		// A background job queued after a write sees the written file (they run in order)
		fake::setSDCardDelay(300);
		n3ds::filewriter::writeFile(path2, std::vector<uint8_t>{ 'l', 'a', 't', 'e', 's', 't' });
		auto seen = std::make_shared<std::string>();
		bool jobDone = false;
		start = std::chrono::steady_clock::now();
		n3ds::filewriter::runInBackground("reading back", [seen, path2]() { *seen = readFile(path2); }, [&jobDone]() { jobDone = true; });
		ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		check(ms < 50, "queuing a background job returns right away (" + std::to_string((int)ms) + " ms)");
		std::this_thread::sleep_for(std::chrono::milliseconds(100));		// Time enough to overtake the write, if it could
		n3ds::filewriter::waitUntilDone();
		check(jobDone && *seen == "latest", "a background read after a write sees the new content ('" + *seen + "'), and reports back on the main thread");

		// Missing folders get created
		fake::setSDCardDelay(0);
		n3ds::filewriter::writeFile("sdmc:/3ds/sonic3air/new/folder/file.txt", std::vector<uint8_t>{ 'h', 'i' });
		n3ds::filewriter::waitUntilDone();
		check(readFile("sdmc:/3ds/sonic3air/new/folder/file.txt") == "hi", "writing into missing folders creates them");

		// The same content again isn't written again (the file is removed in between, so a write would bring it back)
		{
			std::vector<uint8_t> same = { 's', 'a', 'm', 'e' };
			n3ds::filewriter::writeFileIfOnSDCard(L"sdmc:/3ds/sonic3air/same.txt", same);
			n3ds::filewriter::waitUntilDone();
			std::remove("sdmc:/3ds/sonic3air/same.txt");
			std::vector<uint8_t> again = { 's', 'a', 'm', 'e' };
			n3ds::filewriter::writeFileIfOnSDCard(L"sdmc:/3ds/sonic3air/same.txt", again);
			n3ds::filewriter::waitUntilDone();
			check(readFile("sdmc:/3ds/sonic3air/same.txt").empty(), "unchanged content: not written again");
			std::vector<uint8_t> changed = { 'n', 'e', 'w' };
			n3ds::filewriter::writeFileIfOnSDCard(L"sdmc:/3ds/sonic3air/same.txt", changed);
			n3ds::filewriter::waitUntilDone();
			check(readFile("sdmc:/3ds/sonic3air/same.txt") == "new", "changed content: written");
		}

		// A bigger file like the settings: read first, and only what's different gets written
		{
			const std::string settings = "sdmc:/3ds/sonic3air/bigger.txt";
			std::vector<uint8_t> content(5000, 'x');
			std::ofstream(settings, std::ios::binary) << std::string(content.begin(), content.end());
			const auto write = [&]()
			{
				const int before = fake::getWriteCalls();
				n3ds::filewriter::writeFile(settings, std::vector<uint8_t>(content));
				n3ds::filewriter::waitUntilDone();
				check(readFile(settings) == std::string(content.begin(), content.end()), "  the file has the right content");
				return fake::getWriteCalls() - before;
			};
			struct stat before, after;
			stat(settings.c_str(), &before);
			check(write() == 0, "the same content as on the SD card since the last session: nothing written");
			content[1500] = 'y';
			content[1535] = 'z';
			check(write() == 1, "a change in one sector: just that one");
			content[4999] = '!';
			check(write() == 1, "also in the last one, which isn't full");
			stat(settings.c_str(), &after);
			check(before.st_ino == after.st_ino && after.st_size == 5000, "... in place");
			content[511] = 'a';
			content[512] = 'b';
			write();
			stat(settings.c_str(), &before);
			check(before.st_ino != after.st_ino && !std::ifstream(settings + ".new"), "changes in two sectors: the safe way, with a new file");
			content.push_back('+');
			write();
			content.resize(3000);
			write();
			check(readFile(settings).size() == 3000, "and a different size, too");
			n3ds::filewriter::writeFile(settings, std::vector<uint8_t>{ 'h', 'u', 'r', 'r', 'y' });
			n3ds::filewriter::hurry();
			svcSleepThread(200 * 1000 * 1000);
			check(!n3ds::filewriter::isBusy() && readFile(settings) == "hurry", "in a hurry, it doesn't wait for a second");
		}

		// Quick changes to a small file (like options changed one after the other): one write a second later, with the newest
		// content - and written over in place, no temporary file
		{
			std::vector<uint8_t> first = { '1' };
			n3ds::filewriter::writeFileIfOnSDCard(L"sdmc:/3ds/sonic3air/quick.txt", first);
			n3ds::filewriter::waitUntilDone();
			const int callsBefore = fake::getWriteCalls();
			for (char c : std::string("2345"))
			{
				std::vector<uint8_t> next = { (uint8_t)c, (uint8_t)c };
				n3ds::filewriter::writeFileIfOnSDCard(L"sdmc:/3ds/sonic3air/quick.txt", next);
				std::this_thread::sleep_for(std::chrono::milliseconds(150));
			}
			check(readFile("sdmc:/3ds/sonic3air/quick.txt") == "1", "quick changes to a small file wait a moment before being written");
			for (int k = 0; k < 40 && fake::getWriteCalls() == callsBefore; ++k)
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
			check(fake::getWriteCalls() - callsBefore == 1 && readFile("sdmc:/3ds/sonic3air/quick.txt") == "55",
				  "... then they're one write, with the newest content (" + std::to_string(fake::getWriteCalls() - callsBefore) + " write, '" + readFile("sdmc:/3ds/sonic3air/quick.txt") + "')");
			struct stat quickInfo;
			check(stat("sdmc:/3ds/sonic3air/quick.txt.new", &quickInfo) != 0, "... written over in place (it was there already)");
		}

		// Written under another name first, then put in place; interrupted writes get sorted out at the next start
		struct stat info;
		check(stat("sdmc:/3ds/sonic3air/new/folder/file.txt.new", &info) != 0, "no temporary file left behind after writing");
		std::ofstream("sdmc:/3ds/sonic3air/new/folder/file.txt.new") << "half";		// Cut off while writing: the old file is still there
		std::ofstream("sdmc:/3ds/sonic3air/new/folder/other.txt.new") << "complete";	// Cut off after removing the old file
		n3ds::filewriter::recoverInterruptedWrites("sdmc:/3ds/sonic3air/new/folder/");
		check(readFile("sdmc:/3ds/sonic3air/new/folder/file.txt") == "hi" && stat("sdmc:/3ds/sonic3air/new/folder/file.txt.new", &info) != 0,
			  "an unfinished write next to its file gets discarded, the old file stays");
		check(readFile("sdmc:/3ds/sonic3air/new/folder/other.txt") == "complete" && stat("sdmc:/3ds/sonic3air/new/folder/other.txt.new", &info) != 0,
			  "a finished write whose old file was already removed takes its place");

		// The 3DS menu file
		n3ds::shop::get().mNightMode = n3ds::shop::NIGHT_MODE_AFTER_DARK;
		n3ds::shop::get().mSelectedTheme = n3ds::shop::THEME_AUTO;
		n3ds::shop::save();
		n3ds::filewriter::waitUntilDone();
		const std::string shopFile = readFile("sdmc:/3ds/sonic3air/savedata/3ds_shop.txt");
		check(shopFile.find("theme=101\n") != std::string::npos && shopFile.find("night_mode=1\n") != std::string::npos, "3DS menu choices are saved (theme=101, night_mode=1)");
		check(shopFile.find("night_start=1200\n") != std::string::npos && shopFile.find("night_end=360\n") != std::string::npos, "night times are saved too (defaults 20:00 / 6:00)");
	}

	void shopReload()
	{
		// Reading back what "fileWriter" saved: Time of Day and night mode survive a restart
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_shop.txt") << "owned_themes=1\ntheme=101\nowns_shield=0\nshield=0\nshow_menu=1\nnight_mode=2\nnight_start=1350\nnight_end=420\n";
		check(n3ds::shop::get().mSelectedTheme == n3ds::shop::THEME_AUTO, "Time of Day is kept after a restart");
		check(!n3ds::shop::hasStartingShield() && n3ds::shop::get().mShieldUses == 0, "nobody has a starting shield without buying one");
		check(n3ds::shop::get().mNightMode == n3ds::shop::NIGHT_MODE_ALWAYS, "night mode is kept after a restart");
		check(n3ds::shop::get().mNightStart == 22 * 60 + 30 && n3ds::shop::get().mNightEnd == 7 * 60, "own night times are kept after a restart");
		check(n3ds::profile::formatTime(22 * 60 + 30) == "22:30", "times shown as 22:30 on a European 3DS");
	}

	void shopShields()
	{
		// Whoever bought the shield when it lasted forever doesn't lose out
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_shop.txt") << "owned_themes=1\ntheme=0\nowns_shield=1\nshield=2\nshow_menu=1\n";
		n3ds::shop::Data& shop = n3ds::shop::get();
		check(shop.mShieldUses == n3ds::shop::EARLY_SHIELD_USES && shop.mSelectedShield == n3ds::shop::SHIELD_FIRE, "an old starting shield turns into " + std::to_string(shop.mShieldUses) + " of them, still the same kind");
		check(n3ds::shop::hasStartingShield(), "... and it's still switched on");
		shop.mShieldUses = 1;
		n3ds::shop::save();
		n3ds::filewriter::waitUntilDone();
		check(readFile("sdmc:/3ds/sonic3air/savedata/3ds_shop.txt").find("shield_uses=1\n") != std::string::npos, "how many are left is saved");
		shop.mShieldUses = 0;
		check(!n3ds::shop::hasStartingShield(), "without any left there's no starting shield");
	}

	void writeJournal(const std::string& text)
	{
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_journal.txt") << text;
	}

	void postcards()
	{
		// A journal from before postcards: 3 cards completed, and the 7th stamp of the 4th card due today
		fake::setTime(2026, 11, 21, 21, 0);
		writeJournal("started=20261001\nlast_day=20261120\ndays_played=27\nstamps=6\ncards_completed=3\nplay_seconds=36000\n");
		const n3ds::journal::Data& journal = n3ds::journal::get();
		check(journal.mPostcards.size() == 3, "3 cards completed before there were postcards: 3 postcards arrive (" + std::to_string(journal.mPostcards.size()) + ")");
		check(n3ds::journal::takeNewPostcardNotice(), "... with the notice for the 3DS menu");
		bool distinct = true;
		for (size_t i = 0; i < journal.mPostcards.size(); ++i)
			for (size_t k = 0; k < i; ++k)
				distinct = distinct && (journal.mPostcards[i].mFunny >= 0 || journal.mPostcards[k].mFunny >= 0 || journal.mPostcards[i].mZone != journal.mPostcards[k].mZone);
		check(distinct, "... the zone ones each from a different zone");

		for (int i = 0; i < 4 * 60; ++i)
		{
			frame();
			n3ds::journal::update();
		}
		check(journal.mStamps == 7 && journal.mCardsCompleted == 4, "today's stamp completes the 4th card");
		check(journal.mPostcards.size() == 4 && journal.mPostcards.back().mDate == 20261121, "... and its postcard arrives, dated today");
		n3ds::filewriter::waitUntilDone();
		check(readFile("sdmc:/3ds/sonic3air/savedata/3ds_journal.txt").find("stamps=7") == std::string::npos,
			  "the stamp isn't written right away (a slow SD card froze the title screen while it was)");
		for (int i = 0; i < 15 * 60; ++i)
		{
			frame();
			n3ds::journal::update();
		}
		n3ds::filewriter::waitUntilDone();
		check(readFile("sdmc:/3ds/sonic3air/savedata/3ds_journal.txt").find("stamps=7") != std::string::npos, "... but 15 seconds later");
		frames(60);
		shot("badges_4_cards_24h");

		n3ds::journal::save();
		n3ds::filewriter::waitUntilDone();
		const std::string saved = readFile("sdmc:/3ds/sonic3air/savedata/3ds_journal.txt");
		size_t lines = 0;
		for (size_t pos = saved.find("\npostcard="); pos != std::string::npos; pos = saved.find("\npostcard=", pos + 1))
			++lines;
		check(lines == 4, "the postcards are saved in the journal file (" + std::to_string(lines) + " lines)");
		check(saved.find("postcard=" + journal.mPostcards.back().getSpriteName() + " 20261121\n") != std::string::npos, "... like \"postcard=" + journal.mPostcards.back().getSpriteName() + " 20261121\"");
	}

	void rewards()
	{
		// A journal from before vouchers and bonus boxes: the latest of its 3 cards gives one of each, as a welcome
		fake::setTime(2026, 11, 21, 21, 0);
		writeJournal("started=20261001\nlast_day=20261120\ndays_played=27\nstamps=6\ncards_completed=3\nplay_seconds=36000\n"
					 "postcard=zone01_act1a 20261008\npostcard=zone02_act1a 20261015\npostcard=funny_decoys 20261022\n");
		const n3ds::journal::Data& journal = n3ds::journal::get();
		check(journal.mVouchers == 1 && journal.mBonusBoxes == 1 && journal.mRewardedCards == 3, "an older journal with 3 cards gets 1 voucher and 1 bonus box");
		check(n3ds::journal::takeNewRewardNotice() && !n3ds::journal::takeNewRewardNotice(), "... with a notice for the 3DS menu, once");
		check(journal.mPostcards.size() == 3, "... and no extra postcards");

		check(n3ds::journal::giveWelcomePostcard() && journal.mPostcards.size() == 4, "the welcome postcard arrives the first time the journal is opened");
		check(!n3ds::journal::giveWelcomePostcard() && journal.mPostcards.size() == 4, "... only once");

		check(n3ds::journal::prepareBonus(n3ds::journal::BONUS_FIRE_SHIELD) && journal.mBonusBoxes == 0 && journal.mBonusReady == n3ds::journal::BONUS_FIRE_SHIELD,
			  "opening the bonus box with a fire shield in it");
		check(n3ds::journal::prepareBonus(n3ds::journal::BONUS_RINGS) && journal.mBonusReady == n3ds::journal::BONUS_RINGS, "... changing it to rings doesn't need another box");
		n3ds::journal::bonusGiven();
		check(journal.mBonusReady == n3ds::journal::BONUS_NONE, "given in the game: nothing ready any more");
		check(!n3ds::journal::prepareBonus(n3ds::journal::BONUS_FIRE_SHIELD), "no box left to open");
		check(n3ds::journal::useVoucher() && journal.mVouchers == 0 && !n3ds::journal::useVoucher(), "the voucher can be used once");

		for (int i = 0; i < 4 * 60; ++i)
		{
			frame();
			n3ds::journal::update();
		}
		check(journal.mCardsCompleted == 4 && journal.mPostcards.size() == 5, "the 4th card still gets its own postcard after the welcome one (" + std::to_string(journal.mPostcards.size()) + ")");
		check(journal.mVouchers == 1 && journal.mBonusBoxes == 1, "... and a voucher and a bonus box");

		for (int i = 0; i < 100; ++i)
			n3ds::journal::addGameDistance(6 * 256);		// 100 frames at Sonic's top speed: 600 pixels
		check(journal.mGameSteps == 600 / n3ds::journal::GAME_STEP_PIXELS, "Sonic's steps: one per " + std::to_string(n3ds::journal::GAME_STEP_PIXELS) + " pixels (" + std::to_string(journal.mGameSteps) + ")");

		n3ds::journal::save();
		n3ds::filewriter::waitUntilDone();
		const std::string saved = readFile("sdmc:/3ds/sonic3air/savedata/3ds_journal.txt");
		check(saved.find("game_steps=25\n") != std::string::npos, "... saved in the journal file");
		check(saved.find("vouchers=1\n") != std::string::npos && saved.find("bonus_boxes=1\n") != std::string::npos && saved.find("rewarded_cards=4\n") != std::string::npos &&
			  saved.find("welcome_postcard=1\n") != std::string::npos, "rewards are saved in the journal file");
	}

	void rewardsReload()
	{
		// Read back: nothing given twice, and an opened box stays ready
		fake::setTime(2026, 11, 22, 10, 0);
		writeJournal("started=20261001\nlast_day=20261122\ndays_played=28\nstamps=1\ncards_completed=4\nrewarded_cards=4\nvouchers=2\nbonus_boxes=0\nbonus_ready=3\nwelcome_postcard=1\n"
					 "postcard=zone01_act1a 20261008\npostcard=zone02_act1a 20261015\npostcard=funny_decoys 20261022\npostcard=zone03_act1a 20261121\npostcard=zone04_act1a 20261121\n");
		const n3ds::journal::Data& journal = n3ds::journal::get();
		check(journal.mVouchers == 2 && journal.mBonusBoxes == 0 && journal.mBonusReady == n3ds::journal::BONUS_LIGHTNING_SHIELD, "vouchers and the ready bonus are read back");
		check(!n3ds::journal::takeNewRewardNotice() && journal.mPostcards.size() == 5, "nothing is given twice");
		check(!n3ds::journal::giveWelcomePostcard(), "no second welcome postcard");
	}

	void postcardSwap()
	{
		// The message two consoles swap: written and read back, and anything broken or made up is refused
		fake::setTime(2026, 11, 26, 18, 0);
		writeJournal("started=20261001\nlast_day=20261126\ndays_played=30\nstamps=2\ncards_completed=3\nrewarded_cards=3\nwelcome_postcard=1\n"
					 "postcard=zone01_act1a 20261008\npostcard=funny_decoys 20261015\npostcard=zone14_act1b 20261022\npostcard=zone12_act1a 20261121\n");
		n3ds::swap::Message message;
		message.mSenderId = 0x0123456789abcdefull;
		message.mName = "Tails";
		check(n3ds::journal::parsePostcardName("zone05_act2b", message.mPostcard), "a postcard by its name");
		message.mCards = 12;
		message.mDays = 90;
		const std::vector<uint8_t> data = n3ds::swap::encode(message);
		n3ds::swap::Message back;
		check(data.size() == n3ds::swap::MESSAGE_SIZE && n3ds::swap::decode(data.data(), data.size(), back), "a message is written and read back");
		check(back.mSenderId == message.mSenderId && back.mName == "Tails" && back.mPostcard.getSpriteName() == "zone05_act2b" && back.mCards == 12 && back.mDays == 90 && back.mType == n3ds::swap::Message::CARD,
			  "... with everything in it (" + back.mPostcard.getSpriteName() + ")");
		check(n3ds::journal::parsePostcardName("funny_skyhigh", message.mPostcard) && n3ds::swap::decode(n3ds::swap::encode(message).data(), n3ds::swap::MESSAGE_SIZE, back) &&
			  back.mPostcard.getSpriteName() == "funny_skyhigh", "a funny postcard too");

		std::vector<uint8_t> broken = data;
		broken[30] ^= 0x20;
		check(!n3ds::swap::decode(broken.data(), broken.size(), back), "a damaged message is refused (checksum)");
		check(!n3ds::swap::decode(data.data(), 40, back), "a short one too");
		message.mPostcard.mFunny = -1;
		message.mPostcard.mZone = 11;
		message.mPostcard.mAct = 2;		// Hidden Palace has one act
		check(!n3ds::swap::decode(n3ds::swap::encode(message).data(), n3ds::swap::MESSAGE_SIZE, back), "a postcard that doesn't exist is refused");
		message.mName = std::string(50, 'x');
		message.mPostcard.mAct = 1;
		check(n3ds::swap::decode(n3ds::swap::encode(message).data(), n3ds::swap::MESSAGE_SIZE, back) && back.mName.size() == 31, "a long name is cut to fit");
		check(!n3ds::journal::parsePostcardName("zone03_act1c", message.mPostcard) && !n3ds::journal::parsePostcardName("funny_nothing", message.mPostcard) &&
			  !n3ds::journal::parsePostcardName("zone03_act1ax", message.mPostcard), "made-up postcard names are refused");

		// The shared postcard: the newest by default, or the one chosen
		const n3ds::journal::Data& journal = n3ds::journal::get();
		check(n3ds::journal::getSharedPostcard() != nullptr && n3ds::journal::getSharedPostcard()->getSpriteName() == "zone12_act1a", "the newest postcard is shared by default");
		n3ds::journal::setShareIndex(1);
		check(n3ds::journal::getSharedPostcard()->getSpriteName() == "funny_decoys" && journal.mShareIndex == 1, "... or the one chosen");
		const uint64_t id = n3ds::journal::getSwapId();
		check(id != 0 && n3ds::journal::getSwapId() == id, "the journal gets a swap ID, once");

		// A swapped postcard: kept apart from the earned ones (they come one per stamp card), once per partner and day
		n3ds::journal::SwappedPostcard swapped;
		n3ds::journal::parsePostcardName("zone05_act2b", swapped.mPostcard);
		swapped.mFrom = "Tails";
		swapped.mFromCards = 12;
		swapped.mFromDays = 90;
		check(!n3ds::journal::hasSwappedToday(42), "not swapped with partner 42 yet");
		n3ds::journal::addSwappedPostcard(swapped, 42);
		check(journal.mSwapped.size() == 1 && journal.mPostcards.size() == 4 && n3ds::journal::hasSwappedToday(42) && !n3ds::journal::hasSwappedToday(43),
			  "a swapped postcard arrives, apart from the earned ones, and partner 42 counts as swapped today");
		check(n3ds::journal::takeNewSwapNotice() && !n3ds::journal::takeNewSwapNotice(), "... with a notice, once");
		n3ds::journal::save();
		n3ds::filewriter::waitUntilDone();
		const std::string saved = readFile("sdmc:/3ds/sonic3air/savedata/3ds_journal.txt");
		check(saved.find("swapped=zone05_act2b 20261126 12 90 Tails\n") != std::string::npos && saved.find("swap_partner=000000000000002a 20261126\n") != std::string::npos &&
			  saved.find("share=1\n") != std::string::npos, "saved in the journal file");
		fake::setTime(2026, 11, 27, 9, 0);
		check(!n3ds::journal::hasSwappedToday(42), "the next day, partner 42 can swap again");
	}

	void postcardSwapReload()
	{
		// Read back, also with a name with spaces; and the earned postcards still come one per stamp card
		fake::setTime(2026, 11, 26, 20, 0);
		writeJournal("started=20261001\nlast_day=20261126\ndays_played=30\nstamps=6\ncards_completed=3\nrewarded_cards=3\nwelcome_postcard=1\n"
					 "postcard=zone01_act1a 20261008\npostcard=funny_decoys 20261015\npostcard=zone14_act1b 20261022\npostcard=zone12_act1a 20261121\n"
					 "swap_id=00000000deadbeef\nshare=2\nswap_partner=000000000000002a 20261126\n"
					 "swapped=zone05_act2b 20261126 12 90 Big Tails\nswapped=zone99_act1a 20261126 1 1 Nobody\nswapped=funny_heyho 20261126 3 4 Knux\n");
		const n3ds::journal::Data& journal = n3ds::journal::get();
		check(journal.mSwapped.size() == 2 && journal.mSwapped[0].mFrom == "Big Tails" && journal.mSwapped[0].mFromCards == 12 && journal.mSwapped[1].mPostcard.getSpriteName() == "funny_heyho",
			  "swapped postcards are read back (a made-up one is dropped)");
		check(journal.mSwapId == 0xdeadbeef && journal.mShareIndex == 2 && n3ds::journal::hasSwappedToday(42), "... with the swap ID, the shared one and today's partner");
		fake::setTime(2026, 11, 27, 9, 0);
		n3ds::journal::update();
		check(journal.mCardsCompleted == 4 && journal.mPostcards.size() == 5 && journal.mSwapped.size() == 2,
			  "completing a stamp card still brings an earned postcard (" + std::to_string(journal.mPostcards.size()) + " postcards, " + std::to_string(journal.mCardsCompleted) + " cards, stamps " + std::to_string(journal.mStamps) + ")");
	}

	bool actDone(uint8_t zone, uint8_t act, uint16_t rings, uint32_t seconds, bool wasHit, bool lowOnAir = false, uint8_t characters = 1)
	{
		n3ds::challenges::ActResult result;
		result.mZone = zone;
		result.mAct = act;
		result.mRings = rings;
		result.mSeconds = seconds;
		result.mWasHit = wasHit;
		result.mLowOnAir = lowOnAir;
		result.mCharacters = characters;
		return n3ds::challenges::onActCompleted(result);
	}

	void challenges()
	{
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");

		// Today's challenges, set up by hand: 50 rings in Hydrocity, Angel Island 1 in under 2:30, Hydrocity without a hit
		fake::setTime(2026, 11, 23, 18, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20261123\nxp=40\nbeaten=9\nperfect_days=2\nzones=15\n"
			"challenge=0 1 0 50 0 0\nchallenge=4 0 0 150 0 0\nchallenge=6 1 0 0 0 0\n";
		const Data& data = get(15);
		check(data.mDate == 20261123 && data.mXp == 40 && data.mChallenges[0].mType == Type::RINGS_IN_ZONE, "today's challenges are read back");
		check(describe(data.mChallenges[0]) == "Collect 50 rings in Hydrocity" && describe(data.mChallenges[1]) == "Angel Island 1 in under 2:30" &&
			  describe(data.mChallenges[2]) == "Clear Hydrocity, keep your rings", "... and described (" + describe(data.mChallenges[1]) + ")");

		Frame frame;
		frame.mZone = 0;
		frame.mRings = 60;
		onFrame(frame);
		check(!data.mChallenges[0].mDone && data.mChallenges[0].mProgress == 0, "60 rings in Angel Island don't count for Hydrocity");
		frame.mZone = 1;
		frame.mRings = 49;
		onFrame(frame);
		check(!data.mChallenges[0].mDone && describeProgress(data.mChallenges[0]) == "49 / 50 rings" && std::abs(getProgressShare(data.mChallenges[0]) - 0.98f) < 0.001f, "49 rings in Hydrocity: not yet (" + describeProgress(data.mChallenges[0]) + ")");
		frame.mRings = 50;
		onFrame(frame);
		check(data.mChallenges[0].mDone && data.mXp == 50 && getLevel(data.mXp) == 2, "50 rings: beaten, 10 XP, medal level 2 (at 50 XP)");
		check(takeBeatenNotice() == 0 && takeLevelUpNotice() && n3ds::journal::get().mVouchers == 1, "... with a Robotnik voucher for the new level");

		setPinned(0);
		check(data.mPinned == -1, "a beaten challenge can't be pinned");
		setPinned(1);
		check(data.mPinned == 1, "pinning Angel Island 1 in under 2:30");
		actDone(0, 0, 10, 160, false);
		check(!data.mChallenges[1].mDone && describeProgress(data.mChallenges[1]) == "Best: 2:40" && getProgressShare(data.mChallenges[1]) < 0.0f, "Angel Island 1 in 2:40 is too slow");
		actDone(0, 1, 10, 100, false);
		check(!data.mChallenges[1].mDone, "... and act 2 doesn't count");
		actDone(0, 0, 10, 140, false);
		check(data.mChallenges[1].mDone && data.mXp == 70, "2:20: beaten, 20 XP");
		check(data.mPinned == -1, "... and beating it unpins it");

		actDone(1, 1, 0, 100, true);
		check(!data.mChallenges[2].mDone, "a hit in Hydrocity: not beaten");
		actDone(1, 0, 0, 100, false);
		check(data.mChallenges[2].mDone && data.mXp == 100 && data.mPerfectDays == 3 && data.mBeaten == 12, "without a hit: beaten, 30 XP, a perfect day");

		n3ds::filewriter::waitUntilDone();
		const std::string saved = readFile("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt");
		check(saved.find("xp=100\n") != std::string::npos && saved.find("challenge=6 1 0 0 0 1\n") != std::string::npos, "saved right away");

		// The next day: new challenges, the medal stays
		fake::setTime(2026, 11, 24, 9, 0);
		get();
		check(data.mDate == 20261124 && data.mXp == 100 && !data.mChallenges[0].mDone && !data.mChallenges[1].mDone && !data.mChallenges[2].mDone,
			  "a new day brings new challenges: " + describe(data.mChallenges[0]) + " / " + describe(data.mChallenges[1]) + " / " + describe(data.mChallenges[2]));

		// Only zones already reached: with just Angel Island 1 finished, every challenge is there (or has no zone)
		bool onlyAngelIsland = true;
		for (int day = 1; day <= 28; ++day)
		{
			fake::setTime(2027, 2, day, 9, 0);
			const Data& other = get(1);
			for (const Challenge& challenge : other.mChallenges)
				onlyAngelIsland = onlyAngelIsland && (challenge.mZone == 0);
		}
		check(onlyAngelIsland, "with only Angel Island reached, all challenges are there");
		check(getRank(1) == "Rookie" && getRank(2) == "Rookie" && getRank(3) == "Ring Collector" && getRank(25) == "Hyper Hero" && getRank(26) == "Robotnik's Nightmare" &&
			  getRank(27) == "Robotnik's Nightmare II" && getRank(30) == "Robotnik's Nightmare V" && getRank(74) == "Robotnik's Nightmare XLIX",
			  "medal ranks, a new one every two levels, then numerals past the top (" + getRank(74) + ")");
		check(getMetal(4) == Metal::BRONZE && getMetal(5) == Metal::SILVER && getMetal(10) == Metal::GOLD && getMetal(15) == Metal::DIAMOND &&
			  getMetal(20) == Metal::PLATINUM && getMetal(25) == Metal::PLATINUM && getMetal(26) == Metal::EMERALD && getMetal(500) == Metal::EMERALD,
			  "medal metals: bronze 1-4, silver 5-9, gold 10-14, diamond 15-19, platinum 20-25, emerald from 26");
		check(getLevel(49) == 1 && getLevel(50) == 2 && getLevel(110) == 3 && getXpIntoLevel(120) == 10 && getXpForNextLevel(2) == 60 &&
			  getLevel(949) == 10 && getLevel(950) == 11 && getXpForNextLevel(11) == 150 && getXpForNextLevel(40) == 150 && getLevel(2300) == 20,
			  "medal levels: 50 XP for the first, 10 more for each after it, up to 150 (level 20 at 2,300 XP)");
		check(getSlotsForLevel(9) == 3 && getSlotsForLevel(10) == 4 && getSlotsForLevel(20) == 5, "an Expert challenge from level 10, Robotnik's Special from level 20");
	}

	void challengeTypes()
	{
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 11, 23, 18, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20261123\nxp=0\nbeaten=0\nperfect_days=0\nzones=15\n"
			"challenge=8 0 0 10 0 0\nchallenge=9 1 0 0 0 0\nchallenge=13 3 0 0 0 0\nchallenge=11 0 0 20000 0 0\nchallenge=12 0 0 3 0 0\n";
		const Data& data = get(15);
		check(data.mCount == 5 && describe(data.mChallenges[0]) == "Destroy 10 badniks" && describe(data.mChallenges[1]) == "Earn an extra life in Hydrocity" &&
			  describe(data.mChallenges[2]) == "All 3 elemental shields in Carnival Night 1" && describe(data.mChallenges[3]) == "Score 20,000 points in one act" &&
			  describe(data.mChallenges[4]) == "Finish Angel Island as Knuckles", "new challenge types are described (" + describe(data.mChallenges[3]) + ")");

		Frame frame;
		frame.mZone = 1;
		frame.mLives = 3;
		frame.mScore = 5000;
		for (int k = 0; k < 9; ++k)
		{
			frame.mBadniksDestroyed = 1;
			onFrame(frame);
		}
		frame.mBadniksDestroyed = 0;
		check(!data.mChallenges[0].mDone && describeProgress(data.mChallenges[0]) == "9 / 10 badniks", "9 badniks: not yet");
		frame.mBadniksDestroyed = 1;
		onFrame(frame);
		frame.mBadniksDestroyed = 0;
		check(data.mChallenges[0].mDone && std::string(getTaunt(0, true, data.mDate)).find("badniks") != std::string::npos, "the 10th badnik: beaten, and Robotnik misses his badniks");

		frame.mLives = 4;
		onFrame(frame);
		check(data.mChallenges[1].mDone, "an extra life in Hydrocity");

		frame.mShields = 0x10;
		onFrame(frame);
		frame.mShields = 0x20;
		onFrame(frame);
		frame.mShields = 0x40;
		onFrame(frame);
		check(!data.mChallenges[2].mDone, "all three shields in Hydrocity don't count for Carnival Night 1");
		frame.mZone = 3;
		frame.mShields = 0x10;
		onFrame(frame);
		frame.mShields = 0x20;
		onFrame(frame);
		check(!data.mChallenges[2].mDone && describeProgress(data.mChallenges[2]) == "Best: 2 / 3 shields", "fire and lightning in Carnival Night 1: 2 of 3 shields");
		frame.mAct = 1;		// A new act starts the shields over
		frame.mShields = 0x40;
		onFrame(frame);
		frame.mAct = 0;
		frame.mShields = 0x40;
		onFrame(frame);
		check(!data.mChallenges[2].mDone, "the bubble shield after leaving the act doesn't complete the set");
		frame.mShields = 0x10;
		onFrame(frame);
		frame.mShields = 0x20;
		onFrame(frame);
		check(data.mChallenges[2].mDone, "all three in one go through Carnival Night 1: beaten");
		frame.mZone = 1;		// Back to Hydrocity: a new act, counting points from here
		frame.mShields = 0;
		onFrame(frame);

		frame.mScore = 5000 + 19990;
		onFrame(frame);
		check(!data.mChallenges[3].mDone, "19,990 points in the act: not yet");
		frame.mScore = 5000 + 20000;
		onFrame(frame);
		check(data.mChallenges[3].mDone, "20,000 points in the act: beaten");

		actDone(0, 0, 0, 100, false, false, 2);
		check(!data.mChallenges[4].mDone, "Angel Island as Tails doesn't count for Knuckles");
		actDone(0, 0, 0, 100, false, false, 4);
		check(data.mChallenges[4].mDone && data.mPerfectDays == 1, "as Knuckles (and Tails): beaten, a perfect day");
	}

	void challengeTypes2()
	{
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 11, 23, 18, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20261123\nxp=0\nbeaten=0\nperfect_days=0\nzones=15\n"
			"challenge=10 0 0 0 0 0\nchallenge=14 1 0 0 0 0\nchallenge=12 1 0 2 0 0\n";
		const Data& data = get(15);
		check(describe(data.mChallenges[1]) == "Clear Hydrocity, never low on air", "Hydrocity's challenge is described");
		Frame frame;
		frame.mZone = 0x14;
		onFrame(frame);
		check(data.mChallenges[0].mDone, "the Glowing Spheres bonus stage: beaten");
		actDone(1, 0, 0, 100, false, true);
		check(!data.mChallenges[1].mDone, "low on air in Hydrocity: not beaten");
		actDone(1, 1, 0, 100, true, false);
		check(data.mChallenges[1].mDone, "Hydrocity without running low on air (a hit is fine): beaten");
		actDone(1, 0, 0, 100, false, false, 2);
		check(data.mChallenges[2].mDone, "Hydrocity as Tails: beaten");
	}

	void challengeTypes3()
	{
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 11, 24, 18, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20261124\nxp=0\nbeaten=0\nperfect_days=0\nzones=4095\n"
			"challenge=15 7 0 0 0 0\nchallenge=16 0 0 5 0 0\nchallenge=17 0 0 30005 0 0\nchallenge=19 3 0 10 0 0\nchallenge=20 8 1 0 0 0\n";
		const Data& data = get(4095);
		check(data.mCount == 5, "five challenges read back");
		check(describe(data.mChallenges[0]) == "Outrun your shadow in Mushroom Hill 1", "the shadow is described: " + describe(data.mChallenges[0]));
		check(describe(data.mChallenges[2]) == "Use the insta-shield 5 times", "a move is described: " + describe(data.mChallenges[2]));
		check(describe(data.mChallenges[3]) == "Pop 10 balloons in Carnival Night" && describe(data.mChallenges[4]) == "Clear Sandopolis 2 without a ghost", "balloons and ghosts are described");

		bool deadly = true;
		check(isShadowAct(7, 0, deadly) && !deadly && !isShadowAct(7, 1, deadly) && !isShadowAct(0, 1, deadly), "the shadow runs in Mushroom Hill 1 only, not deadly");

		n3ds::challenges::ActResult result;
		result.mZone = 7;
		result.mAct = 0;
		result.mShadowTouched = true;
		onActCompleted(result);
		check(!data.mChallenges[0].mDone, "touched by the shadow: not beaten");
		result.mShadowTouched = false;
		onActCompleted(result);
		check(data.mChallenges[0].mDone && !isShadowAct(7, 0, deadly), "outran the shadow: beaten, and he's gone");

		Frame frame;
		frame.mZone = 0;
		frame.mMonitorsBroken = 2;
		onFrame(frame);
		frame.mMonitorsBroken = 0;
		frame.mMovesUsed[(int)Move::INSTA_SHIELD] = 1;
		frame.mMovesUsed[(int)Move::SPINDASH] = 1;
		for (int k = 0; k < 4; ++k)
			onFrame(frame);
		check(data.mChallenges[1].mProgress == 2 && !data.mChallenges[1].mDone, "two monitors counted");
		check(data.mChallenges[2].mProgress == 4 && !data.mChallenges[2].mDone && describeProgress(data.mChallenges[2]) == "4 / 5", "four insta-shields counted (spindashes don't)");
		onFrame(frame);
		check(data.mChallenges[2].mDone, "five insta-shields: beaten");
		frame = Frame();
		frame.mMonitorsBroken = 3;
		onFrame(frame);
		check(data.mChallenges[1].mDone, "five monitors: beaten");

		frame = Frame();
		frame.mZone = 1;
		frame.mBalloonsPopped = 4;
		onFrame(frame);
		check(data.mChallenges[3].mProgress == 0, "balloons only count in Carnival Night");
		frame.mZone = 3;
		for (int k = 0; k < 3; ++k)
			onFrame(frame);
		check(data.mChallenges[3].mDone, "12 balloons popped in Carnival Night: beaten");

		result = n3ds::challenges::ActResult();
		result.mZone = 8;
		result.mAct = 1;
		result.mGhostsWoken = true;
		onActCompleted(result);
		check(!data.mChallenges[4].mDone, "a ghost came out: not beaten");
		result.mGhostsWoken = false;
		onActCompleted(result);
		check(data.mChallenges[4].mDone, "Sandopolis 2 without a ghost (saved before): still beaten");

		check(getAmbushChance() == 1, "the shadow ambush is on at 1% by default");
		setAmbushChance(25);
		addAmbushSurvived();
		n3ds::filewriter::waitUntilDone();
		const std::string saved = readFile("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt");
		check(saved.find("ambush=25\n") != std::string::npos && saved.find("ambushes_survived=1\n") != std::string::npos, "its chance and the ambushes outrun are saved");
	}

	void challengeLights()
	{
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 11, 24, 18, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20261124\nxp=0\nbeaten=0\nperfect_days=0\nzones=16777215\n"
			"challenge=21 8 1 3 0 0\nchallenge=8 0 0 10 0 0\nchallenge=6 0 0 0 0 0\n";
		const Data& data = get(0xffffff);
		check(describe(data.mChallenges[0]) == "Turn the lights on 3 times in Sandopolis 2", "the light switches are described: " + describe(data.mChallenges[0]));
		Frame frame;
		frame.mZone = 8;
		frame.mAct = 1;
		frame.mLightsTurnedOn = 1;
		onFrame(frame);
		onFrame(frame);
		check(data.mChallenges[0].mProgress == 2 && !data.mChallenges[0].mDone && describeProgress(data.mChallenges[0]) == "2 / 3 times", "the lights turned on twice");
		onFrame(frame);
		check(data.mChallenges[0].mDone, "three times: beaten");
	}

	uint32_t onlySpindash()  { return 1u << (int)n3ds::challenges::Move::SPINDASH; }

	void challengeGeneration()
	{
		// Many days: no move that can't be used, no "Go Super" without the emeralds, no act challenge in Angel Island 1,
		// and a deadly shadow only as Robotnik's Special
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 1, 1, 12, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20250101\nxp=2300\nbeaten=60\nperfect_days=12\nzones=16777215\n";
		setAvailableMovesProvider(&onlySpindash);
		int counts[(int)Type::_NUM] = { 0 };
		bool badMove = false, goSuper = false, angelIsland1 = false, deadlyOutsideSpecial = false, normalShadowInSpecial = false;
		for (int day = 0; day < 400; ++day)
		{
			const int month = 1 + (day / 28) % 12;
			const int year = 2026 + day / (28 * 12);
			fake::setTime(year, month, 1 + day % 28, 12, 0);
			const Data& data = get(0xffffff);
			for (int k = 0; k < data.mCount; ++k)
			{
				const Challenge& challenge = data.mChallenges[k];
				++counts[(int)challenge.mType];
				if (challenge.mType == Type::MOVES && challenge.mTarget / MOVE_FACTOR != 0)
					badMove = true;
				if (challenge.mType == Type::GO_SUPER)
					goSuper = true;
				const bool actSpecific = (challenge.mType == Type::ACT_UNDER_TIME || challenge.mType == Type::FAST_NO_HIT || challenge.mType == Type::SHADOW_RUN);
				if (actSpecific && challenge.mZone == 0 && challenge.mAct == 0)
					angelIsland1 = true;
				if (challenge.mType == Type::SHADOW_RUN && challenge.mTarget == 1 && k != 4)
					deadlyOutsideSpecial = true;
				if (challenge.mType == Type::SHADOW_RUN && challenge.mTarget != 1 && k == 4)
					normalShadowInSpecial = true;
			}
		}
		check(!badMove, "only the spindash for move challenges, when nothing else can be used");
		check(!goSuper, "no Go Super without the emeralds");
		check(!angelIsland1, "no act challenge in Angel Island 1");
		check(!deadlyOutsideSpecial && !normalShadowInSpecial, "the deadly shadow only as Robotnik's Special");
		check(counts[(int)Type::SHADOW_RUN] > 0 && counts[(int)Type::MONITORS] > 0 && counts[(int)Type::MOVES] > 0 && counts[(int)Type::BALLOONS] > 0 && counts[(int)Type::LIGHT_SWITCHES] > 0 && counts[(int)Type::NO_GHOSTS] == 0,
			  "the new challenges come up: shadow " + std::to_string(counts[(int)Type::SHADOW_RUN]) + ", monitors " + std::to_string(counts[(int)Type::MONITORS]) +
			  ", moves " + std::to_string(counts[(int)Type::MOVES]) + ", balloons " + std::to_string(counts[(int)Type::BALLOONS]) + ", light switches " + std::to_string(counts[(int)Type::LIGHT_SWITCHES]) + ", no ghost challenges any more");

		// With all the emeralds seen once, "Go Super" can come up
		Frame frame;
		frame.mEmeralds = 7;
		onFrame(frame);
		for (int day = 0; day < 200 && !goSuper; ++day)
		{
			fake::setTime(2028, 1 + (day / 28) % 12, 1 + day % 28, 12, 0);
			const Data& data = get(0xffffff);
			for (int k = 0; k < data.mCount; ++k)
				goSuper = goSuper || (data.mChallenges[k].mType == Type::GO_SUPER);
		}
		check(goSuper, "Go Super comes up once the emeralds were seen");
	}

	void editedFiles()
	{
		// Players may edit their files: silly numbers load right away and don't overflow
		fake::setTime(2026, 11, 24, 10, 0);
		writeJournal("started=20261001\nlast_day=20261124\ndays_played=28\nstamps=99\ncards_completed=4000000000\nrewarded_cards=0\nvouchers=4294967000\nbonus_boxes=0\n");
		const auto start = std::chrono::steady_clock::now();
		const n3ds::journal::Data& journal = n3ds::journal::get();
		const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
		check(seconds < 1.0, "a journal with 4 billion cards loads right away (" + std::to_string(seconds) + " s)");
		check(journal.mVouchers == 0xffffffffu && journal.mBonusBoxes == 4000000000u && journal.mStamps == n3ds::journal::STAMPS_PER_CARD, "vouchers stop at the biggest number, stamps at a full card");
		check((int)journal.mPostcards.size() == n3ds::journal::getNumPossiblePostcards(), "and all postcards are there, no more");

		using namespace n3ds::challenges;
		check(getLevel(4000000000u) > 26000000 && getXpIntoLevel(4000000000u) < getXpForNextLevel(getLevel(4000000000u)), "4 billion XP: medal level " + std::to_string(getLevel(4000000000u)));
		bool same = true;
		for (uint32_t xp = 0; xp < 20000; xp += 7)
		{
			int level = 1;
			uint32_t rest = xp;
			while (rest >= getXpForNextLevel(level))
			{
				rest -= getXpForNextLevel(level);
				++level;
			}
			same = same && (getLevel(xp) == level) && (getXpIntoLevel(xp) == rest);
		}
		check(same, "the quick medal level is the same as counting level by level");
		check(getRank(getLevel(4000000000u)).length() < 60, "and its rank name stays short: " + getRank(getLevel(4000000000u)));
	}

	// Two consoles exchanging a block each over a bad connection (packets lost, doubled, damaged and out of order), time simulated
	bool exchangeBlobs(const std::vector<uint8_t>& blobA, const std::vector<uint8_t>& blobB, int lossPercent, uint32_t seed, uint64_t& outTime, size_t& outPackets, bool otherKind = false)
	{
		using namespace n3ds::nearby;
		BlobExchange sides[2] = { BlobExchange(Kind::GHOST, 111, blobA), BlobExchange(otherKind ? Kind::TEAM : Kind::GHOST, 222, blobB) };
		std::vector<std::vector<uint8_t>> inTheAir[2];
		const auto random = [&seed](uint32_t range) { seed = seed * 1103515245u + 12345u; return (seed >> 8) % range; };
		outPackets = 0;
		for (outTime = 0; outTime < 60000; outTime += 10)
		{
			for (int side = 0; side < 2; ++side)
			{
				// Arriving packets, in any order
				std::vector<std::vector<uint8_t>> arriving;
				arriving.swap(inTheAir[side]);
				while (!arriving.empty())
				{
					const size_t index = random((uint32_t)arriving.size());
					const std::vector<uint8_t> packet = arriving[index];
					arriving.erase(arriving.begin() + index);
					if (random(100) < 5)
					{
						inTheAir[side].push_back(packet);		// Later, or once more
						if (random(2) == 0)
							continue;
					}
					sides[side].onPacket(packet.data(), packet.size(), outTime);
				}
				std::vector<std::vector<uint8_t>> packets;
				sides[side].collectPackets(outTime, 3, packets);
				for (std::vector<uint8_t>& packet : packets)
				{
					++outPackets;
					if (packet.size() > 1400)
						return false;
					if ((int)random(100) < lossPercent)
						continue;
					if ((int)random(100) < lossPercent)
						packet[random((uint32_t)packet.size())] ^= (uint8_t)(1 + random(255));		// Damaged
					inTheAir[1 - side].push_back(packet);
				}
			}
			if (sides[0].hasReceived() && sides[0].isDelivered() && sides[1].hasReceived() && sides[1].isDelivered())
				return sides[0].getReceived() == blobB && sides[1].getReceived() == blobA && sides[0].getPartnerId() == 222 && sides[1].getPartnerId() == 111;
		}
		return false;
	}

	void nearbyLink()
	{
		const auto makeBlob = [](size_t size, uint32_t seed)
		{
			std::vector<uint8_t> blob(size);
			for (uint8_t& byte : blob)
			{
				seed = seed * 1103515245u + 12345u;
				byte = (uint8_t)(seed >> 16);
			}
			return blob;
		};
		uint64_t time = 0;
		size_t packets = 0;
		bool okay = exchangeBlobs(makeBlob(150000, 1), makeBlob(90000, 2), 0, 1, time, packets);
		check(okay, "two ghosts exchanged over a good connection, in " + std::to_string(time) + " ms with " + std::to_string(packets) + " packets");
		okay = exchangeBlobs(makeBlob(64, 3), makeBlob(64, 4), 0, 1, time, packets);
		check(okay, "two small messages, in " + std::to_string(time) + " ms");
		check(exchangeBlobs(makeBlob(1, 3), makeBlob(1024, 4), 0, 1, time, packets) && exchangeBlobs(makeBlob(1025, 3), makeBlob(2048, 4), 0, 1, time, packets), "sizes around a packet's");
		okay = exchangeBlobs(makeBlob(n3ds::nearby::MAX_BLOB_SIZE, 3), makeBlob(40, 4), 0, 1, time, packets);
		check(okay, "the biggest one possible, in " + std::to_string(time) + " ms");
		int good = 0;
		uint64_t longest = 0;
		for (uint32_t seed = 1; seed <= 40; ++seed)
		{
			good += exchangeBlobs(makeBlob(30000 + seed * 777, seed), makeBlob(1 + seed * 997, seed + 99), 30, seed, time, packets) ? 1 : 0;
			longest = std::max(longest, time);
		}
		check(good == 40, std::to_string(good) + " of 40 exchanges unharmed with 30% of the packets lost and 30% damaged, the longest in " + std::to_string(longest) + " ms");
		check(!exchangeBlobs(makeBlob(64, 3), makeBlob(64, 4), 0, 1, time, packets, true), "a ghost swap and a team meeting don't mix");

		// Made-up packets
		n3ds::nearby::BlobExchange side(n3ds::nearby::Kind::GHOST, 1, makeBlob(5000, 1));
		uint32_t seed = 7;
		for (int k = 0; k < 20000; ++k)
		{
			seed = seed * 1103515245u + 12345u;
			std::vector<uint8_t> junk = makeBlob((seed >> 8) % 1500, seed);
			if (junk.size() > 8)
				memcpy(junk.data(), "S3NB\x01\x01\x01", 7);
			side.onPacket(junk.data(), junk.size(), k);
		}
		check(!side.hasReceived() && !side.isDelivered() && side.getPartnerId() == 0, "20,000 packets of junk are ignored");
	}

	std::vector<uint8_t> makeRecording(uint16_t zoneAndAct, uint8_t category, uint32_t frames, uint16_t sprite = 0x21)
	{
		std::vector<uint8_t> data = { 'S', '3', 'A', 'I', 'R', 'R', 'E', 'C', 0x06, 0x01, 0, 0, 5, 0x26, 2, 0,   1, 2, 3, 4, 1,   5, 6, 7, 8, 0 };
		const auto put = [&data](uint32_t value, int bytes) { for (int k = 0; k < bytes; ++k) data.push_back((uint8_t)(value >> (k * 8))); };
		put(zoneAndAct, 2);
		put(category, 1);
		put(frames, 4);
		for (uint32_t k = 0; k < frames; ++k)
		{
			put(0, 2);
			put(k, 4);
			put(0x400, 4);
			put((k == 0) ? 0x21 : sprite, 2);
			put(0, 2);
		}
		return data;
	}

	void ghostSwap()
	{
		// The package with a ghost: written and read back, and anything that's not a proper recording is refused
		using namespace n3ds::ghostswap;
		Ghost ghost;
		ghost.mPlayerName = "Tails";
		ghost.mRecording = makeRecording(0x0201, 0x20, 2712);
		Ghost back;
		const bool decoded = decode(encode(ghost), back);
		check(decoded && back.mPlayerName == "Tails" && back.mZoneAndAct == 0x0201 && back.mCategory == 0x20 && back.mFrames == 2712 && back.mRecording == ghost.mRecording,
			  "a ghost is written and read back: act " + std::to_string(back.mZoneAndAct) + ", " + std::to_string(back.mFrames) + " frames");
		Ghost empty;
		empty.mPlayerName = "Sonic";
		check(decode(encode(empty), back) && back.mRecording.empty() && back.mPlayerName == "Sonic", "a player without a run");

		const auto refused = [&back](const std::vector<uint8_t>& recording)
		{
			Ghost bad;
			bad.mRecording = recording;
			return !decode(encode(bad), back);
		};
		std::vector<uint8_t> recording = ghost.mRecording;
		recording.pop_back();
		check(refused(recording), "a recording cut off is refused");
		recording = ghost.mRecording;
		recording[8] = 0x07;
		check(refused(recording), "another format version too");
		recording = ghost.mRecording;
		recording[14] = 0xff;
		recording[15] = 0xff;
		check(refused(recording), "a wrong number of settings");
		recording = ghost.mRecording;
		recording[29] = recording[30] = recording[31] = recording[32] = 0xff;
		check(refused(recording), "a wrong number of frames");
		check(refused(makeRecording(0x4000, 0x10, 100)) && refused(makeRecording(0x0002, 0x10, 100)), "an act that doesn't exist");
		check(refused(makeRecording(0x0000, 0x40, 100)) && refused(makeRecording(0x0000, 0x10, 0)) && refused(makeRecording(0x0000, 0x10, MAX_FRAMES + 1)), "a wrong character, no frames, too many frames");
		check(!decode({ 1, 2, 3 }, back) && !decode({}, back), "something else entirely");

		Ghost sprites;
		sprites.mRecording = makeRecording(0x0000, 0x20, 100, 0x1234);
		check(decode(encode(sprites), back) && back.mRecording == makeRecording(0x0000, 0x20, 100, 0x21), "sprites that don't exist keep the one before");
		sprites.mRecording = makeRecording(0x0000, 0x10, 100, 0x103);
		check(decode(encode(sprites), back) && back.mRecording == sprites.mRecording, "... but Sonic's Super Peel-Out is one that does");
		sprites.mPlayerName = "Bad\nName\x01";
		check(decode(encode(sprites), back) && back.mPlayerName == "BadName", "no line breaks in names");
	}

	void teamChallenge()
	{
		// This is one console; the other one's messages are put together here
		using namespace n3ds;
		using team::MeetingResult;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 12, 24, 15, 30);
		challenges::get(0xffffff);
		const uint64_t ME = 1000, FRIEND = 2000, STRANGER = 3000;
		check(!team::hasPartner(), "no team at first");

		const auto theirMessage = [](uint32_t date, uint64_t partner, uint32_t a, uint32_t b, uint32_t c, const char* name)
		{
			std::vector<uint8_t> message(64, 0);
			memcpy(&message[0], "S3TM\x01", 5);
			const auto put = [&message](size_t position, uint64_t value, int bytes) { for (int k = 0; k < bytes; ++k) message[position + k] = (uint8_t)(value >> (k * 8)); };
			put(8, date, 4);
			put(12, a, 4);
			put(16, b, 4);
			put(20, c, 4);
			put(24, partner, 8);
			strncpy((char*)&message[32], name, 31);
			return message;
		};
		std::string name;
		int reached = 0;
		check(team::onMessage(ME, FRIEND, theirMessage(20261223, 0, 0, 0, 0, "Tails"), name, reached) == MeetingResult::OTHER_DATE && !team::hasPartner(), "another date on the other console: no team");
		check(team::onMessage(ME, FRIEND, theirMessage(20261224, STRANGER, 0, 0, 0, "Tails"), name, reached) == MeetingResult::HAS_PARTNER && !team::hasPartner(), "someone who's in a team already: no team");
		check(team::onMessage(ME, FRIEND, { 1, 2, 3 }, name, reached) == MeetingResult::BROKEN && team::onMessage(ME, ME, theirMessage(20261224, 0, 0, 0, 0, "Me"), name, reached) == MeetingResult::BROKEN, "a broken message, or this console's own");

		// Playing before there's a team doesn't count
		challenges::Frame before;
		before.mBadniksDestroyed = 50;
		team::onFrame(before);
		check(team::onMessage(ME, FRIEND, theirMessage(20261224, 0, 0, 0, 0, "Tails"), name, reached) == MeetingResult::PAIRED && team::hasPartner() && name == "Tails" && reached == 0, "teamed up with Tails");
		const team::Data& data = team::get();
		bool allNew = true;
		std::string goals;
		for (const team::Goal& goal : data.mGoals)
		{
			allNew = allNew && goal.mTarget > 0 && goal.mMine == 0 && goal.mPartners == 0 && !goal.mDone;
			goals += "\n        " + team::describe(goal);
		}
		check(allNew && data.mGoals[0].mType != data.mGoals[1].mType && data.mGoals[1].mType != data.mGoals[2].mType && data.mGoals[0].mType != data.mGoals[2].mType, "three different goals:" + goals);
		const std::vector<uint8_t> mine = team::makeMessage(ME, "Sonic");
		check(mine.size() == 64 && mine[24] == (uint8_t)(FRIEND & 0xff) && mine[25] == (uint8_t)(FRIEND >> 8), "my message says who my partner is");
		check(team::onMessage(ME, STRANGER, theirMessage(20261224, 0, 0, 0, 0, "Knuckles"), name, reached) == MeetingResult::HAS_PARTNER && data.mPartnerName == "Tails", "nobody else can join today");

		// The goals, counted: set to known ones
		team::Data& writable = const_cast<team::Data&>(data);
		writable.mGoals[0] = { team::GoalType::BADNIKS, 120, 0, 0, false };
		writable.mGoals[1] = { team::GoalType::STEPS, 6000, 0, 0, false };
		writable.mGoals[2] = { team::GoalType::ACTS_NO_HIT, 4, 0, 0, false };
		const uint32_t xpBefore = challenges::get().mXp;
		const uint32_t vouchersBefore = journal::get().mVouchers;
		const uint32_t boxesBefore = journal::get().mBonusBoxes;
		challenges::Frame frame;
		frame.mBadniksDestroyed = 1;
		frame.mGroundSubpixels = journal::GAME_STEP_PIXELS * 256 / 2;
		bool any = false;
		for (int k = 0; k < 200; ++k)
			any = team::onFrame(frame) || any;
		check(!any && data.mGoals[0].mMine == 200 && data.mGoals[1].mMine == 100 && !data.mGoals[0].mDone, "200 badniks and 100 steps - but no goal is reached alone");
		check(team::onMessage(ME, FRIEND, theirMessage(20261224, ME, 29, 5000, 1, "Tails"), name, reached) == MeetingResult::UPDATED && reached == 0, "met again: Tails has 29 badniks, one short of a quarter");
		check(team::onMessage(ME, FRIEND, theirMessage(20261224, ME, 30, 4000, 1, "Tails"), name, reached) == MeetingResult::UPDATED && reached == 1 && data.mGoals[0].mDone && data.mGoals[1].mPartners == 5000,
			  "30 badniks: goal reached (and progress never goes back)");
		check(challenges::get().mXp == xpBefore + team::GOAL_XP && journal::get().mVouchers >= vouchersBefore + 1, "... with " + std::to_string(team::GOAL_XP) + " XP and a voucher");
		check(team::onMessage(ME, FRIEND, theirMessage(20261224, ME, 300, 5000, 1, "Tails"), name, reached) == MeetingResult::UPDATED && reached == 0, "... once");

		challenges::ActResult act;
		act.mWasHit = true;
		check(!team::onActCompleted(act) && data.mGoals[2].mMine == 0, "an act with a hit doesn't count for the acts without one");
		act.mWasHit = false;
		check(!team::onActCompleted(act) && !team::onActCompleted(act) && team::onActCompleted(act) && data.mGoals[2].mDone, "three acts with all rings and Tails' one: the goal is reached while playing");
		frame.mBadniksDestroyed = 0;
		frame.mGroundSubpixels = journal::GAME_STEP_PIXELS * 256 * 1399;
		check(!team::onFrame(frame) && data.mGoals[1].mMine == 1499, "1,499 steps here, 5,000 there: a quarter isn't reached");
		frame.mGroundSubpixels = journal::GAME_STEP_PIXELS * 256;
		check(team::onFrame(frame) && team::areAllGoalsDone() && data.mTeamsWon == 1, "one more step: all three goals reached");
		check(challenges::get().mXp == xpBefore + 3 * team::GOAL_XP + team::ALL_GOALS_XP && journal::get().mBonusBoxes == boxesBefore + 1, "... with more XP and a bonus box");
		team::save();
		filewriter::waitUntilDone();
		const std::string saved = readFile("sdmc:/3ds/sonic3air/savedata/3ds_team.txt");
		check(saved.find("date=20261224\npartner=00000000000007d0\n") == 0 && saved.find("name=Tails\n") != std::string::npos && saved.find("goal=0 200 300 1\n") != std::string::npos, "saved in its file");

		fake::setTime(2026, 12, 25, 0, 1);
		check(!team::hasPartner() && team::get().mTeamsWon == 1 && team::makeMessage(ME, "Sonic")[24] == 0, "the next day there's no team, but the won ones stay counted");

		// Both consoles choose the same goals, on many days
		int same = 0;
		for (int day = 1; day <= 28; ++day)
		{
			fake::setTime(2027, 2, day, 12, 0);
			const uint32_t date = 20270200 + day;
			team::onMessage(ME, FRIEND, theirMessage(date, 0, 0, 0, 0, "Tails"), name, reached);
			team::GoalType types[3] = { data.mGoals[0].mType, data.mGoals[1].mType, data.mGoals[2].mType };
			writable.mDate = 0;		// The team is over: now as the other console
			team::onMessage(FRIEND, ME, theirMessage(date, 0, 0, 0, 0, "Sonic"), name, reached);
			same += (types[0] == data.mGoals[0].mType && types[1] == data.mGoals[1].mType && types[2] == data.mGoals[2].mType) ? 1 : 0;
		}
		check(same == 28, "the same goals on both consoles, on " + std::to_string(same) + " of 28 days");
	}

	// How long until consoles that are on the air at the same time have seen each other, in minutes (-1: never within 3 hours).
	// "clocks" is how far off each one's clock is, in seconds; "pageAt" when the first one opens the Friends page for half a minute.
	int minutesToMeet(const std::vector<int>& clocks, int pageAt, int& outTogether)
	{
		using namespace n3ds::friends;
		std::vector<Rhythm> rhythms(clocks.size());
		std::vector<uint32_t> seen(clocks.size(), 0);
		int met = -1;
		outTogether = 0;		// Seconds that all are on the air at once, in the last 20 minutes
		const uint64_t start = 3975000000000ull + 12345678;
		for (int second = 0; second < 3 * 3600; ++second)
		{
			std::vector<uint64_t> clock;
			std::vector<bool> onAir;
			size_t numOnAir = 0;
			for (size_t k = 0; k < clocks.size(); ++k)
			{
				clock.push_back(start + (uint64_t)((int64_t)(second + clocks[k]) * 1000));
				onAir.push_back(rhythms[k].isOnAir(clock[k]) || (k == 0 && pageAt >= 0 && second >= pageAt && second < pageAt + 130));
				numOnAir += onAir[k] ? 1 : 0;
			}
			if (numOnAir == clocks.size() && second >= 3 * 3600 - 1200)
				++outTogether;
			// One listens while the others tell
			const size_t listener = (size_t)(second / 2) % clocks.size();
			for (size_t k = 0; k < clocks.size() && onAir[listener]; ++k)
			{
				if (k == listener || !onAir[k])
					continue;
				Note note;
				note.mId = 100 + k * 7;
				note.mRhythm = rhythms[k].getPosition(clock[k]);
				note.mHasRhythm = true;
				rhythms[listener].onNote(100 + listener * 7, note, clock[listener]);
				seen[listener] |= (1u << k);
			}
			bool all = true;
			for (size_t k = 0; k < clocks.size(); ++k)
				all = all && (seen[k] == (((1u << clocks.size()) - 1) & ~(1u << k)));
			if (all && met < 0)
				met = second / 60;
		}
		return met;
	}

	void mailbox()
	{
		using namespace n3ds::friends;
		typedef Message::Kind Kind;
		const uint64_t A = 11, B = 22, C = 33;
		Mailbox a, b, c;
		uint64_t now = 1000000;
		const auto noteOf = [](const Mailbox& box, uint64_t id, const char* name)
		{
			Note note;
			note.mId = id;
			note.mName = name;
			note.mCharacters = 2;
			box.addTo(note);
			const std::vector<uint8_t> data = makeNote(note);
			Note got;
			readNote(data.data(), data.size(), got);
			return got;
		};
		Mailbox::Received received;
		Mailbox::Delivery delivery;

		// An emote for everyone
		check(a.send(Kind::EMOTE, 3, 0, 501, now) && a.isBusy() && !a.send(Kind::EMOTE, 1, 0, 502, now + 500), "an emote goes out, the next one has to wait a moment");
		b.onNote(B, noteOf(a, A, "Amy"), now);
		b.onNote(B, noteOf(a, A, "Amy"), now + 1000);
		c.onNote(C, noteOf(a, A, "Amy"), now + 1000);
		check(b.takeReceived(received) && received.mName == "Amy" && received.mFrom == A && received.mCharacters == 2 && received.mMessage.mValue == 3 && !b.takeReceived(received) && c.takeReceived(received), "everyone nearby gets it, just once");
		a.onNote(A, noteOf(b, B, "Ben"), now + 2000);
		a.onNote(A, noteOf(b, B, "Ben"), now + 2000);
		check(a.takeDelivery(delivery) && delivery.mBy == B && delivery.mArrived && !a.takeDelivery(delivery) && a.isBusy(), "the receipt counts once, and it stays out for others");
		a.update(now + Mailbox::EMOTE_TIME);
		check(!a.isBusy() && !a.takeDelivery(delivery), "until it's old");

		// Gifts
		now += 1000000;
		check(!a.send(Kind::GIFT, GIFT_RINGS, 0, 600, now) && a.send(Kind::GIFT, GIFT_RINGS, B, 601, now) && !a.send(Kind::GIFT, GIFT_SHIELD, B, 602, now + 60000) && a.getWait(Kind::GIFT, B, now + 60000) == Mailbox::GIFT_PAUSE - 60000, "a gift is for someone, and one every 3 minutes for each");
		check(a.send(Kind::GIFT, GIFT_SHIELD, C, 603, now) && a.isWaitingForReceipt(), "two can be on their way");
		c.onNote(C, noteOf(a, A, "Amy"), now);
		check(c.takeReceived(received) && received.mMessage.mKind == Kind::GIFT && received.mMessage.mValue == GIFT_SHIELD && !c.takeReceived(received), "each one gets their own gift only");
		a.onNote(A, noteOf(c, C, "Cream"), now);
		check(a.takeDelivery(delivery) && delivery.mBy == C && delivery.mArrived && !a.takeDelivery(delivery), "and the sender hears about it");
		a.update(now + Mailbox::GIFT_TIME);
		check(a.takeDelivery(delivery) && delivery.mBy == B && !delivery.mArrived && !a.isBusy() && a.getWait(Kind::GIFT, B, now + Mailbox::GIFT_TIME) == 0, "a gift nobody took comes back");

		{
			// A few friends who are gone don't keep the ones that are there from getting something: everything takes turns
			Mailbox full;
			int sent = 0;
			for (uint64_t k = 0; k < 10; ++k)
				sent += full.send(Kind::PRANK, PRANK_WEIGHT, 100 + k, (uint32_t)(900 + k), now) ? 1 : 0;
			full.send(Kind::EMOTE, 3, 0, 950, now);
			std::vector<uint32_t> seen;
			bool emoteAlways = true;
			for (int turn = 0; turn < 6; ++turn)
			{
				full.nextTurn();
				const Note note = noteOf(full, A, "Amy");
				emoteAlways = emoteAlways && note.mMessages.size() == MAX_MESSAGES && note.mMessages[0].mKind == Kind::EMOTE;
				for (const Message& message : note.mMessages)
				{
					if (message.mKind == Kind::PRANK && std::find(seen.begin(), seen.end(), message.mNumber) == seen.end())
						seen.push_back(message.mNumber);
				}
			}
			check(sent == 10 && seen.size() == 10 && emoteAlways, "ten pranks for ten friends: each one is in a note now and then, and the emote always");
			full.update(now + 6 * 60 * 1000);
			check(full.isWaitingForReceipt(), "after 6 minutes they're still on their way");
			full.update(now + Mailbox::GIFT_TIME);
			check(!full.isBusy(), "but not forever");

			// Somebody whose console doesn't answer only blocks their own queue, and all of it can be called back
			Mailbox stuck;
			uint64_t time = now;
			int forOne = 0;
			for (uint32_t k = 0; k < 9; ++k, time += Mailbox::PRANK_PAUSE)
				forOne += stuck.send(Kind::PRANK, PRANK_WEIGHT, B, 1000 + k, time) ? 1 : 0;
			const bool otherIsFine = stuck.send(Kind::PRANK, PRANK_WEIGHT, C, 1020, time);
			stuck.send(Kind::GIFT, GIFT_RINGS, C, 1021, time);
			const bool hadToWait = (stuck.getWait(Kind::PRANK, C, time) > 0);
			const std::vector<Message> canceled = stuck.cancelPranks();
			Mailbox::Delivery nothing;
			check(forOne == (int)Mailbox::MAX_FOR_ONE && otherIsFine && hadToWait && canceled.size() == Mailbox::MAX_FOR_ONE + 1 && stuck.getWait(Kind::PRANK, C, time) == 0 && stuck.isBusy() && !stuck.takeDelivery(nothing) && stuck.cancelPranks().empty(),
				  "six pranks for one friend at most, others still get theirs; canceled ones are gone, the gift isn't");
			full.send(Kind::PRANK, PRANK_BANISH, B, 960, now);
			full.update(now + Mailbox::GIFT_TIME);
			check(full.getWait(Kind::PRANK, B, now + 1000, PRANK_BANISH) == 0, "one that didn't get there doesn't keep the next one waiting");
			uint8_t prank = 0;
			PrankResult result = PrankResult::CAUGHT;
			check(readPrankNews(makePrankNews(PRANK_KNUCKLES, PrankResult::LOST), prank, result) && prank == PRANK_KNUCKLES && result == PrankResult::LOST, "news about any prank fit into a byte");
		}

		// Pranks: like gifts, with a pause of their own
		now += 1000000;
		check(a.send(Kind::GIFT, GIFT_RINGS, B, 610, now) && a.send(Kind::PRANK, PRANK_PIE, B, 611, now) && a.getWait(Kind::PRANK, B, now) == Mailbox::PRANK_PAUSE && !a.send(Kind::PRANK, PRANK_BOX, B, 612, now), "a prank right after a gift is fine, but not two pranks");
		b.onNote(B, noteOf(a, A, "Amy"), now);
		check(b.takeReceived(received) && received.mMessage.mKind == Kind::GIFT && b.takeReceived(received) && received.mMessage.mKind == Kind::PRANK && received.mMessage.mValue == PRANK_PIE, "both arrive");
		a.onNote(A, noteOf(b, B, "Ben"), now);
		check(a.takeDelivery(delivery) && delivery.mArrived && a.takeDelivery(delivery) && delivery.mArrived && delivery.mMessage.mKind == Kind::PRANK && !a.isBusy(), "and the sender hears about both");
		a.update(now + Mailbox::PRANK_PAUSE);
		check(a.getWait(Kind::PRANK, B, now + Mailbox::PRANK_PAUSE) == 0 && a.getWait(Kind::GIFT, B, now + Mailbox::PRANK_PAUSE) > 0, "the next prank can go out before the next gift");
		now += 1000000;
		check(a.send(Kind::PRANK, PRANK_BANISH, B, 620, now) && a.getWait(Kind::PRANK, B, now, PRANK_BANISH) == Mailbox::BANISH_PAUSE && a.getWait(Kind::PRANK, B, now, PRANK_PIE) == Mailbox::BIG_PRANK_PAUSE && a.getWait(Kind::PRANK, C, now, PRANK_BANISH) == 0, "after a banishment: 10 minutes until the next one, 3 for anything else");
		a.update(now + Mailbox::BIG_PRANK_PAUSE);
		check(a.send(Kind::PRANK, PRANK_PIE, B, 621, now + Mailbox::BIG_PRANK_PAUSE) && a.getWait(Kind::PRANK, B, now + Mailbox::BIG_PRANK_PAUSE, PRANK_BANISH) == Mailbox::BANISH_PAUSE - Mailbox::BIG_PRANK_PAUSE, "a pie in between doesn't change that");
		b.onNote(B, noteOf(a, A, "Amy"), now + Mailbox::BIG_PRANK_PAUSE);
		while (b.takeReceived(received)) {}
		a.onNote(A, noteOf(b, B, "Ben"), now + Mailbox::BIG_PRANK_PAUSE);
		while (a.takeDelivery(delivery)) {}
		{
			// Someone nearby: never longer than the pause between two of the short looks
			Rhythm rhythm;
			uint64_t longest = 0, silent = 0, onAir = 0;
			for (uint64_t clock = 0; clock < 1200000; clock += 100)
			{
				silent = rhythm.isOnAir(clock, true) ? 0 : (silent + 100);
				longest = std::max(longest, silent);
				onAir += rhythm.isOnAir(clock, true) ? 1 : 0;
				if (rhythm.isOnAir(clock) && !rhythm.isOnAir(clock, true))
					longest = 1000000;
			}
			check(longest <= Rhythm::QUICK_PERIOD - Rhythm::QUICK_ON_AIR && onAir < 12000 / 2, "with someone nearby it takes seconds, not minutes: " + std::to_string(longest / 1000) + " s at most without listening, on the air " + std::to_string(onAir * 100 / 12000) + "% of the time");
		}

		// Raids
		now += 1000000;
		check(!a.send(Kind::RAID, 7, 0, 650, now) && a.send(Kind::RAID, 7, B, 651, now) && !a.send(Kind::RAID, 8, B, 652, now + Mailbox::RAID_PAUSE - 1) && a.getWait(Kind::RAID, B, now) == Mailbox::RAID_PAUSE && a.getWait(Kind::GIFT, B, now) == 0, "a raid is for someone, and not all the time");
		b.onNote(B, noteOf(a, A, "Amy"), now);
		check(b.takeReceived(received) && received.mMessage.mKind == Kind::RAID && received.mMessage.mValue == 7 && b.send(Kind::RAID_RESULT, 12, A, 653, now) && b.getWait(Kind::RAID_RESULT, A, now) == 0 && b.getWait(Kind::RAID, A, now) == 0, "the result goes right back");
		a.onNote(A, noteOf(b, B, "Ben"), now);
		check(a.takeDelivery(delivery) && delivery.mMessage.mKind == Kind::RAID && delivery.mArrived && a.takeReceived(received) && received.mMessage.mKind == Kind::RAID_RESULT && received.mMessage.mValue == 12 && received.mFrom == B, "and arrives");
		b.onNote(B, noteOf(a, A, "Amy"), now);
		check(b.takeDelivery(delivery) && !b.isBusy(), "with nothing left on the way");
		uint8_t newsPrank = 0;
		PrankResult newsResult = PrankResult::WAITING;
		check(b.send(Kind::PRANK_NEWS, makePrankNews(PRANK_BANISH, PrankResult::DODGED), A, 654, now) && b.getWait(Kind::PRANK, A, now) == 0, "news of a prank go back at any time");
		a.onNote(A, noteOf(b, B, "Ben"), now);
		check(a.takeReceived(received) && received.mMessage.mKind == Kind::PRANK_NEWS && readPrankNews(received.mMessage.mValue, newsPrank, newsResult) && newsPrank == PRANK_BANISH && newsResult == PrankResult::DODGED && !readPrankNews(0xff, newsPrank, newsResult), "and say how it went");
		b.onNote(B, noteOf(a, A, "Amy"), now);
		check(!b.isBusy(), "once");
		a.update(now + Mailbox::GIFT_PAUSE);
		check(a.getWait(Kind::RAID, B, now + Mailbox::GIFT_PAUSE) == Mailbox::RAID_PAUSE - Mailbox::GIFT_PAUSE, "the pause isn't forgotten too early");

		// A lost receipt, and a full box
		now += 1000000;
		Mailbox d, e;
		for (uint32_t k = 0; k < 40; ++k)
		{
			now += 2000;
			d.send(Kind::EMOTE, (uint8_t)(k % NUM_EMOTES), 0, 700 + k, now);
			e.onNote(B, noteOf(d, A, "Amy"), now);
		}
		size_t numReceived = 0;
		while (e.takeReceived(received))
			++numReceived;
		check(numReceived == Mailbox::MAX_WAITING, "with nobody taking them, only a few wait");
		Note eNote = noteOf(e, B, "Ben");
		check(eNote.mReceipts.size() == Mailbox::MAX_WAITING && std::find(eNote.mReceipts.begin(), eNote.mReceipts.end(), 739u) == eNote.mReceipts.end(), "what wasn't taken has no receipt");
		e.onNote(B, noteOf(d, A, "Amy"), now);
		check(e.takeReceived(received) && received.mMessage.mNumber == 739, "so it comes again");

		// Three consoles sending wildly while two of three notes get lost: every gift arrives once, and is known to have arrived
		uint32_t random = 77;
		const auto roll = [&random](uint32_t range) { random = random * 1103515245u + 12345u; return (random >> 8) % range; };
		Mailbox boxes[3];
		const uint64_t ids[3] = { A, B, C };
		std::map<uint32_t, int> sent, arrived, confirmed;
		uint32_t number = 1000;
		for (int second = 0; second < 4 * 3600; ++second)
		{
			now += 1000;
			const uint32_t from = roll(3);
			const uint32_t to = (from + 1 + roll(2)) % 3;
			if (second < 4 * 3600 - 400 && roll(30) == 0 && boxes[from].send(Kind::GIFT, (uint8_t)roll(NUM_GIFTS), ids[to], ++number, now))
				sent[number] = 1;
			const uint32_t speaker = roll(3);
			for (uint32_t k = 0; k < 3; ++k)
			{
				boxes[k].update(now);
				if (k != speaker && roll(3) == 0)
					boxes[k].onNote(ids[k], noteOf(boxes[speaker], ids[speaker], "x"), now);
				while (boxes[k].takeReceived(received))
					++arrived[received.mMessage.mNumber];
				while (boxes[k].takeDelivery(delivery))
					confirmed[delivery.mMessage.mNumber] += delivery.mArrived ? 1 : 100;
			}
		}
		bool once = (sent.size() > 100 && arrived.size() == sent.size() && confirmed.size() == sent.size());
		for (const auto& pair : arrived)
			once = once && pair.second == 1 && confirmed[pair.first] == 1;
		check(once, "with two of three notes lost, each of " + std::to_string(sent.size()) + " gifts arrives exactly once, and its sender knows");
	}

	void raceTalk()
	{
		using namespace n3ds::racetalk;
		const uint64_t A = 11, B = 22, C = 33;
		uint64_t now = 1000000;
		const auto tell = [&now](const Talk& from, uint64_t fromId, Talk& to, uint64_t toId) { to.onSign(toId, fromId, from.getSign(now), now); };
		const auto hostSign = [](const Talk& talk, uint64_t to) { Sign sign; sign.mPhase = Sign::Phase::HOST; sign.mNumber = talk.getNumber(); sign.mTo = to; return sign; };
		bool isHost = false;
		{
			Talk a, b, c;
			check(!a.invite(0, 3, 77, now) && a.invite(B, 3, 77, now) && !a.invite(C, 3, 78, now), "one invitation at a time, for someone");
			tell(a, A, b, B);
			tell(a, A, c, C);
			check(b.getState() == State::INVITED && b.takeNews() == News::INVITED && b.takeNews() == News::NONE && b.getAct() == 3 && b.getPartner() == A && c.getState() == State::IDLE, "only the one it's for hears about it");
			tell(b, B, a, A);
			check(a.getState() == State::INVITING && b.accept(now), "no answer yet, then a yes");
			tell(b, B, a, A);
			check(a.getState() == State::READY_TO_HOST && a.takeStart(isHost, now) && isHost && !a.takeStart(isHost, now), "the one who invited opens the network");
			tell(a, A, b, B);
			check(b.getState() == State::JOINING, "notes that still go out don't look as if it was cancelled");
			Sign wrong = hostSign(a, B);
			wrong.mNumber = 5;
			Talk other = b;
			other.onSign(B, C, hostSign(a, B), now);
			check(other.getState() == State::JOINING, "someone else's network isn't it");
			b.onSign(B, A, hostSign(a, B), now);
			check(b.takeStart(isHost, now) && !isHost && b.getState() == State::IDLE, "and the other one joins once it's there");
			now += 60000;
			tell(a, A, b, B);
			check(b.getState() == State::IDLE && a.getSign(now).mPhase == Sign::Phase::NONE, "afterwards, it's quiet again");
		}
		{
			Talk a, b;
			a.invite(B, 3, 80, now);
			tell(a, A, b, B);
			b.decline(now);
			tell(a, A, b, B);
			check(b.getState() == State::IDLE, "declined once is enough");
			tell(b, B, a, A);
			check(a.getState() == State::IDLE && a.takeNews() == News::DECLINED, "the other one hears about it");
			a.invite(B, 4, 81, now);
			tell(a, A, b, B);
			check(b.getState() == State::INVITED && b.getAct() == 4, "a new invitation gets through");
			a.cancel(now);
			tell(a, A, b, B);
			check(b.getState() == State::IDLE && b.takeNews() == News::CANCELLED, "and goes away if it's cancelled");
			a.invite(B, 4, 82, now);
			now += Talk::INVITE_TIME;
			a.update(now);
			check(a.getState() == State::IDLE && a.takeNews() == News::NO_ANSWER, "no answer at all");
			a.invite(B, 4, 83, now);
			tell(a, A, b, B);
			b.accept(now);
			now += Talk::JOIN_TIME;
			b.update(now);
			check(b.getState() == State::IDLE && b.takeNews() == News::LOST, "or a yes, but then nobody's there");
			tell(a, A, b, B);
			check(b.getState() == State::IDLE, "that invitation doesn't come back");
		}
		{
			// Both at the same time
			Talk a, b;
			a.invite(B, 3, 90, now);
			b.invite(A, 9, 91, now);
			tell(a, A, b, B);
			tell(b, B, a, A);
			check(a.getState() == State::READY_TO_HOST && b.getState() == State::JOINING && a.getAct() == 3 && b.getAct() == 3 && b.getNumber() == a.getNumber(), "both inviting each other is a yes, with the act of one of them");
			Talk c, d;
			c.invite(B, 3, 92, now);
			d.invite(A, 9, 93, now);
			tell(d, B, c, A);
			check(c.getState() == State::INVITING, "in either order");
			tell(c, A, d, B);
			tell(d, B, c, A);
			check(c.getState() == State::READY_TO_HOST && d.getState() == State::JOINING && d.getAct() == 3, "it's the same one's");
		}
	}

	// Two consoles racing over wireless that loses, doubles and swaps packets. The second one starts late and one of them can be slower
	struct RaceTest
	{
		n3ds::race::Session mSides[2];
		uint64_t mGoTimes[2] = { 0, 0 };
		uint32_t mShown[2] = { 0, 0 };		// Frames of the other one
		int mBackwards = 0;
		int mWrong = 0;
		uint32_t mMostBehind = 0;
		uint32_t mNumbers[2] = { 0, 0 };
		uint64_t mNow = 5000;

		explicit RaceTest(uint32_t number = 7) : mSides { n3ds::race::Session(true, 1, 2, number, 1), n3ds::race::Session(false, 2, 1, number, 3) } {}

		// Finish times in frames (0 for never), and how long each frame takes on each side
		void run(uint32_t finishA, uint32_t finishB, int lossPercent, double frameA, double frameB, uint64_t duration, uint32_t seed)
		{
			using namespace n3ds::race;
			const uint32_t finishes[2] = { finishA, finishB };
			const double frameTimes[2] = { frameA, frameB };
			double nextFrame[2] = { 0.0, 0.0 };
			struct InAir { uint64_t mTime; int mTo; std::vector<uint8_t> mData; };
			std::vector<InAir> air;
			uint32_t random = seed;
			const auto roll = [&random](uint32_t range) { random = random * 1103515245u + 12345u; return (random >> 8) % range; };
			const uint64_t start = mNow;
			for (; mNow < start + duration; ++mNow)
			{
				for (int k = 0; k < 2; ++k)
				{
					Session& side = mSides[k];
					if (mNow == start + (k == 0 ? 1200 : 3700))
						side.setReady(mNow);
					if (mGoTimes[k] == 0 && side.getCountdown(mNow) == 0)
					{
						mGoTimes[k] = mNow;
						nextFrame[k] = (double)mNow;
						side.go();
					}
					while (mGoTimes[k] != 0 && (double)mNow >= nextFrame[k])
					{
						nextFrame[k] += frameTimes[k];
						Frame frame;
						++mNumbers[k];
						frame.mX = (uint16_t)(mNumbers[k] * 3);
						frame.mSprite = (uint16_t)(100 + k);
						side.addFrame(frame, (uint16_t)(0x100 + k));
						if (finishes[k] != 0 && side.getTime() == finishes[k])
							side.finish();
						uint16_t zoneAndAct = 0;
						uint32_t index = 0;
						if (side.getNextFrame(frame, zoneAndAct, index))
						{
							mBackwards += (index < mShown[k]) ? 1 : 0;
							mShown[k] = index;
							mWrong += (frame.mX != (uint16_t)(index * 3) || frame.mSprite != 101 - k || zoneAndAct != 0x101 - k) ? 1 : 0;
							if (mNumbers[k] > 300 && mNumbers[1 - k] > index)
								mMostBehind = std::max(mMostBehind, mNumbers[1 - k] - index);
						}
					}
					if ((mNow + k * 13) % 50 == 0)
					{
						const std::vector<uint8_t> packet = side.makePacket(mNow);
						mWrong += (packet.size() > Session::MAX_PACKET_SIZE) ? 1 : 0;
						if ((int)roll(100) >= lossPercent)
							air.push_back({ mNow + 3 + ((lossPercent > 0 && roll(20) == 0) ? 120 : roll(15)), 1 - k, packet });
						if (lossPercent > 0 && roll(10) == 0)
							air.push_back({ mNow + 60, 1 - k, packet });
					}
				}
				for (size_t k = 0; k < air.size(); )
				{
					if (air[k].mTime > mNow)
					{
						++k;
						continue;
					}
					mSides[air[k].mTo].onPacket(air[k].mData.data(), air[k].mData.size(), mNow);
					air.erase(air.begin() + k);
				}
			}
		}
	};

	void liveRace()
	{
		using namespace n3ds::race;
		raceTalk();
		{
			RaceTest race;
			race.run(900, 1000, 0, 16.67, 16.67, 25000, 1);
			const uint64_t difference = (race.mGoTimes[0] > race.mGoTimes[1]) ? (race.mGoTimes[0] - race.mGoTimes[1]) : (race.mGoTimes[1] - race.mGoTimes[0]);
			check(race.mGoTimes[0] >= 5000 + 3700 + Session::COUNTDOWN && race.mGoTimes[1] != 0 && difference < 20, "both start together, once the slower one has loaded (" + std::to_string(difference) + " ms apart)");
			check(race.mSides[0].getOutcome() == Outcome::WON && race.mSides[1].getOutcome() == Outcome::LOST && race.mSides[1].getOtherFinish() == 900 && race.mSides[0].getOtherFinish() == 1000 && race.mSides[0].getOtherCharacter() == 3, "the faster one wins, and both know the times");
			check(race.mWrong == 0 && race.mBackwards == 0 && race.mShown[0] > 500 && race.mMostBehind < 20, "each sees the other one's way, " + std::to_string(race.mMostBehind) + " frames behind at most");
		}
		{
			RaceTest race;
			race.run(1000, 900, 50, 16.67, 16.67, 30000, 2);
			check(race.mSides[0].getOutcome() == Outcome::LOST && race.mSides[1].getOutcome() == Outcome::WON && race.mWrong == 0 && race.mBackwards == 0 && race.mMostBehind < 60, "with half of the packets lost, some doubled and some late, too (" + std::to_string(race.mMostBehind) + " frames behind)");
		}
		{
			// The second console is slower, but took fewer frames
			RaceTest race;
			race.run(1000, 950, 10, 16.67, 22.0, 40000, 3);
			check(race.mSides[0].getOutcome() == Outcome::LOST && race.mSides[1].getOutcome() == Outcome::WON, "a console that's slower doesn't cost its player the race");
			check(race.mWrong == 0 && race.mBackwards == 0, "and the ghosts still run fine");
		}
		{
			RaceTest race;
			race.run(1000, 1000, 10, 16.67, 16.67, 30000, 4);
			check(race.mSides[0].getOutcome() == Outcome::DRAW && race.mSides[1].getOutcome() == Outcome::DRAW, "the very same frame is a draw");
		}
		{
			RaceTest race;
			race.run(600, 0, 10, 16.67, 16.67, 25000, 5);
			check(race.mSides[0].getOutcome() == Outcome::WON && race.mSides[1].getOutcome() == Outcome::LOST && race.mSides[1].getFinish() == 0, "once one took longer than the winner, it's clear, even without an end");
		}
		{
			RaceTest race;
			race.run(0, 0, 0, 16.67, 16.67, 12000, 6);
			check(race.mSides[0].getOutcome() == Outcome::NONE && race.mSides[1].getOutcome() == Outcome::NONE, "still open while both are on their way");
			race.mSides[1].leave();
			const std::vector<uint8_t> bye = race.mSides[1].makePacket(race.mNow);
			race.mSides[0].onPacket(bye.data(), bye.size(), race.mNow);
			check(race.mSides[0].hasOtherLeft() && race.mSides[0].getOutcome() == Outcome::WON, "giving up leaves the other one as the winner");
			check(!race.mSides[0].isLost(race.mNow + 5000) && race.mSides[0].isLost(race.mNow + Session::LOST_AFTER), "silence for a while means the connection's gone");
		}
		{
			RaceTest race;
			race.run(0, 0, 0, 16.67, 16.67, 9000, 7);
			const uint32_t before = race.mSides[0].getTime();
			race.mSides[0].addWaiting(300);
			check(race.mSides[0].getTime() == before + 300, "a pause doesn't stop the clock");

			// Packets of others, and damaged ones
			Session other(true, 1, 2, 8, 1);			// The race before this one
			other.setReady(1);
			const uint32_t known = race.mSides[1].getOtherFinish();
			std::vector<uint8_t> packet = other.makePacket(1);
			race.mSides[1].onPacket(packet.data(), packet.size(), race.mNow + 100000);
			bool heard = !race.mSides[1].isLost(race.mNow + 100000);
			uint32_t random = 9;
			packet = race.mSides[0].makePacket(race.mNow);
			for (int k = 0; k < 20000; ++k)
			{
				std::vector<uint8_t> junk = packet;
				random = random * 1103515245u + 12345u;
				junk[(random >> 8) % junk.size()] ^= (uint8_t)(1 + (random >> 24) % 255);
				race.mSides[1].onPacket(junk.data(), junk.size(), race.mNow + 100000);
				race.mSides[1].onPacket(packet.data(), (random >> 8) % packet.size(), race.mNow + 100000);
			}
			heard |= !race.mSides[1].isLost(race.mNow + 100000);
			check(!heard && race.mSides[1].getOtherFinish() == known, "another race's packets and damaged ones are ignored");
		}
	}

	void onlineMode()
	{
		using namespace n3ds::online;
		Key key;
		for (int k = 0; k < 16; ++k)
			key[k] = (uint8_t)(k * 7 + 1);
		const Code code = getCode(key);
		check(code == 0x1616879a489ef5ull, "the friend code is the one the server calculates (see online/test)");
		const std::string text = formatCode(code);
		printf("        %s\n", text.c_str());
		check(text.size() == 14 && text[4] == '-' && text[9] == '-' && parseCode(text) == code, "written down, it's three groups of four, and reads the same again");
		std::string sloppy;
		for (const char letter : text)
			sloppy += (letter == '-') ? std::string("  ") : std::string(1, (char)tolower(letter == '0' ? 'O' : letter == '1' ? 'l' : letter));
		check(parseCode(sloppy) == code, "also in small letters, without lines, and with O for 0");

		int missed = 0, typos = 0, swapsMissed = 0, swaps = 0;
		for (size_t k = 0; k < text.size(); ++k)
		{
			if (text[k] == '-')
				continue;
			for (int value = 0; value < 32; ++value)
			{
				std::string typo = text;
				typo[k] = getLetter(value);
				if (typo[k] == text[k])
					continue;
				++typos;
				missed += (parseCode(typo) != 0) ? 1 : 0;
			}
		}
		check(typos == 12 * 31 && missed == 0, "every single typo is noticed");
		for (uint64_t k = 1; k < 2000; ++k)
		{
			std::string swapped = formatCode((k * 0x9e3779b97f4a7c15ull) & 0x7fffffffffffffull);
			const size_t at = (k % 3) * 5 + (k / 3 % 3);
			if (swapped[at] == swapped[at + 1])
				continue;
			std::swap(swapped[at], swapped[at + 1]);
			++swaps;
			swapsMissed += (parseCode(swapped) != 0) ? 1 : 0;
		}
		check(swapsMissed * 12 < swaps, "and nearly all swapped neighbors (" + std::to_string(swapsMissed) + " of " + std::to_string(swaps) + " missed)");
		check(parseCode("") == 0 && parseCode("ABCD") == 0 && parseCode(text + "0") == 0 && parseCode("UUUU-UUUU-UUUU") == 0 && parseCode("????-????-????") == 0, "nonsense isn't a code");

		// Contacts
		Contacts contacts;
		contacts.mKey = key;
		Key otherKey = key;
		otherKey[0] = 99;
		const Code other = getCode(otherKey);
		otherKey[0] = 98;
		const Code third = getCode(otherKey);
		check(contacts.add(code) == Contacts::Result::OWN_CODE && contacts.add(other) == Contacts::Result::ADDED && contacts.add(other) == Contacts::Result::KNOWN && contacts.add(third) == Contacts::Result::ADDED, "friends are added once, and never oneself");
		check(contacts.onNote(other, 1234, "Tails the Fox") && contacts.getAll()[0].mName == "Tails the Fox", "with the first note, they get a name");
		check(!contacts.onNote(third, 1234, "Fake") && contacts.getAll()[1].mName.empty(), "nobody can pretend to be another friend");
		check(!contacts.onNote(777, 5, "Stranger"), "and strangers aren't let in");
		Contacts loaded;
		check(loaded.load(contacts.save()) && loaded.mKey == key && loaded.getAll().size() == 2 && loaded.getAll()[0].mCode == other && loaded.getAll()[0].mId == 1234 && loaded.getAll()[0].mName == "Tails the Fox" && loaded.getAll()[1].mName.empty(), "all of that is still there the next time");
		check(!loaded.load("friend junk\nfriend\nkey 12\nkey zz\n") && loaded.getAll().empty() && !loaded.load(""), "a broken file does no harm");
		for (int k = 0; k < 20; ++k)
		{
			otherKey[1] = (uint8_t)k;
			contacts.add(getCode(otherKey));
		}
		check(contacts.getAll().size() == MAX_CONTACTS && contacts.add(12345) == Contacts::Result::FULL && contacts.remove(other) && !contacts.remove(other) && contacts.add(12345) == Contacts::Result::ADDED, "there's room for eight");

		// Letters
		n3ds::friends::Note note;
		note.mId = 42;
		note.mName = "Knuckles";
		note.mLive = note.mTakesMessages = true;
		const std::vector<uint8_t> data = n3ds::friends::makeNote(note);
		const std::vector<uint8_t> request = makeRequest(key, { other, third }, data);
		check(request.size() == 5 + 16 + 1 + 14 + 1 + data.size() && request[21] == 2 && request[36] == data.size(), "the request has everything in its place");
		std::string answer("S3AG\1\5\2", 7);
		for (const Code from : { other, third })
		{
			for (int k = 0; k < 7; ++k)
				answer += (char)(from >> (k * 8));
			answer += (char)data.size();
			answer.append((const char*)data.data(), data.size());
		}
		int pause = 0;
		std::vector<Letter> letters;
		n3ds::friends::Note received;
		check(readAnswer(answer, pause, letters) && pause == 5 && letters.size() == 2 && letters[1].mFrom == third && n3ds::friends::readNote(letters[1].mNote.data(), letters[1].mNote.size(), received) && received.mName == "Knuckles", "letters from two friends arrive");
		bool refused = true;
		for (size_t size = 0; size < answer.size(); ++size)
			refused = refused && !readAnswer(answer.substr(0, size), pause, letters);
		check(refused && !readAnswer("<html>Not the server</html>", pause, letters), "and half an answer, or something else, is refused");
	}

	void modFaces()
	{
		using namespace n3ds::emotes;
		const std::pair<const char*, Face> NAMES[] =
		{
			{ "JUWL-Mighty", Face::MIGHTY }, { "MIGHTY", Face::MIGHTY }, { "Juwl Amy", Face::AMY }, { "RAY", Face::RAY }, { "CHARACTER_FANG", Face::FANG }, { "FabChaotix Fang - MISCfit", Face::FANG },
			{ "MISCfit Cream", Face::CREAM }, { "RougeRefreshed", Face::ROUGE }, { "METALSONIC", Face::METAL }, { "Metal Sonic", Face::METAL }, { "MKII", Face::MECHA }, { "Ultimate Mecha Sonic-MISC", Face::MECHA },
			{ "Eggman Rampage (MISC)", Face::EGGMAN }, { "3D2DSHADOW", Face::SHADOW }, { "All Extra 3D in 2D Shadow", Face::SHADOW }, { "Blaze", Face::BLAZE }, { "CHARACTER_VECTOR", Face::VECTOR }, { "NORBERT", Face::NORBERT },
			{ "", Face::SONIC }, { "SONIC", Face::SONIC }, { "Gray Sonic", Face::SONIC }, { "Array", Face::SONIC }, { "Dreamy", Face::SONIC }, { "Scream", Face::SONIC }, { "Metallic Madness", Face::SONIC }, { "New Fangled", Face::SONIC }, { "Tikal", Face::SONIC }
		};
		std::string wrong;
		for (const auto& pair : NAMES)
		{
			if (findFace(pair.first) != pair.second)
				wrong += std::string(" ") + pair.first;
		}
		check(wrong.empty(), "characters from mods are recognized by their names, and nobody else is" + wrong);

		// What goes to a friend is only the name, cut to what fits
		bool same = true;
		for (int k = (int)Face::AMY; k < (int)Face::_NUM; ++k)
		{
			n3ds::Look look;
			look.setName(getName((Face)k));
			same = same && findFace(look.mName) == (Face)k;
		}
		check(same, "each one is still recognized by a friend");

		std::set<std::vector<uint32_t>> pictures;
		bool inside = true;
		for (int face = 0; face < (int)Face::_NUM; ++face)
		{
			for (uint8_t emote = 0; emote < 6; ++emote)
			{
				std::vector<uint32_t> pixels(24 * 24 + 1, 0x12345678);
				paint(pixels.data(), 24, (Face)face, emote);
				inside = inside && pixels.back() == 0x12345678 && (pixels[12 + 12 * 24] >> 24) == 0xff && (pixels[0] >> 24) == 0;
				pictures.insert(pixels);
			}
		}
		check(inside && pictures.size() == (size_t)Face::_NUM * 6, "each face looks different with each emote");

		n3ds::Look unknown;
		unknown.setName("TIKAL");
		unknown.setColor(n3ds::Look::FUR, 0xff2060f0);
		unknown.setColor(n3ds::Look::SKIN, 0xff90b4fc);
		std::vector<uint32_t> recolored(24 * 24), sonic(24 * 24);
		paint(recolored.data(), 24, Face::SONIC, 1, unknown);
		paint(sonic.data(), 24, Face::SONIC, 1);
		check(recolored != sonic, "somebody unknown gets Sonic's in other colors");

		bool fits = true;
		for (const int size : { 24, 48 })
		{
			for (const int source : { 1, 16, 24, 64 })
			{
				const std::vector<uint32_t> picture(source * (source + 1) / 2 + source * source, 0xff4080c0);
				std::vector<uint32_t> pixels(size * size + 1, 0x12345678);
				paintPortrait(pixels.data(), size, picture.data(), source, source, 1, 0xff2060f0);
				fits = fits && pixels.back() == 0x12345678 && pixels[size / 2 + size / 2 * size] == 0xff4080c0;
				paintPortrait(pixels.data(), size, picture.data(), source, (source + 1) / 2, 4, 0xff2060f0);
				fits = fits && pixels.back() == 0x12345678;
			}
		}
		check(fits, "a mod's own picture fits into its frame, whatever its size");
	}

	void looks()
	{
		using n3ds::Look;
		// Two small characters: a red one with a peach face, and a black one. The colors are 0xAABBGGRR
		const uint32_t O = 0xff242424, R = 0xff2400d8, D = 0xff24006c, P = 0xff90b4fc, W = 0xfffcfcfc, B = 0xfffc6c00, K = 0xff403838, _ = 0;
		const std::vector<uint32_t> ball = { _, O, O, O, O, _,  O, W, R, R, R, O,  O, R, R, R, D, O,  O, R, R, D, D, O,  _, O, O, O, O, _ };
		const std::vector<uint32_t> standing = { _, O, O, O, O, _,  O, R, R, R, O, _,  O, R, P, P, O, _,  O, R, P, P, P, O,  _, O, D, D, O, _,  _, W, W, W, W, _,  _, R, _, R, _, _,  _, W, _, W, _, _,
												 _, W, _, W, _, _,  _, D, _, D, _, _,  B, B, B, B, B, B,  _, _, _, _, _, _ };
		Look red;
		check(!red.isSet() && red.recolor(0xffe85828) == 0xffe85828, "without a look, Sonic stays blue");
		red.findColors(ball.data(), 6, 5, standing.data(), 6, 12);
		const auto isClose = [](uint32_t a, uint32_t b) { for (int k = 0; k < 24; k += 8) { if (std::abs((int)((a >> k) & 0xff) - (int)((b >> k) & 0xff)) > 8) return false; } return true; };
		check(red.isSet() && isClose(red.getColor(Look::FUR), R) && isClose(red.getColor(Look::SKIN), P) && isClose(red.getColor(Look::SHOES), B), "a character's main colors are found: fur, skin and shoes");
		std::vector<uint32_t> darkBall = ball;
		for (uint32_t& color : darkBall)
			color = (color == R || color == D) ? K : color;
		Look dark;
		dark.findColors(darkBall.data(), 6, 5, standing.data(), 6, 12);
		check(isClose(dark.getColor(Look::FUR), K), "even black fur");
		Look nothing;
		nothing.findColors(nullptr, 0, 0, nullptr, 0, 0);
		check(nothing.isSet(), "and pictures without anything do no harm");

		const uint32_t light = red.recolor(0xfffc6c48), middle = red.recolor(0xffd82424), low = red.recolor(0xff902424);
		check((light & 0xff) > (low & 0xff) && isClose(middle, R) && (middle & 0xff) > ((middle >> 16) & 0xff) * 3, "Sonic's blue turns into its fur, light and dark");
		check(red.recolor(W) == W && red.recolor(O) == O && red.recolor(0x00d82424) >> 24 == 0, "white gloves, black outlines and transparency stay");
		check(isClose(red.recolor(0xff0000fc), B), "his shoes change, too");

		red.setName(" MIGHTY\n THE ARMADILLO ");
		red.mHash = Look::makeHash(0x123456789abcdef0ull);
		check(red.mName == "MIGHTY THE A" && red.mHash != 0 && red.mHash <= 0xffffff && Look::makeHash(0) != 0, "the name is cut to what fits");
		n3ds::friends::Note note;
		note.mId = 5;
		note.mName = "Ben";
		note.mCharacters = 1;
		note.mRhythm = 4711;
		note.mMedalLevel = 12;
		note.mLook = red;
		std::vector<uint8_t> data = n3ds::friends::makeNote(note);
		n3ds::friends::Note got;
		check(n3ds::friends::readNote(data.data(), data.size(), got) && got.mLook == red && got.mRhythm == 4711 && got.mMedalLevel == 12, "it goes along with the note");
		check(n3ds::friends::readNote(data.data(), n3ds::friends::B133_NOTE_SIZE, got) && !got.mLook.isSet() && got.mName == "Ben" && got.mCharacters == 1, "a note from b133 works without it");
		uint32_t random = 5;
		bool good = true;
		for (int k = 0; k < 20000; ++k)
		{
			for (size_t i = 178; i < data.size(); ++i)
			{
				random = random * 1103515245u + 12345u;
				data[i] = (uint8_t)(random >> 16);
			}
			good &= n3ds::friends::readNote(data.data(), data.size(), got) && got.mLook.mName.size() <= Look::NAME_LENGTH && std::all_of(got.mLook.mName.begin(), got.mLook.mName.end(), [](char ch) { return ch >= 0x20 && ch < 0x7f; });
		}
		check(good, "whatever name comes in, it can be shown");

		// In a race
		n3ds::race::Session one(true, 1, 2, 7, 1), two(false, 2, 1, 7, 1), other(false, 2, 1, 8, 1);
		check(one.makeLookPacket().empty(), "Sonic himself needs no packet for his look");
		one.setLook(red);
		std::vector<uint8_t> packet = one.makeLookPacket();
		two.onPacket(packet.data(), packet.size(), 1000);
		other.onPacket(packet.data(), packet.size(), 1000);
		check(two.getOtherLook() == red && !other.getOtherLook().isSet() && !two.isConnected(), "in a race the look has a packet of its own, and only counts for that race");
		packet[21] ^= 1;
		n3ds::race::Session three(false, 2, 1, 7, 1);
		three.onPacket(packet.data(), packet.size(), 1000);
		three.onPacket(packet.data(), 20, 1000);
		check(!three.getOtherLook().isSet(), "a damaged one is ignored");

		// And in the log
		n3ds::passersby::Log log;
		log.onSeen(note, 5000);
		note.mId = 6;
		note.mName = "Look 5";
		note.mLook = Look();
		log.onSeen(note, 5001);
		n3ds::passersby::Log copy;
		copy.fromText(log.toText());
		check(copy.toText() == log.toText() && copy.getPeople().size() == 2 && copy.find(5)->mLook == red && !copy.find(6)->mLook.isSet() && copy.find(6)->mName == "Look 5", "the log remembers it");
		note.mId = 5;
		note.mName = "Ben";
		note.mActivity = n3ds::friends::Activity::RACING;
		log.onSeen(note, 5002);
		check(log.find(5)->mLook == red, "also when a beacon doesn't tell");
		n3ds::passersby::Log full;
		for (int k = 1; k <= 101; ++k)
		{
			note.mId = (uint64_t)k;
			note.mActivity = n3ds::friends::Activity::MENU;
			note.mLook = red;
			full.onSeen(note, 5000 + k * 100);
		}
		copy.fromText(full.toText());
		check(copy.getPeople().size() == n3ds::passersby::Log::MAX_PEOPLE && copy.toText() == full.toText(), "for as many people as there's room for");
	}

	// Co-op: what happened in the act has to arrive exactly once and in order, no matter what gets lost, doubled or swapped on the way
	void coopEvents()
	{
		using namespace n3ds::race;
		Session sides[2] = { Session(true, 1, 2, 0xfffffffeu, 1), Session(false, 2, 1, 0xfffffffeu, 2) };
		Session plain(false, 2, 1, 0xfffffffeu, 2);
		check(sides[0].makeTeamPacket().empty(), "a race has no team packets");
		for (Session& side : sides)
			side.setTeam();
		struct InAir { uint64_t mTime; int mTo; std::vector<uint8_t> mData; };
		std::vector<InAir> air;
		uint32_t random = 4711;
		const auto roll = [&random](uint32_t range) { random = random * 1103515245u + 12345u; return (random >> 8) % range; };
		uint64_t now = 1000;
		uint16_t sent[2] = { 0, 0 };
		uint16_t got[2] = { 0, 0 };
		bool inOrder = true;
		size_t biggest = 0;
		const auto run = [&](int ticks, int eventsPerTick, uint32_t loss)
		{
			for (int tick = 0; tick < ticks; ++tick)
			{
				now += 50;
				for (int k = 0; k < 2; ++k)
				{
					for (int n = (int)roll((uint32_t)eventsPerTick + 1); n > 0; --n)
					{
						Event event;
						event.mKind = (uint8_t)(1 + sent[k] % 5);
						event.mValue = sent[k]++;
						event.mExtra = (uint16_t)(event.mValue * 7);
						sides[k].addEvent(event);
					}
					for (const std::vector<uint8_t>& packet : { sides[k].makeTeamPacket(), sides[k].makePacket(now) })
					{
						biggest = std::max(biggest, packet.size());
						for (int copies = (roll(100) < loss) ? 0 : (roll(100) < 10) ? 2 : 1; copies > 0; --copies)
							air.push_back({ now + roll(160), 1 - k, packet });
					}
				}
				for (size_t k = 0; k < air.size(); )
				{
					if (air[k].mTime > now) { ++k; continue; }
					sides[air[k].mTo].onPacket(air[k].mData.data(), air[k].mData.size(), now);
					plain.onPacket(air[k].mData.data(), air[k].mData.size(), now);
					air.erase(air.begin() + k);
				}
				for (int k = 0; k < 2; ++k)
				{
					Event event;
					while (sides[k].takeEvent(event))
					{
						inOrder &= (event.mValue == got[k] && event.mExtra == (uint16_t)(event.mValue * 7) && event.mKind == 1 + event.mValue % 5);
						++got[k];
					}
				}
			}
		};
		sides[0].accessMyState().mPostNumber = 3;
		sides[0].accessMyState().mPost[31] = 77;
		sides[0].accessMyState().mWorld = 0x12345678;
		sides[1].accessMyState().mFlags = 5;
		run(400, 4, 30);
		run(60, 0, 30);
		check(inOrder && got[0] == sent[1] && got[1] == sent[0] && sent[0] > 500, "every event arrives once and in order, with a third of the packets lost");
		check(biggest <= 48 + TeamState::POST_SIZE + Session::EVENTS_PER_PACKET * 5 && biggest < 1000, "and the packets stay small");
		check(sides[1].getTheirState().mPostNumber == 3 && sides[1].getTheirState().mPost[31] == 77 && sides[1].getTheirState().mWorld == 0x12345678 && sides[0].getTheirState().mFlags == 5, "the star post, the checksum and the flags too");

		// The next act: one of them is there earlier. Nothing from the last one may get mixed in
		sides[0].addEvent(Event());
		sides[0].nextRound();
		sent[0] = got[1] = 0;
		check(sides[0].getRound() == 1 && sides[0].getTheirState().mFlags == 0 && sides[0].isConnected() && sides[0].isTeam() && sides[0].getOtherCharacter() == 2, "the next act starts fresh, with the same friend");
		for (uint16_t k = 0; k < 100; ++k)
		{
			Event event;
			event.mKind = (uint8_t)(1 + sent[0] % 5);
			event.mValue = sent[0]++;
			event.mExtra = (uint16_t)(event.mValue * 7);
			sides[0].addEvent(event);
		}
		run(30, 0, 30);
		check(inOrder && got[1] == 0 && sides[1].hasOtherMovedOn() && !sides[0].hasOtherMovedOn() && !sides[0].isLost(now) && !sides[1].isLost(now), "one act apart, they know about each other, but don't mix things up");
		sides[1].nextRound();
		sent[1] = got[0] = 0;
		run(100, 3, 30);
		run(60, 0, 30);
		check(inOrder && got[0] == sent[1] && got[1] == sent[0] && sent[0] > 100 && !sides[1].hasOtherMovedOn(), "together again, all of it arrives, even with the number starting from zero again");

		// Goodbye counts in any act
		sides[0].nextRound();
		sides[0].leave();
		std::vector<uint8_t> packet = sides[0].makePacket(now);
		sides[1].onPacket(packet.data(), packet.size(), now);
		check(sides[1].hasOtherLeft(), "leaving counts, no matter in which act the other one is");
		check(!plain.hasOtherLeft() && plain.getOtherCharacter() == 1, "and a race takes no notice of all that");

		Session strict(false, 2, 1, 7, 2);
		Session source(true, 1, 2, 7, 1);
		strict.setTeam();
		source.setTeam();
		source.addEvent(Event());
		packet = source.makeTeamPacket();
		bool ignored = true;
		for (size_t k = 0; k < packet.size(); ++k)
		{
			std::vector<uint8_t> damaged = packet;
			damaged[k] ^= 0x10;
			strict.onPacket(damaged.data(), damaged.size(), now);
			strict.onPacket(packet.data(), k, now);
			Event event;
			ignored &= !strict.takeEvent(event);
		}
		check(ignored, "damaged or cut packets are ignored");
	}

	void passersbyLog()
	{
		using namespace n3ds::passersby;
		n3ds::friends::Note note;
		Log log;
		uint32_t now = 66738000;
		const auto see = [&](uint64_t id, const char* name) { note.mId = id; note.mName = name; return log.onSeen(note, now); };
		note.mCharacters = 2;
		note.mMedalLevel = 5;
		check(see(1, "Amy") == Meeting::FIRST && see(1, "Amy") == Meeting::NONE && log.takeChanged() && !log.takeChanged(), "someone new gets into the log, once");
		now += 30;
		check(see(1, "Amy") == Meeting::NONE && see(2, "Ben Blue") == Meeting::FIRST && log.getPeople()[0].mId == 2, "still there half an hour later: the same meeting. The latest one comes first");
		now += 70;
		note.mMedalLevel = 7;
		check(see(1, "Amy Rose") == Meeting::AGAIN && log.getPeople()[0].mId == 1 && log.find(1)->mMeetings == 2 && log.find(1)->mName == "Amy Rose" && log.find(1)->mMedalLevel == 7 && log.find(1)->mFirstMet == 66738000, "gone for an hour, it's a new one; and the new name is kept");
		note.mActivity = n3ds::friends::Activity::SWAPPING_GHOSTS;
		note.mCharacters = 0;
		see(1, "Amy Rose");
		check(log.find(1)->mCharacters == 2, "beacons that don't tell the character don't change it");
		log.onEvent(1, Event::GIFT_SENT);
		log.onEvent(1, Event::PRANK_GOT);
		log.onEvent(2, Event::RACE_WON);
		log.onEvent(2, Event::RACE_WON);
		log.onEvent(2, Event::RACE_LOST);
		log.onEvent(9, Event::RACE_LOST);

		Log copy;
		copy.fromText(log.toText());
		check(copy.toText() == log.toText() && copy.getPeople().size() == 2 && copy.find(2)->mRacesWon == 2 && copy.find(2)->mRacesLost == 1 && copy.find(2)->mName == "Ben Blue" && copy.find(1)->mGiftsSent == 1 && copy.find(1)->mPranksGot == 1, "saved and loaded, it's the same");
		std::string text = log.toText();
		copy.fromText(text.substr(0, text.size() - 5));
		check(copy.getPeople().size() == 1, "a file cut short still gives the ones before");
		copy.fromText("passersby 1\nnonsense\n\n" + text.substr(text.find('\n') + 1) + text.substr(text.find('\n') + 1));
		check(copy.getPeople().size() == 2, "broken lines and doubles are left out");
		copy.fromText("something else");
		check(copy.getPeople().empty(), "and another file isn't read at all");

		// A lot of people
		see(1, "Amy Rose");
		for (uint32_t k = 0; k < 500; ++k)
		{
			now += 100;
			see(1000 + k, "Someone");
			if (k % 20 == 0)
				see(2, "Ben Blue");
		}
		check(log.getPeople().size() == Log::MAX_PEOPLE && nullptr != log.find(2) && log.find(2)->mMeetings > 20 && nullptr != log.find(1499), "with too many, the old ones met just once go, regulars stay");

		check(describeDate(0) == "Jan 1, 1900" && describeDate(46378u * 1440) == "Dec 24, 2026" && describeDate(45350u * 1440 + 1439) == "Mar 1, 2024" && describeDate(45349u * 1440) == "Feb 29, 2024", "dates: " + describeDate(46378u * 1440));

		// The real one
		note.mActivity = n3ds::friends::Activity::MENU;
		note.mId = 77;
		note.mName = "Cream";
		n3ds::passersby::onSeen(note);
		n3ds::passersby::onEvent(77, Event::RACE_DRAWN);
		for (int k = 0; k < 300; ++k)
			n3ds::passersby::update(1.0f / 60.0f);
		n3ds::filewriter::waitUntilDone();
		copy.fromText(readFile("sdmc:/3ds/sonic3air/savedata/3ds_passersby.txt"));
		check(nullptr != copy.find(77) && copy.find(77)->mName == "Cream" && copy.find(77)->mRacesDrawn == 1, "the log gets saved a moment after a change");
	}

	void passersbyReload()
	{
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_passersby.txt") << "passersby 1\n000000000000004d 1 66738000 66738000 66738000 1 7 0 0 0 0 0 0 1 Cream\n";
		const n3ds::passersby::Person* person = n3ds::passersby::get().find(77);
		check(nullptr != person && person->mName == "Cream" && person->mMeetings == 1 && person->mRacesDrawn == 1, "the log is still there after a restart");

		// Met someone and left the game right away
		n3ds::friends::Note note;
		note.mId = 78;
		note.mName = "Vanilla";
		n3ds::passersby::onSeen(note);
		n3ds::passersby::update(0.016f);
		n3ds::passersby::save();
		n3ds::filewriter::waitUntilDone();
		check(readFile("sdmc:/3ds/sonic3air/savedata/3ds_passersby.txt").find("Vanilla") != std::string::npos, "someone met just before leaving the game is saved");
		const int before = fake::getWriteCalls();
		n3ds::passersby::save();
		n3ds::filewriter::waitUntilDone();
		check(fake::getWriteCalls() == before, "... once");
	}

	void ringBank()
	{
		using namespace n3ds::ringbank;
		// The list of prizes: always more rings, and no theme or prank twice
		bool rising = true;
		for (uint32_t k = 1; k < 200; ++k)
			rising = rising && getPrize(k).mRings > getPrize(k - 1).mRings;
		check(rising, "each prize takes more rings than the one before");

		Bank bank;
		Prize prize;
		uint64_t rings = 0, size = 0;
		bank.getLevel(120, rings, size);
		check(!bank.isFull(getPrize(0).mRings - 1) && !bank.take(getPrize(0).mRings - 1, prize) && rings == 120 && size == getPrize(0).mRings, "one ring short: nothing yet");
		check(bank.take(getPrize(0).mRings, prize) && prize.mKind == getPrize(0).mKind && bank.isTaken(prize.mKind, prize.mValue) && !bank.isTaken(getPrize(2).mKind, getPrize(2).mValue) && !bank.take(getPrize(0).mRings, prize), "the first prize, once");
		bank.getLevel(getPrize(0).mRings, rings, size);
		check(rings == 0 && size == getPrize(1).mRings - getPrize(0).mRings, "then the tank is empty again");
		bank.getLevel(1000000, rings, size);
		check(rings == size, "it never has more in it than fits");
		bank.getLevel(3, rings, size);
		check(rings == 0, "with a journal that started over it's empty");
		int prizes = 0;
		while (bank.take(100000, prize))
			++prizes;
		check(prizes == 17 && !bank.isFull(100000), "a lot of rings at once: all the prizes, one after the other (" + std::to_string(prizes) + ")");

		// Friends
		Bank shared;
		check(shared.onFriend(5, 30, 100) == 30 && shared.onFriend(6, 50000, 100) == Bank::FIRST_TIME && shared.getFromFriends() == 30 + Bank::FIRST_TIME, "someone new brings what they have, up to a limit");
		check(shared.onFriend(5, 30, 100) == 0 && shared.onFriend(5, 45, 100) == 15 && shared.onFriend(0, 45, 100) == 0, "after that, only new ones count");
		check(shared.onFriend(5, 10, 100) == 0 && shared.onFriend(5, 25, 100) == 15, "a friend who started over takes nothing away");
		const uint32_t first = shared.onFriend(6, 51000, 100);
		const uint32_t second = shared.onFriend(6, 90000, 100);
		check(first == 1000 && first + second + Bank::FIRST_TIME == Bank::MAX_PER_DAY && shared.onFriend(6, 90100, 100) == 0 && shared.onFriend(6, 90200, 101) == 100, "there's a limit per day");
		shared.take(5000, prize);

		Bank copy;
		copy.fromText(shared.toText());
		check(copy.toText() == shared.toText() && copy.getNumTaken() == 1 && copy.getFromFriends() == shared.getFromFriends() && copy.onFriend(6, 90200, 101) == 0, "saved and loaded, it's the same");
		copy.fromText("ringbank 1\ntaken=2\nnonsense\nfriends=77\n0000000000000005 1 2 3\n0000000000000005 9 9 9\nfriends=9");
		check(copy.getNumTaken() == 2 && copy.getFromFriends() == 77 && copy.onFriend(5, 3, 2) == 2, "broken lines, doubles and a last line cut off are left out");
		copy.fromText("something else\ntaken=5\n");
		check(copy.getNumTaken() == 0, "another file isn't read at all");
		for (uint64_t k = 1; k <= 500; ++k)
		{
			copy.onFriend(1000 + k, 10, 5);
			copy.onFriend(7, 10 + k, 5);
		}
		check(copy.toText().size() < 16000 && copy.getFromFriends() == 500 * 10 + 510, "a lot of friends: the old ones go, regulars stay");

		// Upgrades
		Bank shop;
		check(!shop.buy(Upgrade::BADNIK_RADAR, getUpgradePrice(Upgrade::BADNIK_RADAR) - 1) && shop.getStation() == -1 && shop.payInterest(20261224) == 0, "one ring short of an upgrade; nothing pays or plays by itself");
		check(!shop.buy(Upgrade::LURE, 100000) && shop.getBalance(100000) == 100000, "a lure is no use without the radar");
		check(shop.buy(Upgrade::BADNIK_RADAR, 1000) && !shop.buy(Upgrade::BADNIK_RADAR, 1000) && shop.has(Upgrade::BADNIK_RADAR) && shop.getBalance(1000) == 1000 - getUpgradePrice(Upgrade::BADNIK_RADAR), "the radar, once, and it's paid");
		check(shop.getTotal(1000) == 1000 && shop.isFull(1000), "buying takes nothing out of the tank");
		check(shop.getBalance(5) == 0, "with a journal that started over there's nothing to spend, and not a lot of it");
		{
			Bank idle;
			idle.onMinute();
			const bool one = (idle.getRingsPerMinute() == 1 && idle.getInterest() == 1 && !idle.takeChanged());
			check(one && idle.buyVault(1, 1000000) && idle.buy(Upgrade::SAVINGS, 1000000) && idle.getRingsPerMinute() == 3, "the bank makes a ring a minute, and more with a second vault and savings");
			check(idle.upgradeVault(1, 1000000) && idle.getRingsPerMinute() == 4 && idle.upgradeVault(1, 1000000) && idle.getRingsPerMinute() == 4 && idle.upgradeVault(1, 1000000) && idle.getRingsPerMinute() == 5 && idle.buyVault(7, 1000000) && idle.getRingsPerMinute() == 8, "better vaults make more a minute, and expensive ones start with more");
			bool isWorthIt = true;
			for (uint32_t level = 1; level <= 200; ++level)
			{
				uint32_t rate = 0, heists = 0;
				for (int vault = 0; vault < NUM_VAULTS; ++vault)
				{
					rate += getVaultRate(vault, level);
					heists += getHeistBonus(HEIST_RINGS, vault, level, 1);
				}
				// A heist takes about three minutes
				isWorthIt = isWorthIt && (heists / NUM_VAULTS * 2 >= rate * 3 * 3);
			}
			check(isWorthIt, "one heist always pays at least half more than what all vaults together make in that time, even against the weakest robbers");
		}
		check(shop.buy(Upgrade::SAVINGS, 5000) && shop.payInterest(20261224) == INTEREST && shop.payInterest(20261224) == 0 && shop.payInterest(20261225) == INTEREST && shop.getInterest() == 2 * INTEREST && shop.getTotal(0) == 2 * INTEREST, "interest, once a day");
		{
			Bank owner;
			owner.buyVault(1, 1000000);
			for (int k = 0; k < 3; ++k)
				owner.upgradeVault(1, 1000000);
			check(owner.getDailyPay() == INTEREST + 50 + 30, "Robotnik pays more with more vaults and better ones");
		}
		shop.setStation(7);

		// The Vault Defense and the lucky ring
		const uint64_t before = shop.getInterest();
		check(getHeistBonus(0, 0, 1, 1) == 0 && getHeistBonus(29, 0, 1, 1) == 58 && getHeistBonus(HEIST_RINGS, 0, 1, 1) == 100 && getHeistBonus(-3, 0, 1, 1) == 0, "each ring saved counts, and all of them a lot more");
		check(getHeistBonus(HEIST_RINGS, 2, 3, 4) == 190, "a better vault and better robbers pay more");
		check(shop.isHeistOpen(0, 20261225) && shop.payHeist(0, 20261225, 0, 300, false) == 0 && shop.isHeistOpen(0, 20261225) && shop.payHeist(0, 20261225, 10, 1500, false) == 20 && !shop.isHeistOpen(0, 20261225) && shop.payHeist(0, 20261225, 5, 900, false) == 0, "the best defense of the day pays, not each one");
		check(shop.getVault(0).mHeist == 1 && shop.payHeist(0, 20261225, 30, 1200, false) == 80 && shop.getVault(0).mHeist == 2 && shop.payHeist(0, 20261225, 99, 100, false) == 10 && shop.getVault(0).mHeist == 3, "beaten robbers come back stronger");
		check(shop.payHeist(0, 20261225, 0, 1, false) == 0 && shop.getVault(0).mHeist == 2 && shop.payHeist(0, 20261225, 30, 1, true) == 220 && shop.payHeist(0, 20261225, 14, 1, false) == 0 && shop.getVault(0).mHeist == 3, "and weaker when they got everything; an alarm pays twice, on top");
		check(shop.getVault(0).mBestScore == 1500 && shop.isHeistOpen(0, 20261226) && !shop.isHeistOpen(1, 20261226) && shop.payHeist(0, 20261226, 15, 4000, false) == 36 && shop.getVault(0).mBestScore == 4000 && shop.getInterest() == before + 366, "the next day it pays again, and the record stays");
		check(shop.isLuckyRingOpen(20261225) && shop.payLuckyRing(20261225) == LUCKY_RING && shop.payLuckyRing(20261225) == 0 && !shop.isLuckyRingOpen(20261225) && shop.payLuckyRing(20261226) == LUCKY_RING, "one lucky ring a day");

		// The Ring Rush: ring for ring, but only the best one of the day
		{
			Bank rush;
			check(rush.payRush(20261225, 300) == 300 && rush.payRush(20261225, 250) == 0 && rush.payRush(20261225, 420) == 120 && rush.getRushToday(20261225) == 420 && rush.getInterest() == 420, "the best Ring Rush of the day gets paid");
			check(rush.payRush(20261226, 100) == 100 && rush.getRushBest() == 420 && rush.getNumRushes() == 4 && rush.getRushToday(20261226) == 100 && rush.getRushToday(20261225) == 0, "and the next day it pays again");
			check(!rush.announceRush(4000) && rush.announceRush(4600) && !rush.announceRush(9000), "it's announced once, with 5,000 rings");
			Bank rushAgain;
			rushAgain.fromText(rush.toText());
			check(rushAgain.toText() == rush.toText() && rushAgain.getRushBest() == 420 && !rushAgain.announceRush(9000), "all of that is saved, too");
		}

		// The heist of the day, jackpots and raids
		{
			Bank day;
			check(day.isDailyOpen(20261225) && day.payDaily(20261225, 0, 900) == 0 && day.isDailyOpen(20261225) && day.payDaily(20261225, 10, 700) == 40 && day.payDaily(20261225, 5, 100) == 0 && day.payDaily(20261225, 30, 9000) == 160 && !day.isDailyOpen(20261225), "the heist of the day pays 200 rings at most");
			check(day.getDailyBest(20261225) == 9000 && day.getDailyBest(20261226) == 0 && day.payDaily(20261226, -4, 50) == 0 && day.getDailyBest(20261226) == 50, "its record is a new one each day");
			check(day.payHeist(0, 20261226, 10, 1, false, 2) == 20 + 2 * JACKPOT && day.payHeist(0, 20261226, 10, 1, false, 2) == 0, "a jackpot counts for the best try, too, so nobody can collect it again and again");
			uint32_t paid = 0;
			for (int k = 0; k < 10; ++k)
				paid += day.payRaid(20261226, 60);
			check(paid == 60 * MAX_PAID_RAIDS && day.payRaid(20261227, 0) == 0 && day.payRaid(20261227, 12) == 12, "only a few raids a day pay");
			Bank dayAgain;
			dayAgain.fromText(day.toText());
			check(dayAgain.toText() == day.toText() && dayAgain.getDailyBest(20261226) == 50, "all of that is saved");
		}

		// More vaults
		{
			Bank rich;
			check(rich.ownsVault(0) && !rich.ownsVault(1) && !rich.setCurrentVault(1) && !rich.buyVault(1, 4999) && !rich.upgradeVault(1, 90000), "the first vault is there, the others cost something");
			check(rich.buyVault(1, 5600) && !rich.buyVault(1, 50000) && rich.getCurrentVault() == 1 && rich.getBalance(5600) == 600 && rich.isHeistOpen(1, 20261225), "a new vault, right in");
			check(rich.upgradeVault(1, 5600) && !rich.upgradeVault(1, 5600) && rich.upgradeVault(1, 5750) && rich.getVault(1).mLevel == 3 && rich.getBalance(5750) == 0 && rich.getLuckyRing() == LUCKY_RING + 10, "each level costs more than the one before");
			for (int k = 0; k < 500; ++k)
				rich.upgradeVault(1, 1000000000);
			check(rich.getVault(1).mLevel == 503, "and there's always another one");
			Bank handy;
			check(!handy.buyGadget(Gadget::OIL, 499) && handy.buyGadget(Gadget::OIL, 500) && !handy.buyGadget(Gadget::OIL, 1499) && handy.buyGadget(Gadget::OIL, 1500) && handy.getGadgetLevel(Gadget::OIL) == 2 && handy.getBalance(1500) == 0, "gadgets, level by level");
			for (int k = 0; k < 9; ++k)
				handy.buyGadget(Gadget::OIL, 100000);
			check(handy.getGadgetLevel(Gadget::OIL) == MAX_GADGET_LEVEL && handy.getBalance(100000) == 100000 - 500 * 15 && handy.getGadgetLevel(Gadget::ZAPPER) == 0, "and they end at the top, without paying more");
			Bank handyAgain;
			handyAgain.fromText(handy.toText());
			check(handyAgain.getGadgetLevel(Gadget::OIL) == MAX_GADGET_LEVEL && handyAgain.toText() == handy.toText(), "the gadgets are saved");
			handyAgain.fromText("ringbank 1\ngadgets=99 1 -1 0\n");
			check(handyAgain.getGadgetLevel(Gadget::ZAPPER) == MAX_GADGET_LEVEL && handyAgain.getGadgetLevel(Gadget::FLICKY) <= MAX_GADGET_LEVEL, "never above the top");
			Bank again;
			again.fromText(rich.toText());
			check(again.getCurrentVault() == 1 && again.getVault(1).mLevel == 503 && again.ownsVault(0) && !again.ownsVault(2) && again.toText() == rich.toText(), "the vaults are saved");
			again.fromText("ringbank 1\nvault=0 0 0 0 0 0\nvault=9 1 1 1 1 1\nvault=-1 1 1 1 1 1\ncurrent=3\n");
			check(again.getVault(0).mLevel == 1 && again.getVault(0).mHeist == 1 && again.getCurrentVault() == 0, "nonsense in the file does no harm");
		}
		copy.fromText(shop.toText());
		check(copy.toText() == shop.toText() && copy.has(Upgrade::BADNIK_RADAR) && copy.has(Upgrade::SAVINGS) && !copy.has(Upgrade::RADIO) && copy.getStation() == 7 && copy.getBalance(5000) == shop.getBalance(5000) && copy.payInterest(20261225) == 0 && copy.getVault(0).mBestScore == 4000 && !copy.isHeistOpen(0, 20261226) && copy.payHeist(0, 20261226, 5, 1, false) == 0 && !copy.isLuckyRingOpen(20261226), "saved and loaded, the upgrades are the same");

		// The real one
		n3ds::journal::addRings(480);
		check(!isFull() && !hasTheme(8) && hasTheme(7) && !hasPrank(n3ds::friends::PRANK_RAIN) && hasPrank(n3ds::friends::PRANK_VISIT), "480 rings: nothing yet; what isn't a prize is there from the start");
		check(onFriend(9, 20) == 20 && isFull() && take(prize) && hasTheme(8) && !isFull(), "and 20 of a friend: a new theme");
		n3ds::journal::addRings(5500);
		const uint32_t boxes = n3ds::journal::get().mBonusBoxes, vouchers = n3ds::journal::get().mVouchers;
		take(prize);
		take(prize);
		take(prize);
		take(prize);
		check(n3ds::journal::get().mBonusBoxes == boxes + 1 && n3ds::journal::get().mVouchers == vouchers + 2 && hasPrank(n3ds::friends::PRANK_RAIN) && hasPrank(n3ds::friends::PRANK_SPRINGS) && !hasPrank(n3ds::friends::PRANK_WEIGHT) && !hasPrank(n3ds::friends::PRANK_GOLD) && !take(prize), "a box, a prank and vouchers; the journal has them");
		n3ds::filewriter::waitUntilDone();
		copy.fromText(readFile("sdmc:/3ds/sonic3air/savedata/3ds_ringbank.txt"));
		check(copy.getNumTaken() == 5 && copy.getFromFriends() == 20, "a prize gets saved right away");
		onFriend(9, 25);
		for (int k = 0; k < 30 * 60; ++k)
			n3ds::ringbank::update(1.0f / 60.0f);
		n3ds::filewriter::waitUntilDone();
		copy.fromText(readFile("sdmc:/3ds/sonic3air/savedata/3ds_ringbank.txt"));
		check(copy.getFromFriends() == 20, "a friend's rings can wait...");
		n3ds::ringbank::save();
		n3ds::filewriter::waitUntilDone();
		copy.fromText(readFile("sdmc:/3ds/sonic3air/savedata/3ds_ringbank.txt"));
		check(copy.getFromFriends() == 25, "... but not longer than until the exit");
	}

	void ringBankReload()
	{
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_ringbank.txt") << "ringbank 1\ntaken=3\nfriends=1234\n0000000000000009 500 1 1\n";
		check(n3ds::ringbank::get().getNumTaken() == 3 && n3ds::ringbank::get().getFromFriends() == 1234 && n3ds::ringbank::hasPrank(n3ds::friends::PRANK_RAIN) && n3ds::ringbank::onFriend(9, 510) == 10, "the Ring Bank is still there after a restart");
		using n3ds::ringbank::Prize;
		n3ds::ringbank::Bank old;
		old.fromText("ringbank 1\ntaken=5\n");
		check(old.isTaken(Prize::Kind::THEME, 9) && old.isTaken(Prize::Kind::PRANK, n3ds::friends::PRANK_WEIGHT) && !old.isTaken(Prize::Kind::PRANK, n3ds::friends::PRANK_GOLD), "prizes from before there were more of them are kept");
		old.fromText("ringbank 1\ntaken=8\n");
		check(old.isTaken(Prize::Kind::THEME, 10) && old.getNumTaken() == 11, "all of them, too");
		old.fromText(old.toText());
		check(old.getNumTaken() == 11, "and that happens only once");
	}

	void goldVaults()
	{
		using namespace n3ds::goldvault;
		int rooms[NUM_ROOMS] = { 0 };
		int twists[NUM_TWISTS] = { 0 };
		int metals[NUM_METALS] = { 0 };
		int withCrazy = 0;
		bool good = true, same = true, sorted = true;
		size_t fewest = 100000;
		std::set<std::string> names;
		for (uint32_t seed = 0; seed < 3000; ++seed)
		{
			const Vault vault = build(seed * 2654435761u);
			good = good && isPlayable(vault) && getSeconds(vault) >= 60 && getSeconds(vault) <= 90;
			for (const Room room : vault.mRooms)
				++rooms[(int)room];
			++twists[(int)vault.mTwist];
			++metals[vault.mMetal];
			withCrazy += vault.mCrazyX.empty() ? 0 : 1;
			fewest = std::min(fewest, vault.mRings.size());
			names.insert(vault.mName);
			for (size_t k = 1; k < vault.mRings.size(); ++k)
				sorted = sorted && vault.mRings[k - 1].mX <= vault.mRings[k].mX;
			for (size_t k = 1; k < vault.mObjects.size(); ++k)
				sorted = sorted && vault.mObjects[k - 1].mX <= vault.mObjects[k].mX;
			if (seed < 50)
			{
				const Vault again = build(seed * 2654435761u);
				same = same && again.mName == vault.mName && again.mRings.size() == vault.mRings.size() && again.getWidth() == vault.getWidth() && again.mGateX == vault.mGateX;
			}
		}
		check(good, "each vault can be played from the start to the gate");
		check(same, "the same seed makes the same vault");
		check(sorted, "rings and objects are in the order the game needs");
		check(fewest > 120, "plenty of rings in each");
		check(*std::min_element(rooms, rooms + NUM_ROOMS) > 100, "every kind of room comes up");
		check(*std::min_element(twists, twists + NUM_TWISTS) > 200 && *std::min_element(metals, metals + NUM_METALS) > 200, "all twists and metals");
		check(withCrazy > 1800 && withCrazy < 2700 && names.size() > 150, "most have something crazy, and a name of their own");

		// One that's broken doesn't get through
		Vault vault = build(1);
		vault.mColumns[10].mFloorRow -= 4;
		check(!isPlayable(vault), "a wall in the way gets noticed");
		vault = build(1);
		vault.mRings[5].mY = getFloor(vault.mColumns[(size_t)(vault.mRings[5].mX / PIECE)], 64) + 40;
		check(!isPlayable(vault), "a ring in the ground too");
	}

	void ringRushRules()
	{
		using namespace n3ds::ringrush;
		// The plans: three different zones each time, and every act comes up. And vaults, in about every other one
		std::vector<int> used((size_t)getNumActs(), 0);
		bool good = true;
		int withVault = 0, onlyVaults = 0;
		for (uint32_t k = 0; k < 3000; ++k)
		{
			const Plan plan = makePlan(k * 7919);
			const int vaults = (int)std::count(plan.mActs, plan.mActs + NUM_ROUNDS, VAULT);
			withVault += (vaults > 0) ? 1 : 0;
			onlyVaults += (vaults == NUM_ROUNDS) ? 1 : 0;
			good = good && vaults != 2;
			for (int a = 0; a < NUM_ROUNDS; ++a)
			{
				if (plan.mActs[a] == VAULT)
					continue;
				good = good && plan.mActs[a] >= 0 && plan.mActs[a] < getNumActs();
				++used[(size_t)plan.mActs[a]];
				for (int b = 0; b < a; ++b)
					good = good && (plan.mActs[b] == VAULT || getAct(plan.mActs[a]).mZone != getAct(plan.mActs[b]).mZone);
			}
		}
		check(good, "three different zones in each rush");
		check(*std::min_element(used.begin(), used.end()) > 200, "every act comes up");
		check(withVault > 1500 && withVault < 1900 && onlyVaults > 90 && onlyVaults < 270, "about every other rush has a vault, and a few nothing else");

		// Where the rings are: always the same for a seed, inside of their cell, and one flashing ring each three screens
		int counts[(int)Pattern::_NUM] = { 0 };
		int rings = 0;
		bool inside = true;
		for (int y = 0; y < 16; ++y)
		{
			for (int x = 0; x < 160; ++x)
			{
				const Pattern pattern = getPattern(1234, x, y);
				inside = inside && pattern == getPattern(1234, x, y) && (int)pattern < (int)Pattern::_NUM;
				++counts[(int)pattern];
				Spot spots[MAX_SPOTS];
				const int count = getSpots(pattern, spots);
				inside = inside && count <= MAX_SPOTS;
				rings += count;
				for (int k = 0; k < count; ++k)
					inside = inside && spots[k].mColumn < NUM_COLUMNS && std::abs((int)spots[k].mX) <= CELL_SIZE / 2 - 8 && spots[k].mUp >= 10 && spots[k].mUp <= 80;
			}
		}
		check(inside, "the rings stay in their cells");
		check(counts[(int)Pattern::JUMP] == 0 && std::count_if(counts, counts + (int)Pattern::_NUM, [](int count) { return count > 50; }) == (int)Pattern::_NUM - 1 && rings > 160 * 16 * 5, "all patterns come up (a jump is up to the ground), and there are plenty of rings");
		check(getPattern(1, 0, 3) != Pattern::FRENZY && getPattern(2, 1, 3) != Pattern::FRENZY && getPattern(3, 2, 3) != Pattern::FRENZY, "no flashing ring right at the start");

		{
			const int flat[NUM_COLUMNS] = { 300, 302, 304, 300, 298 }, slope[NUM_COLUMNS] = { 280, 290, 300, 310, 320 }, ledge[NUM_COLUMNS] = { 300, 300, 300, -1, -1 };
			const int gap[NUM_COLUMNS] = { 300, -1, -1, -1, 320 }, cliff[NUM_COLUMNS] = { 300, 300, -1, -1, 350 }, end[NUM_COLUMNS] = { 300, 300, -1, -1, -1 };
			check(getSuitable(Pattern::CIRCLE, flat) == Pattern::CIRCLE && getSuitable(Pattern::ARROWS, flat) == Pattern::ARROWS && getSuitable(Pattern::LINE, flat) == Pattern::LINE, "shapes are for flat ground");
			check(getSuitable(Pattern::CIRCLE, slope) == Pattern::WAVE && getSuitable(Pattern::BLOCK, ledge) == Pattern::TWO_LINES && getSuitable(Pattern::LINE, slope) == Pattern::LINE && getSuitable(Pattern::BIG_RING, slope) == Pattern::BIG_RING, "lines go along slopes");
			check(getSuitable(Pattern::LINE, gap) == Pattern::JUMP && getSuitable(Pattern::LINE, cliff) == Pattern::NOTHING && getSuitable(Pattern::LINE, end) == Pattern::NOTHING, "a jump is for gaps with another side");
			Spot spots[MAX_SPOTS];
			bool fits = true;
			for (int k = 0; k < getSpots(Pattern::JUMP, spots); ++k)
				fits = fits && spots[k].mColumn == -1 && std::abs((int)spots[k].mX) <= 54;
			check(fits && (int)Pattern::_NUM <= 16, "a jump reaches from one side to the other");
		}

		// A whole rush
		Rush rush;
		check(rush.getState() == Rush::State::FINISHED && rush.addRings(5) == 0, "nothing counts before it starts");
		rush.start(makePlan(5));
		rush.beginAct();
		check(rush.getState() == Rush::State::PLAYING && rush.getRound() == 0 && rush.getSeconds() == rush.getCurrentAct().mSeconds, "the first act");
		check(rush.addRings(50) == 50 && rush.hit() == SPILLED_RINGS && rush.getRings() == 18 && rush.hit() == 18 && rush.hit() == 0, "a hit costs what the game throws around");
		rush.addRings(101);
		check(rush.loseLife() == 50 && rush.getRings() == 51, "a life costs half of them");
		const int before = rush.getFrames();
		rush.onStarPost();
		check(rush.getFrames() == std::min(before + POST_SECONDS * 60, MAX_SECONDS * 60), "star posts give more time");
		Frenzy last = Frenzy::NONE;
		bool twice = false;
		for (uint32_t k = 0; k < 100; ++k)
		{
			const Frenzy next = rush.startFrenzy(k * 31);
			twice = twice || next == last || next == Frenzy::NONE;
			last = next;
		}
		check(!twice, "never the same frenzy twice in a row");
		for (uint32_t k = 0; k < 200 && rush.getFrenzy() != Frenzy::DOUBLE; ++k)
			rush.startFrenzy(k * 31);
		check(rush.addRings(10) == 20, "double rings");
		for (int k = 0; k < FRENZY_FRAMES; ++k)
			rush.tick();
		check(rush.getFrenzy() == Frenzy::NONE && rush.addRings(10) == 10, "until it's over");
		rush.beginAct();
		check(rush.getRound() == 0, "no next act before the gate");
		const int rest = rush.getSeconds();
		const int had = rush.getRings();
		rush.onGoal();
		check(rush.getState() == Rush::State::GOAL && rush.getTimeBonus() == rest && rush.getRings() == had + rest && rush.addRings(1) == 0, "the seconds left turn into rings");
		int stops[NUM_PRIZES] = {};
		for (uint32_t k = 0; k < 100; ++k)
			++stops[pickPrize(k)];
		bool fine = true;
		for (int k = 0; k < NUM_PRIZES; ++k)
			fine = fine && stops[k] > 0 && (isJackpot(k) == (getPrize(k, 0) == 200)) && (getPrize(k, 0) == PRIZE_TIME ? getPrize(k, 2) == PRIZE_TIME : getPrize(k, 2) == 2 * getPrize(k, 0)) && (!isJackpot(k) || stops[k] == 4);
		check(fine, "the wheel stops everywhere, but rarely at the jackpot");
		int time = 0;
		while (getPrize(time, 0) != PRIZE_TIME)
			++time;
		check(rush.onPrize(time, true) == 2 * rest && rush.getRings() == had + 3 * rest && rush.getPrizeRings(0) == 2 * rest && rush.onPrize(0, false) == 0, "one prize for each act, twice as much for a perfect jump");
		rush.beginAct();
		check(rush.getRound() == 1 && rush.getState() == Rush::State::PLAYING && rush.onPrize(0, false) == 0, "the second act");
		int frames = 0;
		while (!rush.tick())
			++frames;
		check(frames + 1 == rush.getCurrentAct().mSeconds * 60 && rush.getState() == Rush::State::TIME_UP && rush.getRings() == had + 3 * rest, "when the time is up, the rings stay");
		rush.beginAct();
		check(rush.getState() == Rush::State::TIME_UP && !rush.tick() && rush.hit() == 0 && rush.loseLife() == 0, "and it's over");
		rush.start(makePlan(6));
		for (int k = 0; k < NUM_ROUNDS; ++k)
		{
			rush.beginAct();
			rush.onGoal();
		}
		check(rush.getState() == Rush::State::FINISHED && rush.getRound() == NUM_ROUNDS - 1, "all three beaten");
	}

	std::string startFlakyServer(int& outPid)		// The PID is to end it afterwards
	{
		unlink("port.txt");
		if (FILE* pipe = popen("python3 " HOSTTEST_DIR "/flaky_server.py port.txt > /dev/null 2>&1 & echo $!", "r"))
		{
			check(fscanf(pipe, "%d", &outPid) == 1, "the test server runs");
			pclose(pipe);
		}
		int port = 0;
		for (int k = 0; k < 100 && port == 0; ++k)
		{
			usleep(50 * 1000);
			std::ifstream("port.txt") >> port;
		}
		return "http://127.0.0.1:" + std::to_string(port);
	}

	void downloadQueue()
	{
		using namespace n3ds;
		using Stage = gamebanana::QueueItem::Stage;
		int pid = 0;
		const std::string base = startFlakyServer(pid);
		check(system("rm -rf queue_mods queue_work && mkdir queue_mods queue_work && python3 -c \"import zipfile, os\n"
					 "for name in ('One', 'Two', 'Three', 'Four'):\n"
					 "\tz = zipfile.ZipFile(name + '.zip', 'w')\n"
					 "\tz.writestr(name + '/mod.json', '{ \\\"Metadata\\\": { \\\"Name\\\": \\\"' + name + '\\\", \\\"Author\\\": \\\"Me\\\", \\\"UniqueID\\\": \\\"me.' + name + '\\\" } }')\n"
					 "\tz.writestr(name + '/audio/noise.bin', os.urandom(400000))\n"
					 "\tz.close()\"") == 0, "four mods to download");
		const auto makeFile = [&](uint32_t id, const std::string& name)
		{
			gamebanana::FileInfo file;
			file.mId = id;
			file.mName = name;
			file.mUrl = base + "/files/" + name;
			file.mSize = 400000;
			return file;
		};
		const auto waitFor = [](const std::function<bool(const gamebanana::State&)>& condition)
		{
			for (int k = 0; k < 2000 && !condition(gamebanana::getState()); ++k)
				usleep(5 * 1000);
			return gamebanana::getState();
		};
		const auto getStage = [](const gamebanana::State& state, uint32_t number)
		{
			for (const gamebanana::QueueItem& item : state.mQueue)
			{
				if (item.mNumber == number)
					return (int)item.mStage;
			}
			return -1;
		};

		gamebanana::start("queue_mods/", "queue_work/");
		const uint32_t one = gamebanana::requestInstall(makeFile(1, "One.zip"), "One", 101, 5);
		const uint32_t two = gamebanana::requestInstall(makeFile(2, "Two.zip"), "Two", 102, 5);
		const uint32_t missing = gamebanana::requestInstall(makeFile(9, "Missing.zip"), "Missing", 109, 5);
		const uint32_t three = gamebanana::requestInstall(makeFile(3, "Three.zip"), "Three", 103, 5);
		check(one != 0 && two != 0 && three != 0 && missing != 0 && gamebanana::requestInstall(makeFile(2, "Two.zip"), "Two", 102, 5) == 0, "four in the queue, and the same one can't be there twice");
		gamebanana::State state = waitFor([&](const gamebanana::State& s) { return getStage(s, one) == (int)Stage::DOWNLOADING && s.mQueue[0].mBytes > 50000; });
		check(getStage(state, two) == (int)Stage::WAITING && getStage(state, three) == (int)Stage::WAITING && state.getNumPending() == 4, "the first one downloads, the others wait");
		gamebanana::removeFromQueue(two);
		check(gamebanana::getState().mQueue.size() == 3, "one is taken out while it waits");
		state = waitFor([](const gamebanana::State& s) { return s.getNumPending() == 0; });
		check(getStage(state, one) == (int)Stage::INSTALLED && getStage(state, three) == (int)Stage::INSTALLED && getStage(state, missing) == (int)Stage::FAILED,
			  "the rest came one after another, and the one that's not there didn't stop them: " + (state.mQueue.size() == 3 ? state.mQueue[1].mMessage : ""));
		std::string first, second, third;
		check(gamebanana::takeInstalledMod(first) && gamebanana::takeInstalledMod(second) && !gamebanana::takeInstalledMod(third) && first == "One" && second == "Three" &&
			  access("queue_mods/One/mod.json", F_OK) == 0 && access("queue_mods/Three/mod.json", F_OK) == 0 && access("queue_mods/Two", F_OK) != 0, "both are for the game to turn on");

		// Cancelled while it's downloading, and one that gets interrupted because the sockets are needed
		const uint32_t four = gamebanana::requestInstall(makeFile(4, "Four.zip"), "Four", 104, 5);
		const uint32_t again = gamebanana::requestInstall(makeFile(2, "Two.zip"), "Two", 102, 5);
		waitFor([&](const gamebanana::State& s) { return getStage(s, four) == (int)Stage::DOWNLOADING && nullptr != s.getRunning() && s.getRunning()->mBytes > 50000; });
		gamebanana::removeFromQueue(four);
		state = waitFor([&](const gamebanana::State& s) { return getStage(s, again) == (int)Stage::DOWNLOADING && nullptr != s.getRunning() && s.getRunning()->mBytes > 50000; });
		check(getStage(state, four) == -1 && getStage(state, again) == (int)Stage::DOWNLOADING, "cancelled: the next one goes on");
		gamebanana::setPaused(true);
		check(getStage(gamebanana::getState(), again) == (int)Stage::WAITING, "paused: it waits");
		gamebanana::setPaused(false);
		state = waitFor([](const gamebanana::State& s) { return s.getNumPending() == 0; });
		check(getStage(state, again) == (int)Stage::INSTALLED && access("queue_mods/Four", F_OK) != 0 && !hasDownloadedFiles("queue_work/"), "and then it's done, with nothing left behind");

		// Only the pictures: it doesn't get installed, whatever happens
		const uint32_t pictures = gamebanana::requestInstall(makeFile(4, "Four.zip"), "Four", 104, 5, true, "Somebody");
		state = waitFor([](const gamebanana::State& s) { return s.getNumPending() == 0; });
		check(getStage(state, pictures) == (int)Stage::FAILED && access("queue_mods/Four", F_OK) != 0 && access("queue_work/gamebanana_pictures", F_OK) != 0 && !guests::hasPictures(104), "only the pictures of a mod without any: " + state.mQueue.back().mMessage);
		gamebanana::removeFromQueue(pictures);

		// A failed one again
		gamebanana::retryInstall(missing);
		check(getStage(gamebanana::getState(), missing) == -1 && gamebanana::getState().mQueue.back().mName == "Missing", "trying again puts it at the end");
		waitFor([](const gamebanana::State& s) { return s.getNumPending() == 0; });
		int added = 0;
		for (uint32_t k = 0; k < 40; ++k)
			added += (gamebanana::requestInstall(makeFile(1000 + k, "Missing.zip"), "M") != 0) ? 1 : 0;
		check(added >= (int)gamebanana::MAX_QUEUE && gamebanana::getState().mQueue.size() <= gamebanana::MAX_QUEUE, "it doesn't get longer than " + std::to_string(gamebanana::MAX_QUEUE));
		gamebanana::stop();
		check(gamebanana::getState().getNumPending() > 0, "leaving doesn't wait for all of them");

		// The browser gets closed: they go on, but get unpacked only when it's open again
		gamebanana::start("queue_mods/", "queue_work/");
		check(gamebanana::getState().mQueue.empty(), "after it was all stopped, the list is empty");
		const uint32_t quiet = gamebanana::requestInstall(makeFile(4, "Four.zip"), "Four", 104, 5);
		waitFor([&](const gamebanana::State& s) { return getStage(s, quiet) == (int)Stage::DOWNLOADING; });
		gamebanana::leave();
		int notices = gamebanana::updateBackground(false) ? 1 : 0;
		check(gamebanana::getNumPending() == 1, "in the background: it goes on");
		gamebanana::updateBackground(true);
		waitFor([&](const gamebanana::State& s) { return getStage(s, quiet) == (int)Stage::WAITING && !gamebanana::isUsingNetwork(); });
		check(!gamebanana::isUsingNetwork() && getStage(gamebanana::getState(), quiet) == (int)Stage::WAITING, "... but not while local wireless is needed");
		waitFor([&](const gamebanana::State& s) { notices += gamebanana::updateBackground(false) ? 1 : 0; return getStage(s, quiet) == (int)Stage::DOWNLOADED && notices > 0; });
		usleep(400 * 1000);
		notices += gamebanana::updateBackground(false) ? 1 : 0;
		check(notices == 1 && gamebanana::getNumDownloaded() == 1 && access("queue_mods/Four", F_OK) != 0 && !gamebanana::isUsingNetwork(), "it's there, and that's told once (" + std::to_string(notices) + ")");
		std::string later;
		while (gamebanana::takeInstalledMod(later)) {}		// Of the ones before
		gamebanana::start("queue_mods/", "queue_work/");
		state = waitFor([](const gamebanana::State& s) { return s.getNumPending() == 0; });
		check(getStage(state, quiet) == (int)Stage::INSTALLED && access("queue_mods/Four", F_OK) == 0 && gamebanana::takeInstalledMod(later) && later == "Four", "unpacked when the browser is open again");
		gamebanana::stop();
		kill(pid, SIGTERM);
	}

	void brokenDownloads()
	{
		int pid = 0;
		const std::string base = startFlakyServer(pid);
		const auto isRight = []()
		{
			std::ifstream file("download.bin", std::ios::binary);
			const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			bool right = (content.size() == 1000000);
			for (size_t k = 0; k < content.size() && right; ++k)
				right = ((uint8_t)content[k] == (uint8_t)(k * 7 + k / 251));
			return right;
		};
		n3ds::http::Progress progress;
		n3ds::http::Result result = n3ds::http::download(base + "/cut/300000", "download.bin", &progress);
		check(result.mSuccess && isRight() && progress.mBytes == 1000000 && progress.mTotalBytes == 1000000, "a connection that breaks off every 300 KB: it goes on each time " + result.mError);
		result = n3ds::http::download(base + "/whole/400000", "download.bin", &progress);
		check(result.mSuccess && isRight(), "a server that only sends the whole file: once more from the start " + result.mError);
		result = n3ds::http::download(base + "/whole/1000000", "download.bin", &progress);
		check(result.mSuccess && isRight(), "nothing breaks off");
		progress.mCancel = true;
		result = n3ds::http::download(base + "/cut/300000", "download.bin", &progress);
		check(!result.mSuccess && result.mError == "Cancelled." && access("download.bin", F_OK) != 0, "cancelled: nothing's left");
		kill(pid, SIGTERM);
	}

	void uninstallMod()
	{
		using n3ds::ModRemover;
		check(system("rm -rf rm_mods && mkdir -p rm_mods/Good/sprites rm_mods/Bad/sprites/deep/er rm_mods/Bad/audio rm_mods/Pack/One rm_mods/Pack/Two rm_mods/Zips && "
					 "touch rm_outside rm_mods/active-mods.json rm_mods/Good/mod.json rm_mods/Bad/mod.json rm_mods/Pack/One/mod.json rm_mods/Pack/Two/mod.json rm_mods/Zips/a.zip && "
					 "for i in $(seq 300); do touch rm_mods/Bad/sprites/$i.png rm_mods/Bad/sprites/deep/er/$i.bin; done") == 0, "some mods to uninstall");
		const std::string mods = "rm_mods/";
		const auto exists = [](const std::string& path) { return access(path.c_str(), F_OK) == 0; };
		for (const char* path : { "", "/", ".", "..", "../rm_outside", "Good/../../rm_outside", "Good//sprites", "/etc", "Good\\sprites", "sdmc:/3ds", "Missing", "#uninstalled", "Good/." })
			check(ModRemover::getPathToRemove(mods, path).empty() && !ModRemover().start(mods, path), std::string("\"") + path + "\" isn't a mod to uninstall");
		check(!ModRemover().start("", "rm_outside") && exists("rm_outside") && !exists("rm_mods/#uninstalled"), "nothing was touched");
		check(ModRemover::getPathToRemove(mods, "Pack/One") == "Pack/One" && ModRemover::getPathToRemove(mods, "Zips/a.zip/Some Mod") == "Zips/a.zip", "a mod in a folder, and one in a .zip file");

		ModRemover remover;
		check(!remover.startLeftovers(mods) && !remover.isRunning(), "nothing's left from before");
		check(remover.start(mods, "Bad") && remover.isRunning() && !exists("rm_mods/Bad") && remover.getTotal() == 607 && remover.getDone() == 0, "it's gone at once, with all of its files");
		remover.update(0);
		check(remover.isRunning() && remover.getDone() == 1, "they get deleted bit by bit");

		// Turned off meanwhile
		ModRemover later;
		check(later.startLeftovers(mods) && later.getTotal() == 606, "the next time, it goes on");
		check(later.start(mods, "Pack/One") && exists("rm_mods/Pack/Two/mod.json") && !exists("rm_mods/Pack/One"), "another one at the same time");
		while (later.update(5)) {}
		check(!exists("rm_mods/#uninstalled") && later.getDone() == later.getTotal(), "all of it is deleted");
		check(later.start(mods, "Pack/Two") && !exists("rm_mods/Pack") && later.start(mods, "Zips/a.zip") && !exists("rm_mods/Zips"), "folders without anything left in them go, too");
		while (later.update(5)) {}
		check(exists("rm_mods/Good/mod.json") && exists("rm_mods/Good/sprites") && exists("rm_mods/active-mods.json") && exists("rm_outside") && !exists("rm_mods/#uninstalled"), "everything else is still there");
	}

	void memoryPool()
	{
		n3ds::MemoryPool pool;
		check(nullptr == pool.allocate(100) && !pool.contains(&pool), "without any memory, it has none to give");
		const size_t SIZE = 8 * 1024 * 1024;
		std::vector<uint64_t> memory(SIZE / 8 + 2, 0x1111111111111111ull);
		pool.setup(&memory[1], SIZE);
		void* all = pool.allocate(SIZE - 24);
		check(nullptr != all && nullptr == pool.allocate(1) && pool.isValid(), "all of it at once");
		pool.release(all);
		check(pool.getUsed() == 0 && nullptr == pool.allocate(SIZE) && nullptr == pool.allocate((size_t)-1) && pool.isValid(), "too much: nothing");
		{
			// The largest gap, not all of what's free
			void* first = pool.allocate(1024 * 1024);
			void* second = pool.allocate(3 * 1024 * 1024);
			void* third = pool.allocate(1000);
			pool.release(second);
			const size_t largest = pool.getLargestFree();
			void* fitting = pool.allocate(largest);
			check(largest > 3 * 1024 * 1024 && largest < SIZE - 4 * 1024 * 1024 && nullptr != fitting && nullptr == pool.allocate(largest), "the largest gap is what fits in at once");
			pool.release(fitting);
			pool.release(first);
			pool.release(third);
			check(pool.getUsed() == 0 && pool.getLargestFree() == SIZE - 24 && pool.isValid(), "everything's one piece again");
		}

		// Sizes like in the game, in no order. Each block is filled, and has to be the same at its end
		struct Part { uint8_t* mData; size_t mSize; uint8_t mValue; };
		std::vector<Part> parts;
		std::mt19937 random(12345);
		int failed = 0;
		int broken = 0;
		int unaligned = 0;
		int invalid = 0;
		size_t most = 0;
		for (int round = 0; round < 400000; ++round)
		{
			const bool filling = ((round / 20000) & 1) == 0;
			if (parts.empty() || random() % 100 < (filling ? 58u : 42u))
			{
				const size_t size = (random() % 100 < 90) ? (random() % 3000) : (random() % 400 != 0) ? (random() % 60000) : (random() % 2000000);
				Part part = { (uint8_t*)pool.allocate(size), size, (uint8_t)random() };
				if (nullptr == part.mData)
				{
					++failed;
					continue;
				}
				if (((uintptr_t)part.mData & 7) != 0 || !pool.contains(part.mData) || !pool.contains(part.mData + size))
					++unaligned;
				memset(part.mData, part.mValue, size);
				parts.push_back(part);
				most = std::max(most, pool.getUsed());
			}
			else
			{
				const size_t index = random() % parts.size();
				const Part part = parts[index];
				if (part.mSize > 0 && (part.mData[0] != part.mValue || memcmp(part.mData, part.mData + 1, part.mSize - 1) != 0))
					++broken;
				pool.release(part.mData);
				parts[index] = parts.back();
				parts.pop_back();
			}
			if (round % 500 == 0 && !pool.isValid())
				++invalid;
		}
		check(broken == 0 && unaligned == 0 && invalid == 0, "400000 blocks came and went, none of them touched another");
		check(failed > 0 && most > SIZE * 85 / 100, "it was full in between: " + std::to_string(most * 100 / SIZE) + "% used, " + std::to_string(failed) + " times there was no room");
		for (const Part& part : parts)
			pool.release(part.mData);
		all = pool.allocate(SIZE - 24);
		check(nullptr != all && memory.front() == 0x1111111111111111ull && memory.back() == 0x1111111111111111ull, "afterwards, it's one piece again, and nothing around it was touched");
	}

	void updaterInfo()
	{
		using namespace n3ds::updater;
		check(getBuildNumber("b138-47ea893") == 138 && getBuildNumber("v0.1.0-b150") == 150 && getBuildNumber("b7") == 7, "the number of published builds");
		check(getBuildNumber("47ea893") == 0 && getBuildNumber("b47ea89") == 0 && getBuildNumber("local") == 0 && getBuildNumber("") == 0 && getBuildNumber("b-1") == 0, "local builds have none, even if the commit starts with a b");

		// SHA-256, in pieces of any size
		Sha256 empty;
		check(empty.finish() == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "SHA-256 of nothing");
		std::string text;
		for (int k = 0; k < 1000; ++k)
			text += (char)(k * 7 + k / 13);
		std::ofstream("sha_test.bin", std::ios::binary) << text;
		std::string expected;
		if (FILE* pipe = popen("sha256sum sha_test.bin", "r"))
		{
			char line[80] = "";
			if (nullptr != fgets(line, 65, pipe))
				expected = line;
			pclose(pipe);
		}
		bool same = true;
		for (const size_t piece : { 1, 55, 63, 64, 65, 119, 1000 })
		{
			Sha256 hash;
			for (size_t k = 0; k < text.size(); k += piece)
				hash.add(text.data() + k, std::min(piece, text.size() - k));
			same = same && (hash.finish() == expected);
		}
		check(same && expected.length() == 64, "SHA-256 is the same as sha256sum's: " + expected);

		// What CI makes for a build
		std::string made;
		std::ofstream("made.cia") << "cia";
		std::ofstream("made.3dsx") << "3dsx!";
		if (FILE* pipe = popen(("python3 " HOSTTEST_DIR "/../make_update_info.py --label b9000-1234567 --build 9000 --cia made.cia --3dsx made.3dsx --output update.txt 2>&1"), "r"))
		{
			char line[256];
			while (nullptr != fgets(line, sizeof(line), pipe))
				made += line;
			pclose(pipe);
		}
		std::ifstream file("update.txt");
		const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		Info info;
		check(parseInfo(content, info) && info.mBuild == 9000 && info.mLabel == "b9000-1234567" && info.mCia.mSize == 3 && info.m3dsx.mSize == 5, "CI's update.txt can be read " + made);
		check(info.mCia.mHash.length() == 64 && info.mCia.mHash != info.m3dsx.mHash && info.mNews.size() == 6 && !info.mNews[0].mPoints.empty(), "... with the hashes, and what's new in " + std::to_string(info.mNews.size()) + " builds");
		check(content.size() < 40 * 1024, "... it's small: " + std::to_string(content.size()) + " bytes");
		{
			using n3ds::whatsnew::splitPoint;
			const n3ds::whatsnew::Point one = splitPoint("Eggspionage: levels and hats! Every round brings XP.");
			const n3ds::whatsnew::Point two = splitPoint("Friends see it. All of them");
			const n3ds::whatsnew::Point three = splitPoint("Say \"No! Never!\" to them, and it's over: really");
			check(one.mTopic == "Eggspionage" && one.mHeadline == "Levels and hats!" && one.mText == "Every round brings XP." && two.mTopic.empty() && two.mHeadline == "Friends see it" && two.mText == "All of them" &&
				  three.mTopic.empty() && three.mHeadline.empty() && three.mText.length() == 47, "What's New: points with topics and headlines");
		}
		const std::vector<n3ds::whatsnew::Entry> all = getNewsSince(info, 1);
		check(all.size() == info.mNews.size() && getNewsSince(info, 9000).empty(), "all of the news for an old build, none for the same one");

		const std::string hash(64, 'a');
		const std::string good = "sonic3air-3ds update 1\r\nlabel=b9-x\nbuild=9\nsomething=new\ncia=100 " + hash + "\n3dsx=99 " + hash + "\n\n## next | Today\n- A\n## b8 | Before\n- B\n## b6 | Long ago\n- C\n";
		check(parseInfo(good, info) && info.mNews.size() == 3 && info.mNews[0].mBuild == "b9" && getNewsSince(info, 7).size() == 2 && getNewsSince(info, 8).size() == 1, "\"next\" is the build itself");
		int refused = 0;
		for (const std::string& bad : { std::string(), std::string("<html>Not Found</html>"), good.substr(0, 60), std::string("sonic3air-3ds update 2\n") + good.substr(24),
										std::string("sonic3air-3ds update 1\nbuild=0\ncia=1 ") + hash + "\n3dsx=1 " + hash, std::string("sonic3air-3ds update 1\nbuild=9\ncia=1 abc\n3dsx=1 ") + hash,
										std::string("sonic3air-3ds update 1\nbuild=9\ncia=99999999999 ") + hash + "\n3dsx=1 " + hash })
			refused += parseInfo(bad, info) ? 0 : 1;
		check(refused == 7, "anything else is refused");
	}

	void featureSwitches()
	{
		using namespace n3ds::features;
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
		const char* path = "sdmc:/3ds/sonic3air/savedata/3ds_features.txt";
		std::ofstream(path) << "raids=0\nsomething_new=0\nnonsense\n";
		check(!isOn(Feature::RAIDS), "a feature that was switched off stays off after a restart");
		check(isOn(Feature::EXTRAS) && isOn(Feature::SONIC_GEAR) && isOn(Feature::CHALLENGES) && isOn(Feature::BANK_ALARM) && isOn(Feature::UPDATE_NOTICE) && isOn(Feature::SAVE_BUTTONS) && isOn(Feature::SCREENSHOTS), "... and all the others are on");
		getSwitch(Feature::EXTRAS) = false;
		check(!isOn(Feature::SONIC_GEAR) && !isOn(Feature::CHALLENGES) && !isOn(Feature::UPDATE_NOTICE), "without the extras, none of them is there");
		check(isOn(Feature::SAVE_BUTTONS) && isOn(Feature::SCREENSHOTS) && isOn(Feature::UPDATE_CHECK), "... save states and screenshots have their own switches");
		save();
		n3ds::filewriter::waitUntilDone();
		std::ifstream file(path);
		const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		check(content.find("extras=0\n") != std::string::npos && content.find("raids=0\n") != std::string::npos && content.find("sonic_gear=1\n") != std::string::npos, "the switches get saved");
		getSwitch(Feature::EXTRAS) = true;
		check(isOn(Feature::SONIC_GEAR) && !isOn(Feature::RAIDS), "with the extras back, everything is as it was chosen");
	}

	void badniksRadar()
	{
		using namespace n3ds::badniks;
		int inZones[NUM_ZONES] = { 0 };
		bool sane = true;
		for (int k = 0; k < NUM_BADNIKS; ++k)
		{
			const Info& info = getInfo(k);
			sane = sane && info.mZone < NUM_ZONES && std::string(info.mName).length() <= 16 && std::string(info.mNote).length() <= 60 && ((info.mRarity == Rarity::LEGEND) == (k == LEGEND));
			++inZones[std::min<int>(info.mZone, NUM_ZONES - 1)];
		}
		check(sane && *std::min_element(inZones, inZones + NUM_ZONES) >= 1, "each zone has a badnik, and there's one legend");
		check(getZone(3) == 3 && getZone(0x16) == 9 && getZone(0x0c) == 11 && getZone(0x13) == -1, "zones for the radar");

		// Signals
		Collection collection;
		check(collection.getSignalsLeft(20261224, false) == 1 && collection.getSignalsLeft(20261224, true) == 2, "one signal a day, two with another dish");
		const Signal signal = collection.getSignal(77, 20261224, 0, false, true);
		check(signal.mIndex == collection.getSignal(77, 20261224, 0, false, true).mIndex, "trying again gives the same one");
		check(collection.add(signal, 20261224).mIsNew && collection.getSignalsLeft(20261224, false) == 0 && collection.getSignalsLeft(20261224, true) == 1 && collection.getSignalsLeft(20261225, false) == 1, "caught, the next one comes tomorrow");
		check(collection.onFriendNearby(20261224) && !collection.onFriendNearby(20261224) && collection.getSignalsLeft(20261224, false) == 1 && collection.getSignalsLeft(20261225, false) == 1, "a friend brings one a day");

		// From here, rare ones, gold
		int here = 0, rare = 0, rareWithLure = 0, gold = 0, noGold = 0, legends = 0;
		const Collection empty;
		for (uint32_t k = 0; k < 4000; ++k)
		{
			const Signal plain = empty.getSignal(k * 7919, 20260000 + k, 6, false, false);
			const Signal better = empty.getSignal(k * 7919, 20260000 + k, 6, true, true);
			here += (getInfo(plain.mIndex).mZone == 6) ? 1 : 0;
			rare += (getInfo(plain.mIndex).mRarity == Rarity::RARE) ? 1 : 0;
			rareWithLure += (getInfo(better.mIndex).mRarity == Rarity::RARE) ? 1 : 0;
			gold += better.mGold ? 1 : 0;
			noGold += plain.mGold ? 1 : 0;
			legends += (plain.mIndex == LEGEND || better.mIndex == LEGEND) ? 1 : 0;
		}
		check(here > 3400 && here < 3800 && rareWithLure > rare * 2 && gold > 400 && gold < 600 && noGold == 0 && legends == 0, "most come from here (" + std::to_string(here) + "), " + std::to_string(rare) + " rare, " + std::to_string(rareWithLure) + " with a lure, " + std::to_string(gold) + " of gold, no legend yet");

		// How long it takes to get all of them, with a signal a day in different zones
		int longest = 0, sum = 0;
		bool legendLast = true, zoneOnce = true;
		for (uint64_t player = 1; player <= 50; ++player)
		{
			Collection mine;
			int days = 0, zones = 0;
			while (mine.getNumKinds() < NUM_BADNIKS && days < 5000)
			{
				const Signal next = mine.getSignal(player * 1234567, 20000000 + days, days % NUM_ZONES, false, false);
				legendLast = legendLast && (next.mIndex != LEGEND || mine.getNumKinds() == NUM_BADNIKS - 1);
				const Collection::Catch result = mine.add(next, 20000000 + days);
				zones += result.mZoneDone ? 1 : 0;
				legendLast = legendLast && (result.mAllDone == (result.mIsNew && mine.getNumKinds() == NUM_BADNIKS - 1));
				++days;
			}
			zoneOnce = zoneOnce && (zones == NUM_ZONES);
			longest = std::max(longest, days);
			sum += days;
		}
		check(longest < 400 && legendLast && zoneOnce, "all of them take " + std::to_string(sum / 50) + " signals on average, " + std::to_string(longest) + " at most, the legend comes last");

		// Saved and loaded
		Collection copy;
		collection.add({ 12, true }, 20261224);
		copy.fromText(collection.toText());
		check(copy.toText() == collection.toText() && copy.hasGold(12) && copy.getNumGold() == 1 && copy.getSignalsLeft(20261224, false) == 0, "saved and loaded, it's the same");
		copy.fromText("badniks 1\ncaught=20261224 -5\n3 0 1\n99 4 0\n-1 4 0\n4 70000 0\njunk\n5 1 0");
		check(copy.getNumKinds() == 1 && copy.getCount(4) == 9999 && copy.getSignalsLeft(20261224, false) == 1, "broken lines are left out");
		copy.fromText("other\n4 1 0\n");
		check(copy.getNumKinds() == 0, "another file isn't read at all");

		// The real one needs the upgrade
		check(n3ds::badniks::getSignalsLeft() == 0 && !n3ds::badniks::onFriendNearby(), "no radar, no signals");
		n3ds::journal::addRings(400);
		check(n3ds::ringbank::buy(n3ds::ringbank::Upgrade::BADNIK_RADAR) && n3ds::badniks::getSignalsLeft() == 1, "with the radar there's one");
		n3ds::badniks::add(n3ds::badniks::getSignal(0));
		n3ds::filewriter::waitUntilDone();
		copy.fromText(readFile("sdmc:/3ds/sonic3air/savedata/3ds_badniks.txt"));
		check(n3ds::badniks::getSignalsLeft() == 0 && copy.getNumKinds() == 1 && readFile("sdmc:/3ds/sonic3air/savedata/3ds_ringbank.txt").find("upgrades=1") != std::string::npos, "both are saved right away");
	}

	void badniksReload()
	{
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_badniks.txt") << "badniks 1\ncaught=20200101 1\nfriend=0\n5 3 0\n36 1 1\n";
		check(n3ds::badniks::get().getNumKinds() == 2 && n3ds::badniks::get().hasGold(36) && n3ds::badniks::get().getCount(5) == 3, "the badniks are still there after a restart");
	}

	void flickbookRules()
	{
		using namespace n3ds::flickbook;
		World world;
		world.mPlayerName = "Fluffy";
		const uint8_t emojis[3] = { NONE, NONE, NONE };
		const auto find = [](Kind kind, const char* start)
		{
			for (int group = 0; group < getNumGroups(kind); ++group)
			{
				for (const Template* line : getTemplates(kind, group))
				{
					if (std::string(line->mText).find(start) == 0)
						return line;
				}
			}
			return (const Template*)nullptr;
		};
		int garlic = -1;
		for (int k = 0; k < getNumWords(Blank::FOOD); ++k)
			garlic = (std::string(getWord(Blank::FOOD, k)) == "garlic") ? k : garlic;
		const Template* yuck = find(Kind::POST, "{food}? Yuck!");
		const Template* best = find(Kind::POST, "{who} is the best!");
		check(garlic >= 0 && nullptr != yuck && nullptr != best, "there are sentences with blanks");

		// The player gets told who answered, liked or ate something, and it survives being saved
		{
			check(getNumShownGroups(Kind::COMMENT) < getNumGroups(Kind::COMMENT), "some comments only show where they fit");
			size_t numComments = 0, mostInGroup = 0;
			std::set<std::string> different;
			for (int group = 0; group < getNumGroups(Kind::COMMENT); ++group)
			{
				for (const Template* line : getTemplates(Kind::COMMENT, group))
					different.insert(line->mText);
				numComments += getTemplates(Kind::COMMENT, group).size();
				mostInGroup = std::max(mostInGroup, getTemplates(Kind::COMMENT, group).size());
			}
			check(different.size() >= 480 && mostInGroup < 250, "there's a lot to say");
			std::printf("  (%d comments, %d different ones)\n", (int)numComments, (int)different.size());
			bool fits = true;
			for (int intent = 0; intent < (int)Intent::_NUM; ++intent)
				fits = fits && getTemplates(Kind::COMMENT, getFittingGroup((Intent)intent)).size() >= 10 && getFittingGroup((Intent)intent) >= getNumShownGroups(Kind::COMMENT);
			for (int tone = 0; tone < (int)Tone::_NUM; ++tone)
				fits = fits && getAnswerGroup((Tone)tone) < getNumGroups(Kind::COMMENT) && getAnswerGroup((Tone)tone) > getFittingGroup(Intent::WISDOM);
			check(fits, "something fits every post and every comment");

			int counts[(int)Notice::Why::_NUM] = { 0 };
			bool isSorted = true, isSaved = true, isRead = true, hasNews = false, isThere = true;
			for (int seed = 1; seed <= 20; ++seed)
			{
				World everybody = world;
				everybody.mHasMetWawario = true;
				Network network;
				network.setSeed(seed * 31);
				network.setWorld(everybody);
				uint64_t now = 4200000000ull;
				network.update(now);
				Fill fill;
				for (int k = 0; k < NUM_BLANKS; ++k)
					fill.mWords[k] = network.pickWord((Blank)k);
				fill.set(Blank::FOOD, (uint8_t)garlic);
				network.post(*best, fill, emojis, Picture(), now);
				network.post(*yuck, fill, emojis, Picture(), now + 1);
				for (int hour = 0; hour < 30; ++hour)
				{
					for (const Post& post : std::vector<Post>(network.getPosts().begin(), network.getPosts().begin() + (ptrdiff_t)std::min<size_t>(network.getPosts().size(), 3)))
						network.comment(post.mId, *getTemplates(Kind::COMMENT, getFittingGroup(post.mIntent))[(size_t)hour % 10], fill, NONE, now);
					for (int minute = 0; minute < 60; minute += 5)
						network.update(now += 300);
					if (network.getMeal().mPost != 0)
						network.eat(now);
					std::string news;
					hasNews = (network.takeNoticeNews(news) && !news.empty()) || hasNews;
					for (const Notice& notice : network.getNotices())
						counts[(int)notice.mWhy] += (notice.mTime + 3600 > now) ? 1 : 0;		// It's a short list, and they're talking a lot here
				}
				uint64_t last = ~0ull;
				for (const Notice& notice : network.getNotices())
				{
					isSorted = isSorted && notice.mTime <= last && notice.mTime <= now + 60;
					last = notice.mTime;
					isThere = isThere && notice.mWho != PLAYER && (!notice.mIsNew || nullptr != network.findPost(notice.mPost) || network.getNotices().size() > 5);
				}
				Network copy;
				copy.fromText(network.toText());
				isSaved = isSaved && copy.getNotices().size() == network.getNotices().size() && copy.countNotices() == network.countNotices() && network.countNotices() > 0;
				network.readNotices();
				isRead = isRead && network.countNotices() == 0;
			}
			std::printf("  (commented %d, answered %d, liked %d, disliked %d, liked a comment %d, wrote about them %d, eaten %d)\n", counts[0], counts[1], counts[2], counts[3], counts[4], counts[5], counts[6]);
			check(counts[0] > 0 && counts[1] > 0 && counts[2] > 0 && counts[4] > 0 && counts[5] > 0 && counts[6] > 0, "they're told about everything");
			check(isSorted && isThere, "the newest news is on top");
			check(isSaved && isRead, "the news gets saved, and read");
			check(hasNews, "a reply can be announced while playing");
		}

		// What fits as an answer: for each of these messages there are three, and the reaction belongs to it
		{
			World everybody = world;
			everybody.mHasMetWawario = true;
			everybody.mHasNorbert = true;
			std::set<std::string> asks, seen;
			for (int k = 0; k < NUM_CHATS; ++k)
				asks.insert(CHATS[k].mAsk);
			int missing = 0;
			for (int k = 0; k < NUM_LINES; ++k)
				missing += (LINES[k].mSituation == DM_FIRST && asks.count(LINES[k].mText) == 0) ? 1 : 0;
			check(missing == 0, "there's an answer to everything they write first");
			int numAnswered = 0, numRight = 0, numGaps = 0;
			for (int seed = 1; seed <= 12; ++seed)
			{
				Network network;
				network.setSeed(seed * 77);
				network.setWorld(everybody);
				uint64_t now = 4100000000ull;
				network.update(now);
				for (int hour = 0; hour < 24 * 12; ++hour)
				{
					now += 3600;
					network.update(now);
					for (int who = 1; who < NUM_WHO; ++who)
					{
						const std::vector<std::string> replies = network.getQuickReplies((uint8_t)who);
						if (replies.size() != 3 || network.getThread((uint8_t)who).mMessages.back().mIsOwn)
							continue;
						const int index = (hour + who) % 3;
						numGaps += (replies[index].find('{') != std::string::npos) ? 1 : 0;
						const std::string ask = network.getThread((uint8_t)who).mMessages.back().mText;
						network.readThread((uint8_t)who);
						network.writeQuickReply((uint8_t)who, index, now);
						++numAnswered;
						bool isRight = (network.getThread((uint8_t)who).mMessages.back().mText == replies[index] && network.getQuickReplies((uint8_t)who).empty());
						for (int wait = 0; wait < 40 && network.getThread((uint8_t)who).mMessages.back().mIsOwn; ++wait)
							network.update(now += 60);
						const Message& last = network.getThread((uint8_t)who).mMessages.back();
						isRight = isRight && !last.mIsOwn && last.mText.find('{') == std::string::npos;
						numRight += isRight ? 1 : 0;
						if (seen.insert(ask).second && seen.size() < 60)
							std::printf("  %s\n    > %s\n    %s\n", ask.c_str(), replies[index].c_str(), last.mText.c_str());
					}
				}
			}
			check(numAnswered > 30 && numRight >= numAnswered * 95 / 100 && numGaps == 0, "they react to those answers");
			std::printf("  (%d of %d, %d different ones)\n", numRight, numAnswered, (int)seen.size());
		}

		// Replies, Wawario's own emotes, and somebody who has to say it every single time
		{
			Network network;
			network.setSeed(11);
			World everybody = world;
			everybody.mHasMetWawario = true;
			network.setWorld(everybody);
			uint64_t now = 4100000000ull;
			network.update(now);
			network.setOpen(true, now);
			Fill fill;
			fill.set(Blank::WHO, VECTOR);
			fill.set(Blank::PLACE, 0);
			const uint32_t id = network.post(*find(Kind::POST, "{who}! You, me, {place}"), fill, emojis, Picture(), now);
			check(network.findPost(id)->mComments.size() == 1 && network.findPost(id)->mComments[0].mAuthor == OMOCHAO && network.findPost(id)->mComments[0].mText == "You're going up against VECTOR!", "you're going up against VECTOR");
			network.comment(id, *getTemplates(Kind::COMMENT, 0)[0], Fill(), NONE, now + 1, getCommentKey(network.findPost(id)->mComments[0]));
			for (int k = 0; k < 12; ++k)
				network.update(++now);
			int numHints = 0;
			for (const Comment& comment : network.findPost(id)->mComments)
				numHints += (comment.mAuthor == OMOCHAO) ? 1 : 0;
			check(numHints == 2, "Omochao always has an answer");

			std::map<int, int> replies;		// By how deep they are
			std::set<uint32_t> seen;
			bool isGood = true, isHisOnly = true;
			int numHis = 0, numAnswered = 0, numAsked = 0, numQuick = 0, numLate = 0, numFromHim = 0;
			bool isTakingTime = true;
			for (int k = 0; k < 6 * 3600; ++k)
			{
				network.update(++now);
				network.eat(now);
				if (k % 30 != 0)
					continue;
				for (const Post& post : network.getPosts())
				{
					for (const Comment& comment : post.mComments)
					{
						if (!seen.insert(post.mId * 31u + getCommentKey(comment)).second)
							continue;
						int depth = 0;
						uint32_t to = comment.mReplyTo;
						while (to != 0 && depth < 20)
						{
							const auto it = std::find_if(post.mComments.begin(), post.mComments.end(), [&](const Comment& other)  { return getCommentKey(other) == to; });
							isGood = isGood && it != post.mComments.end() && it < post.mComments.begin() + (&comment - post.mComments.data());
							to = (it != post.mComments.end()) ? it->mReplyTo : 0;
							++depth;
						}
						++replies[depth];
						if (comment.mAuthor == WAWARIO && comment.mReplyTo != 0)
						{
							// He takes his time, unless he's just eaten that comment
							const auto it = std::find_if(post.mComments.begin(), post.mComments.end(), [&](const Comment& other)  { return getCommentKey(other) == comment.mReplyTo; });
							isTakingTime = isTakingTime && (it == post.mComments.end() || it->mIsEaten || (comment.mTime >= it->mTime + 60 && comment.mTime <= it->mTime + 1900));
							++numFromHim;
						}
						const bool isHis = (comment.mEmoji != NONE && comment.mEmoji >= NUM_FOR_ALL);
						isHisOnly = isHisOnly && (isHis == (comment.mAuthor == WAWARIO && comment.mEmoji != NONE));
						numHis += isHis ? 1 : 0;
					}
				}
				// Answer somebody now and then
				if (k % 600 == 0)
				{
					for (const Post& post : network.getPosts())
					{
						if (isGood && post.mComments.size() >= 2 && post.mComments.size() < 10 && !post.mIsEaten && post.mComments[0].mAuthor < NUM_WHO && post.mComments[0].mAuthor > PLAYER && post.mComments[0].mAuthor != post.mAuthor && !post.mComments[0].mIsEaten)
						{
							const uint8_t whom = post.mComments[0].mAuthor;
							const uint32_t postId = post.mId;
							network.comment(postId, *getTemplates(Kind::COMMENT, 0)[k / 600 % 5], fill, NONE, now, getCommentKey(post.mComments[0]));
							const uint32_t mine = getCommentKey(network.findPost(postId)->mComments.back());
							const uint64_t asked = now;
							++numAsked;
							for (int n = 0; n < 2400; ++n)
							{
								network.update(++now);
								network.eat(now);
							}
							if (nullptr == network.findPost(postId))
								break;
							for (const Comment& comment : network.findPost(postId)->mComments)
							{
								if (comment.mReplyTo == mine && comment.mAuthor == whom)
								{
									++numAnswered;
									numQuick += (comment.mTime <= asked + 90) ? 1 : 0;
									numLate += (comment.mTime > asked + 90) ? 1 : 0;
									break;
								}
							}
							break;
						}
					}
				}
			}
			std::string text;
			for (const auto& pair : replies)
				text += " " + std::to_string(pair.first) + ": " + std::to_string(pair.second);
			check(isGood && replies[1] > replies[0] / 5 && replies[2] > 10 && replies[3] > 0, "they answer each other (" + text + ")");
			check(isTakingTime && numFromHim > 10, "Wawario takes his time (" + std::to_string(numFromHim) + ")");
			check(isHisOnly && numHis > 10, "only Wawario has Wawario's emotes (" + std::to_string(numHis) + ")");
			check(numQuick > numLate && numLate > 0, "most answer soon, and some let the player wait (" + std::to_string(numQuick) + " / " + std::to_string(numLate) + ")");
			check(numAsked > 10 && numAnswered * 10 >= numAsked * 9, "whoever gets an answer from the player says something back (" + std::to_string(numAnswered) + " of " + std::to_string(numAsked) + ")");
			const std::string file = network.toText();
			Network copy;
			copy.setWorld(everybody);
			copy.fromText(file);
			check(copy.toText() == file && file.find("Omochao") == std::string::npos, "replies are still there after a restart");
		}

		// Every sentence can be filled in, whatever gets chosen
		{
			Network network;
			network.setSeed(5);
			network.setWorld(world);
			bool good = true;
			for (int kind = 0; kind < 3; ++kind)
			{
				for (int group = 0; group < getNumGroups((Kind)kind); ++group)
				{
					good = good && !getTemplates((Kind)kind, group).empty();
					for (const Template* line : getTemplates((Kind)kind, group))
					{
						Fill fill;
						for (int k = 0; k < NUM_BLANKS; ++k)
							fill.mWords[k] = network.pickWord((Blank)k);
						const std::string text = network.fillIn(line->mText, fill);
						good = good && text.find('{') == std::string::npos && text.find("___") == std::string::npos;
					}
				}
			}
			check(good, "every sentence can be filled in");
			bool hidden = !network.isThere(WAWARIO) && !network.isThere(NORBERT);
			for (const uint8_t who : network.getChoices(Blank::WHO))
				hidden = hidden && who != WAWARIO && who != NORBERT && who != PLAYER;
			check(hidden, "who hasn't been met yet isn't there");
		}

		int numAnswered = 0;
		int numEaten = 0;
		int numLiked = 0;
		int numSame = 0;
		int numBad = 0;
		int numKept = 0;
		for (int seed = 1; seed <= 40; ++seed)
		{
			Network network;
			network.setSeed((uint32_t)seed);
			network.setWorld(world);
			uint64_t now = 4000000000ull;
			network.update(now);
			network.setOpen(true, now);
			Fill fill;
			fill.set(Blank::WHO, TAILS);
			fill.set(Blank::FOOD, (uint8_t)garlic);
			const uint32_t nice = network.post(*best, fill, emojis, Picture(), now);
			network.post(*yuck, fill, emojis, Picture(), now + 1);
			network.post(*yuck, fill, emojis, Picture(), now + 2);
			network.write(KNUCKLES, *getTemplates(Kind::MESSAGE, 0)[0], fill, NONE, now + 2);
			for (int k = 0; k < 240; ++k)
			{
				network.update(++now);
				if (network.getMeal().mPost != 0)
					network.eat(now);
			}
			numEaten += (network.getNumEaten() > 0) ? 1 : 0;
			const std::vector<Message>& messages = network.getThread(KNUCKLES).mMessages;
			// They may have written first
			size_t own = 0;
			while (own < messages.size() && !messages[own].mIsOwn)
				++own;
			numAnswered += (own + 1 < messages.size() && !messages[own + 1].mIsOwn) ? 1 : 0;
			const Post* post = network.findPost(nice);
			numLiked += (nullptr != post && post->countLikes() > post->countDislikes()) ? 1 : 0;
			for (const Post& other : network.getPosts())
			{
				numBad += (other.mText.find("___") != std::string::npos || other.mText.find('{') != std::string::npos) ? 1 : 0;
				for (size_t k = 0; k < other.mComments.size(); ++k)
				{
					numBad += (other.mComments[k].mText.find("___") != std::string::npos || other.mComments[k].mText.find('{') != std::string::npos) ? 1 : 0;
					for (size_t j = 0; j < k; ++j)
						numSame += (other.mComments[k].mText == other.mComments[j].mText && other.mComments[k].mAuthor != PLAYER && other.mComments[j].mAuthor != other.mAuthor && other.mComments[k].mAuthor != other.mAuthor) ? 1 : 0;
				}
			}
			const std::string text = network.toText();
			Network copy;
			copy.setWorld(world);
			copy.fromText(text);
			numKept += (copy.toText() == text) ? 1 : 0;
			// A broken file is no reason to crash
			for (size_t length = 0; length < text.length(); length += 97)
			{
				Network broken;
				broken.setWorld(world);
				broken.fromText(text.substr(0, length));
				broken.update(now + 100);
			}
			std::string garbled = text;
			for (size_t k = 13; k < garbled.length(); k += 31)
				garbled[k] = (char)('0' + (k % 10));
			Network broken;
			broken.setWorld(world);
			broken.fromText(garbled);
			broken.setOpen(true, now);
			for (int k = 0; k < 200; ++k)
				broken.update(now + (uint64_t)k * 7);
		}
		check(numKept == 40, "all of it is still there after a restart");
		check(numEaten >= 36 && numAnswered == 40 && numLiked >= 36, "he eats what's rude about garlic, friends answer, and something nice gets liked (" + std::to_string(numEaten) + ", " + std::to_string(numAnswered) + ", " + std::to_string(numLiked) + ")");
		check(numBad == 0 && numSame == 0, "no blanks are left, and nobody says the same as somebody else (" + std::to_string(numBad) + ", " + std::to_string(numSame) + ")");

		// Two friends: each on their own console, with pages in between
		{
			World worlds[2];
			worlds[0].mPlayerName = "Fluffy";
			worlds[0].mPlayerId = 0x1234567812345678ull;
			worlds[1].mPlayerName = "Celi";
			worlds[1].mPlayerId = 0x8765432187654321ull;
			worlds[1].mHasMetWawario = worlds[1].mHasNorbert = true;
			Network networks[2];
			uint64_t now = 4000000000ull;
			Person people[2];
			for (int k = 0; k < 2; ++k)
			{
				networks[k].setSeed((uint32_t)(77 + k * 1000));
				networks[k].setWorld(worlds[k]);
				networks[k].update(now);
				networks[k].setOpen(true, now);
				now += 150;		// The other one opens it a bit later
				people[k].mId = worlds[k].mPlayerId;
				people[k].mName = worlds[k].mPlayerName;
			}
			const auto run = [&](int seconds)
			{
				for (int n = 0; n < seconds; ++n)
				{
					++now;
					for (Network& network : networks)
						network.update(now);
				}
			};
			const auto exchange = [&]()
			{
				for (int k = 0; k < 2; ++k)
				{
					for (const std::vector<uint8_t>& page : networks[k].makePages(now))
					{
						check(page.size() <= Network::PAGE_SIZE, "a page isn't too big");
						networks[1 - k].onPage(people[k], page, now);
					}
				}
			};
			run(1500);
			int numSame = 0, numShared = 0, numSameComments = 0, numComments = 0;
			const Post* crews = nullptr;
			for (const Post& post : networks[0].getPosts())
			{
				if (post.mId >= 0x40000000 || post.mTime + 1500 < now)
					continue;
				const Post* other = networks[1].findPost(post.mId);
				++numShared;
				numSame += (nullptr != other && other->mText == post.mText && other->mAuthor == post.mAuthor) ? 1 : 0;
				if (nullptr != other)
					crews = other;
				for (const Comment& comment : post.mComments)
				{
					if (comment.mIsEaten || comment.mAuthor == WAWARIO || nullptr == other)
						continue;
					++numComments;
					for (const Comment& there : other->mComments)
						numSameComments += (there.mAuthor == comment.mAuthor && there.mText == comment.mText) ? 1 : 0;
				}
			}
			// Never on a beat
			std::vector<uint64_t> gaps;
			uint64_t before = 0;
			for (const Post& post : networks[0].getPosts())
			{
				if (post.mId < 0x40000000 && post.mTime + 1500 > now)
				{
					if (before != 0)
						gaps.push_back(before - post.mTime);
					before = post.mTime;
				}
			}
			std::sort(gaps.begin(), gaps.end());
			check(gaps.size() >= 3 && gaps.back() >= gaps.front() * 2, "they come at odd times (" + (gaps.empty() ? std::string() : std::to_string(gaps.front()) + " to " + std::to_string(gaps.back())) + " s, " + std::to_string(gaps.size()) + ")");
			check(numShared >= 5 && numSame == numShared, "both see the same posts (" + std::to_string(numSame) + " of " + std::to_string(numShared) + ")");
			check(numComments >= 10 && numSameComments * 100 >= numComments * 85, "and the crew says the same there (" + std::to_string(numSameComments) + " of " + std::to_string(numComments) + ")");

			// Fluffy writes about somebody, Celi likes it, answers and likes an answer. And both do something with one of the crew's posts
			Fill fill;
			fill.set(Blank::WHO, KNUCKLES);
			const uint32_t id = networks[0].post(*best, fill, emojis, Picture(), now);
			const uint32_t crewId = (nullptr != crews) ? crews->mId : 0;
			networks[0].react(crewId, true, now);
			networks[0].comment(crewId, *getTemplates(Kind::COMMENT, 0)[0], fill, NONE, now);
			run(60);
			exchange();
			run(5);
			const Post* there = networks[1].findPost(id);
			check(nullptr != there && there->mText == "Knuckles is the best!" && networks[1].getName(there->mAuthor) == "Fluffy" && networks[1].getHandle(there->mAuthor) == "fluffy", "a post gets to the friend");
			const Post* here = networks[0].findPost(id);
			std::string mine, theirs;
			for (const Comment& comment : here->mComments)
				mine += networks[0].getName(comment.mAuthor) + ": " + comment.mText + "|";
			for (size_t k = 0; nullptr != there && k < there->mComments.size(); ++k)
				theirs += networks[1].getName(there->mComments[k].mAuthor) + ": " + there->mComments[k].mText + "|";
			check(!mine.empty() && (theirs.find(mine) == 0 || mine.find(theirs) == 0), "with the same answers (" + mine + " / " + theirs + ")");
			const Post* crewThere = networks[1].findPost(crewId);
			bool hasComment = false;
			for (size_t k = 0; nullptr != crewThere && k < crewThere->mComments.size(); ++k)
				hasComment = hasComment || networks[1].getName(crewThere->mComments[k].mAuthor) == "Fluffy";
			check(nullptr != crewThere && (crewThere->mLikedBy >> FIRST_FRIEND) != 0 && hasComment, "who liked and commented on what is the same there");
			std::string news;
			check(networks[1].takeFriendNews(news) && news == "Fluffy posted something!", "the friend hears about it (" + news + ")");

			Fill about;
			about.set(Blank::WHO, there->mAuthor);
			networks[1].react(id, true, now);
			networks[1].comment(id, *getTemplates(Kind::COMMENT, 0)[1], about, HEART, now);
			networks[1].likeComment(id, 0);
			const uint32_t aboutFriend = networks[1].post(*best, about, emojis, Picture(), now);
			run(3);
			exchange();
			exchange();
			here = networks[0].findPost(id);
			int numFromCeli = 0;
			for (const Comment& comment : here->mComments)
				numFromCeli += (networks[0].getName(comment.mAuthor) == "Celi" && comment.mText == "You're the best, Fluffy!" && comment.mEmoji == HEART) ? 1 : 0;
			check((here->mLikedBy >> FIRST_FRIEND) == 1 && numFromCeli == 1 && (here->mComments[0].mLikedBy >> FIRST_FRIEND) == 1, "an answer and likes come back, each only once");
			check(nullptr != networks[0].findPost(aboutFriend) && networks[0].findPost(aboutFriend)->mText == "Fluffy is the best!", "friends can write about each other");
			// An answer to a comment, and one back
			{
				const Comment* fromCeli = nullptr;
				for (const Comment& comment : here->mComments)
					fromCeli = (networks[0].getName(comment.mAuthor) == "Celi") ? &comment : fromCeli;
				const uint32_t replyTo = (nullptr != fromCeli) ? getCommentKey(*fromCeli) : 0;
				Fill whom;
				whom.set(Blank::WHO, (nullptr != fromCeli) ? fromCeli->mAuthor : (uint8_t)NONE);
				networks[0].comment(id, *getTemplates(Kind::COMMENT, 0)[1], whom, NONE, now, replyTo);
				run(3);
				exchange();
				exchange();
				const Post* post = networks[1].findPost(id);
				int numReplies = 0;
				for (size_t k = 0; nullptr != post && k < post->mComments.size(); ++k)
					numReplies += (replyTo != 0 && post->mComments[k].mReplyTo == replyTo && networks[1].getName(post->mComments[k].mAuthor) == "Fluffy" && post->mComments[k].mText == "You're the best, Celi!") ? 1 : 0;
				check(numReplies == 1, "a reply to a friend's comment gets there, with the right name");
			}
			networks[1].react(id, true, now);
			networks[0].erase(id);
			exchange();
			check(nullptr == networks[1].findPost(id), "what's deleted is gone everywhere");
			const std::string text = networks[1].toText();
			Network copy;
			copy.setWorld(worlds[1]);
			copy.fromText(text);
			check(copy.toText() == text && copy.makePages(now) == networks[1].makePages(now), "friends are still there after a restart");

			// Anything can come out of the air
			uint32_t random = 12345;
			const std::vector<std::vector<uint8_t>> pages = networks[1].makePages(now);
			for (int n = 0; n < 20000 && !pages.empty(); ++n)
			{
				std::vector<uint8_t> page = pages[(size_t)n % pages.size()];
				for (int changes = 0; changes < 1 + n % 9; ++changes)
				{
					random = random * 1664525u + 1013904223u;
					page[4 + (random >> 8) % (page.size() - 4)] = (uint8_t)(random >> 24);
				}
				if (n % 7 == 0)
					page.resize((random >> 12) % 200);
				Person person = people[1];
				person.mId = 1 + (uint64_t)(n % 23);
				person.mName = "P" + std::to_string(n % 23);
				networks[0].onPage(person, page, now);
				if (n % 50 == 0)
					networks[0].update(++now);
			}
			int numBroken = 0;
			for (const Post& post : networks[0].getPosts())
				numBroken += (post.mText.find("___") != std::string::npos || post.mText.empty()) ? 1 : 0;
			check(numBroken == 0 && networks[0].getPosts().size() <= (size_t)Network::MAX_POSTS, "broken pages do no harm");
			uint64_t from = 0;
			std::vector<uint8_t> data;
			const std::vector<uint8_t> packed = n3ds::friends::makePage(42, pages[0]);
			n3ds::friends::Note note;
			check(packed.size() == n3ds::friends::NOTE_SIZE && n3ds::friends::readPage(packed.data(), packed.size(), from, data) && from == 42 && data == pages[0] && !n3ds::friends::readNote(packed.data(), packed.size(), note), "a page fits where a note does, and nobody takes it for one");
		}

		// The clock was set back or far ahead
		Network network;
		network.setWorld(world);
		network.update(4000000000ull);
		network.update(100);
		network.update(4000000000ull + 86400ull * 400);
		check(network.getPosts().size() <= (size_t)Network::MAX_POSTS && !network.getPosts().empty(), "a clock that jumps does no harm");
	}

	void petRules()
	{
		using namespace n3ds::pet;
		n3ds::badniks::Collection collection;
		collection.add({ 27, false }, 20261224);
		collection.add({ 18, true }, 20261224);
		Keeper keeper;
		check(!keeper.getLook().isValid() && !keeper.adopt(3, collection) && !keeper.adopt(-1, collection) && !keeper.adopt(99, collection) && keeper.care(Care::MEAL, 20261224) == 0, "only a badnik that was caught can be a pet");
		check(keeper.adopt(27, collection) && keeper.getLook().mKind == 27 && keeper.getLook().mLevel == 1 && keeper.isFollowing(), "Butterdroid moves in, and comes along");
		check(keeper.setColor(Color::GREEN, collection) && !keeper.setColor(Color::GOLD, collection) && keeper.getLook().mColor == Color::GREEN, "a green one! Gold is only for the golden ones");
		check(keeper.setHat(Hat::BOW, 7) && !keeper.setHat(Hat::CROWN, 7) && !keeper.setHat(Hat::SANTA, 7) && keeper.setHat(Hat::SANTA, 12), "a bow is there right away, the crown isn't, and Santa's hat only in December");

		uint32_t sum = 0;
		for (int k = 0; k < 50; ++k)
			sum += keeper.care(Care::MEAL, 20261224);
		check(sum == 30 && keeper.getMealsLeft(20261224) == 0 && keeper.getMealsLeft(20261225) == 3 && keeper.getLook().mLevel == 2, "three meals a day, and that makes it level 2");
		check(keeper.visit(77, 20261224) && !keeper.visit(77, 20261224) && keeper.visit(78, 20261224) && !keeper.visit(0, 20261224) && keeper.visit(77, 20261225), "each friend's pet counts once a day");
		int days = 0;
		while (keeper.getLook().mLevel < MAX_LEVEL && days < 100)
		{
			++days;
			for (int k = 0; k < 50; ++k)
			{
				for (int kind = 0; kind < (int)Care::VISIT; ++kind)
					keeper.care((Care)kind, 20270100 + days);
			}
		}
		check(days >= 3 && days <= 7, "best friends within a week");
		check(keeper.setHat(Hat::CROWN, 1) && keeper.setColor(Color::RAINBOW, collection) && !keeper.setHat(Hat::HALO, 1) && keeper.countBestFriends() == 1 && keeper.getFactor() == 1, "and there's the crown, and the rainbow. The halo takes more friends");
		{
			n3ds::badniks::Collection all;
			Keeper many;
			int daysForAll = 0;
			bool halo = true;
			for (int kind = 0; kind < n3ds::badniks::NUM_BADNIKS; ++kind)
			{
				all.add({ kind, false }, 20261224);
				many.adopt(kind, all);
				halo = halo && many.setHat(Hat::HALO, 1) == (kind >= FRIENDS_FOR_HALO) && !many.setColor(Color::RAINBOW, all);
				while (many.getLook().mLevel < MAX_LEVEL && daysForAll < 1000)
				{
					++daysForAll;
					for (int k = 0; k < 50; ++k)
					{
						for (int care = 0; care < (int)Care::VISIT; ++care)
							many.care((Care)care, 20270000 + daysForAll);
					}
				}
			}
			check(halo && many.countBestFriends() == n3ds::badniks::NUM_BADNIKS && many.getFactor() == 3 && daysForAll < 120, "with more friends it's faster: " + std::to_string(daysForAll) + " days for all of them");
		}
		keeper.setColor(Color::GREEN, collection);
		check(keeper.getDaysAway(20270100 + days) == 0 && keeper.getDaysAway(20270200 + days) == 31 && Keeper().getDaysAway(20270101) == 0, "it knows how long it was alone");

		keeper.adopt(18, collection);
		check(keeper.getLook().mLevel == 1 && keeper.setColor(Color::GOLD, collection) && keeper.adopt(27, collection) && keeper.getLook().mLevel == MAX_LEVEL && keeper.getLook().mColor == Color::GREEN, "each has its own friendship and color");
		Keeper copy;
		copy.fromText(keeper.toText());
		check(copy.toText() == keeper.toText() && copy.getLook() == keeper.getLook(), "saved and loaded, it's the same");
		copy.fromText("pet 1\ncurrent=99 0\ntoday=20270101 -5 99 0 0 0\n27 4294967295 77 -1\n18 0 11 6\n-4 1 1 1\n400 1 1 1\n12 5 1");
		copy.validate(collection, 6);
		check(!copy.getLook().isValid() && !copy.isFollowing() && copy.getMealsLeft(20270101) == 3 && copy.getPet(27).mColor == Color::NORMAL && copy.getPet(18).mHat == Hat::NONE && copy.getPet(18).mColor == Color::GOLD && copy.getPet(12).mFriendship == 0, "nonsense in the file does no harm");
		copy.fromText("something else");
		check(!copy.getLook().isValid(), "another file isn't read");

		// What friends get to see
		bool same = true;
		int valid = 0;
		for (int kind = 0; kind < n3ds::badniks::NUM_BADNIKS; ++kind)
		{
			for (int k = 0; k < NUM_COLORS * NUM_HATS * MAX_LEVEL; ++k)
			{
				Look look;
				look.mKind = kind;
				look.mColor = (Color)(k % NUM_COLORS);
				look.mHat = (Hat)(k / NUM_COLORS % NUM_HATS);
				look.mLevel = (uint8_t)(1 + k / NUM_COLORS / NUM_HATS);
				same = same && Look::unpack(look.pack()) == look && look.pack() != 0;
			}
		}
		for (int data = 0; data < 0x10000; ++data)
			valid += Look::unpack((uint16_t)data).isValid() ? 1 : 0;
		check(same && !Look::unpack(0).isValid() && valid == n3ds::badniks::NUM_BADNIKS * NUM_COLORS * NUM_HATS * MAX_LEVEL, "every look fits into two bytes, and nothing else is taken for one");
		n3ds::friends::Note note;
		note.mId = 5;
		note.mName = "Ray";
		note.mPet = keeper.getLook().pack();
		const std::vector<uint8_t> data = n3ds::friends::makeNote(note);
		n3ds::friends::Note other;
		check(n3ds::friends::readNote(data.data(), data.size(), other) && Look::unpack(other.mPet) == keeper.getLook(), "and goes along with the note");

		// The real one
		n3ds::journal::addRings(400);
		n3ds::ringbank::buy(n3ds::ringbank::Upgrade::BADNIK_RADAR);
		const int caught = n3ds::badniks::getSignal(0).mIndex;
		n3ds::badniks::add(n3ds::badniks::getSignal(0));
		const uint64_t balance = n3ds::ringbank::getBalance();
		check(!adopt((caught + 1) % 40) && adopt(caught) && setColor(Color::PINK) && care(Care::MEAL) == 10 && n3ds::ringbank::spend(10) && !n3ds::ringbank::spend(100000) && n3ds::ringbank::getBalance() == balance - 10, "the first pet, and its first meal");
		for (int k = 0; k < 70; ++k)
			n3ds::pet::update(0.1f);
		n3ds::filewriter::waitUntilDone();
		copy.fromText(readFile("sdmc:/3ds/sonic3air/savedata/3ds_pet.txt"));
		check(copy.getLook() == get().getLook() && copy.getPet(caught).mFriendship == 10, "it's saved a moment later");
	}

	void petsReload()
	{
		fake::setTime(2026, 12, 24, 12, 0);
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_badniks.txt") << "badniks 1\ncaught=20200101 1\nfriend=0\n27 3 0\n";
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_pet.txt") << "pet 1\ncurrent=27 1\ntoday=20261214 3 0 0 0 0\nvisitors=0 0 0\n27 120 4 1\n";
		check(n3ds::pet::get().getLook().mKind == 27 && n3ds::pet::get().getLook().mColor == n3ds::pet::Color::GREEN && n3ds::pet::get().getLook().mLevel == 3 && n3ds::pet::getDaysAway() == 10 && n3ds::pet::getMealsLeft() == 3, "the green Butterdroid waited the whole time");
		const int vouchers = (int)n3ds::journal::get().mVouchers;
		int rewards = 0;
		for (int day = 1; day <= 8; ++day)
		{
			fake::setTime(2027, 1, day, 12, 0);
			for (int k = 0; k < 40; ++k)
			{
				n3ds::pet::care(n3ds::pet::Care::MEAL);
				n3ds::pet::care(n3ds::pet::Care::STROKE);
				n3ds::pet::care(n3ds::pet::Care::WALK);
				rewards += n3ds::pet::takeReward().empty() ? 0 : 1;
			}
		}
		check(rewards == 1 && (int)n3ds::journal::get().mVouchers == vouchers + 1 && n3ds::pet::setColor(n3ds::pet::Color::RAINBOW), "a best friend brings one voucher, only once, and the rainbow");
	}

	std::string describe(const n3ds::heists::Plan& plan)
	{
		std::string text = std::to_string(plan.mHeist) + " " + std::to_string((int)plan.mTwist) + " " + std::to_string((int)plan.mBoss);
		for (const std::vector<n3ds::heists::Robber>& wave : plan.mWaves)
		{
			text += " ";
			for (const n3ds::heists::Robber& robber : wave)
				text += std::string(robber.mTogether ? "+" : "") + robber.mKind + (robber.mShield ? "|" : "") + ((robber.mHelmet > 0) ? std::to_string(robber.mHelmet) : std::string());
			const size_t index = (size_t)(&wave - &plan.mWaves[0]);
			text += "/" + std::to_string((int)plan.mJobs[index]) + ((plan.mGetaway == (int)index) ? "!" : "");
		}
		return text;
	}

	void heistRules()
	{
		using namespace n3ds::heists;
		// The first heist is the easy one
		check(describe(makePlan(1, 5, Twist::NONE)) == "1 0 0 rwrhwr/0 fhrwfr/1! srfsfrB/2" && describe(makePlan(-3, 9, Twist::NONE)) == "1 0 0 rwrhwr/0 fhrwfr/1! srfsfrB/2", "the first heist is always the same: " + describe(makePlan(1, 5, Twist::NONE)));
		{
			// What else there is to do
			int jobs[NUM_JOBS] = { 0 };
			int getaways = 0, plans = 0;
			bool good = true, varied = true;
			for (int heist = 2; heist <= 60; ++heist)
			{
				for (uint32_t seed = 0; seed < 40; ++seed)
				{
					const Plan plan = makePlan(heist, seed * 131 + heist, Twist::NONE);
					const int count = (int)plan.mWaves.size();
					good = good && (int)plan.mJobs.size() == count && plan.mGetaway < count - 1 && plan.mGetaway != 0;
					good = good && (plan.mBoss == Boss::EGG_ROBO || plan.mJobs.back() == Job::NONE);
					for (int k = 0; k < count; ++k)
					{
						++jobs[(int)plan.mJobs[k]];
						good = good && !(plan.mTwist == Twist::DARK && plan.mJobs[k] == Job::POWER) && plan.mWaves[k].size() >= 3;
						varied = varied && (k == 0 || plan.mJobs[k] == Job::NONE || plan.mJobs[k] != plan.mJobs[k - 1]);
					}
					getaways += (plan.mGetaway > 0) ? 1 : 0;
					++plans;
				}
			}
			check(good, "bombs, claws, moles and power cuts only where they fit");
			check(varied && *std::min_element(jobs, jobs + NUM_JOBS) > 300, "all of them come, and never the same one twice in a row");
			check(getaways * 2 > plans && getaways * 5 < plans * 4, "about two of three heists have a getaway (" + std::to_string(getaways) + " of " + std::to_string(plans) + ")");
		}
		int strength[121] = { 0 };
		bool valid = true, bosses = true, repeats = false;
		int twists[NUM_TWISTS] = { 0 };
		Twist last = Twist::NONE;
		for (int heist = 1; heist <= 120; ++heist)
		{
			for (uint32_t seed = 0; seed < 50; ++seed)
			{
				const Plan plan = makePlan(heist, seed * 977 + heist, last);
				int numBosses = 0, numGolden = 0;
				for (const std::vector<Robber>& wave : plan.mWaves)
				{
					valid = valid && !wave.empty() && !wave[0].mTogether && wave[0].mKind != 'G';
					for (const Robber& robber : wave)
					{
						strength[heist] += 1 + robber.mHelmet + (robber.mShield ? 1 : 0);
						numBosses += (robber.mKind == 'X') ? 1 : 0;
						numGolden += (robber.mKind == 'G') ? 1 : 0;
						valid = valid && ((robber.mKind != 'B' && robber.mKind != 'X' && robber.mKind != 'G' && robber.mKind != 's') || (robber.mHelmet == 0 && !robber.mShield));
					}
				}
				const bool special = (heist % BOSS_EVERY == 0);
				bosses = bosses && numBosses == (special ? 1 : 0) && (plan.mBoss != Boss::EGG_ROBO) == special && (!special || plan.mTwist == Twist::NONE);
				valid = valid && numGolden == ((plan.mTwist == Twist::GOLDEN) ? (int)plan.mWaves.size() : 0) && (heist >= 3 || plan.mTwist == Twist::NONE) && (special || heist < 3 || plan.mTwist != Twist::NONE);
				repeats = repeats || (plan.mTwist != Twist::NONE && plan.mTwist == last);
				++twists[(int)plan.mTwist];
				if (plan.mTwist != Twist::NONE)
					last = plan.mTwist;
			}
		}
		check(valid, "120 heists, 50 times each: all of them make sense");
		check(bosses, "every fifth one has a special boss, just one, and no twist on top");
		check(!repeats && *std::min_element(twists + 1, twists + NUM_TWISTS) > 300, "all twists come, and never the same one twice in a row");
		check(strength[1] < strength[6] && strength[6] < strength[11] && strength[11] < strength[21] && strength[21] < strength[31] && strength[31] < strength[61] && strength[61] < strength[101] && strength[101] < strength[120],
			  "it keeps getting harder (" + std::to_string(strength[1] / 50) + ", " + std::to_string(strength[11] / 50) + ", " + std::to_string(strength[31] / 50) + ", " + std::to_string(strength[101] / 50) + " hits)");

		// Everyone gets a turn, from all zones
		bool different = true, shooters = true;
		int zones = 0;
		for (uint32_t seed = 0; seed < 200; ++seed)
		{
			for (const char kind : std::string("rwhfst"))
			{
				int badniks[NUM_VARIANTS], again[NUM_VARIANTS];
				getBadniks(kind, seed, badniks);
				getBadniks(kind, seed, again);
				for (int k = 0; k < NUM_VARIANTS; ++k)
				{
					different = different && badniks[k] == again[k] && badniks[k] != badniks[(k + 1) % NUM_VARIANTS] && badniks[k] >= 0 && badniks[k] < n3ds::badniks::NUM_BADNIKS;
					zones |= 1 << n3ds::badniks::getInfo(badniks[k]).mZone;
				}
			}
			const std::string text = describe(makePlan(2 + (int)seed, seed, Twist::NONE));
			shooters = shooters && std::count(text.begin(), text.end(), 't') >= 2 && std::count(text.begin(), text.end(), 't') <= 40;
		}
		check(different, "three different badniks for each kind, the same ones for the same seed");
		int expected = 0;
		for (int k = 0; k < n3ds::badniks::LEGEND; ++k)
			expected |= (k == 36) ? 0 : (1 << n3ds::badniks::getInfo(k).mZone);		// The Egg Robo is there anyway
		check(zones == expected, "they come from all zones with badniks (" + std::to_string(zones) + ")");
		check(shooters, "from the second heist on, some of them shoot");

		// The heist of the day
		std::vector<std::string> days;
		bool complete = true;
		int vaults[4] = { 0 };
		for (uint32_t day = 1; day <= 30; ++day)
		{
			const Plan plan = makeDailyPlan(20260100 + day);
			complete = complete && describe(plan) == describe(makeDailyPlan(20260100 + day)) && plan.mTwist != Twist::NONE && plan.mBoss != Boss::EGG_ROBO && plan.mWaves.back().back().mKind == 'X' && plan.mWaves.size() == 4 && plan.mGetaway > 0 && plan.mJobs[0] != Job::NONE && plan.mJobs[3] == Job::NONE;
			days.push_back(describe(plan));
			++vaults[getDailyVault(20260100 + day, 4)];
		}
		std::sort(days.begin(), days.end());
		check(complete && std::unique(days.begin(), days.end()) == days.end(), "the heist of the day is the same for everyone, and a new one each day");
		check(*std::min_element(vaults, vaults + 4) >= 2, "it's in every vault now and then");

		// Power-ups
		bool offers = true;
		int offered[NUM_PERKS] = { 0 };
		for (uint32_t seed = 0; seed < 1000; ++seed)
		{
			uint32_t owned = 0;
			for (int wave = 0; wave < 5; ++wave)
			{
				Perk perks[3], again[3];
				makeOffer(seed, wave, owned, wave % 2 == 0, perks);
				makeOffer(seed, wave, owned, wave % 2 == 0, again);
				for (int k = 0; k < 3; ++k)
				{
					offers = offers && perks[k] == again[k] && perks[k] != perks[(k + 1) % 3] && (owned & (1u << (int)perks[k])) == 0 && (perks[k] != Perk::SPARE || wave % 2 == 0);
					++offered[(int)perks[k]];
				}
				owned |= 1u << (int)perks[seed % 3];
			}
		}
		check(offers && *std::min_element(offered, offered + NUM_PERKS) > 500, "three different power-ups each time, none of them twice");

		// Raids
		int kinds[SQUAD_SIZE] = { 0, 0, 0 };
		int numValid = 0;
		bool same = true;
		for (int k = 0; k < 256; ++k)
		{
			if (!readSquad((uint8_t)k, kinds))
				continue;
			++numValid;
			same = same && makeSquad(kinds) == k;
			const Plan plan = makeRaidPlan((uint8_t)k, 500, 3);
			same = same && plan.mWaves.size() == 3 && plan.mHeist == 20 && plan.mJobs.size() == 3 && plan.mJobs[1] != Job::NONE && plan.mGetaway < 0;
			for (int wave = 0; wave < 3; ++wave)
				same = same && std::any_of(plan.mWaves[wave].begin(), plan.mWaves[wave].end(), [&](const Robber& robber) { return robber.mKind == SQUAD_KINDS[kinds[wave]]; });
		}
		check(same && numValid == 125 + 75, "every squad gets there as it was sent, with one Egg Robo at most (" + std::to_string(numValid) + ")");
		check(isRaidResult(0) && isRaidResult(30) && !isRaidResult(31) && !isRaidResult(253) && isRaidResult(RAID_NOBODY_CAME) && isRaidResult(RAID_BUSY), "nobody can claim more rings than there were");
	}

	void friendsNearby()
	{
		using namespace n3ds::friends;
		// The note
		Note note;
		note.mId = 0x1122334455667788ull;
		note.mName = "K\xc3\xa4the";
		note.mActivity = Activity::TIME_ATTACK;
		note.mZone = 1;
		note.mAct = 1;
		note.mCharacters = 2;
		note.mMedalLevel = 300;
		note.mTeamPartner = 0x99;
		note.mRhythm = 54321;
		std::vector<uint8_t> data = makeNote(note);
		Note got;
		check(data.size() == NOTE_SIZE && data.size() <= 200 && readNote(data.data(), data.size(), got), "a note gets read");
		check(got.mId == note.mId && got.mName == note.mName && got.mActivity == note.mActivity && got.mZone == 1 && got.mAct == 1 && got.mCharacters == 2 && got.mMedalLevel == 300 &&
			  got.mTeamPartner == 0x99 && got.mRhythm == 54321 && got.mHasRhythm, "with everything in it");
		int accepted = 0;
		for (size_t size = 0; size < OLD_NOTE_SIZE; ++size)
			accepted += readNote(data.data(), size, got) ? 1 : 0;
		check(accepted == 0, "a note cut short is refused, at any length");
		for (size_t size = OLD_NOTE_SIZE; size < B119_NOTE_SIZE; ++size)
			accepted += (!readNote(data.data(), size, got) || got.mTakesMessages || !got.mMessages.empty() || !got.mReceipts.empty()) ? 1 : 0;
		check(accepted == 0, "cut short in the messages, it's a note without them");
		{
			std::vector<uint8_t> bad = data;
			bad[16] = 200;
			check(!readNote(bad.data(), bad.size(), got), "an unknown activity is refused");
			bad = data;
			memcpy(&bad[24], "A\x01\xff\n\xc3", 5);
			bad[29] = 0;
			check(readNote(bad.data(), bad.size(), got) && got.mName == "A", "broken characters in a name are left out");
			memset(&bad[24], 0xff, 32);
			check(readNote(bad.data(), bad.size(), got) && got.mName == "A player", "a name of only those gets a stand-in");
			bad[64] = bad[65] = bad[66] = 0xff;
			check(readNote(bad.data(), bad.size(), got) && !got.mHasRhythm, "an impossible rhythm is ignored");
			uint32_t random = 5;
			for (int k = 0; k < 20000; ++k)
			{
				std::vector<uint8_t> junk = data;
				for (int i = 0; i < 6; ++i)
				{
					random = random * 1103515245u + 12345u;
					junk[6 + (random >> 8) % (junk.size() - 6)] = (uint8_t)(random >> 20);
				}
				if (readNote(junk.data(), junk.size(), got) && (got.mActivity >= Activity::_NUM || got.mName.empty() || got.mName.size() > 31))
					++accepted;
			}
			check(accepted == 0, "20000 damaged notes: refused, or harmless");
		}
		{
			// The beacon of someone waiting to swap ghosts or for a team partner
			std::vector<uint8_t> beacon(data.begin(), data.begin() + 56);
			beacon[5] = (uint8_t)n3ds::nearby::Kind::TEAM;
			memset(&beacon[16], 0, 8);
			check(readNote(beacon.data(), beacon.size(), got) && got.mActivity == Activity::FINDING_TEAM && got.mTeamPartner == 0 && !got.mHasRhythm, "someone looking for a team partner shows up, too");
			beacon[5] = (uint8_t)n3ds::nearby::Kind::GHOST;
			check(readNote(beacon.data(), beacon.size(), got) && got.mActivity == Activity::SWAPPING_GHOSTS, "and someone swapping ghosts");
		}

		{
			// Emotes, gifts and receipts in a note
			Note full = note;
			full.mLive = true;
			full.mHasMods = true;
			for (uint32_t k = 0; k < 5; ++k)
			{
				Message message;
				message.mKind = (k == 0) ? Message::Kind::EMOTE : Message::Kind::GIFT;
				message.mValue = (uint8_t)(k == 1 ? 1 : 0);
				message.mNumber = 0xf0000000u + k;
				message.mTo = (k == 0) ? 0 : 0x8877665544332211ull;
				full.mMessages.push_back(message);
			}
			for (uint32_t k = 1; k < 12; ++k)
				full.mReceipts.push_back(k * 0x10203040u);
			std::vector<uint8_t> fullData = makeNote(full);
			check(readNote(fullData.data(), fullData.size(), got) && got.mTakesMessages && got.mLive && got.mHasMods && got.mMessages.size() == MAX_MESSAGES && got.mReceipts.size() == MAX_RECEIPTS &&
				  got.mMessages[0].mKind == Message::Kind::EMOTE && got.mMessages[1].mValue == 1 && got.mMessages[2].mNumber == 0xf0000002u && got.mMessages[2].mTo == 0x8877665544332211ull && got.mReceipts[7] == 8 * 0x10203040u, "emotes, gifts and receipts arrive, as many as fit");
			check(readNote(fullData.data(), OLD_NOTE_SIZE, got) && !got.mTakesMessages && got.mMessages.empty() && !got.mLive, "a note from b118 still works, without them");
			full.mCanRace = true;
			full.mTakesPranks = true;
			full.mTakesWarps = true;
			full.mRace.mPhase = n3ds::racetalk::Sign::Phase::ACCEPT;
			full.mRace.mAct = 7;
			full.mRace.mNumber = 0xcafe1234u;
			full.mRace.mTo = 0x8877665544332211ull;
			fullData = makeNote(full);
			check(fullData.size() <= 200 && readNote(fullData.data(), fullData.size(), got) && got.mCanRace && got.mTakesPranks && got.mTakesWarps && got.mRace.mPhase == n3ds::racetalk::Sign::Phase::ACCEPT && got.mRace.mAct == 7 && got.mRace.mNumber == 0xcafe1234u && got.mRace.mTo == 0x8877665544332211ull, "an answer about a race gets through");
			{
				full.mTakesRaids = true;
				full.mKnowsMorePranks = true;
				full.mKnowsBossPranks = true;
				const std::vector<uint8_t> onlineData = makeNote(toOnlineNote(full));
				Note online;
				const bool read = readNote(onlineData.data(), onlineData.size(), online);
				online = fromOnlineNote(online);
				check(read && !online.mCanRace && online.mRace.mPhase == n3ds::racetalk::Sign::Phase::NONE && online.mTakesPranks && online.mTakesWarps && online.mKnowsMorePranks && online.mKnowsBossPranks && online.mTakesRaids && online.mTakesMessages && online.mHasBank,
					  "over the Internet, there are no races, but pranks and raids");
			}
			uint8_t prankOfNews = 0;
			PrankResult resultOfNews = PrankResult::CAUGHT;
			full.mKnowsPartners = true;
			full.mBuild = 1234;
			full.mTeamDay = 31;
			fullData = makeNote(full);
			check(readNote(fullData.data(), fullData.size(), got) && got.mKnowsPartners && got.mBuild == 1234 && got.mTeamDay == 31 && readNote(fullData.data(), B141_NOTE_SIZE, got) && !got.mKnowsPartners && got.mTeamDay == 31, "a note from b141 works, without partners");
			check(NUM_PRANKS <= 32 && readPrankNews(makePrankNews(PRANK_BADNIKS, PrankResult::WAITING), prankOfNews, resultOfNews) && prankOfNews == PRANK_BADNIKS && resultOfNews == PrankResult::WAITING, "news about the last prank fit, too");
			{
				Note mischief;
				const std::vector<uint8_t> plainData = makeNote(full);
				full.mKnowsMischief = true;
				const std::vector<uint8_t> mischiefData = makeNote(full);
				full.mKnowsMischief = false;
				check(readNote(plainData.data(), plainData.size(), mischief) && !mischief.mKnowsMischief && readNote(mischiefData.data(), mischiefData.size(), mischief) && mischief.mKnowsMischief && mischief.mKnowsPartners && mischief.mBuild == 1234,
					  "a note says whether the fifth page of pranks is known");
				check(PRANK_KICK == NUM_PRANKS - 1 && readPrankNews(makePrankNews(PRANK_KICK, PrankResult::CAUGHT), prankOfNews, resultOfNews) && prankOfNews == PRANK_KICK && resultOfNews == PrankResult::CAUGHT && readPrankNews(makePrankNews(PRANK_WAWARIO, PrankResult::WENT_OFF), prankOfNews, resultOfNews) && prankOfNews == PRANK_WAWARIO && resultOfNews == PrankResult::WENT_OFF, "news about Wawario arrive");
				{
					Note visitor;
					const std::vector<uint8_t> without = makeNote(full);
					full.mKnowsWawario = true;
					const std::vector<uint8_t> with = makeNote(full);
					full.mKnowsWawario = false;
					check(readNote(without.data(), without.size(), visitor) && !visitor.mKnowsWawario && readNote(with.data(), with.size(), visitor) && visitor.mKnowsWawario && !visitor.mKnowsMischief, "a note says whether Wawario can come");
					full.mKnowsKick = true;
					const std::vector<uint8_t> withKick = makeNote(full);
					full.mKnowsKick = false;
					check(!visitor.mKnowsKick && readNote(withKick.data(), withKick.size(), visitor) && visitor.mKnowsKick && !visitor.mKnowsWawario, "and whether he can kick them somewhere else");
				}
				check(readPrankNews(makePrankNews(PRANK_SCRIBBLES, PrankResult::CAUGHT), prankOfNews, resultOfNews) && prankOfNews == PRANK_SCRIBBLES && resultOfNews == PrankResult::CAUGHT, "news about the scribbles arrive");
				full.mKnowsMoreJobs = true;
				const std::vector<uint8_t> moreData = makeNote(full);
				check(!got.mKnowsGolden && !makeNote(got).empty(), "no golden Switcheroo for older builds");
				full.mKnowsGolden = true;
				Note golden;
				const std::vector<uint8_t> goldenData = makeNote(full);
				check(readNote(goldenData.data(), goldenData.size(), golden) && golden.mKnowsGolden && golden.mKnowsMoreJobs, "a note says whether the golden Switcheroo is known");
				full.mKnowsGolden = false;
				bool arrives = true, freeStaysFree = true;
				uint32_t number = 99;
				for (int k = 0; k < 100000; ++k)
				{
					number = number * 1103515245 + 12345;
					Message message;
					message.mNumber = makeJobNumber(number, (uint8_t)(GOLDEN_SONIC + k % 4));
					arrives = arrives && getJob(message) == GOLDEN_SONIC + k % 4 && isGolden(PRANK_SWAP, getJob(message)) && !isGolden(PRANK_VISIT, getJob(message));
					message.mNumber = makeJobNumber(number, 0);
					freeStaysFree = freeStaysFree && !isGolden(PRANK_SWAP, getJob(message));
				}
				check(arrives && freeStaysFree, "the choice of a golden Switcheroo arrives, and a free one is never golden");
				check(!got.mKnowsMoreJobs && readNote(moreData.data(), moreData.size(), got) && got.mKnowsMoreJobs && got.mKnowsPartners, "a note says whether Robotnik's newer jobs are known");
				bool good = true, goodForOld = true;
				uint32_t random = 12345;
				for (int k = 0; k < 200000; ++k)
				{
					random = random * 1664525 + 1013904223;
					const uint8_t job = (uint8_t)(k % 32);
					Message message;
					message.mNumber = makeJobNumber((k < 64) ? ((k & 32) ? 0xffffffffu : (MORE_JOBS | (uint32_t)k)) : random, job);
					good = good && (getJob(message) == job) && message.mNumber != 0;
					// What builds before b149 make of it
					const int old = ((message.mNumber & 0xff) == FIFTH_JOB) ? 4 : (int)(message.mNumber & 3);
					goodForOld = goodForOld && ((job < 5) ? (old == job) : (old >= 0 && old < 4));
				}
				check(good, "all of Robotnik's jobs fit into the number of a prank");
				check(goodForOld, "older builds still understand the first five");
			}
			check(readNote(fullData.data(), B119_NOTE_SIZE, got) && got.mTakesMessages && got.mLive && !got.mCanRace && !got.mTakesPranks && got.mRace.mPhase == n3ds::racetalk::Sign::Phase::NONE, "a note from b119 works, without races and pranks");
			check(!got.mHasBank && readNote(fullData.data(), B120_NOTE_SIZE, got) && got.mCanRace && got.mTakesPranks && got.mRace.mAct == 7 && !got.mHasBank && got.mRings == 0, "a note from b120 still has them, without the Ring Bank");
			full.mRings = 4000000001u;
			full.mTakesRaids = true;
			full.mDailyScore = 123456;
			full.mDailyDate = 1225;
			fullData = makeNote(full);
			check(fullData.size() <= 200 && readNote(fullData.data(), fullData.size(), got) && got.mHasBank && got.mRings == 4000000001u, "the rings of a friend get through");
			check(got.mTakesRaids && got.mDailyScore == 123456 && got.mDailyDate == 1225 && readNote(fullData.data(), B121_NOTE_SIZE, got) && got.mHasBank && got.mRings == 4000000001u && !got.mTakesRaids && got.mDailyScore == 0, "the heist of the day as well; a note from b128 works without it");
			fullData[74] = (uint8_t)Message::Kind::RAID;
			fullData[75] = 216;						// No such squad
			fullData[74 + 28] = (uint8_t)Message::Kind::RAID_RESULT;
			fullData[74 + 28 + 1] = 31;				// More than there are
			check(readNote(fullData.data(), fullData.size(), got) && got.mMessages.size() == 1, "raids and results that can't be are left out");
			fullData[148] = (uint8_t)n3ds::racetalk::Sign::Phase::HOST;		// Not for notes
			check(readNote(fullData.data(), fullData.size(), got) && got.mRace.mPhase == n3ds::racetalk::Sign::Phase::NONE, "nobody can claim to be a race's network in a note");
			fullData[74] = 9;						// A kind of a later build
			fullData[74 + 14 + 1] = NUM_GIFTS;		// A gift of a later build
			memset(&fullData[74 + 28 + 6], 0, 8);	// A gift for nobody in particular
			check(readNote(fullData.data(), fullData.size(), got) && got.mMessages.empty(), "what this build doesn't know is left out");
			full.mCharacters = 255;
			full.mZone = 200;
			fullData = makeNote(full);
			check(readNote(fullData.data(), fullData.size(), got) && got.mCharacters == 255 && got.mZone == 200, "a mod's own character and zone go through");
		}
		mailbox();

		// Meeting
		int together = 0;
		int minutes = minutesToMeet({ 0, 0 }, -1, together);
		check(minutes >= 0 && minutes <= 2, "two consoles meet within 2 minutes (" + std::to_string(minutes) + ")");
		check(together >= 190 && together <= 210, "then they're on the air for a sixth of the time (" + std::to_string(together) + " of 1200 seconds)");
		minutes = minutesToMeet({ 0, 14 }, -1, together);
		check(minutes >= 0 && minutes <= 4 && together >= 190, "with clocks 14 seconds apart, too, and get in step (" + std::to_string(together) + " seconds together)");
		minutes = minutesToMeet({ 0, 60 }, -1, together);
		check(minutes < 0, "a whole minute apart, they don't on their own");
		minutes = minutesToMeet({ 0, 60 }, 600, together);
		check(minutes >= 10 && minutes <= 12 && together >= 190, "but do once one has the Friends page open (at 10 minutes: " + std::to_string(minutes) + "), and stay in step");
		minutes = minutesToMeet({ 0, 3000 + 60, -7200 - 45, 33 }, 600, together);
		check(together >= 190, "four consoles with very different clocks end up in step (" + std::to_string(together) + " seconds together)");
		minutes = minutesToMeet({ 12, 0, -12 }, -1, together);
		check(minutes >= 0 && together >= 190, "three in a chain, too");

		// The list
		List list;
		const auto makeFriend = [](uint64_t id, Activity activity)
		{
			Note friendNote;
			friendNote.mId = id;
			friendNote.mName = "Friend " + std::to_string(id);
			friendNote.mActivity = activity;
			friendNote.mMedalLevel = 7;
			friendNote.mTeamPartner = 55;
			return friendNote;
		};
		const auto liveNoteOf = [](Note friendNote)
		{
			friendNote.mLive = true;
			return friendNote;
		};
		check(list.onNote(makeFriend(1, Activity::MENU), 1000) && !list.onNote(makeFriend(1, Activity::PLAYING), 2000) && list.getFriends().size() == 1 && list.getFriends()[0].mNote.mActivity == Activity::PLAYING, "someone new is noticed once, then kept up to date");
		list.onNote(makeFriend(2, Activity::MENU), 200000);
		list.update(200000);
		check(list.getFriends()[0].mNote.mId == 1, "nobody changes places while they're there");
		list.update(2000 + List::NEARBY_TIME);
		check(list.getFriends().size() == 2 && list.getFriends()[0].mNote.mId == 2 && !List::isNearby(list.getFriends()[1], 2000 + List::NEARBY_TIME), "someone gone for 5 minutes moves to the end");
		{
			List liveList;
			Note liveNote = makeFriend(9, Activity::PLAYING);
			liveNote.mLive = true;
			liveList.onNote(liveNote, 1000, true);
			check(List::isNearby(liveList.getFriends()[0], 70000) && !List::isNearby(liveList.getFriends()[0], 80000), "both LIVE: someone who left is gone after 75 seconds");
			liveList.onNote(liveNote, 1000, false);
			check(List::isNearby(liveList.getFriends()[0], 250000), "but not if this console only listens every 2 minutes");
		}
		{
			// Off to the Internet, so local wireless goes quiet
			Note browsing = makeFriend(9, Activity::MENU);
			browsing.mLive = true;
			browsing.mPlace = Place::MOD_DOWNLOAD;
			Note received;
			const std::vector<uint8_t> bytes = makeNote(browsing);
			check(readNote(bytes.data(), bytes.size(), received) && received.mPlace == Place::MOD_DOWNLOAD && received.mZone == 0 && std::string(describePlace(received.mPlace)) == "Downloading mods", "a friend is downloading mods");
			List quietList, onlineList;
			quietList.onNote(received, 1000, true);
			onlineList.onNote(received, 1000, true, true);
			check(List::isNearby(quietList.getFriends()[0], 10 * 60000) && !List::isNearby(quietList.getFriends()[0], 16 * 60000), "... so they still count as there for 15 minutes");
			check(!List::isNearby(onlineList.getFriends()[0], 80000), "... but not online, where they go on telling");
			quietList.onNote(liveNoteOf(makeFriend(9, Activity::PLAYING)), 60000, true);
			check(!List::isNearby(quietList.getFriends()[0], 60000 + 80000), "... and back in a level, it's as always");
			browsing.mPlace = Place::QUIZ;
			const std::vector<uint8_t> bytes3 = makeNote(browsing);
			check(readNote(bytes3.data(), bytes3.size(), received) && received.mPlace == Place::QUIZ && !needsInternet(Place::QUIZ) && !needsInternet(Place::VAULT_DEFENSE) && !needsInternet(Place::MODS) && needsInternet(Place::UPDATE), "in the quiz, the radio goes on");
			Note playing = makeFriend(9, Activity::PLAYING);
			playing.mZone = 3;
			playing.mPlace = Place::MODS;
			const std::vector<uint8_t> bytes2 = makeNote(playing);
			check(readNote(bytes2.data(), bytes2.size(), received) && received.mZone == 3 && received.mPlace == Place::NONE, "in a level, it's the zone");
			browsing.mPlace = Place::SPYGAME;
			browsing.mAct = packRound(Round::MEETING, 0);
			const std::vector<uint8_t> bytes4 = makeNote(browsing);
			check(readNote(bytes4.data(), bytes4.size(), received) && describePlace(received) == "Eggspionage: in a MEETING" && !needsInternet(received.mPlace), "in Eggspionage, friends see what's going on");
			browsing.mAct = packRound(Round::LOBBY, -1);
			const std::vector<uint8_t> bytes5 = makeNote(browsing);
			check(readNote(bytes5.data(), bytes5.size(), received) && describePlace(received) == "Eggspionage: in the lobby", "... and in its lobby");
			bool allFit = true;
			for (int k = 0; k < 4 * n3ds::spygame::NUM_MAPS; ++k)
			{
				for (const Place place : { Place::SPYGAME, Place::HIDE_AND_SEEK })
				{
					browsing.mPlace = place;
					browsing.mAct = packRound((Round)(k % 4), k / 4);
					allFit = allFit && describePlace(browsing).length() <= 32 && describePlace(browsing).length() > 10;
				}
			}
			check(allFit, "... short enough for the friends list, with every map");
		}
		Note waiting = makeFriend(2, Activity::SWAPPING_GHOSTS);
		waiting.mMedalLevel = 0;
		waiting.mTeamPartner = 0;
		list.onNote(waiting, 210000);
		check(list.getFriends()[0].mNote.mMedalLevel == 7 && list.getFriends()[0].mNote.mTeamPartner == 55, "what a swap's beacon doesn't tell is kept");
		check(list.onNote(makeFriend(1, Activity::MENU), 2000 + List::NEARBY_TIME * 2), "someone coming back is noticed again");
		list.update(210000 + List::FORGET_TIME);
		check(list.getFriends().size() == 1, "after a day they're forgotten");
		{
			// Quitting and coming back 20 minutes later
			const uint64_t week = 7 * 24 * 60 * 60 * 1000ull;
			List before, after;
			before.onNote(makeFriend(1, Activity::PLAYING), week + 1000, true);
			before.onNote(makeFriend(2, Activity::MENU), week + 61000, true);
			const std::vector<uint8_t> saved = before.save(week + 121000, 5000000000ull);
			after.load(saved, week + 3000, 5000000000ull + 20 * 60000);
			after.update(week + 3000);
			check(after.getFriends().size() == 2 && after.getFriends()[0].mNote.mActivity == Activity::PLAYING && !List::isNearby(after.getFriends()[0], week + 3000) && (week + 3000 - after.getFriends()[0].mLastSeen) / 60000 == 22 && (week + 3000 - after.getFriends()[1].mLastSeen) / 60000 == 21, "friends and what they did are still there after quitting, not as nearby");
			check(after.onNote(makeFriend(1, Activity::MENU), week + 4000), "and get noticed when they show up again");
			List late, broken;
			late.load(saved, week + 3000, 5000000000ull + List::FORGET_TIME);
			List winter, past;
			winter.load(saved, week + 3000, 5000000000ull - 60 * 60000);
			past.load(saved, week + 3000, 5000000000ull - 5 * 60 * 60000);
			check(winter.getFriends().size() == 2 && winter.getFriends()[0].mLastSeen == week + 3000 && !List::isNearby(winter.getFriends()[0], week + 3000) && past.getFriends().empty(), "the clock was set back by an hour: they are still there, but not nearby");
			for (size_t size = 0; size < saved.size(); ++size)
				broken.load(std::vector<uint8_t>(saved.begin(), saved.begin() + size), week, 5000000000ull);
			check(late.getFriends().empty() && broken.getFriends().size() == 1, "not a day later; a file that got cut off does no harm");
		}
		for (uint64_t id = 10; id < 40; ++id)
			list.onNote(makeFriend(id, Activity::MENU), 5000000 + id);
		check(list.getFriends().size() == List::MAX_FRIENDS && list.getFriends().back().mNote.mId == 39, "a crowd: the last 8 are kept");
	}

	void teamReload()
	{
		using namespace n3ds;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 12, 24, 20, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_team.txt") << "date=20261224\npartner=00000000000007d0\nmeeting=930\nteams_won=3\nname=Big Tails\ngoal=0 45 30 0\ngoal=4 8 2 1\ngoal=3 9 99999999 0\n";
		const team::Data& data = team::get();
		check(data.mPartnerId == 2000 && data.mPartnerName == "Big Tails" && data.mTeamsWon == 3 && data.mLastMeeting == 930, "today's team is read back, also a name with a space");
		check(data.mGoals[0].mTarget == 100 && data.mGoals[0].mMine == 45 && data.mGoals[0].mPartners == 30 && data.mGoals[1].mDone && data.mGoals[1].mType == team::GoalType::ACTS, "... with its goals");
		{
			// Their progress comes along with their notes
			const uint16_t theirs[3] = { 80, 2, 20 };
			const uint16_t older[3] = { 10, 0, 0 };
			std::string name, text;
			check(!team::onProgress(2001, 24, theirs) && !team::onProgress(2000, 23, theirs) && !team::onProgress(2000, 0, theirs) && data.mGoals[0].mPartners == 30, "progress of somebody else or another day doesn't count");
			check(!team::takeNews(name, text) && team::onProgress(2000, 24, theirs) && data.mGoals[0].mDone && data.mGoals[0].mPartners == 80 && team::getProgress(0) == 45 && team::getDay() == 24, "45 here and 80 from the partner nearby: 100 badniks, without a meeting");
			check(team::takeNews(name, text) && name == "Big Tails" && text.find("100 badniks") != std::string::npos && !team::takeNews(name, text), "... and it gets told once: " + name + " " + text);
			check(!team::onProgress(2000, 24, older) && data.mGoals[0].mPartners == 80, "an older note changes nothing");
		}
		team::onActCompleted(challenges::ActResult());
		check(data.mGoals[1].mMine == 9 && data.mTeamsWon == 3, "a goal reached before isn't rewarded again");
	}

	void chaosChallenge()
	{
		// The Chaos Challenge: the same for everyone on a day, varied over the days, one reward a day, and the streak
		using namespace n3ds;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 12, 23, 12, 0);
		challenges::get(0xffffff);
		std::set<int> acts;
		std::set<int> modifiers[3];
		std::set<int> combinations;
		bool valid = true, noRepeats = true, superValid = true;
		int superDays = 0;
		std::set<int> superDangers;
		bool doomValid = true;
		int doomDays = 0;
		std::set<int> doomModifiers;
		bool holidaysValid = true;
		std::string holidays;
		int lastAct = -1;
		chaos::Modifier last[3] = { chaos::Modifier::_NUM, chaos::Modifier::_NUM, chaos::Modifier::_NUM };
		static const int DAYS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
		for (int month = 1; month <= 12; ++month)
		{
			for (int day = 1; day <= DAYS[month - 1]; ++day)
			{
				fake::setTime(2027, month, day, 12, 0);
				const chaos::Daily& daily = chaos::get();
				const int act = daily.mZone * 2 + daily.mAct;
				valid = valid && (daily.mIsMade || (daily.mZone <= 11 && daily.mZone != 10 && act != 0 && act != 19 && act != 23));
				noRepeats = noRepeats && (act != lastAct || daily.mIsMade);
				lastAct = daily.mIsMade ? -1 : act;		// Those are never the same
				if (daily.isHoliday())
				{
					// The holiday's own modifier and two of the usual ones, and never Super or Doom
					holidays += std::to_string(month * 100 + day) + "=" + std::to_string((int)daily.mHoliday) + " ";
					holidaysValid = holidaysValid && !daily.mIsSuper && !daily.mIsDoom && daily.mNumModifiers == 3 && daily.getXp() == chaos::HOLIDAY_REWARD_XP && chaos::getGreeting(daily.mHoliday)[0] != 0;
					holidaysValid = holidaysValid && (int)daily.mModifiers[0] == chaos::FIRST_HOLIDAY + (int)daily.mHoliday - 1 && (int)daily.mModifiers[1] < chaos::FIRST_DOOM && (int)daily.mModifiers[2] < chaos::FIRST_DOOM && daily.mModifiers[1] != daily.mModifiers[2];
					holidaysValid = holidaysValid && std::string(chaos::getName(daily.mModifiers[0])).length() > 2 && std::string(chaos::getHint(daily.mModifiers[0])).length() > 10;
					last[0] = last[1] = last[2] = chaos::Modifier::_NUM;
					continue;
				}
				if (!daily.mIsMade)
					acts.insert(act);
				if (daily.mIsDoom)
				{
					// Mecha Sonic and the twins, and four attacks
					++doomDays;
					doomValid = doomValid && !daily.mIsSuper && daily.mNumModifiers == chaos::NUM_DOOM_MODIFIERS && daily.getXp() == chaos::DOOM_REWARD_XP && !daily.mEscaping;
					doomValid = doomValid && daily.has(chaos::Modifier::MECHA_HUNT) && daily.has(chaos::Modifier::EVIL_TWINS);
					for (int k = 0; k < daily.mNumModifiers; ++k)
					{
						doomValid = doomValid && daily.mModifiers[k] >= chaos::Modifier::MECHA_HUNT && (int)daily.mModifiers[k] < chaos::FIRST_HOLIDAY && (k == 0 || (int)daily.mModifiers[k] > (int)daily.mModifiers[k - 1]);
						doomModifiers.insert((int)daily.mModifiers[k]);
					}
					last[0] = last[1] = last[2] = chaos::Modifier::_NUM;
					continue;
				}
				if (daily.mIsSuper)
				{
					// One movement, three different dangers, one madness
					++superDays;
					const int kinds[5] = { 0, 1, 1, 1, 2 };
					superValid = superValid && daily.mNumModifiers == 5 && daily.getXp() == chaos::SUPER_REWARD_XP;
					int dangers = 0;
					for (int k = 0; k < 5; ++k)
					{
						superValid = superValid && chaos::getKind(daily.mModifiers[k]) == kinds[k];
						superValid = superValid && (k == 0 || (int)daily.mModifiers[k] > (int)daily.mModifiers[k - 1]);
						if (kinds[k] == 1)
							dangers |= 1 << (int)daily.mModifiers[k];
					}
					superDangers.insert(dangers);
					last[0] = last[1] = last[2] = chaos::Modifier::_NUM;
					continue;
				}
				valid = valid && daily.mNumModifiers == 3 && !daily.has(chaos::Modifier::_NUM);
				for (int k = 0; k < 3; ++k)
				{
					valid = valid && chaos::getKind(daily.mModifiers[k]) == k;
					noRepeats = noRepeats && daily.mModifiers[k] != last[k];
					modifiers[k].insert((int)daily.mModifiers[k]);
					last[k] = daily.mModifiers[k];
				}
				combinations.insert((int)daily.mModifiers[0] * 10000 + (int)daily.mModifiers[1] * 100 + (int)daily.mModifiers[2]);
			}
		}
		check(valid, "a year of them: only acts that end with a results screen, and one modifier of each kind");
		check(noRepeats, "... never the same act or modifier two days in a row");
		printf("        %d acts, %d combinations of modifiers in a year\n", (int)acts.size(), (int)combinations.size());
		check(acts.size() == 19 && modifiers[0].size() == 9 && modifiers[1].size() == 12 && modifiers[2].size() == 10 && combinations.size() > 60, "... and all of them turn up, in many combinations");
		printf("        %d Super challenges, with %d different sets of dangers\n", superDays, (int)superDangers.size());
		check(superValid && superDays >= 28 && superDays <= 32 && superDangers.size() >= 20, "... and about every 12 days a Super challenge, with three dangers at once");

		printf("        %d Doom challenges\n", doomDays);
		check(doomValid && doomDays >= 11 && doomDays <= 13 && doomModifiers.size() == 9, "... and about once a month a Doom challenge, with its own rules only, all of which turn up");

		printf("        holidays: %s\n", holidays.c_str());
		check(holidaysValid && holidays == "101=2 214=3 328=4 329=4 623=5 1031=6 1224=1 1225=1 1231=2 ", "the holidays of 2027 have their own challenges");
		check(chaos::getHoliday(20260405) == chaos::Holiday::EASTER && chaos::getHoliday(20270328) == chaos::Holiday::EASTER && chaos::getHoliday(20280416) == chaos::Holiday::EASTER && chaos::getHoliday(20290401) == chaos::Holiday::EASTER &&
			  chaos::getHoliday(20380425) == chaos::Holiday::EASTER && chaos::getHoliday(20270327) == chaos::Holiday::NONE && chaos::getHoliday(20270330) == chaos::Holiday::NONE, "Easter is found in any year");
		{
			// A Doom day never gets lost, also over many years: it moves behind the holiday
			int counted = 0, days = 0;
			bool never = true;
			for (int year = 2026; year < 2040; ++year)
			{
				for (int month = 1; month <= 12; ++month)
				{
					for (int day = 1; day <= DAYS[month - 1]; ++day)
					{
						fake::setTime(year, month, day, 12, 0);
						const chaos::Daily& daily = chaos::get();
						++days;
						counted += daily.mIsDoom ? 1 : 0;
						never = never && !(daily.mIsDoom && daily.isHoliday());
					}
				}
			}
			printf("        %d Doom days in %d days\n", counted, days);
			check(never && counted >= days / 30 - 6 && counted <= days / 30 + 6, "... and never on a holiday, but none are lost");
		}

		// Doom practice: any act, with the same rules as a real one, and without touching the day's challenge
		{
			fake::setTime(2027, 1, 12, 12, 0);
			const chaos::Daily before = chaos::get();
			std::set<int> practiceActs, practiceModifiers;
			bool practiceValid = true;
			uint32_t random = 12345;
			for (int k = 0; k < 2000; ++k)
			{
				random = random * 1664525u + 1013904223u;
				const chaos::Daily practice = chaos::makeDoomPractice(-1, random >> 3);
				practiceActs.insert(practice.mZone * 2 + practice.mAct);
				practiceValid = practiceValid && practice.mIsPractice && practice.mIsDoom && !practice.isHoliday() && practice.mNumModifiers == chaos::NUM_DOOM_MODIFIERS && practice.has(chaos::Modifier::MECHA_HUNT) && practice.has(chaos::Modifier::EVIL_TWINS);
				for (int i = 0; i < practice.mNumModifiers; ++i)
				{
					practiceModifiers.insert((int)practice.mModifiers[i]);
					practiceValid = practiceValid && (int)practice.mModifiers[i] < chaos::FIRST_HOLIDAY;
				}
			}
			check(practiceValid && (int)practiceActs.size() == chaos::getNumActs() && practiceModifiers.size() == 9, "Doom practice: every act and every attack come up");
			uint8_t zone = 0, act = 0;
			chaos::getAct(7, zone, act);
			const chaos::Daily chosen = chaos::makeDoomPractice(7, 99);
			check(chosen.mZone == zone && chosen.mAct == act, "... or in the act that was chosen");
			check(chaos::get().mZone == before.mZone && chaos::get().mAct == before.mAct && chaos::get().mTries == before.mTries && !chaos::get().mIsPractice, "... and the day's challenge stays as it was");
		}

		// The Act Machine
		{
			std::set<std::string> names;
			std::set<int> themes;
			int made = 0;
			bool valid = true;
			uint32_t random = 777;
			for (int k = 0; k < 300; ++k)
			{
				fake::setTime(2028, 1 + (k / 28) % 12, 1 + k % 28, 12, 0);
				const chaos::Daily& daily = chaos::get();
				valid = valid && (!daily.mIsMade || (!daily.mIsDoom && !daily.isHoliday()));
				made += daily.mIsMade ? 1 : 0;
				random = random * 1664525u + 1013904223u;
				const chaos::Daily practice = chaos::makeMadePractice(-1, random >> 3);
				uint8_t zone = 0, act = 0;
				madeact::getTheme(practice.mTheme, zone, act);
				themes.insert(practice.mTheme);
				names.insert(madeact::makeName(practice.mTheme, practice.mSeed));
				valid = valid && practice.mIsMade && practice.mIsPractice && practice.mNumModifiers == 0 && practice.mZone == zone && practice.mAct == act;
			}
			printf("        %d made-up acts in 300 days, like \"%s\"\n", made, names.begin()->c_str());
			check(valid && made > 60 && made < 140 && (int)themes.size() == madeact::getNumThemes() && names.size() > 60, "made-up acts: about every third day, from all of their zones, never on holidays or Doom days");
			bool hasCodes = true;		// The name in a note to friends
			for (int theme = 0; theme < madeact::getNumThemes(); ++theme)
			{
				uint8_t zone = 0, act = 0;
				madeact::getTheme(theme, zone, act);
				for (uint32_t seed = 0; seed < 100; ++seed)
				{
					const std::string name = madeact::makeName(theme, seed);
					const uint8_t code = madeact::getNameCode(zone, name);
					std::string shown = madeact::getNameFromCode(zone, code);
					for (char& c : shown)
						c = (char)toupper(c);
					hasCodes = hasCodes && code >= 0x80 && shown == name;
				}
				hasCodes = hasCodes && madeact::getNameCode(zone, "GREEN HILL") == 0 && madeact::getNameFromCode(zone, 0xc1).empty() && madeact::getNameFromCode(zone, 1).empty();
			}
			check(madeact::getNameFromCode(11, madeact::getNameCode(11, "NOWHERE")) == "Nowhere" && madeact::getNameFromCode(11, madeact::CODE_ESCAPE_ZONE) == "the Escape Zone", "prisons and vaults have names, too");
			check(hasCodes && madeact::getNameFromCode(99, 0x80).empty(), "... whose names fit into a note to friends");
			check(chaos::makeMadePractice(4, 5).mTheme == 4 && !madeact::build(0, 1, nullptr, 0).isValid(), "... from the zone that was chosen, and none without a ROM");
		}

		// The maps of the Escape Zone
		{
			using namespace escapemaps;
			std::set<int> rooms, themes;
			bool good = true, sorted = true, placed = true, same = true;
			size_t fewest = 100000;
			for (int theme = 0; theme < NUM_THEMES; ++theme)
			{
				std::set<std::vector<int>> different;
				for (uint32_t seed = 0; seed < 600; ++seed)
				{
					const Map map = build(theme, seed * 7919u);
					different.insert(map.mRooms);
					rooms.insert(map.mRooms.begin(), map.mRooms.end());
					const auto getPiece = [&map](int x, int y)  { return map.mPieces[(size_t)(y / 128 * map.mColumns + x / 128)]; };
					good = good && map.mColumns >= 115 && map.mColumns <= 147 && (int)map.mPieces.size() == map.mColumns * NUM_ROWS && map.mGateX < (map.mColumns - 4) * 128 && map.mLastStretchX > map.mMeltdownX && map.mMeltdownX >= 55 * 128 && getLayoutSize(map.mPieces, map.mColumns) <= MAX_LAYOUT_SIZE;
					good = good && getPiece(64, 19 * 128) == 0x02 && getPiece(64, 18 * 128) == 0x00;		// Where the character starts
					for (const uint8_t piece : map.mPieces)
						good = good && piece < 0xe5;
					for (int row = 0; row < 3; ++row)
						good = good && getPiece(map.mGateX, row * 128) == 0x00;								// The open sky
					for (size_t k = 0; k < map.mObjects.size(); ++k)
					{
						const Object& object = map.mObjects[k];
						sorted = sorted && (k == 0 || map.mObjects[k - 1].mX <= object.mX);
						placed = placed && object.mX > 400 && object.mX < map.mGateX && object.mY > 0 && object.mY < NUM_ROWS * 128 && getPiece(object.mX, object.mY) != 0x01;
					}
					for (size_t k = 0; k < map.mRings.size(); ++k)
					{
						sorted = sorted && (k == 0 || map.mRings[k - 1].mX <= map.mRings[k].mX);
						placed = placed && map.mRings[k].mY > 0 && getPiece(map.mRings[k].mX, map.mRings[k].mY) != 0x01;
					}
					if (seed < 20)
						same = same && build(theme, seed * 7919u).mPieces == map.mPieces;
				}
				fewest = std::min(fewest, different.size());
			}
			check(good && sorted && placed && same, "Escape Zone: complete maps with a way in and out, with everything where it can be reached, and the same ones for the same day");
			check((int)rooms.size() == NUM_ROOMS && fewest > 400, "... with all of the rooms, in ever different orders");
			bool changes = true;
			for (uint32_t month = 1; month <= 12; ++month)
			{
				themes.insert(getThemeOfDay(20270000 + month * 100 + 5));
				changes = changes && getThemeOfDay(20270000 + month * 100 + 5) != getThemeOfDay((month < 12) ? (20270000 + (month + 1) * 100 + 9) : 20280109);
			}
			check(changes && (int)themes.size() == NUM_THEMES, "... and another one of the five looks each month");
		}

		// The reward of a Doom challenge only comes after the escape
		fake::setTime(2027, 1, 27, 23, 58);
		{
			const chaos::Daily doom = chaos::get();
			const uint32_t xpBefore = challenges::get().mXp;
			const uint32_t vouchersBefore = journal::get().mVouchers;
			check(doom.mIsDoom && !doom.mEscaping, "2027-01-27 is a Doom day");
			chaos::reachEscape(doom.mDate);
			check(chaos::get().mEscaping && !chaos::get().mBeaten && challenges::get().mXp == xpBefore, "the act is beaten: on to the escape, and no reward yet");
			filewriter::waitUntilDone();
			std::ifstream file("sdmc:/3ds/sonic3air/savedata/3ds_chaos.txt");
			const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			check(content.find("escaping=1") != std::string::npos, "... which is saved");
			fake::setTime(2027, 1, 28, 0, 3);
			check(!chaos::get().mIsDoom && !chaos::get().mEscaping, "the next day is a usual one");
			check(chaos::beat(doom.mDate) && challenges::get().mXp == xpBefore + chaos::DOOM_REWARD_XP && journal::get().mVouchers >= vouchersBefore + chaos::DOOM_REWARD_VOUCHERS, "escaped after midnight: 666 XP and six vouchers all the same");
			check(chaos::get().mSuperEmeralds == 1 && chaos::get().mEmeralds == 0, "... and a Super Emerald, but no Chaos Emerald");
			filewriter::waitUntilDone();
			std::ifstream after("sdmc:/3ds/sonic3air/savedata/3ds_chaos.txt");
			const std::string saved((std::istreambuf_iterator<char>(after)), std::istreambuf_iterator<char>());
			check(saved.find("super_emeralds=1\n") != std::string::npos && saved.find("\nemeralds=0\n") != std::string::npos, "... which are saved");
			check(chaos::takeSuperEmerald() && chaos::get().mSuperEmeralds == 0 && !chaos::takeSuperEmerald(), "... it can be put into a save, once");
		}

		// Beating a Super challenge brings more
		for (int day = 1; day <= 24; ++day)
		{
			fake::setTime(2028, 1, day, 12, 0);
			if (!chaos::get().mIsSuper)
				continue;
			const uint32_t xpBefore = challenges::get().mXp;
			const uint32_t vouchersBefore = journal::get().mVouchers;
			check(chaos::beat(chaos::get().mDate) && challenges::get().mXp == xpBefore + chaos::SUPER_REWARD_XP && journal::get().mVouchers >= vouchersBefore + chaos::SUPER_REWARD_VOUCHERS, "a Super challenge brings 400 XP and three vouchers");
			break;
		}

		fake::setTime(2026, 12, 24, 23, 50);
		{
			// The calendar
			const uint32_t day = chaos::get().mDate;
			check(chaos::getWeekday(20261228) == 0 && chaos::getWeekday(20270101) == 4 && chaos::getWeekday(20280229) == 1, "the calendar knows the days of the week");
			check(chaos::addDays(20261231, 1) == 20270101 && chaos::addDays(20280228, 1) == 20280229 && chaos::addDays(20270228, 1) == 20270301 && chaos::addDays(20270301, -1) == 20270228 && chaos::addDays(day, 400) > day &&
				  chaos::getDaysBetween(day, chaos::addDays(day, 400)) == 400 && chaos::addDays(chaos::addDays(day, 400), -400) == day, "... and gets from one day to another, over the years");
			const chaos::Daily next = chaos::getForDate(chaos::addDays(day, 1));
			check(chaos::get().mDate == day && next.mDate == chaos::addDays(day, 1) && !next.mBeaten && next.mTries == 0, "looking ahead doesn't change today's challenge");
			check(chaos::getForDate(20261225).mHoliday == chaos::Holiday::CHRISTMAS, "Christmas is in the calendar");
			check(!chaos::wasBeaten(19990101), "nobody has beaten anything in 1999");
		}
		const chaos::Daily first = chaos::get();
		check(first.mZone < 12 && first.mTries == 0 && !first.mBeaten, "a new one today, not tried yet");
		chaos::addTry();
		chaos::addTry();
		const uint32_t xp = challenges::get().mXp;
		const uint32_t vouchers = journal::get().mVouchers;
		const auto boxes = journal::get().mBonusBoxes;
		check(chaos::get().mTries == 2 && chaos::beat(first.mDate) && chaos::get().mBeaten, "beaten at the second try");
		check(first.mHoliday == chaos::Holiday::CHRISTMAS && challenges::get().mXp == xp + 500 && journal::get().mVouchers >= vouchers + 5, "... at Christmas, with 500 XP and five vouchers");
		check(journal::get().mBonusBoxes > boxes, "... and a bonus box");
		check(!chaos::beat(first.mDate) && challenges::get().mXp == xp + first.getXp(), "... only once a day");

		fake::setTime(2026, 12, 25, 0, 5);
		const chaos::Daily second = chaos::get();
		check(!second.mBeaten && second.mTries == 0 && second.mStreak == 1, "the next day it's a new one, and the streak goes on");
		fake::setTime(2026, 12, 26, 0, 5);
		check(chaos::beat(second.mDate) && chaos::get().mStreak == 2 && !chaos::get().mBeaten, "started before midnight, beaten after it: counts for the day before, today's is still open");
		fake::setTime(2026, 12, 28, 9, 0);
		check(chaos::beat(chaos::get().mDate) && chaos::get().mStreak == 1 && chaos::get().mTotalBeaten == 5, "after a day left out, the streak starts over; the total goes on");
		check(chaos::get().mEmeralds == 3 && chaos::get().mSuperEmeralds == 0 && !chaos::takeEmeraldSet(), "Super and Doom challenges bring no Chaos Emeralds, all others one each; three can't be put into a save");
		check(chaos::wasBeaten(20261224) && chaos::wasBeaten(20261225) && !chaos::wasBeaten(20261226) && !chaos::wasBeaten(20261227) && chaos::getForDate(20261225).mBeaten && chaos::getForDate(20261228).mBeaten, "the calendar shows which days were beaten");
		filewriter::waitUntilDone();
	}

	void chaosReload()
	{
		using namespace n3ds;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 12, 24, 20, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_chaos.txt") << "date=20261224\ntries=7\nbeaten=1\ntotal=12\nstreak=3\nlast_beaten=20261224\nsuper_emeralds=2\n";
		const chaos::Daily& daily = chaos::get();
		check(daily.mTries == 7 && daily.mBeaten && daily.mTotalBeaten == 12 && daily.mStreak == 3, "today's is still beaten after a restart");
		check(!chaos::beat(20261224), "... and can't be won again");
		check(chaos::wasBeaten(20261224) && chaos::wasBeaten(20261222) && !chaos::wasBeaten(20261221), "from before the calendar: the days of the current streak are marked");
		check(daily.mEmeralds == 12, "wins from before there were emeralds count for them too");
		check(daily.mSuperEmeralds == 2, "Super Emeralds are still there after a restart");
		check(chaos::takeEmeraldSet() && daily.mEmeralds == 5 && !chaos::takeEmeraldSet(), "seven of them can be put into a save, once");

		// In the middle of a Doom challenge
		fake::setTime(2026, 12, 26, 20, 0);
		check(chaos::get().mIsDoom && !chaos::get().mEscaping, "the first Doom day is 2026-12-26");
	}

	void challengeSwap()
	{
		// Swapping a challenge (bought in the 3DS menu): another kind, the same slot, not one of today's; counted and kept
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");
		fake::setTime(2026, 3, 14, 12, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20250101\nxp=2300\nbeaten=60\nperfect_days=12\nzones=16777215\n";
		setAvailableMovesProvider(&onlySpindash);
		const Data& data = get(0xffffff);
		check(data.mCount == 5 && data.mSwaps == 0, "five challenges at a high medal level, none swapped yet");
		bool allDifferent = true, allSwapped = true;
		for (int round = 0; round < 40; ++round)
		{
			const int index = round % data.mCount;
			const Challenge before = data.mChallenges[index];
			allSwapped = allSwapped && swapChallenge(index);
			const Challenge& after = data.mChallenges[index];
			if (after.mType == before.mType)
				allDifferent = false;
			for (int other = 0; other < data.mCount; ++other)
			{
				const Challenge& c = data.mChallenges[other];
				if (other != index && c.mType == after.mType && c.mZone == after.mZone && c.mAct == after.mAct && c.mTarget == after.mTarget)
					allDifferent = false;
			}
			if (index != 4 && after.mType == Type::SHADOW_RUN && after.mTarget == 1)
				allDifferent = false;		// The deadly shadow is only for Robotnik's Special
		}
		check(allSwapped && allDifferent, "40 swaps: each one another kind of challenge, never a copy of one of the others");
		check(data.mSwaps == 40, "the swaps are counted");

		// A beaten one can't be swapped (it would sell XP)
		ActResult result;
		result.mZone = 0;
		fake::setTime(2026, 3, 14, 12, 5);
		{
			// Beat the easy one by making it "finish Angel Island" and finishing it there
			Data& writable = const_cast<Data&>(data);
			writable.mChallenges[0].mType = Type::FINISH_ZONE;
			writable.mChallenges[0].mZone = 0;
			onActCompleted(result);
		}
		check(data.mChallenges[0].mDone && !swapChallenge(0), "a beaten challenge can't be swapped");
		check(!swapChallenge(-1) && !swapChallenge(5), "no swapping slots that aren't there");
		save();
		n3ds::filewriter::waitUntilDone();
		std::ifstream file("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt");
		std::stringstream text;
		text << file.rdbuf();
		check(text.str().find("swaps=40") != std::string::npos, "the swap count is saved");

		// The next day: new challenges, the count starts over
		fake::setTime(2026, 3, 15, 9, 0);
		check(get(0xffffff).mSwaps == 0, "a new day starts with no swaps");
	}

	void challengesSlots()
	{
		using namespace n3ds::challenges;
		FTX::FileSystem->createDirectory(L"sdmc:/3ds/sonic3air/savedata");

		// Yesterday's challenges at medal level 20: today has all five
		fake::setTime(2026, 11, 23, 18, 0);
		std::ofstream("sdmc:/3ds/sonic3air/savedata/3ds_challenges.txt") << "date=20261122\nxp=2300\nbeaten=60\nperfect_days=12\nzones=4095\n"
			"challenge=0 1 0 50 50 1\nchallenge=4 0 0 150 0 0\nchallenge=6 1 0 0 0 0\nchallenge=3 0 0 250 0 0\n";
		const Data& data = get(4095);
		std::string list;
		for (int k = 0; k < data.mCount; ++k)
			list += ((k > 0) ? " / " : "") + describe(data.mChallenges[k]);
		check(data.mDate == 20261123 && data.mCount == 5, "at medal level 20, five challenges a day: " + list);
		check(getXpFor(3) == 40 && getXpFor(4) == 50 && std::string(getSlotName(4)) == "Robotnik's Special", "expert 40 XP, Robotnik's Special 50 XP");
	}

	void postcardsAll()
	{
		// Loads of cards: every zone first, then the rest, and never more than there are pictures
		fake::setTime(2026, 11, 21, 21, 0);
		writeJournal("started=20250101\nlast_day=20261121\ndays_played=420\nstamps=0\ncards_completed=80\npostcard=zone05_act2b 20250108\npostcard=funny_decoys 20250115\n");
		const n3ds::journal::Data& journal = n3ds::journal::get();
		check(n3ds::journal::getNumPossiblePostcards() == 71 && n3ds::journal::getNumFunnyPostcards() == 21, "71 postcards to collect: 50 zone pictures and 21 funny ones");
		check((int)journal.mPostcards.size() == 71, "80 cards: all 71 postcards, no more (" + std::to_string(journal.mPostcards.size()) + ")");
		check(journal.mPostcards[0].getSpriteName() == "zone05_act2b" && journal.mPostcards[0].mDate == 20250108, "a saved postcard is read back (IceCap Act 2, 8 Jan 2025)");
		check(journal.mPostcards[1].getSpriteName() == "funny_decoys" && journal.mPostcards[1].mDate == 20250115, "... and a funny one (decoys, 15 Jan 2025)");
		std::vector<int> zoneOrder;
		for (const n3ds::journal::Postcard& postcard : journal.mPostcards)
			if (postcard.mFunny < 0)
				zoneOrder.push_back(postcard.mZone);
		bool firstAllZones = (zoneOrder.size() >= 14);
		for (int zone = 1; zone <= 14 && firstAllZones; ++zone)
			firstAllZones = (std::find(zoneOrder.begin(), zoneOrder.begin() + 14, zone) != zoneOrder.begin() + 14);
		check(firstAllZones, "the first 14 zone postcards are one from each zone");
		bool unique = true;
		for (size_t i = 0; i < journal.mPostcards.size(); ++i)
			for (size_t k = 0; k < i; ++k)
				unique = unique && (journal.mPostcards[i].getSpriteName() != journal.mPostcards[k].getSpriteName());
		check(unique, "no postcard twice");

		frames(60);
		shot("badges_60_cards_24h");
	}
}

// Mods over Wi-Fi: the real little web server on this PC, a mod uploaded with curl like a browser does
void modServer()
{
	using namespace n3ds;
	const auto run = [](const std::string& command) -> std::string
	{
		std::string output;
		if (FILE* pipe = popen(command.c_str(), "r"))
		{
			char buffer[4096];
			size_t count;
			while ((count = fread(buffer, 1, sizeof(buffer), pipe)) > 0)
				output.append(buffer, count);
			pclose(pipe);
		}
		return output;
	};
	const auto exists = [](const std::string& path) { struct stat info; return stat(path.c_str(), &info) == 0; };

	// The checks for what's in a zip
	{
		std::vector<std::string> roots;
		std::string error;
		check(modserver::findModRoots({ "mod.json", "sprites/a.png", "extra/mod.json" }, roots, error) && roots.size() == 1 && roots[0].empty(), "mod.json at the top: the zip is the mod");
		bool found = modserver::findModRoots({ "Cool Mod/", "Cool Mod/mod.json", "Cool Mod/sprites/a.png", "__MACOSX/Cool Mod/mod.json" }, roots, error);
		check(found && roots.size() == 1 && roots[0] == "Cool Mod/", "mod.json in an extra folder: that folder is the mod");
		found = modserver::findModRoots({ "Pack/readme.txt", "Pack/B/mod.json", "Pack/A/mod.json", "Pack/A/old/mod.json", "C/mod.json" }, roots, error);
		check(found && roots.size() == 3 && roots[0] == "C/" && roots[1] == "Pack/A/" && roots[2] == "Pack/B/", "several mods in one zip are all found, and one inside another belongs to that one");
		found = modserver::findModRoots({ "readme.txt" }, roots, error);
		check(!found, "no mod.json: refused (" + error + ")");
		check(!modserver::isSafeZipPath("../evil.txt") && !modserver::isSafeZipPath("a/../../b") && !modserver::isSafeZipPath("/abs") &&
			  !modserver::isSafeZipPath("sdmc:/x") && modserver::isSafeZipPath("a/b..c/d.png"), "unsafe paths in zips are refused");
		check(modserver::cleanFolderName("My Mod: v2?") == "My Mod_ v2_" && modserver::cleanFolderName(" .. ") == "mod", "folder names are cleaned up");
		{
			const std::vector<modserver::Photo> photos = modserver::sortPhotos({ ".", "..", "notes.txt", "s3air_2026-12-30_04-26.png", "s3air_2026-12-30_04-26_2.png", "s3air_2026-12-30_04-26_10.png", "s3air_2026-12-30_04-26_2_both.png",
																				 "s3air_2027-01-01_00-00.png", "s3air_2027-01-01_00-00_both.png", "s3air_2025-06-01_12-00_both.png", "s3air_../../../../x.png", "s3air_2026-12-30_04-26<b>.png" });
			check(photos.size() == 4 && photos[0].mName == "s3air_2027-01-01_00-00.png" && photos[0].mBoth == "s3air_2027-01-01_00-00_both.png" && photos[1].mName == "s3air_2026-12-30_04-26_10.png" && photos[1].mBoth.empty() &&
				  photos[2].mBoth == "s3air_2026-12-30_04-26_2_both.png" && photos[3].mName == "s3air_2026-12-30_04-26.png", "photos for the phone: newest first, and nothing but photos");
		}
		check(modserver::cleanFilePath("Extra MMM\\I\xef""LL CRUSH YOU!!!.jpeg") == "Extra MMM/I_LL CRUSH YOU!!!.jpeg" && modserver::cleanFilePath("a /b./c?.png") == "a_/b_/c_.png" &&
			  modserver::cleanFilePath("Pok\xc3\xa9/mod.json") == "Pok\xc3\xa9/mod.json" && modserver::cleanFilePath("a/../b/") == "a/../b/", "file names the SD card can't have are cleaned up");
	}

	// A QR code for the address is made on the 3DS
	{
		const qrcode::Code code = qrcode::encode("http://192.168.178.200:8080/");
		check(code.mSize == 29, "QR code for the address: " + std::to_string(code.mSize) + " modules (version 3)");
		std::ofstream out(gOut + "/../qr_test.txt");
		out << "http://192.168.178.200:8080/\n";
		for (int y = 0; y < code.mSize; ++y)
		{
			for (int x = 0; x < code.mSize; ++x)
				out << (code.get(x, y) ? '#' : '.');
			out << "\n";
		}
	}

	// Several mods in one archive, but only one of them is wanted
	{
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		run("mkdir -p 'pack_src/All/One' 'pack_src/All/Not One' && printf '{\\\"Metadata\\\":{\\\"Name\\\":\\\"The One\\\"}}' > 'pack_src/All/One/mod.json' && cp 'pack_src/All/One/mod.json' 'pack_src/All/Not One/mod.json'");
		run("cd pack_src && python3 -m zipfile -c ../several.zip All");
		const std::string target = "sdmc:/3ds/sonic3air/modsone/";
		const modserver::InstallResult one = modserver::installZip("several.zip", "several.zip", target, "sdmc:/3ds/sonic3air/one_install/", nullptr, "One");
		struct stat info;
		check(one.mSuccess && one.mFolder == "One" && one.mFolders.size() == 1 && stat((target + "One/mod.json").c_str(), &info) == 0 && stat((target + "Not One").c_str(), &info) != 0, "only one mod out of an archive with several: " + one.mMessage);
		const modserver::InstallResult none = modserver::installZip("several.zip", "several.zip", target, "sdmc:/3ds/sonic3air/one_install/", nullptr, "Another");
		check(!none.mSuccess, "or none if it isn't in there: " + none.mMessage);
	}

	// A .7z made right here (with the 7z tool, if it's there), and a file that's no archive at all
	if (run("command -v 7z").find("7z") != std::string::npos)
	{
		mkdir("sdmc:/3ds", 0777);
		mkdir("sdmc:/3ds/sonic3air", 0777);
		const std::string folder = "sevenzip_src/Seven Mod/";
		run("mkdir -p '" + folder + "sprites' && printf '{\\\"Metadata\\\":{\\\"Name\\\":\\\"Seven Mod\\\"}}' > '" + folder + "mod.json' && head -c 70000 /dev/urandom > '" + folder + "sprites/big.bin'");
		run("cd sevenzip_src && 7z a -bd -y ../seven.7z 'Seven Mod' >/dev/null");
		const modserver::InstallResult result = modserver::installZip("seven.7z", "seven.7z", "sdmc:/3ds/sonic3air/mods7z/", "sdmc:/3ds/sonic3air/seven_install/", nullptr);
		check(result.mSuccess && result.mFolder == "Seven Mod" && exists("sdmc:/3ds/sonic3air/mods7z/Seven Mod/sprites/big.bin"), "a .7z mod unpacks: " + result.mMessage);
		run("mkdir -p 'many_src/Pack/One/a' many_src/Pack/Two many_src/Pack/Sub/one && for m in One Two Sub/one; do printf '{\\\"Metadata\\\":{\\\"Name\\\":\\\"Mod %s\\\"}}' $m > many_src/Pack/$m/mod.json; done && echo hi > many_src/Pack/One/a/b.txt && echo hi > many_src/Pack/readme.txt && cd many_src && 7z a -bd -y -tzip ../many.zip Pack >/dev/null");
		for (int k = 0; k < 2; ++k)
		{
			const modserver::InstallResult many = modserver::installZip("many.zip", "many.zip", "sdmc:/3ds/sonic3air/mods7z/", "sdmc:/3ds/sonic3air/seven_install/", nullptr);
			check(many.mSuccess && many.mFolder.empty() && many.mFolders.size() == 3 && many.mWarnings.empty() && exists("sdmc:/3ds/sonic3air/mods7z/One/a/b.txt") && exists("sdmc:/3ds/sonic3air/mods7z/Two/mod.json") &&
				  exists("sdmc:/3ds/sonic3air/mods7z/one (2)/mod.json") && !exists("sdmc:/3ds/sonic3air/seven_install") && !exists("sdmc:/3ds/sonic3air/seven_install_replaced"), "three mods in one .zip" + std::string((k == 1) ? ", once more over the old ones: " : ": ") + many.mMessage);
		}
		run("mkdir -p pack_src/Amy pack_src/Framework && printf '{\\\"Metadata\\\":{\\\"Name\\\":\\\"Amy\\\",\\\"UniqueID\\\":\\\"amy\\\"},\\\"OtherMods\\\":{\\\"frame-work\\\":{\\\"IsRequired\\\":\\\"1\\\"}}}' > pack_src/Amy/mod.json && printf '{\\\"Metadata\\\":{\\\"Name\\\":\\\"Framework\\\",\\\"UniqueID\\\":\\\"frame-work\\\"}}' > pack_src/Framework/mod.json && cd pack_src && 7z a -bd -y -tzip ../pack.zip . >/dev/null");
		const modserver::InstallResult pack = modserver::installZip("pack.zip", "pack.zip", "sdmc:/3ds/sonic3air/mods7z/", "sdmc:/3ds/sonic3air/seven_install/", nullptr);
		check(pack.mSuccess && pack.mTurnOnAll && pack.mFolders.size() == 2 && pack.mFolders[0] == "Framework" && pack.mFolders[1] == "Amy", "mods that need each other get turned on, the needed one first: " + pack.mMessage);
		run("head -c 1000 /dev/urandom > notanarchive.zip");
		const modserver::InstallResult bad = modserver::installZip("notanarchive.zip", "notanarchive.zip", "sdmc:/3ds/sonic3air/mods7z/", "sdmc:/3ds/sonic3air/seven_install/", nullptr);
		check(!bad.mSuccess && bad.mMessage.find(".rar or .7z") != std::string::npos, "a file that's no archive: " + bad.mMessage);
	}

	// The server
	mkdir("sdmc:/3ds", 0777);
	const std::string modsDir = "sdmc:/3ds/sonic3air/savedata/mods/";
	const std::string workDir = "sdmc:/3ds/sonic3air/savedata/";
	modserver::setInstalledModsJson("[{\"name\":\"Old Mod\",\"folder\":\"Old Mod\",\"active\":true}]");
	check(modserver::start(modsDir, workDir, inet_addr("127.0.0.1")), "the server starts");
	const modserver::Status ready = modserver::getStatus();
	check(ready.mState == modserver::Status::State::READY, "... and waits for an upload at " + ready.mAddress);
	const std::string base = ready.mAddress;

	const std::string page = run("curl -s " + base);
	check(page.find("<title>Sonic 3 A.I.R. 3DS - Mods</title>") != std::string::npos && page.find("/upload") != std::string::npos, "the page is served");
	check(run("curl -s " + base + "mods").find("Old Mod") != std::string::npos, "the list of mods is served");
	check(run("curl -s -o /dev/null -w '%{http_code}' " + base + "nothing") == "404", "unknown addresses: 404");

	// A mod in an extra folder, with a shader and a big image, as most downloads are
	run("python3 -c \"import zipfile, struct; z = zipfile.ZipFile('upload_test.zip', 'w', zipfile.ZIP_DEFLATED); "
		"z.writestr('Super Mod/mod.json', '{\\\"Metadata\\\": {\\\"Name\\\": \\\"Super Test Mod\\\", \\\"Author\\\": \\\"Me\\\"}}'); "
		"z.writestr('Super Mod/sprites/big.png', b'\\x89PNG\\r\\n\\x1a\\n' + b'\\0\\0\\0\\x0dIHDR' + struct.pack('>II', 2048, 512) + bytes(200)); "
		"z.writestr('Super Mod/shaders/glow.glsl', 'void main() {}'); "
		"z.writestr('Super Mod/data/' + 'x' * 10 + '.bin', bytes(300000)); z.close()\"");
	const std::string uploadAnswer = run("curl -s -X POST --data-binary @upload_test.zip -H 'X-File-Name: Super%20Mod%20v1.zip' " + base + "upload");
	check(uploadAnswer.find("\"installs\":0") != std::string::npos, "upload accepted (" + uploadAnswer + ")");

	modserver::Status status;
	std::string installed;
	for (int k = 0; k < 400; ++k)
	{
		n3ds::filewriter::update();
		status = modserver::getStatus();
		if (status.mInstalls > 0)
			break;
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	check(status.mInstalls == 1 && status.mLastSuccess, "unpacked: " + status.mLastMessage);
	const bool told = modserver::takeInstalledMod(installed);
	check(told && installed == "Super Mod", "the game gets told the new mod's folder ('" + installed + "')");
	check(exists(modsDir + "Super Mod/mod.json") && exists(modsDir + "Super Mod/sprites/big.png") && exists(modsDir + "Super Mod/data/xxxxxxxxxx.bin"),
		  "its files are in the mods folder, without the extra folder");
	check(!exists(workDir + "wifi_upload.bin") && !exists(workDir + "wifi_install"), "nothing left over");
	check(status.mLastWarnings.size() == 2, "warnings for the shader and the big image (" + std::to_string(status.mLastWarnings.size()) + ")");
	check(status.mLastMessage.find("Super Test Mod") != std::string::npos, "the message names the mod by its name in mod.json");
	const std::string statusJson = run("curl -s " + base + "status");
	check(statusJson.find("\"installs\":1") != std::string::npos && statusJson.find("\"success\":true") != std::string::npos, "the page sees it too");

	// Again: an update replaces it
	run("python3 -c \"import zipfile; z = zipfile.ZipFile('upload_test2.zip', 'w'); z.writestr('mod.json', '{}'); z.writestr('new.txt', 'new'); z.close()\"");
	run("curl -s -X POST --data-binary @upload_test2.zip -H 'X-File-Name: Super%20Mod.zip' " + base + "upload");
	for (int k = 0; k < 400 && modserver::getStatus().mInstalls < 2; ++k)
	{
		n3ds::filewriter::update();
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	status = modserver::getStatus();
	check(status.mInstalls == 2 && exists(modsDir + "Super Mod/new.txt") && !exists(modsDir + "Super Mod/sprites"), "uploading it again replaces the old version (" + status.mLastMessage + ")");
	check(!exists(workDir + "wifi_install_replaced") && !exists(workDir + "wifi_install"), "... and the old version that was moved aside is gone");

	// Not a mod
	run("python3 -c \"import zipfile; z = zipfile.ZipFile('upload_test3.zip', 'w'); z.writestr('readme.txt', 'hi'); z.close()\"");
	run("curl -s -X POST --data-binary @upload_test3.zip -H 'X-File-Name: notamod.zip' " + base + "upload");
	for (int k = 0; k < 400; ++k)
	{
		n3ds::filewriter::update();
		status = modserver::getStatus();
		if (status.mState == modserver::Status::State::READY && !status.mLastSuccess)
			break;
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	check(!status.mLastSuccess && status.mLastMessage.find("No mod.json") != std::string::npos, "a zip without a mod: refused (" + status.mLastMessage + ")");
	run("printf 'OggS1234' > song.ogg");
	run("curl -s -X POST --data-binary @song.ogg -H 'X-File-Name: song.ogg' " + base + "upload");
	for (int k = 0; k < 100 && !exists("sdmc:/3ds/sonic3air/music/menu.ogg"); ++k)
		usleep(50000);
	check(exists("sdmc:/3ds/sonic3air/music/menu.ogg"), "a song for the mod browser: " + modserver::getStatus().mLastMessage);
	check(run("curl -s -X POST --data-binary @upload_test3.zip -H 'X-File-Name: picture.png' " + base + "upload").find("Only .zip") != std::string::npos, "only .zip files");

	modserver::stop();
	check(!modserver::isRunning() && run("curl -s -m 2 " + base) .empty(), "stopped: the page is gone");
}

// The GameBanana mod browser: GameBanana's real answers (saved in "fixtures"), and with N3DS_TEST_ONLINE=1 the real thing
void gameBanana()
{
	using namespace n3ds;
	const std::string fixtures = std::string(HOSTTEST_DIR) + "/fixtures/";
	const auto readFile = [](const std::string& path)
	{
		std::ifstream in(path, std::ios::binary);
		return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	};
	const auto exists = [](const std::string& path) { struct stat info; return stat(path.c_str(), &info) == 0; };

	// Addresses
	check(gamebanana::getListUrl(gamebanana::Listing::POPULAR, "", 2) == "https://gamebanana.com/apiv11/Mod/Index?_nPage=2&_nPerpage=15&_aFilters%5BGeneric_Game%5D=6878&_sSort=Generic_MostDownloaded",
		  "list address: " + gamebanana::getListUrl(gamebanana::Listing::POPULAR, "", 2));
	const std::string searchUrl = gamebanana::getListUrl(gamebanana::Listing::SEARCH, "super sonic & tails", 1);
	check(searchUrl.find("_sSearchString=super%20sonic%20%26%20tails&") != std::string::npos, "search address with the words encoded: " + searchUrl);

	const std::string recommendedUrl = gamebanana::getListUrl(gamebanana::Listing::RECOMMENDED, "", 1);
	check(recommendedUrl.find("https://gamebanana.com/apiv11/Mod/Multi?_csvRowIds=650382,500302,") == 0 && recommendedUrl.find(",356612&_csvProperties=_idRow,") != std::string::npos, "recommended mods, all with one request: " + recommendedUrl);

	// Mods that aren't on GameBanana
	{
		const std::string button = "<a class=\"input popsok\" aria-label=\"Download file\" href=\"";
		const std::string link = "https://download941.mediafire.com/i4491m-_x/rpi9ewrethooyj9/Extra+Slot+Cosmo.zip";
		check(elsewhere::findDownloadLink("<a href=\"https://downloads.example.com/a.zip\"><a href=\"https://download1.mediafire.com.example.com/a.zip\"><a href=\"https://download.example.com/x.mediafire.com/a\">" + button + link + "\" id=\"downloadButton\">") == link,
			  "MediaFire: the address behind the button, and not the advertising");
		check(elsewhere::findDownloadLink("<html>Invalid or Deleted File.</html>").empty() && elsewhere::findDownloadLink(button + link).empty() && elsewhere::findDownloadLink("").empty(), "MediaFire: no button, no address");

		const elsewhere::Mod* cosmo = elsewhere::find(elsewhere::EXTRA_SLOT_COSMO);
		const elsewhere::Mod* framework = elsewhere::find(elsewhere::EXTRA_SLOTS_UNLIMITED);
		check(nullptr != cosmo && nullptr != framework && cosmo->mNeeds == framework->mId && nullptr == elsewhere::find(650382) && nullptr == elsewhere::find(0), "Cosmo needs the framework");
		const gamebanana::ModDetails details = elsewhere::getDetails(*cosmo);
		check(details.mFiles.size() == 1 && details.mFiles[0].mSize == 943751 && details.mRequirements.size() == 1 && details.mRequirements[0].mModId == framework->mId && gamebanana::getFileProblem(details.mFiles[0]) == nullptr,
			  "its details: " + details.mName + " by " + details.mAuthor + " from " + details.mSite);
		check(elsewhere::search("cosmo").size() == 1 && elsewhere::search("Extra SLOT").size() == 2 && elsewhere::search("zerograndark cosmo").size() == 1 && elsewhere::search("amy").empty() && elsewhere::search(" ").empty(), "found by name and author");
		check(elsewhere::findNeeded("ESU Framekwork", "") == framework->mId && elsewhere::findNeeded("Extra Character Slots - Unlimited", "") == framework->mId && elsewhere::findNeeded("Resume", "") == 0 && elsewhere::findNeeded("Extra Slot Characters", "") == 0,
			  "what others mean by \"ESU\"");
		check(elsewhere::readUniqueId("{ \"Metadata\": { \"UniqueID\": \"es-cosmo\" } }") == "es-cosmo" && elsewhere::readUniqueId("{ \"UniqueID\": 5 }").empty() && elsewhere::readUniqueId("").empty() && elsewhere::findByUniqueId("es-cosmo") == cosmo, "known by its own ID");

		// Only exactly the file that was tried out
		const auto writeFile = [](const std::string& path, const std::string& content) { std::ofstream(path, std::ios::binary) << content; };
		elsewhere::Mod mod = *cosmo;
		mod.mSize = 3;
		mod.mHash = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";		// The example from the standard, "abc"
		writeFile("elsewhere.bin", "abc");
		const bool same = elsewhere::checkFile(mod, "elsewhere.bin").empty();
		writeFile("elsewhere.bin", "abd");
		const bool other = elsewhere::checkFile(mod, "elsewhere.bin").empty();
		writeFile("elsewhere.bin", "abcd");
		const bool longer = elsewhere::checkFile(mod, "elsewhere.bin").empty();
		check(same && !other && !longer && !elsewhere::checkFile(mod, "nothere.bin").empty(), "a changed file isn't installed: " + elsewhere::checkFile(mod, "elsewhere.bin"));
	}

	// The framework for them: places without a character are left out
	{
		std::bitset<256> used;
		extraslots::addUsed("{ \"dataSel_slot164\": 1, \"hud_lives_icon_slot164\": 2, \"monitor_icon_slot7_speedshoes\": 3, \"slots\": 4, \"slot999\": 5 }", used);
		check(used.count() == 2 && used.test(164) && used.test(7), "characters found by their pictures: " + std::to_string(used.count()));
		check(extraslots::getSlot(L"charscripts/char164.lemon") == 164 && extraslots::getSlot(L"charscripts/char.lemon") == -1 && extraslots::getSlot(L"charscripts/char256.lemon") == -1 && extraslots::getSlot(L"maingame/character/character.lemon") == -1, "which place a script is for");
		std::string script = "function void ExtraChar.startup_char5()\r\n{\r\n\tif (true)\r\n\t{\r\n\t\tx = 1\r\n\t}\r\n}\r\n\r\n//@ Original function\r\nfunction u64 ExtraChar.getIconSpriteKey_char5(u8 type)\r\n{\r\n\treturn 5\r\n}\r\n";
		check(extraslots::shorten(script) && script == "function void ExtraChar.startup_char5()\n{\n}\nfunction u64 ExtraChar.getIconSpriteKey_char5(u8 type)\n{\n\treturn 0\n}\n", "a place without a character");
		for (const char* text : { "//# address-hook(0x1234)\nfunction void a()\n{\n}\n", "global u8 x\n", "function string a()\n{\n}\n", "function void a()\n{\n", "" })
		{
			script = text;
			check(!extraslots::shorten(script) && script == text, "something else stays the same");
		}
	}

	// Lists
	{
		std::vector<gamebanana::ModSummary> mods;
		int total = 0;
		std::string recommendedError;
		const bool recommended = gamebanana::parseRecommended(readFile(fixtures + "gb_recommended.json"), mods, recommendedError);		// Comes in another order, and one is missing
		check(recommended && mods.size() == 11 && mods[0].mId == 650382 && mods[0].mNote == "Amy, Mighty and Ray" && !mods[0].mAuthor.empty() && mods[0].mThumbnailUrl.find("/100-90_") != std::string::npos && mods.back().mId == 596251,
			  "recommended: " + std::to_string(mods.size()) + " mods, first \"" + (mods.empty() ? std::string() : mods[0].mName) + "\"");
		check(!gamebanana::parseRecommended("{\"_sErrorCode\":\"X\",\"_sErrorMessage\":\"Too many requests\"}", mods, recommendedError) && recommendedError.find("Too many") != std::string::npos && !gamebanana::parseRecommended("{}", mods, recommendedError), "recommended: errors are shown");
		check(nullptr != gamebanana::getRecommendedNote(596251) && nullptr == gamebanana::getRecommendedNote(1), "which ones are recommended");
		std::string error;
		const bool parsed = gamebanana::parseModList(readFile(fixtures + "gb_list_popular.json"), mods, total, error);
		check(parsed && mods.size() == 15 && total > 6000, "most downloaded: " + std::to_string(mods.size()) + " mods of " + std::to_string(total));
		if (!mods.empty())
		{
			const gamebanana::ModSummary& first = mods[0];
			check(first.mId != 0 && !first.mName.empty() && !first.mAuthor.empty() && first.mThumbnailUrl.find("https://images.gamebanana.com/") == 0 && first.mThumbnailUrl.find("/100-90_") != std::string::npos,
				  "first: \"" + first.mName + "\" by " + first.mAuthor + " (" + first.mCategory + "), " + std::to_string(first.mLikes) + " likes, picture " + first.mThumbnailUrl);
		}
		mods.clear();
		const bool searched = gamebanana::parseModList(readFile(fixtures + "gb_search_tails.json"), mods, total, error);
		bool allTails = searched && !mods.empty();
		std::string names;
		for (const gamebanana::ModSummary& mod : mods)
			names += (names.empty() ? "" : ", ") + mod.mName;
		check(allTails && total > 100, "search for \"tails\": " + std::to_string(mods.size()) + " of " + std::to_string(total) + " (" + names.substr(0, 120) + "...)");
		const bool htmlRefused = !gamebanana::parseModList("<html>Bad gateway</html>", mods, total, error);
		check(htmlRefused && !error.empty(), "an HTML error page instead of JSON: '" + error + "'");
		const bool errorRefused = !gamebanana::parseModList("{\"_sErrorCode\":\"Throttled\",\"_sErrorMessage\":\"Too many requests\"}", mods, total, error);
		check(errorRefused && error.find("Too many requests") != std::string::npos, "GameBanana's own error message is shown: '" + error + "'");
	}

	// Details
	{
		gamebanana::ModDetails details;
		std::string error;
		const bool parsedDetails = gamebanana::parseModDetails(readFile(fixtures + "gb_details_zip.json"), details, error);
		check(parsedDetails && details.mName == "Character Underwater Palette Scripted" && details.mFiles.size() == 2,
			  "details: \"" + details.mName + "\" by " + details.mAuthor + ", " + std::to_string(details.mFiles.size()) + " files, " + std::to_string(details.mDownloads) + " downloads");
		if (details.mFiles.size() == 2)
		{
			check(details.mFiles[0].mName == "character_underwater_palette_scripted_v11.zip" && details.mFiles[0].mDateAdded >= details.mFiles[1].mDateAdded,
				  "newest file first: " + details.mFiles[0].mName + " (" + std::to_string(details.mFiles[0].mSize) + " bytes)");
			check(gamebanana::getFileProblem(details.mFiles[0]) == nullptr && !details.mFiles[0].mFlagged, "a .zip that passed GameBanana's checks can be installed");
		}
		check(details.mText.find('<') == std::string::npos && details.mText.find("&nbsp;") == std::string::npos, "description as plain text: \"" + details.mText.substr(0, 80) + "...\"");
		check(!details.mImageUrls.empty() && details.mImageUrls[0].find("/220-90_") != std::string::npos, "preview pictures: " + std::to_string(details.mImageUrls.size()));

		gamebanana::ModDetails rar;
		const bool parsedRar = gamebanana::parseModDetails(readFile(fixtures + "gb_details_rar.json"), rar, error);
		check(parsedRar && !rar.mFiles.empty(), "a mod with .rar files: " + std::to_string(rar.mFiles.size()) + " files");
		const char* problem = rar.mFiles.empty() ? nullptr : gamebanana::getFileProblem(rar.mFiles[0]);
		check(nullptr == problem, std::string("... can be installed on the 3DS now") + (problem ? std::string(": no, ") + problem : std::string()));
		gamebanana::FileInfo exe;
		exe.mName = "tool.exe";
		problem = gamebanana::getFileProblem(exe);
		check(nullptr != problem, std::string("a file that's no archive can't: ") + (problem ? problem : "(no reason)"));
	}

	// Text
	check(gamebanana::htmlToText("Hello<br>World &amp; more<br><br><br>&nbsp;<ul><li>One</li><li>Two</li></ul>") == "Hello\nWorld & more\n\n- One\n- Two",
		  "HTML to text: '" + gamebanana::htmlToText("Hello<br>World &amp; more<br><br><br>&nbsp;<ul><li>One</li><li>Two</li></ul>") + "'");
	check(gamebanana::toDisplayText("Sonic\xe2\x80\x99s \xe2\x80\x9c" "caf\xc3\xa9\xe2\x80\x9d \xe2\x80\x93 ok\xe2\x80\xa6 \xf0\x9f\x94\xa5!") == "Sonic's \"cafe\" - ok... !",
		  "display text: '" + gamebanana::toDisplayText("Sonic\xe2\x80\x99s \xe2\x80\x9c" "caf\xc3\xa9\xe2\x80\x9d \xe2\x80\x93 ok\xe2\x80\xa6 \xf0\x9f\x94\xa5!") + "' (emoji left out)");
	check(gamebanana::toDisplayText("cut \xe2\x80") == "cut ", "a character cut off at the end doesn't break anything");

	// Pictures
	{
		gamebanana::Thumbnail thumbnail;
		const bool decoded = gamebanana::decodeJpeg(readFile(fixtures + "gb_thumb_100.jpg"), 100, thumbnail);
		check(decoded && thumbnail.mWidth == 100 && thumbnail.mHeight == 56 && thumbnail.mPixels.size() == 5600,
			  "thumbnail JPEG decoded: " + std::to_string(thumbnail.mWidth) + "x" + std::to_string(thumbnail.mHeight));
		gamebanana::Thumbnail small;
		const bool decodedSmall = gamebanana::decodeJpeg(readFile(fixtures + "gb_thumb_100.jpg"), 50, small);
		check(decodedSmall && small.mWidth == 50 && small.mHeight == 28, "... and scaled down while decoding: " + std::to_string(small.mWidth) + "x" + std::to_string(small.mHeight));
		gamebanana::Thumbnail webp;
		check(!gamebanana::decodeJpeg("RIFF....WEBPVP8 ", 100, webp), "a WebP picture is skipped (shown as a placeholder)");
		if (thumbnail.mWidth == 100)
		{
			// As a picture, to look at
			std::ofstream out(gOut + "/gamebanana_thumbnail.ppm", std::ios::binary);
			out << "P6\n100 56\n255\n";
			for (const uint32_t pixel : thumbnail.mPixels)
				out << (char)(pixel & 0xff) << (char)((pixel >> 8) & 0xff) << (char)((pixel >> 16) & 0xff);
		}
	}

	if (nullptr == getenv("N3DS_TEST_ONLINE"))
	{
		printf("  (set N3DS_TEST_ONLINE=1 to also test against the real GameBanana)\n");
		return;
	}

	// The real GameBanana
	if (const char* ca = getenv("CURL_CA_BUNDLE"))
		setenv("N3DS_TEST_CA_FILE", ca, 1);
	mkdir("sdmc:/3ds", 0777);
	mkdir("sdmc:/3ds/sonic3air", 0777);
	mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
	const std::string modsDir = "sdmc:/3ds/sonic3air/savedata/mods/";
	const std::string workDir = "sdmc:/3ds/sonic3air/savedata/";
	gamebanana::start(modsDir, workDir);

	const auto waitFor = [](const std::function<bool(const gamebanana::State&)>& done, double seconds)
	{
		const auto start = std::chrono::steady_clock::now();
		gamebanana::State state;
		while (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < seconds)
		{
			state = gamebanana::getState();
			if (done(state))
				return std::make_pair(true, state);
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
		return std::make_pair(false, state);
	};

	auto t0 = std::chrono::steady_clock::now();
	const auto seconds = [&]() { return std::to_string((int)(std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 1000)) + " ms"; };
	gamebanana::requestList(gamebanana::Listing::NEWEST, "", 1);
	const auto isInstallDone = [](const gamebanana::State& s) { return !s.mQueue.empty() && s.mQueue.back().isDone(); };
	auto listed = waitFor([](const gamebanana::State& s) { return s.mListLoad == gamebanana::Load::READY || s.mListLoad == gamebanana::Load::FAILED; }, 30);
	check(listed.second.mListLoad == gamebanana::Load::READY && listed.second.mMods.size() == 15,
		  "online, newest: " + std::to_string(listed.second.mMods.size()) + " mods in " + seconds() + (listed.second.mListError.empty() ? "" : " - " + listed.second.mListError) +
		  (listed.second.mMods.empty() ? "" : ", first \"" + listed.second.mMods[0].mName + "\""));

	// Those from elsewhere: the list has them, and MediaFire and the Sonic Hacking Contest still send the same files
	{
		gamebanana::requestList(gamebanana::Listing::RECOMMENDED, "", 1);
		const auto recommended = waitFor([](const gamebanana::State& s) { return s.mListing == gamebanana::Listing::RECOMMENDED && (s.mListLoad == gamebanana::Load::READY || s.mListLoad == gamebanana::Load::FAILED); }, 30);
		check(recommended.second.mMods.size() >= 5 && recommended.second.mMods.back().mId == elsewhere::EXTRA_SLOTS_UNLIMITED, "online: " + std::to_string(recommended.second.mMods.size()) + " recommended mods, with those from elsewhere");
		for (const uint32_t id : { elsewhere::EXTRA_SLOTS_UNLIMITED, elsewhere::EXTRA_SLOT_COSMO })
		{
			t0 = std::chrono::steady_clock::now();
			const gamebanana::ModDetails details = elsewhere::getDetails(*elsewhere::find(id));
			gamebanana::requestInstall(details.mFiles[0], details.mName, details.mId, details.mDateUpdated);
			const auto installed = waitFor(isInstallDone, 60);
			const gamebanana::QueueItem item = installed.second.mQueue.empty() ? gamebanana::QueueItem() : installed.second.mQueue.back();
			std::string folder;
			gamebanana::InstalledMod note;
			check(item.mStage == gamebanana::QueueItem::Stage::INSTALLED && gamebanana::takeInstalledMod(folder) && gamebanana::getInstalledMod(id, note) && note.mFolder == folder && exists(modsDir + folder + "/mod.json"),
				  "online, from " + details.mSite + " in " + seconds() + ": " + item.mMessage);
		}
		for (const uint32_t id : { elsewhere::SILVER_PICTURES, elsewhere::SURGE_PICTURES })
		{
			// Those two are works in progress there: only for Eggspionage
			const gamebanana::ModDetails details = elsewhere::getDetails(*elsewhere::find(id));
			gamebanana::requestInstall(details.mFiles[0], details.mName, details.mId, details.mDateUpdated, true, details.mAuthor);
			const auto installed = waitFor(isInstallDone, 60);
			const gamebanana::QueueItem item = installed.second.mQueue.empty() ? gamebanana::QueueItem() : installed.second.mQueue.back();
			gamebanana::InstalledMod note;
			check(item.mStage == gamebanana::QueueItem::Stage::INSTALLED && guests::hasPictures(id) && !gamebanana::getInstalledMod(id, note), "online, only the pictures: " + item.mMessage);
			guests::removePicturesFrom(id);
		}
		check(!exists(modsDir + "Extra Slot Mighty"), "only the framework, not the characters that come with it");
	}

	// Requests replace each other: only the last list counts
	t0 = std::chrono::steady_clock::now();
	gamebanana::requestList(gamebanana::Listing::POPULAR, "", 1);
	gamebanana::requestList(gamebanana::Listing::SEARCH, "underwater palette", 1);
	listed = waitFor([](const gamebanana::State& s) { return s.mListLoad == gamebanana::Load::READY || s.mListLoad == gamebanana::Load::FAILED; }, 30);
	uint32_t underwaterId = 0;
	for (const gamebanana::ModSummary& mod : listed.second.mMods)
	{
		if (mod.mName == "Character Underwater Palette Scripted")
			underwaterId = mod.mId;
	}
	check(listed.second.mListing == gamebanana::Listing::SEARCH && underwaterId == 743095, "online search \"underwater palette\" finds the mod (" + seconds() + ")");

	if (!listed.second.mMods.empty())
	{
		gamebanana::requestThumbnail(listed.second.mMods[0].mThumbnailUrl, 64);
		gamebanana::Thumbnail thumbnail;
		bool got = false;
		for (int k = 0; k < 300 && !got; ++k)
		{
			got = gamebanana::takeThumbnail(thumbnail);
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
		check(got && !thumbnail.mFailed && thumbnail.mWidth >= 50, "online thumbnail: " + std::to_string(thumbnail.mWidth) + "x" + std::to_string(thumbnail.mHeight));
	}

	gamebanana::requestDetails(743095);
	auto detailed = waitFor([](const gamebanana::State& s) { return s.mDetailsLoad == gamebanana::Load::READY || s.mDetailsLoad == gamebanana::Load::FAILED; }, 30);
	check(detailed.second.mDetailsLoad == gamebanana::Load::READY && !detailed.second.mDetails.mFiles.empty(), "online details: " + std::to_string(detailed.second.mDetails.mFiles.size()) + " files");

	if (!detailed.second.mDetails.mFiles.empty())
	{
		t0 = std::chrono::steady_clock::now();
		gamebanana::requestInstall(detailed.second.mDetails.mFiles[0], detailed.second.mDetails.mName, detailed.second.mDetails.mId, detailed.second.mDetails.mDateUpdated);
		auto installed = waitFor(isInstallDone, 60);
		check((installed.second.mQueue.back().mStage == gamebanana::QueueItem::Stage::INSTALLED), "online install: " + installed.second.mQueue.back().mMessage + " (" + seconds() + ")");
		std::string folder;
		const bool told = gamebanana::takeInstalledMod(folder);
		check(told && exists(modsDir + folder + "/mod.json") && exists(modsDir + folder + "/scripts/main.lemon"), "... in the mods folder: " + folder);
		check(!hasDownloadedFiles(workDir) && !exists(workDir + "gamebanana_install"), "... and the download is cleaned up");

		// Noted as installed from GameBanana, also after the browser is opened again
		gamebanana::InstalledMod note;
		const bool noted = gamebanana::getInstalledMod(743095, note);
		check(noted && note.mFileId == detailed.second.mDetails.mFiles[0].mId && note.mFolder == folder && exists(modsDir + folder + "/3ds_gamebanana.txt"),
			  "noted as installed: mod " + std::to_string(note.mModId) + ", file " + std::to_string(note.mFileId) + ", in " + note.mFolder);
		gamebanana::stop();
		gamebanana::start(modsDir, workDir);
		bool foundAgain = false;
		for (int k = 0; k < 100 && !foundAgain; ++k)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
			foundAgain = gamebanana::getInstalledMod(743095, note);
		}
		check(foundAgain && note.mModUpdated == detailed.second.mDetails.mDateUpdated, "... found again when the browser opens: " + std::to_string(note.mModUpdated));
	}

	// A .rar (RAR5) and a .7z mod, unpacked with libarchive
	for (const auto& test : { std::make_pair(std::string("shadow_the_hedgehog.rar"), std::string("https://gamebanana.com/dl/434763")),
							  std::make_pair(std::string("custom_super_knuckles_sprites.7z"), std::string("https://gamebanana.com/dl/483644")) })
	{
		gamebanana::FileInfo file;
		file.mName = test.first;
		file.mUrl = test.second;
		t0 = std::chrono::steady_clock::now();
		gamebanana::requestInstall(file, test.first);
		auto installed = waitFor(isInstallDone, 60);
		std::string folder;
		const bool told = (installed.second.mQueue.back().mStage == gamebanana::QueueItem::Stage::INSTALLED) && gamebanana::takeInstalledMod(folder);
		check(told && exists(modsDir + folder + "/mod.json"), "online " + test.first + ": " + installed.second.mQueue.back().mMessage + " -> " + folder + " (" + seconds() + ")");
	}

	// Cancelling a bigger download (Amy Galore, about 10 MB)
	{
		gamebanana::FileInfo big;
		big.mName = "amy_galore.zip";
		big.mUrl = "https://gamebanana.com/dl/1752484";
		big.mSize = 9607788;
		gamebanana::requestInstall(big, "Amy Galore");
		waitFor([](const gamebanana::State& s) { return nullptr != s.getRunning() && s.getRunning()->mBytes > 0; }, 20);
		gamebanana::removeFromQueue(gamebanana::getState().mQueue.back().mNumber);
		for (int k = 0; k < 200 && hasDownloadedFiles(workDir); ++k)
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		check(gamebanana::getState().getNumPending() == 0 && !hasDownloadedFiles(workDir), "online cancel: nothing left behind");
	}

	// Leaving the game while a mod is being unpacked: it gets finished first
	{
		gamebanana::FileInfo file;
		file.mName = "amy_galore.zip";		// The big one, so it takes a moment
		file.mUrl = "https://gamebanana.com/dl/1752484";
		gamebanana::requestInstall(file, file.mName);
		gamebanana::QueueItem::Stage install = gamebanana::QueueItem::Stage::WAITING;
		for (int k = 0; k < 60000 && install <= gamebanana::QueueItem::Stage::DOWNLOADING; ++k)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
			install = gamebanana::getState().mQueue.back().mStage;
		}
		const bool stillUnpacking = (install == gamebanana::QueueItem::Stage::UNPACKING);
		gamebanana::finishUnpacking();
		const gamebanana::State state = gamebanana::getState();
		check(state.mQueue.back().mStage == gamebanana::QueueItem::Stage::INSTALLED, std::string("leaving while a mod is ") + (stillUnpacking ? "being unpacked" : "(just) installed") + ": it's complete");
	}
	gamebanana::stop();
}

// Eggspionage with several consoles, over wireless that loses, doubles and swaps packets
struct SpyParty
{
	struct Console
	{
		n3ds::spynet::Session mSession;
		n3ds::spygame::Game mGame;
		uint8_t mRound = 0;
		bool mIsOn = true;				// Else it's in its owner's pocket
		bool mIsAlone = false;
		uint32_t mRandom = 1;
		n3ds::spygame::Input mHeld;
		int mPlayed = 0;
		std::map<uint32_t, uint32_t> mChecksums;
	};
	struct InAir { uint64_t mTime; int mTo; std::vector<uint8_t> mData; };
	std::vector<Console> mConsoles;
	std::vector<InAir> mAir;
	uint64_t mNow = 5000;
	uint32_t mRandom = 77;
	int mLoss = 0;
	size_t mLargest = 0;
	int mMostWaiting = 0;
	int mStalled = 0;					// Ticks without anything to do
	int mDifferent = 0;
	int mCompared = 0;
	bool mIsHunt = false;				// Hide and seek
	int mBreakAt = 0;					// One of them calculates something else from that tick on

	static uint32_t roll(uint32_t& random, uint32_t range)	{ random = random * 1103515245u + 12345u; return (random >> 8) % range; }

	explicit SpyParty(int consoles)
	{
		for (int k = 0; k < consoles; ++k)
		{
			mConsoles.emplace_back();
			mConsoles.back().mSession = n3ds::spynet::Session(k == 0, 100 + k, "Console " + std::to_string(k), 9, (uint8_t)(k / 2));		// Two of them want the same one each time
			mConsoles.back().mRandom = 1000 + k * 77;
			std::vector<uint32_t> ids;
			for (uint32_t id = 1; id <= n3ds::guests::MAX_GUESTS; ++id)
				ids.push_back(id * 7919);
			mConsoles.back().mSession.setKnownGuests(ids);			// As many as possible, for the largest packets
		}
	}

	void startGame(Console& console)
	{
		using namespace n3ds;
		console.mRound = console.mSession.getRound();
		console.mSession.setLoaded();
		spygame::Setup setup;
		setup.mPlayers = 8;
		setup.mSpies = 2;
		setup.mSeed = console.mSession.getSeed();
		setup.mIsHunt = mIsHunt;
		setup.mHasRoles = !mIsHunt;
		const std::vector<spynet::Person>& people = console.mSession.getRoundPeople();
		setup.mHumans = (int)people.size();
		setup.mCharacter = people[0].mCharacter;
		for (size_t k = 1; k < people.size(); ++k)
			setup.mOthers[k] = people[k].mCharacter;
		console.mGame.start(setup);
		console.mChecksums.clear();
		console.mPlayed = 0;
	}

	n3ds::spynet::Frame play(Console& console)
	{
		// Somebody without any manners, who tries everything at any time
		using namespace n3ds::spygame;
		n3ds::spynet::Frame frame;
		uint32_t& random = console.mRandom;
		if (roll(random, 40) == 0)
		{
			console.mHeld.mMove = (int)roll(random, 3) - 1;
			console.mHeld.mUp = (roll(random, 6) == 0);
			console.mHeld.mDown = (roll(random, 6) == 0);
			console.mHeld.mJumpHeld = (roll(random, 3) == 0);
		}
		frame.mInput = console.mHeld;
		frame.mInput.mJump = (roll(random, 80) == 0);
		frame.mInput.mUse = (roll(random, 60) == 0);
		frame.mInput.mCapture = (roll(random, 90) == 0);
		if (mIsHunt)
		{
			frame.mInput.mSpecial = (roll(random, 300) == 0);
			frame.mInput.mOther = (roll(random, 900) == 0);
		}
		if (roll(random, 200) == 0)
			frame.mInput.mCapture = true;
		if (roll(random, 900) == 0)
			frame.mInput.mSabotage = (roll(random, 2) == 0) ? Sabotage::LIGHTS : Sabotage::ENGINE;
		if (roll(random, 50) == 0)
		{
			frame.mCommand.mKind = (uint8_t)roll(random, Command::LEAVE);
			frame.mCommand.mSay = (Say)(3 + roll(random, 34));
			frame.mCommand.mWho = (int8_t)roll(random, 8);
			frame.mCommand.mPlace = (int8_t)roll(random, 12);
		}
		return frame;
	}

	void step(Console& console, const std::vector<n3ds::spynet::Frame>& frames)
	{
		using namespace n3ds::spygame;
		Input inputs[MAX_PLAYERS];
		for (size_t k = 0; k < frames.size(); ++k)
		{
			inputs[k] = frames[k].mInput;
			console.mGame.apply((int)k, frames[k].mCommand);
		}
		console.mGame.update(inputs);
		EventInfo info;
		while (console.mGame.takeEvent(info)) {}
		++console.mPlayed;
		const uint32_t tick = console.mGame.getTick();
		uint32_t checksum = console.mGame.getChecksum();
		if (mBreakAt != 0 && &console == &mConsoles[1] && (int)tick >= mBreakAt)
			checksum ^= 1;
		console.mChecksums[tick] = checksum;
		if (tick % n3ds::spynet::Session::CHECK_EVERY == 0)
			console.mSession.addChecksum(tick, checksum);
		if (&console != &mConsoles[0] && !console.mIsAlone && mBreakAt == 0)
		{
			++mCompared;
			const auto it = mConsoles[0].mChecksums.find(tick);
			mDifferent += (it == mConsoles[0].mChecksums.end() || it->second != checksum) ? 1 : 0;
		}
	}

	void run(uint64_t duration)
	{
		using namespace n3ds;
		const uint64_t end = mNow + duration;
		for (; mNow < end; ++mNow)
		{
			for (size_t k = 0; k < mConsoles.size(); ++k)
			{
				Console& console = mConsoles[k];
				if (!console.mIsOn)
					continue;
				spynet::Session& session = console.mSession;
				// Some take longer for loading
				if (session.getRound() != console.mRound && session.getMyIndex() >= 0 && mNow % 1000 == k * 100)
					startGame(console);
				if ((mNow + k * 5) % 17 == 0 && console.mRound != 0 && console.mRound == session.getRound() && console.mGame.getPhase() != spygame::Phase::OVER)
				{
					if (session.isHost())
					{
						if (session.isEverybodyLoaded(mNow))
							step(console, session.addStep(play(console), mNow));
					}
					else if (!console.mIsAlone)
					{
						session.setInput(play(console));
						mMostWaiting = std::max(mMostWaiting, session.getNumWaiting());
						std::vector<spynet::Frame> frames;
						bool any = false;
						for (int i = 0; i < (session.getNumWaiting() > 6 ? 2 : 1) && session.takeStep(frames); ++i)
						{
							step(console, frames);
							any = true;
						}
						mStalled += (!any && console.mPlayed > 60) ? 1 : 0;
					}
				}
				if (session.isHost() && console.mGame.getNumPlayers() > 0 && console.mGame.getPhase() == spygame::Phase::OVER)
					session.endRound();
				if ((mNow + k * 7) % 25 == 0)
				{
					const std::vector<uint8_t> packet = session.makePacket(mNow);
					mLargest = std::max(mLargest, packet.size());
					for (size_t to = 0; to < mConsoles.size(); ++to)
					{
						if (to == k)
							continue;
						if ((int)roll(mRandom, 100) >= mLoss)
							mAir.push_back({ mNow + 2 + ((mLoss > 0 && roll(mRandom, 20) == 0) ? 90 : roll(mRandom, 12)), (int)to, packet });
						if (mLoss > 0 && roll(mRandom, 10) == 0)
							mAir.push_back({ mNow + 60, (int)to, packet });
					}
				}
			}
			for (size_t k = 0; k < mAir.size(); )
			{
				if (mAir[k].mTime > mNow)
				{
					++k;
					continue;
				}
				if (mConsoles[mAir[k].mTo].mIsOn)
					mConsoles[mAir[k].mTo].mSession.onPacket(mAir[k].mData.data(), mAir[k].mData.size(), mNow);
				mAir.erase(mAir.begin() + k);
			}
		}
	}
};

static void songLayers()
{
	using namespace n3ds::songlayers;
	typedef SoundChipWrite::Target Target;
	const auto make = [](Target target, uint8 address, uint8 data)
	{
		SoundChipWrite write;
		write.mTarget = target;
		write.mAddress = address;
		write.mData = data;
		return write;
	};
	// Bass with algorithm 0, middle with 4, a bell and hats, and a bit of a drum
	const std::vector<SoundChipWrite> start = { make(Target::YAMAHA_FMI, 0xb0, 0x30), make(Target::YAMAHA_FMI, 0x40, 25), make(Target::YAMAHA_FMI, 0x4c, 10),
		make(Target::YAMAHA_FMII, 0xb0, 0x24), make(Target::YAMAHA_FMII, 0x40, 30), make(Target::YAMAHA_FMII, 0x48, 12), make(Target::YAMAHA_FMII, 0x4c, 14),
		make(Target::SN76489, 0, 0x92), make(Target::SN76489, 0, 0xf3), make(Target::SN76489, 0, 0x85), make(Target::YAMAHA_FMI, 0x2a, 0xc0) };
	const std::vector<SoundChipWrite> later = { make(Target::YAMAHA_FMI, 0x2a, 0xc0) };
	Mixer mixer;
	mixer.reset();
	std::vector<SoundChipWrite> out = mixer.process(start, 0);
	check(out.size() == start.size() && out[1].mData == 25 && out[2].mData == 0x7f, "calm: no bass, but its instrument stays what it is");
	check(out[4].mData == 30 && out[5].mData > 12 && out[5].mData < 40 && out[6].mData - out[5].mData == 2, "the middle is quiet");
	check(out[7].mData == 0x92 && out[8].mData > 0xf3 && out[9].mData == 0x85, "the bells are as loud as always, and the hats aren't");
	check(out[10].mData == 0x80, "no drums");
	int frame = 1;
	for (; frame < 100; ++frame)
		mixer.process(later, 0);
	int first = -1;
	int bass = 0x7f, middle = 0x7f, hats = 0, drum = 0x80;
	bool louder = true;
	for (; frame < 250; ++frame)
	{
		out = mixer.process(later, 2);
		if (out.size() > 1 && first < 0)
			first = frame;
		drum = out[0].mData;
		for (size_t k = 1; k < out.size(); ++k)
		{
			int& value = (out[k].mTarget == Target::SN76489) ? hats : (out[k].mTarget == Target::YAMAHA_FMI) ? bass : middle;
			if (out[k].mTarget == Target::YAMAHA_FMII && out[k].mAddress != 0x4c)
				continue;
			louder = louder && (out[k].mTarget == Target::SN76489 || (int)out[k].mData < value);
			value = out[k].mData;
		}
	}
	check(first == 128, "the other layers wait for the beat (frame " + std::to_string(first) + ")");
	check(louder && bass == 10 && middle == 14 && hats == 0xf3 && drum == 0xc0, "and then all of it is as loud as it was written");
	int silent = -1;
	for (int k = 0; k < 400 && silent < 0; ++k)
	{
		out = mixer.process(later, 0);
		silent = (out[0].mData == 0x80) ? k : -1;
	}
	check(silent > 100 && silent < 180, "calm again: it fades out within " + std::to_string(silent) + " frames");
}

static void spyGuests()
{
	using namespace n3ds::guests;
	Guest espio;
	const uint32_t id = getId("ESPIO");
	check(load(id, espio) && espio.mInfo.mName == "ESPIO" && espio.mInfo.mIsBuiltIn, "Espio is always there");
	{
		Guest trip;
		check(load(getId("TRIP"), trip) && trip.mInfo.mName == "TRIP" && trip.mInfo.mIsBuiltIn && trip.mFrames[14].mWidth > 8, "and so is Trip");
	}
	bool complete = true;
	for (const n3ds::guests::Frame& frame : espio.mFrames)
		complete = complete && frame.mWidth > 8 && frame.mPixels.size() == (size_t)frame.mWidth * frame.mHeight;
	check(complete, "with all of his pictures");
	std::set<std::vector<uint32_t>> palettes = { espio.mPalette };
	std::set<std::string> names;
	bool same = true;
	for (int k = 1; k < NUM_DYES; ++k)
	{
		Guest other = espio;
		dye(other, k);
		palettes.insert(other.mPalette);
		names.insert(getName({ id, (uint8_t)k }, "ESPIO"));
		same = same && other.mPalette.size() == espio.mPalette.size() && other.mPalette[0] == espio.mPalette[0];
	}
	check((int)palettes.size() == NUM_DYES && same, "in all colors");
	check((int)names.size() == NUM_DYES - 1 && names.count("ESPIO") == 0, "each with another silly name");
	check(getName({ id, 0 }, "ESPIO") == "ESPIO" && getName({ getId("VECTOR"), 2 }, "VECTOR") == "FREDERICK" && std::string(getColor(Look(getId("VECTOR"), 2))) == "orange", "and there's Frederick, the orange Vector");

	// Who comes along
	const std::vector<uint32_t> known = { id, getId("VECTOR"), getId("AMY"), getId("MIGHTY"), getId("RAY") };
	std::vector<uint32_t> turned(known.rbegin(), known.rend());
	int guests = 0, repainted = 0, none = 0;
	bool unique = true, repeats = true, mine = true;
	std::map<uint32_t, int> each;
	for (uint32_t seed = 1; seed <= 400; ++seed)
	{
		const Look own = { getId("VECTOR"), 2 };
		const std::vector<Look> looks = cast({ own }, known, seed);
		repeats = repeats && looks == cast({ own }, turned, seed);
		mine = mine && looks[0] == own;
		std::set<std::string> taken;
		int count = 0;
		for (size_t k = 1; k < looks.size(); ++k)
		{
			if (looks[k].mGuest == 0)
				continue;
			++count;
			++each[looks[k].mGuest];
			repainted += (looks[k].mDye != 0) ? 1 : 0;
			unique = unique && taken.insert(getName(looks[k], std::to_string(looks[k].mGuest))).second && !(looks[k] == own);
		}
		guests += count;
		none += (count == 0) ? 1 : 0;
	}
	check(repeats && mine, "the same seed means the same guests, in any order");
	check(unique, "nobody's there twice");
	check(guests > 400 * 4 && guests < 400 * 9 && none < 10, "about " + std::to_string(guests / 400) + " of the 14 CPUs are guests, and the crew's still there");
	check(each.size() == known.size() && repainted > guests / 3 && repainted < guests, "all of them come at some time, many in other colors");
	check(cast({ Look() }, {}, 5) == std::vector<Look>(MAX_SEATS), "without any guests it's just the crew");
	check(cast({ { 1234, 1 } }, known, 5)[0] == Look(), "somebody who's not known doesn't get in");
}

static void spyParties()
{
	using namespace n3ds;
	{
		// Characters from mods: only those that all of them have
		SpyParty party(3);
		party.mLoss = 20;
		party.mConsoles[0].mSession.setKnownGuests({ 11, 22, 33, 44 });
		party.mConsoles[1].mSession.setKnownGuests({ 22, 33, 55 });
		party.mConsoles[2].mSession.setKnownGuests({ 33, 22, 44 });
		party.mConsoles[0].mSession.setLook({ 22, 3 });
		party.mConsoles[1].mSession.setLook({ 22, 3 });
		party.mConsoles[2].mSession.setLook({ 44, 0 });
		for (int k = 0; k < 3; ++k)
			party.mConsoles[k].mSession.setHat((uint8_t)(4 + k), (uint8_t)(10 + k));
		party.run(3000);
		bool common = true, looks = true;
		for (const SpyParty::Console& console : party.mConsoles)
		{
			const std::vector<uint32_t>& ids = console.mSession.getCommonGuests();
			common = common && std::set<uint32_t>(ids.begin(), ids.end()) == std::set<uint32_t>({ 22, 33 });
			std::set<int> dyes;
			int others = 0;
			for (const spynet::Person& person : console.mSession.getPeople())
			{
				if (person.mLook.mGuest == 22)
					dyes.insert(person.mLook.mDye);
				else
					others += (person.mLook == guests::Look()) ? 1 : 0;
			}
			looks = looks && dyes.size() == 2 && others == 1;
		}
		check(common, "all consoles agree on the guests that everybody has");
		check(looks, "two of the same get different colors, and somebody unknown isn't there");
		party.mConsoles[0].mSession.startRound(77);
		party.run(3000);
		bool same = true;
		for (const SpyParty::Console& console : party.mConsoles)
			same = same && console.mSession.getRoundLooks().size() == (size_t)guests::MAX_SEATS && console.mSession.getRoundLooks() == party.mConsoles[0].mSession.getRoundLooks();
		bool dressed = true;
		for (const SpyParty::Console& console : party.mConsoles)
		{
			for (const std::vector<spynet::Person>* people : { &console.mSession.getPeople(), &console.mSession.getRoundPeople() })
			{
				int sum = 0;
				for (const spynet::Person& person : *people)
				{
					sum += person.mHat;
					dressed = dressed && person.mLevel == person.mHat + 6;
				}
				dressed = dressed && sum == 4 + 5 + 6;
			}
		}
		check(dressed, "everybody sees the hats of the others, and their level");
		check(same && party.mConsoles[0].mSession.getRoundLooks()[0] == guests::Look({ 22, 3 }), "in a round everybody sees the same ones, also for the CPUs");
		check(party.mDifferent == 0, "and it still runs in step");
	}
	for (const int consoles : { 2, 6, 5 })
	{
		const bool isHunt = (consoles == 5);
		const std::string who = std::to_string(consoles) + (isHunt ? " consoles, hide and seek" : " consoles");
		SpyParty party(consoles);
		party.mIsHunt = isHunt;
		party.mLoss = 20;
		party.run(3000);
		std::set<int> characters;
		bool aboard = true;
		for (const SpyParty::Console& console : party.mConsoles)
		{
			aboard = aboard && console.mSession.isAboard() && (int)console.mSession.getPeople().size() == consoles;
			for (const spynet::Person& person : console.mSession.getPeople())
				characters.insert(person.mCharacter);
		}
		check(aboard, who + ": everybody comes aboard");
		check((int)characters.size() == consoles, who + ": nobody plays as the same character");
		int over = 0;
		int same = 0;
		for (int round = 1; round <= 3; ++round)
		{
			party.mConsoles[0].mSession.startRound(round * 991);
			int seconds = 0;
			for (; seconds < 40 * 60 && party.mConsoles[0].mSession.isPlaying(); ++seconds)
				party.run(1000);
			party.run(3000);
			printf("        round %d: %d:%02d minutes\n", round, seconds / 60, seconds % 60);
			bool all = true;
			for (const SpyParty::Console& console : party.mConsoles)
			{
				all = all && console.mRound == round && console.mGame.getPhase() == spygame::Phase::OVER && console.mGame.getChecksum() == party.mConsoles[0].mGame.getChecksum() && console.mGame.getEnding() == party.mConsoles[0].mGame.getEnding();
			}
			over += (party.mConsoles[0].mGame.getPhase() == spygame::Phase::OVER) ? 1 : 0;
			same += all ? 1 : 0;
		}
		check(over == 3 && same == 3, who + ": three rounds with a lot of lost packets, all end the same way");
		check(party.mDifferent == 0 && party.mCompared > 5000, who + ": the same on all of them in each of " + std::to_string(party.mCompared) + " ticks");
		check(party.mLargest < 1450, who + ": the packets fit in, the largest one has " + std::to_string(party.mLargest) + " bytes");
		check(party.mStalled * 12 < party.mCompared, who + ": hardly any waiting (" + std::to_string(party.mStalled) + " ticks, up to " + std::to_string(party.mMostWaiting) + " behind)");
	}
	{
		SpyParty party(3);
		party.mLoss = 10;
		party.run(2000);
		party.mConsoles[0].mSession.startRound(5);
		party.run(15000);
		const int one = party.mConsoles[1].mSession.getMyIndex();		// In the order they've come aboard
		const int two = party.mConsoles[2].mSession.getMyIndex();
		party.mConsoles[1].mSession.leave();
		party.run(500);
		party.mConsoles[1].mIsOn = false;
		party.run(500);
		check(!party.mConsoles[0].mGame.getPlayer(one).mIsHuman && !party.mConsoles[2].mGame.getPlayer(one).mIsHuman, "somebody leaves: a CPU takes over on all of them");
		check(party.mConsoles[0].mGame.getPlayer(two).mIsHuman, "but not for the one who's still there");
		party.mConsoles[2].mIsOn = false;
		party.run(12000);
		check(!party.mConsoles[0].mGame.getPlayer(two).mIsHuman && party.mConsoles[0].mSession.getPeople().size() == 1, "somebody's battery is empty: here, too");
		check(party.mDifferent == 0, "all of that in the same tick");
		party.mConsoles[2].mIsOn = true;
		party.run(2000);
		check(party.mConsoles[2].mSession.isAboard() && !party.mConsoles[2].mSession.isInRound(), "back again: aboard, and the round goes on without them");
		party.mConsoles[0].mSession.endRound();
		party.mConsoles[0].mSession.startRound(6);
		party.run(5000);
		check(party.mConsoles[2].mSession.isInRound() && party.mConsoles[2].mGame.getChecksum() != 0 && party.mConsoles[2].mPlayed > 100 && party.mDifferent == 0, "and in the next one they're there again");
		party.mConsoles[0].mSession.leave();
		party.run(300);
		check(party.mConsoles[2].mSession.isLost(party.mNow), "the host leaves, and the others get to know it right away");
		spygame::Command gone;
		gone.mKind = spygame::Command::LEAVE;
		spygame::Game& game = party.mConsoles[2].mGame;
		game.apply(0, gone);
		spygame::Input inputs[spygame::MAX_PLAYERS];
		for (int k = 0; k < 20 * 60 * spygame::TICKS && game.getPhase() != spygame::Phase::OVER; ++k)
			game.update(inputs);
		check(game.getPhase() == spygame::Phase::OVER, "that round can be finished alone, with CPUs");
	}
	{
		SpyParty party(3);
		spynet::Settings settings;
		settings.mCast = 2;
		party.mConsoles[0].mSession.setSettings(settings);
		party.mConsoles[1].mSession.setCharacter(23);
		party.mConsoles[2].mSession.setCharacter(3);
		party.run(1000);
		const std::vector<spynet::Person>& people = party.mConsoles[2].mSession.getPeople();
		const auto has = [&](uint8_t character) { return std::count_if(people.begin(), people.end(), [&](const spynet::Person& person) { return person.mCharacter == character; }) == 1; };
		check(people.size() == 3 && has(23) && has(3) && has(0), "a mixed group has twice as many to choose from");
		settings.mCast = 1;
		party.mConsoles[0].mSession.setSettings(settings);
		party.run(1000);
		check(people.size() == 3 && has(3) && has(4) && has(0), "and nobody becomes the same one if that changes");
	}
	{
		SpyParty party(2);
		party.run(1000);
		party.mConsoles[0].mSession.startRound(8);
		party.mBreakAt = 600;
		party.run(15000);
		check(!party.mConsoles[1].mSession.isInRound() && !party.mConsoles[0].mGame.getPlayer(1).mIsHuman, "one that's out of step gets noticed");
	}
	{
		// Anything could be in there
		SpyParty party(2);
		party.run(1000);
		party.mConsoles[0].mSession.startRound(8);
		party.run(3000);
		std::vector<uint8_t> packets[2] = { party.mConsoles[1].mSession.makePacket(party.mNow), party.mConsoles[0].mSession.makePacket(party.mNow) };
		uint32_t random = 5;
		for (int k = 0; k < 40000; ++k)
		{
			std::vector<uint8_t> packet = packets[k & 1];
			packet.resize(24 + SpyParty::roll(random, (uint32_t)packet.size()), 0xff);
			for (int i = 0; i < 6; ++i)
				packet[(i == 0) ? 7 : (24 + SpyParty::roll(random, (uint32_t)packet.size() - 23) % (packet.size() - 24 + (packet.size() == 24)))] = (uint8_t)SpyParty::roll(random, 256);
			for (int i = 20; i < 24; ++i)
				packet[i] = 0;
			uint32_t hash = 2166136261u;
			for (const uint8_t byte : packet)
				hash = (hash ^ byte) * 16777619u;
			for (int i = 0; i < 4; ++i)
				packet[20 + i] = (uint8_t)(hash >> (i * 8));
			party.mConsoles[k & 1].mSession.onPacket(packet.data(), packet.size(), party.mNow);
			if (k % 10 == 0 && party.mConsoles[0].mGame.getPhase() != spygame::Phase::OVER)
				party.step(party.mConsoles[0], party.mConsoles[0].mSession.addStep(spynet::Frame(), party.mNow));
		}
		check(party.mConsoles[0].mSession.getPeople().size() <= (size_t)spynet::MAX_HUMANS, "broken packets don't do any harm");
	}
}

// Cameras in four rooms, and binoculars for everything
static void spyCameras()
{
	using namespace n3ds::spygame;
	for (int index = 0; index < NUM_MAPS; ++index)
	{
		useMap(index);
		const Map& map = getMap();
		const Lookout& lookout = getLookout();
		const std::string name = std::string(map.mName) + ": ";
		bool isFree = true;
		for (int k = 0; k < 2; ++k)
		{
			// Nothing else right there, and the ground is about flat
			const int room = (k == 0) ? lookout.mCamsRoom : lookout.mScopeRoom;
			const int x = (k == 0) ? lookout.mCamsX : lookout.mScopeX;
			const int deck = room / map.mPerDeck;
			const auto test = [&](int other, int otherX, int width) { isFree = isFree && (other != room || std::abs(otherX - x) >= width + 20); };
			isFree = isFree && map.hasRoom(room) && x / ROOM_WIDTH == room % map.mPerDeck;
			for (const Station& station : map.mStations)
				test(station.mRoom, station.mX, 10);
			for (const Vent& vent : map.mVents)
				test(vent.mRoom, vent.mX, 14);
			for (const Lever& lever : map.mLevers)
				test(lever.mRoom, lever.mX, 6);
			for (int i = 0; i < 3; ++i)
				test(map.mRepairRoom[i], map.mRepairX[i], 10);
			test(map.mVitalsRoom, map.mVitalsX, 16);
			test(map.mHall, map.mButtonX, 90);
			for (const Shaft& shaft : map.mShafts)
				isFree = isFree && (shaft.mDeck != deck || (std::abs(shaft.mSpringX - x) >= 30 && std::abs(shaft.mTrapX - x) >= TRAP_WIDTH / 2 + 20));
			isFree = isFree && std::abs(getRise(deck, (float)(x - 16)) - getRise(deck, (float)(x + 16))) <= 8;
		}
		for (int k = 0; k < NUM_CAMS; ++k)
			isFree = isFree && map.hasRoom(lookout.mCams[k]) && lookout.mCams[k] != lookout.mCamsRoom && Game::getCamAt(lookout.mCams[k]) == k;
		check(isFree, name + "the cameras' screens and the binoculars have their own place");

		// Somebody at the screens, and somebody else in front of each of the cameras
		Game game;
		Setup setup;
		setup.mMap = index;
		setup.mSeed = 5;
		setup.mPlayers = 10;
		setup.mHasRoles = false;
		game.start(setup);
		Input inputs[MAX_PLAYERS];
		for (int k = 0; k < 60 * TICKS && game.getPhase() != Phase::PLAYING; ++k)
			game.update(inputs);
		int me = 0;
		while (me < 9 && !game.getPlayer(me).mIsHuman)
			++me;
		const auto put = [&](int player, int room, int x)
		{
			Player& edited = game.editPlayer(player);
			edited.mX = (float)x;
			edited.mY = (float)getFloor(room / map.mPerDeck, (float)x);
			edited.mSpeedX = edited.mSpeedY = 0.0f;
			edited.mOnGround = true;
			edited.mIsOut = false;
			edited.mRide = edited.mVent = edited.mStation = -1;
		};
		const int other = (me + 1) % 10;
		put(me, lookout.mCamsRoom, lookout.mCamsX);
		bool works = (game.getPlayer(me).mIsHuman && game.getPhase() == Phase::PLAYING && game.getAction(me) == Game::Action::CAMS && !game.areCamsOn());
		inputs[me].mUse = true;
		game.update(inputs);
		inputs[me].mUse = false;
		works = works && game.getPlayer(me).mWatch == 1 && game.areCamsOn();
		for (int k = 0; k < NUM_CAMS; ++k)
		{
			const int cam = game.getPlayer(me).mCam;
			const int room = lookout.mCams[cam];
			const int middle = room % map.mPerDeck * ROOM_WIDTH + ROOM_WIDTH / 2;
			works = works && cam == k;
			put(other, room, middle);
			const int elsewhere = lookout.mCams[(cam + 1) % NUM_CAMS];
			works = works && game.canSee(me, other) && !game.canSeePlace(me, (float)(elsewhere % map.mPerDeck * ROOM_WIDTH + ROOM_WIDTH / 2), elsewhere / map.mPerDeck);
			for (int i = 0; i < 12; ++i)
			{
				put(other, room, middle);
				game.update(inputs);
			}
			const std::vector<Note>& notes = game.getNotes(me, other);
			works = works && !notes.empty() && notes.back().mByCam && notes.back().mRoom == room;
			inputs[me].mMove = 1;
			game.update(inputs);
			inputs[me].mMove = 0;
			game.update(inputs);
		}
		const float standing = game.getPlayer(me).mX;
		works = works && game.getPlayer(me).mCam == 0 && std::fabs(standing - (float)lookout.mCamsX) < 2.0f;
		inputs[me].mJump = true;
		game.update(inputs);
		inputs[me].mJump = false;
		works = works && game.getPlayer(me).mWatch == 0;
		check(works, name + "four cameras, one after another, and what's on them gets noted");

		// And through the binoculars, all over the place
		game.update(inputs);
		put(me, lookout.mScopeRoom, lookout.mScopeX);
		works = (game.getAction(me) == Game::Action::SCOPE);
		inputs[me].mUse = true;
		game.update(inputs);
		inputs[me].mUse = false;
		works = works && game.getPlayer(me).mWatch == 2 && !game.areCamsOn();
		inputs[me].mMove = 1;
		inputs[me].mDown = true;
		for (int k = 0; k < 8 * TICKS && game.getPhase() == Phase::PLAYING; ++k)
			game.update(inputs);
		inputs[me] = Input();
		const Player& player = game.getPlayer(me);
		works = works && (game.getPhase() != Phase::PLAYING || (player.mLookX > (float)(map.getWidth() - 110) && player.mLookY > (float)(map.getHeight() - 60) && std::fabs(player.mX - (float)lookout.mScopeX) < 2.0f && game.canSeePlace(me, player.mLookX, map.mDecks - 1)));
		check(works, name + "the binoculars move where the player wants, and the player stays");
	}
}

// Whole rounds of Eggspionage, with nobody but CPUs
static void spyMaps()
{
	using namespace n3ds::spygame;
	spyCameras();
	int talks[(int)Say::_NUM] = { 0 };
	// Whole rounds on the other maps
	for (int map = 1; map < NUM_MAPS; ++map)
	{
		const int NUM = 150;
		int wins = 0;
		int unfinished = 0;
		int frozen = 0;
		int ends[(int)Ending::_NUM] = { 0 };
		int levers = 0;
		size_t prints = 0;
		float darkest = 1.0f;
		int64_t light = 0;
		int64_t total = 0;
		int visits[MAX_ROOMS] = { 0 };
		for (int seed = 1; seed <= NUM; ++seed)
		{
			Game game;
			Setup setup;
			setup.mAllBots = true;
			setup.mMap = map;
			setup.mSeed = (uint32_t)seed;
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			float lastX[MAX_PLAYERS] = { 0.0f };
			int still[MAX_PLAYERS] = { 0 };
			int ticks = 0;
			while (game.getPhase() != Phase::OVER && ++ticks < 30 * 60 * TICKS)
			{
				game.update(inputs);
				EventInfo info;
				while (game.takeEvent(info))
				{
					levers += (info.mEvent == Event::LEVER) ? 1 : 0;
					if (info.mEvent == Event::LINE)
						++talks[(int)game.getLines().back().mSay];
				}
				prints = std::max(prints, game.getPrints().size());
				if (game.getPhase() == Phase::PLAYING)
				{
					const float now = game.getLight(getMap().mDecks - 1);
					darkest = std::min(darkest, now);
					light += (int64_t)(now * 100.0f);
					++total;
				}
				for (int k = 0; k < game.getNumPlayers(); ++k)
				{
					const Player& player = game.getPlayer(k);
					++visits[player.getRoom()];
					const bool waits = (game.getPhase() != Phase::PLAYING || player.mStation >= 0 || player.mRepairs || player.mWatch != 0 || player.mVent >= 0 || player.mIsOut);
					still[k] = (waits || player.mX != lastX[k]) ? 0 : (still[k] + 1);
					lastX[k] = player.mX;
					if (still[k] == 30 * TICKS)			// A spy who pretends to be nice may stay with somebody for up to 25
					{
						++frozen;
						printf("        stuck on map %d: seed %d, player %d at %d, %d in %s, spy %d, cooldown %d\n", map, seed, k, (int)player.mX, (int)player.mY, getRoomName(player.getRoom()), (int)player.mIsSpy, player.mCooldown);
					}
				}
			}
			unfinished += (game.getPhase() != Phase::OVER) ? 1 : 0;
			wins += game.hasCrewWon() ? 1 : 0;
			++ends[(int)game.getEnding()];
		}
		const int percent = wins * 100 / NUM;
		const std::string name = std::string(getMap().mName) + ": ";
		const bool isOpen = (map < OPEN_MAPS);			// The others aren't in the game yet, that has to be right before they are
		check(unfinished <= (isOpen ? 0 : 2) && frozen <= (isOpen ? 2 : 6), name + "all rounds end (" + std::to_string(unfinished) + " don't), and nobody gets stuck (" + std::to_string(frozen) + ")" + (isOpen ? "" : ", not open yet"));
		check(percent >= 40 && percent <= 82, name + "the crew wins " + std::to_string(percent) + " % (work " + std::to_string(ends[1]) + ", spies out " + std::to_string(ends[2]) + ", few left " + std::to_string(ends[3]) + ", engine " + std::to_string(ends[4]) + ", secret jobs " + std::to_string(ends[5]) + ")");
		int lonely = 0;
		for (int room = 0; room < getMap().getNumRooms(); ++room)
			lonely += (getMap().hasRoom(room) && visits[room] == 0) ? 1 : 0;
		check(lonely == 0, name + "somebody's in every room");
		if (getMap().mLevers.mCount > 0)
			check(levers > NUM && darkest < 0.5f && light / total > 60, name + std::to_string(levers) + " levers pulled, " + std::to_string(light / total) + " % light, at the darkest " + std::to_string((int)(darkest * 100.0f)));
		if (map == 1)
			check(prints > 60 && prints <= 280, name + "up to " + std::to_string(prints) + " tracks in the snow");
	}
	bool all = true;
	for (int k = (int)Say::FOUND; k < (int)Say::_NUM; ++k)
		all = all && (talks[k] > 0);
	std::string unsaid;
	for (int k = (int)Say::FOUND; k < (int)Say::_NUM; ++k)
		unsaid += (talks[k] == 0) ? (std::to_string(k) + " ") : std::string();
	check(all, "everything there is to say gets said " + unsaid + "(always there " + std::to_string(talks[(int)Say::ALWAYS]) + ", job " + std::to_string(talks[(int)Say::HABITJOB]) + ", like " + std::to_string(talks[(int)Say::HABITLIKE]) + ", way " + std::to_string(talks[(int)Say::HABITWAY]) + ", locked in " + std::to_string(talks[(int)Say::LOCKEDIN]) + ", not shut " + std::to_string(talks[(int)Say::NOTSHUT]) + ", yes " + std::to_string(talks[(int)Say::YES]) + ", no " + std::to_string(talks[(int)Say::NO]) + ", arrested " + std::to_string(talks[(int)Say::ARRESTED]) + ", hard clear " + std::to_string(talks[(int)Say::HARDCLEAR]) + ", faking " + std::to_string(talks[(int)Say::FAKEWORK]) + ", claims " + std::to_string(talks[(int)Say::CLAIM]) + ", answers of the last kind " + std::to_string(talks[(int)Say::SHORTCUT]) + " " + std::to_string(talks[(int)Say::MAYVENT]) + " " + std::to_string(talks[(int)Say::CORNER]) + " " + std::to_string(talks[(int)Say::JUSTMISSED]) + " " + std::to_string(talks[(int)Say::BARMOVED]) + " " + std::to_string(talks[(int)Say::JOBSDONE]) + " " + std::to_string(talks[(int)Say::DUMBSPY]) + " " + std::to_string(talks[(int)Say::LASTSPY]) + " " + std::to_string(talks[(int)Say::WHYME]) + " " + std::to_string(talks[(int)Say::CONFESS]) + ", vent jumps " + std::to_string(talks[(int)Say::VENTJUMP]) + ", not in there " + std::to_string(talks[(int)Say::NOTINTHERE]) + " and " + std::to_string(talks[(int)Say::HARDROOM]) + ", don't skip " + std::to_string(talks[(int)Say::DONTSKIP]) + ")");
	useMap(0);
}

static n3ds::spygame::Record::Result makeResult(bool wasSpy, bool won, uint32_t captures = 0, uint32_t correctVotes = 0)
{
	n3ds::spygame::Record::Result result;
	result.mWasSpy = wasSpy;
	result.mWon = won;
	result.mCaptures = captures;
	result.mCorrectVotes = correctVotes;
	return result;
}

static void raidCrew()
{
	using namespace n3ds::raids;
	int leaders = 0;
	for (int k = 0; k < n3ds::badniks::NUM_BADNIKS; ++k)
		leaders += canLead(k) ? 1 : 0;
	check(leaders == 38 && !canLead(36) && !canLead(39), "Raids: everybody but the Egg Robo and Mecha Sonic can lead a wave");

	// There and back again, whatever it is
	n3ds::heists::Random random(12345);
	int good = 0, tooExpensive = 0, wrong = 0;
	for (int k = 0; k < 60000; ++k)
	{
		Crew crew;
		for (int w = 0; w < NUM_WAVES; ++w)
		{
			do { crew.mBadniks[w] = (uint8_t)random.next(40); } while (!canLead(crew.mBadniks[w]));
			crew.mExtras[w] = (Extra)random.next(NUM_EXTRAS);
		}
		crew.mTwist = (n3ds::heists::Twist)random.next(n3ds::heists::NUM_TWISTS);
		crew.mBoss = (n3ds::heists::Boss)random.next(NUM_BOSSES);
		crew.mTaunt = (uint8_t)random.next(NUM_TAUNTS);
		uint8_t value = 0;
		uint32_t number = 0;
		pack(crew, (uint32_t)k, value, number);
		int kinds[3];
		Crew other;
		const bool read = unpack(value, number, other);
		if (getCost(crew) > getBudget(1000000, 1000000))
			tooExpensive += read ? 0 : 1;
		else if (read && other == crew && number != 0 && value >= 216 && !n3ds::heists::readSquad(value, kinds))
			++good;
		else
			++wrong;
	}
	check(wrong == 0 && good + tooExpensive == 60000, "Raids: every crew fits into a message, and nobody can send one that's too expensive (" + std::to_string(good) + ", " + std::to_string(tooExpensive) + ", " + std::to_string(wrong) + ")");
	{
		uint8_t values[2];
		uint32_t numbers[2];
		Crew crew;
		pack(crew, 1, values[0], numbers[0]);
		pack(crew, 2, values[1], numbers[1]);
		check(numbers[0] != numbers[1], "Raids: the same crew twice is two messages");
		Crew other;
		check(!unpack(100, numbers[0], other) && !unpack(216, 0, other) && !unpack(216, 0xffffffffu, other), "Raids: nonsense isn't a crew");
		int kinds[3];
		check(n3ds::heists::readSquad(makeOldSquad(crew), kinds), "Raids: older builds get something they know");
	}

	// What comes out of it
	Crew crew;
	crew.mBadniks[0] = 6;
	crew.mBadniks[1] = 12;
	crew.mBadniks[2] = 29;
	crew.mExtras[0] = Extra::PAIRS;
	crew.mExtras[1] = Extra::BOMBS;
	crew.mExtras[2] = Extra::HELMETS;
	crew.mBoss = n3ds::heists::Boss::DEATH_BALL;
	bool fine = true;
	size_t most = 0;
	for (int heist = 1; heist <= 60; ++heist)
	{
		for (uint32_t seed = 1; seed < 20; ++seed)
		{
			const n3ds::heists::Plan plan = makePlan(crew, heist, seed * 7919);
			fine = fine && plan.mWaves.size() == 3 && plan.mJobs.size() == 3 && plan.mJobs[1] == n3ds::heists::Job::BOMBS && plan.mWaves[2].back().mKind == 'X' && plan.mBoss == crew.mBoss;
			for (size_t w = 0; w < plan.mWaves.size(); ++w)
			{
				most = std::max(most, plan.mWaves[w].size());
				int own = 0;
				for (const n3ds::heists::Robber& robber : plan.mWaves[w])
				{
					own += (robber.mVariant == (int)w) ? 1 : 0;
					fine = fine && (robber.mKind == 'X' || (robber.mVariant >= 0 && robber.mVariant < 3 && robber.mKind == getKind(crew.mBadniks[robber.mVariant])));
					fine = fine && (w != 2 || robber.mKind == 'X' || robber.mHelmet > 0);
				}
				fine = fine && own >= 4 && plan.mWaves[w][0].mVariant == (int)w;
			}
		}
	}
	check(fine && most <= 20, "Raids: each wave is led by its badnik, with what it brings along");

	Record record;
	record.mCrews[1] = crew;
	record.mCurrent = 1;
	record.mStolen = 77;
	record.mSalt = 5;
	Record again;
	again.read(record.write());
	check(again.mCrews[1] == crew && again.mCurrent == 1 && again.mStolen == 77 && again.mSalt == 5, "Raids: crews are saved");
	again = Record();
	again.read("crew1=99 0 0 0 0 0 0 0 0\ncrew7=1 1 1 0 0 0 0 0 0\ncrew0=1 5 8 0 0 0 0 0\ncurrent=9\nstolen=oops\ncrew2=1 5 36 0 0 0 0 0 0");
	check(again.mCrews[1] == Record().mCrews[1] && again.mCrews[2] == Record().mCrews[2] && again.mCurrent == 0, "Raids: a damaged file doesn't matter");
	for (const Crew& first : Record().mCrews)
		check(getCost(first) <= getBudget(0), "Raids: the crews at the start can be paid");
	check(getVaultPoints(0) == 0 && getVaultPoints(1) == 1 && getVaultPoints(1000) == 8 && getBudget(100000, 1000) == 26 && getStepsToNext(4) == 2 && getStepsToNext(36) == 0, "Raids: a better vault gives more points");
	check(getBudget(0) == 8 && getBudget(24) == 8 && getBudget(25) == 9 && getBudget(100000) == 18 && getRingsToNext(30) == 20 && getRingsToNext(100000) == 0, "Raids: more points for stolen rings");
}

static void taxDay()
{
	using namespace n3ds::taxforms;
	for (int k = 0; k < getNumRules(); ++k)
	{
		for (const char* words : { getRule(k).mGood, getRule(k).mBad })
		{
			std::stringstream stream(words);
			std::string word;
			while (std::getline(stream, word, '|'))
			{
				if (n3ds::flickbook::findItem(word) < 0)
					check(false, "there's a picture of \"" + word + "\"");
			}
		}
	}
	for (int talk = 0; talk < (int)Talk::_NUM; ++talk)
	{
		for (int k = 0; k < getNumLines((Talk)talk); ++k)
		{
			if (strlen(getLine((Talk)talk, k)) > 42)
				check(false, std::string("fits on the screen: ") + getLine((Talk)talk, k));
		}
	}
	for (int k = 0; k < getNumQuestions(); ++k)
		check(getQuestion(k).mRight >= 0 && getQuestion(k).mRight < 3 && getQuestion(k).mText.size() <= 34, "question " + std::to_string(k) + " is fine");

	{
		// What's in the piles
		Office office;
		office.start(77);
		std::set<std::string> things;
		for (int visits = 0; visits < 200; ++visits)
		{
			office.start((uint32_t)visits * 31);
			while (!office.isOver())
			{
				office.update(Input());
				if (office.mKind == Kind::BALANCE)
					things.insert(office.mPile.begin(), office.mPile.end());
			}
		}
		for (const std::string& thing : things)
		{
			if (n3ds::flickbook::findItem(thing) < 0)
				check(false, "there's a picture of \"" + thing + "\"");
		}
		check(things.size() == 12, "twelve things to balance");
	}

	// Somebody good at it, with the reactions of a human; somebody who only presses everything; and somebody who does nothing
	int solved[3] = { 0, 0, 0 }, forms[3] = { 0, 0, 0 }, failedKind[(int)Kind::_NUM] = { 0 }, seen[(int)Kind::_NUM] = { 0 };
	bool endsInTime = true, sameTwice = false, sumsRight = true, goldIsSafe = true, endsRight = true;
	int endings[3][3] = {};
	const int ROUNDS = 60;
	for (int who = 0; who < 3; ++who)
	{
		for (int round = 0; round < ROUNDS; ++round)
		{
			Office office;
			office.start((uint32_t)(round * 7919 + 13));
			int ticks = 0, wait = 0, lastForm = 0, sinceTurn = 1000;
			Kind last = Kind::_NUM;
			uint32_t dice = (uint32_t)round + 5;
			while (!office.isOver() && ticks < 20000)
			{
				Input input;
				++ticks;
				--wait;
				if (office.mPhase == Phase::WORK && who == 0)
				{
					switch (office.mKind)
					{
						case Kind::STAMP:
							for (const Office::Box& box : office.mBoxes)
								input.mButton = input.mButton || (!box.mIsStamped && std::fabs(box.mX - office.mMarker) < 0.03f && office.mStampTicks > 17);
							break;
						case Kind::SORT:		if (wait <= 0) { input.mDirections[office.mThings[(size_t)office.mDone].mIsGood ? RIGHT : LEFT] = true; wait = 45; }	break;
						case Kind::QUESTION:
							if (office.mPhaseTicks > 150 && wait <= 0)
							{
								input.mDirections[DOWN] = (office.mChoice != office.mQuestion.mRight);
								input.mButton = !input.mDirections[DOWN];
								wait = 15;
							}
							break;
						case Kind::SIGN:		if (wait <= 0) { input.mDirections[office.mPenIsLeft ? LEFT : RIGHT] = true; wait = 11; }	break;
						case Kind::SHRED:		if (wait <= 0) { input.mButton = true; wait = 10; }	break;
						case Kind::HIDE:
							sinceTurn = (office.mLook == Office::Look::AWAY) ? 0 : sinceTurn + 1;
							if (wait <= 0 && sinceTurn < 18) { input.mButton = true; wait = 14; }
							break;
						case Kind::ROUTE:		if (wait <= 0) { input.mDirections[office.mRoute[(size_t)office.mDone]] = true; wait = 22; }	break;
						case Kind::BALANCE:
							if (wait <= 0 && std::fabs(office.mTilt + office.mTiltSpeed * 12.0f) > 0.12f) { input.mDirections[(office.mTilt + office.mTiltSpeed * 12.0f > 0.0f) ? LEFT : RIGHT] = true; wait = 16; }
							break;
						case Kind::SWAT:		if (office.mFlyTicks == FLY_TICKS + 24) input.mDirections[office.mFly] = true;	break;
						case Kind::PAY:
							if (wait <= 0 && office.mPhaseTicks > 50)
							{
								const int left = office.mNeeded - office.mDone;
								input.mDirections[(left >= 10) ? RIGHT : (left >= 5) ? UP : LEFT] = true;
								wait = 20;
							}
							break;
						case Kind::FOLLOW:
							if (office.mSwaps == 0 && office.mSwapTicks > SWAP_TICKS + 20)
							{
								static const Direction WHERE[3] = { LEFT, UP, RIGHT };
								input.mDirections[WHERE[office.mPlaces[office.mRoute[0]]]] = true;
							}
							break;
						case Kind::POUR:		input.mButton = (office.mPourTicks == 0 && office.mLevel > office.mLine - 0.02f);	break;
						default:				break;
					}
				}
				else if (who == 1 && ticks % 6 == 0)
				{
					dice = dice * 1103515245u + 12345u;
					input.mButton = ((dice >> 16) & 1) != 0;
					input.mDirections[(dice >> 18) & 3] = true;
				}
				const int goldBefore = (office.mKind == Kind::HIDE && office.mPhase == Phase::WORK && office.mLook == Office::Look::LOOKS) ? office.mDone : -1;
				office.update(input);
				if (goldBefore >= 0 && office.mPhase == Phase::WORK && office.mDone != goldBefore)
					goldIsSafe = false;
				if (office.mEvents & EVENT_NEW_FORM)
				{
					sameTwice = sameTwice || office.mKind == last || office.mForm != lastForm + 1;
					last = office.mKind;
					lastForm = office.mForm;
					++seen[(int)office.mKind];
					if (office.mKind == Kind::QUESTION && office.mQuestion.mIsSum)
					{
						int a = 0, b = 0;
						char sign = 0;
						sscanf(office.mQuestion.mText.c_str(), "%d %c %d", &a, &sign, &b);
						sumsRight = sumsRight && std::stoi(office.mQuestion.mAnswers[office.mQuestion.mRight]) == ((sign == '+') ? (a + b) : (a - b)) && office.mQuestion.mAnswers[0] != office.mQuestion.mAnswers[1]
									&& office.mQuestion.mAnswers[1] != office.mQuestion.mAnswers[2] && office.mQuestion.mAnswers[0] != office.mQuestion.mAnswers[2];
					}
				}
				if ((office.mEvents & EVENT_FAILED) && who == 0)
					++failedKind[(int)office.mKind];
			}
			endsInTime = endsInTime && ticks == OFFICE_TICKS + TALLY_TICKS;
			solved[who] += office.mSolved;
			forms[who] += office.mForm;
			++endings[who][(int)office.mEnding];
			endsRight = endsRight && (office.mEnding == Office::Ending::LAZY) == (office.mSolved < ENOUGH_FORMS);
			check(office.getRings() <= MAX_RINGS, "not too many rings");
		}
	}
	std::cout << "      forms per visit: good " << (float)solved[0] / ROUNDS << " of " << (float)forms[0] / ROUNDS << ", mashing " << (float)solved[1] / ROUNDS << " of " << (float)forms[1] / ROUNDS << ", nothing " << (float)solved[2] / ROUNDS << " of " << (float)forms[2] / ROUNDS << "; failed by the good one:";
	for (int count : failedKind)
		std::cout << " " << count;
	std::cout << std::endl;
	std::cout << "      good: through the door " << endings[0][(int)Office::Ending::DOOR] << ", window because he feels like it " << endings[0][(int)Office::Ending::MOOD] << ", because of too few " << endings[0][(int)Office::Ending::LAZY] << std::endl;
	check(endsRight, "whoever does too few forms leaves through the window, and nobody else for that reason");
	check(endings[2][(int)Office::Ending::LAZY] == ROUNDS, "above all whoever does nothing");
	check(endings[0][(int)Office::Ending::MOOD] > ROUNDS / 4 && endings[0][(int)Office::Ending::DOOR] > ROUNDS / 4, "and about half of the good ones, because he feels like it");
	check(endsInTime, "a minute of taxes is a minute, then he counts");
	check(!sameTwice, "never the same kind twice in a row");
	check(*std::min_element(std::begin(seen), std::end(seen)) > ROUNDS, "every kind of form gets its turn");
	check(sumsRight, "the sums are right, with three different answers");
	check(goldIsSafe, "no gold moves while the inspector is looking");
	check(solved[0] >= forms[0] * 9 / 10 - ROUNDS, "whoever knows how can do nearly all of them");
	check(solved[0] >= ROUNDS * 7, "and there are quite a few in a minute");
	check(solved[1] * 2 < forms[1], "pressing everything isn't enough");
	check(solved[2] == 0, "and nothing gets done by itself");
}

static void goalHunt()
{
	using namespace n3ds::goalhunt;
	int least = 99;
	bool isInside = true, isApart = true;
	for (int k = 0; k < getNumActs(); ++k)
	{
		const Act& act = getAct(k);
		for (const uint8_t who : { ANYONE_ELSE, KNUCKLES, BOTH })
		{
			// All of them once before the first one again
			std::vector<const Spot*> seen;
			for (int moves = 0; moves < 40; ++moves)
			{
				const Spot& spot = getSpot(k, 1234 + (uint32_t)k, moves, who);
				if (std::find(seen.begin(), seen.end(), &spot) != seen.end())
					break;
				seen.push_back(&spot);
				isInside = isInside && (spot.mWho & who) == who && spot.mX < act.mEndX && spot.mX > 100 && spot.mY > 80 && spot.mY < 0x1000;
			}
			least = std::min(least, (int)seen.size());
			for (size_t a = 0; a < seen.size(); ++a)
				for (size_t b = 0; b < a; ++b)
					isApart = isApart && (std::abs(seen[a]->mX - seen[b]->mX) + std::abs(seen[a]->mY - seen[b]->mY) > 300);
		}
	}
	check(least >= 9 && isInside && isApart, "Secret Goal: " + std::to_string(getNumActs()) + " acts, at least " + std::to_string(least) + " places in each, for everybody and well apart");
	bool isSpread = true;
	std::set<int> firstParts;
	for (uint32_t k = 0; k < 60; ++k)
	{
		const Plan plan = makePlan(k * 131);
		int parts = 0;
		for (int i = 0; i < NUM_ROUNDS; ++i)
		{
			const int part = getPart(plan.mSeed, i);
			parts |= 1 << part;
			const Act& act = getAct(plan.mActs[i]);
			const Spot& spot = getSpot(plan.mActs[i], plan.mSeed + (uint32_t)i * 7919, 0, BOTH, part);
			isSpread = isSpread && (int)(&spot - act.mSpots) * 3 / act.mNumSpots == part;
			std::set<const Spot*> all;
			for (int moves = 0; moves < 9; ++moves)
				all.insert(&getSpot(plan.mActs[i], plan.mSeed + (uint32_t)i * 7919, moves, BOTH, part));
			isSpread = isSpread && all.size() == 9;
		}
		isSpread = isSpread && parts == 7;
		firstParts.insert(getPart(plan.mSeed, 0));
	}
	check(isSpread && firstParts.size() == 3, "Secret Goal: one close to the start, one in the middle and one far away, in any order");
	std::set<int> zones;
	bool isDifferent = true;
	for (uint32_t k = 0; k < 300; ++k)
	{
		const Plan plan = makePlan(k * 977);
		for (int i = 0; i < NUM_ROUNDS; ++i)
		{
			zones.insert(getAct(plan.mActs[i]).mZone);
			for (int j = 0; j < i; ++j)
				isDifferent = isDifferent && getAct(plan.mActs[i]).mZone != getAct(plan.mActs[j]).mZone;
		}
	}
	check(isDifferent && zones.size() == 11, "three different zones each time, and all of them come up");
	bool isRising = true;
	for (float distance = 10.0f; distance < 6000.0f; distance += 10.0f)
		isRising = isRising && getHeat(distance) >= getHeat(distance + 10.0f) && getWarmth(distance) >= getWarmth(distance + 10.0f) && (getBeepPause(distance + 10.0f) == 0 || getBeepPause(distance) <= getBeepPause(distance + 10.0f));
	check(isRising && getBeepPause(5000.0f) == 0 && getBeepPause(50.0f) > 5, "the closer, the hotter, and the faster it beeps");
	bool isClearer = true;
	for (int k = 1; k < NUM_CLUES; ++k)
		isClearer = isClearer && getPhotoBlock(k) < getPhotoBlock(k - 1);
	check(isClearer && getPhotoBlock(NUM_CLUES - 1) == 1 && CLUE_FRAMES * (NUM_CLUES - 1) < MOVE_FRAMES, "the photo gets clear before the goal moves away");
	Record record;
	check(record.onHunt(5, 3, 7, 9000) && record.mBest == 9000 && record.mFound == 3 && record.onHunt(5, 2, 5, 400) && record.mBest == 9000, "only a hunt with all three can be a record");
	check(record.onHunt(5, 3, 9, 8000) && !record.onHunt(5, 3, 9, 8500) && record.mBest == 8000 && record.onHunt(6, 1, 1, 0) && !record.onHunt(6, 0, 0, 0), "three hunts a day are paid");
	Record copy;
	copy.fromText(record.toText());
	check(copy.toText() == record.toText() && copy.mMostStars == 9, "the record is saved: " + record.toText().substr(0, record.toText().length() - 1));
	copy.fromText("1 2 x");
	check(copy.mFound == 0, "a damaged file starts over");
}

void zoneHunt()
{
	// Hide and Seek inside of the zones, in a made-up act: ground with hills, platforms, a wall and a spring
	using namespace n3ds::zonehunt;
	using n3ds::hidenav::Solid;
	const int WIDTH = 2400, HEIGHT = 1200;
	const auto level = [&](int x, int y)
	{
		if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT)
			return Solid::NO;
		const int ground = 1000 + (int)(24.0f * std::sin((float)x * 0.01f));
		if (y >= ground || (x >= 1700 && x < 1732 && y >= ground - 70))
			return Solid::ALL;
		if (y >= 900 && y < 908 && (x / 160) % 3 == 1)
			return Solid::FROM_ABOVE;
		return (y >= 700 && y < 716 && x >= 900 && x < 1300) ? Solid::FROM_ABOVE : Solid::NO;
	};
	std::vector<n3ds::hidenav::Spring> springs(1);
	springs[0].mX = 1100;
	springs[0].mY = 990;
	springs[0].mIsStrong = true;
	n3ds::hidenav::Map map;
	const int nodes = map.build(getArea(1000, 990, WIDTH, HEIGHT), 1000, 990, level, springs);
	check(nodes >= 30, "there's a way to a lot of places: " + std::to_string(nodes));

	int wins = 0;
	int rounds = 0;
	bool isSame = true;
	bool isInside = true;
	for (uint32_t seed = 1; seed <= 24; ++seed)
	{
		Setup setup;
		setup.mNumPlayers = 4 + (int)seed % 9;
		setup.mNumSeekers = 1 + setup.mNumPlayers / 5;
		setup.mNumReal = 0;
		setup.mSeed = seed;
		setup.mStartX = 1000.0f;
		setup.mStartY = 990.0f;
		Game game, again;
		if (!game.start(setup, map) || !again.start(setup, map))
			continue;
		++rounds;
		int frames = 0;
		while (game.getPhase() != Phase::OVER && ++frames < 60 * 60 * 15)
		{
			game.update();
			again.update();
			for (size_t k = 0; k < game.getPlayers().size(); ++k)
			{
				const Player& player = game.getPlayers()[k];
				isSame = isSame && player.mX == again.getPlayers()[k].mX && player.mY == again.getPlayers()[k].mY && player.mKind == again.getPlayers()[k].mKind;
				isInside = isInside && player.mX >= 0.0f && player.mX < (float)WIDTH && player.mY > 0.0f && player.mY < (float)HEIGHT;
			}
		}
		check(game.getPhase() == Phase::OVER, "round " + std::to_string(seed) + " ends");
		int winners = 0;
		int goal = 0;
		for (int k = 0; k < (int)game.getPlayers().size(); ++k)
		{
			winners += game.hasWon(k) ? 1 : 0;
			goal += (game.hasWon(k) && game.getPlayers()[k].mSoughtFirst) ? 1 : 0;
		}
		check(winners > 0, "somebody wins round " + std::to_string(seed));
		check((goal > 0) == (game.countFound() >= game.getGoal()), "the first seekers win with half of them, in round " + std::to_string(seed));
		wins += (goal > 0) ? 1 : 0;
	}
	check(rounds == 24, "there's room for everybody");
	check(isSame, "the same seed is the same round");
	check(isInside, "nobody leaves the act");
	check(wins >= 3 && wins <= 23, "both sides can win: the seekers won " + std::to_string(wins) + " of 24");
	std::printf("Zone hunt: %d places, the seekers won %d of %d\n", nodes, wins, rounds);

	// Whose part it is, with several real ones
	for (uint32_t seed = 1; seed <= 12; ++seed)
	{
		for (int role = 0; role < 4; ++role)
		{
			Setup setup;
			setup.mNumPlayers = 8;
			setup.mNumSeekers = 2;
			setup.mNumReal = 3;
			setup.mRole = (Role)role;
			setup.mSeed = seed;
			setup.mStartX = 1000.0f;
			setup.mStartY = 990.0f;
			Game game;
			game.start(setup, map);
			int real = 0;
			int all = 0;
			for (int k = 0; k < 8; ++k)
			{
				all += game.getPlayers()[k].mSeeks ? 1 : 0;
				real += (k < 3 && game.getPlayers()[k].mSeeks) ? 1 : 0;
			}
			check((role == (int)Role::HIDE) ? (real == 0 && all == 2) : (role == (int)Role::SEEK) ? (real >= 1 && all == 2) : (role == (int)Role::ALL_SEEK) ? (real == 3 && all == 3) : (all == 2), "the parts are as wished: " + std::to_string(role));
		}
	}

	// Several consoles, over wireless that loses, doubles and swaps packets. Everybody runs around in their own act
	struct Console
	{
		n3ds::spynet::Session mSession;
		Game mGame;
		uint8_t mRound = 0;
		uint32_t mRandom = 1;
		float mX = 1000.0f, mSpeed = 0.0f, mUp = 0.0f, mFall = 0.0f;
		std::map<uint32_t, uint32_t> mChecksums;
		uint32_t mSteps = 0;
		bool mIsOn = true;
	};
	struct InAir { uint64_t mTime; size_t mTo; std::vector<uint8_t> mData; };
	for (int consoles = 2; consoles <= 6; consoles += 2)
	{
		const std::string who = std::to_string(consoles) + " consoles in a zone";
		std::vector<Console> all((size_t)consoles);
		for (int k = 0; k < consoles; ++k)
		{
			all[k].mSession = n3ds::spynet::Session(k == 0, 100 + k, "Console " + std::to_string(k), 9, (uint8_t)k);
			all[k].mRandom = 500 + k * 91;
		}
		std::vector<InAir> air;
		uint32_t random = 99;
		const auto roll = [](uint32_t& state, uint32_t range) { state = state * 1103515245u + 12345u; return (state >> 8) % range; };
		uint64_t now = 5000;
		size_t largest = 0;
		size_t bytes = 0;
		int different = 0, compared = 0, stalled = 0, farAway = 0;
		int64_t lateness = 0;
		n3ds::spynet::Settings settings;
		settings.mMap = 9;
		settings.mSpot = 17;
		settings.mSpecials = 4;
		const auto start = [&](Console& console)
		{
			console.mRound = console.mSession.getRound();
			Setup setup;
			setup.mNumPlayers = 8;
			setup.mNumSeekers = 2;
			setup.mNumKinds = 5;
			setup.mNumReal = (int)console.mSession.getRoundPeople().size();
			setup.mSeed = console.mSession.getSeed();
			setup.mStartX = 1000.0f;
			setup.mStartY = 990.0f;
			console.mGame.start(setup, map);
			console.mSteps = 0;
			console.mChecksums.clear();
			console.mSession.setLoaded();
		};
		const auto play = [&](Console& console)
		{
			// Runs, jumps, presses everything
			if (roll(console.mRandom, 50) == 0)
				console.mSpeed = ((float)roll(console.mRandom, 13) - 6.0f);
			if (console.mUp == 0.0f && roll(console.mRandom, 90) == 0)
				console.mFall = -6.5f;
			const Player& me = console.mGame.getPlayers()[console.mSession.getMyIndex()];
			if (me.mKind < 0)
				console.mX = std::max(100.0f, std::min(console.mX + console.mSpeed, 1650.0f));
			console.mUp += -console.mFall;
			console.mFall = (console.mUp <= 0.0f) ? 0.0f : (console.mFall + 0.22f);
			console.mUp = std::max(console.mUp, 0.0f);
			n3ds::spynet::Frame frame;
			frame.mPlace.mX = (uint16_t)console.mX;
			frame.mPlace.mY = (uint16_t)(1000.0f + 24.0f * std::sin(console.mX * 0.01f) - console.mUp);
			frame.mPlace.mFlags = (console.mUp == 0.0f ? n3ds::spynet::Place::ON_GROUND : 0) | (console.mSpeed < 0.0f ? n3ds::spynet::Place::FACES_LEFT : 0);
			frame.mPlace.mKind = (uint8_t)roll(console.mRandom, 5);
			frame.mPlace.mSprite = (uint16_t)(0x100 + roll(console.mRandom, 4));
			frame.mPlace.mTurn = (uint8_t)((roll(console.mRandom, 3) == 0) ? 0x20 : 0);
			frame.mInput.mUse = (roll(console.mRandom, 100) == 0);
			frame.mInput.mOther = (roll(console.mRandom, 700) == 0);
			frame.mInput.mJump = (roll(console.mRandom, 400) == 0);
			return frame;
		};
		const auto step = [&](Console& console, const std::vector<n3ds::spynet::Frame>& frames)
		{
			for (int k = 0; k < (int)frames.size(); ++k)
			{
				if (frames[k].mCommand.mKind == n3ds::spygame::Command::LEAVE)
					console.mGame.leave(k);
				const Player& player = console.mGame.getPlayers()[k];
				if (!player.mIsReal)
					continue;
				const n3ds::spynet::Place& place = frames[k].mPlace;
				Input input;
				input.mX = (place.mX == 0) ? player.mX : (float)place.mX;
				input.mY = (place.mX == 0) ? player.mY : (float)place.mY;
				input.mIsOnGround = (place.mFlags & n3ds::spynet::Place::ON_GROUND) != 0;
				input.mFacesLeft = (place.mFlags & n3ds::spynet::Place::FACES_LEFT) != 0;
				input.mKind = place.mKind;
				input.mSprite = place.mSprite;
				input.mTurn = place.mTurn;
				input.mAction = frames[k].mInput.mUse;
				input.mWhistle = frames[k].mInput.mOther;
				input.mLeaves = frames[k].mInput.mJump;
				console.mGame.setInput(k, input);
			}
			console.mGame.update();
			const uint32_t checksum = console.mGame.getChecksum();
			console.mChecksums[++console.mSteps] = checksum;
			if (console.mSteps % n3ds::spynet::Session::CHECK_EVERY == 0)
				console.mSession.addChecksum(console.mSteps, checksum);
			if (&console != &all[0])
			{
				++compared;
				different += (all[0].mChecksums[console.mSteps] != checksum) ? 1 : 0;
				lateness += (int64_t)all[0].mSteps - (int64_t)console.mSteps;
			}
		};
		const auto run = [&](uint64_t duration)
		{
			const uint64_t end = now + duration;
			for (; now < end; ++now)
			{
				for (size_t k = 0; k < all.size(); ++k)
				{
					Console& console = all[k];
					if (!console.mIsOn)
						continue;
					n3ds::spynet::Session& session = console.mSession;
					if (session.getRound() != console.mRound && session.getMyIndex() >= 0 && now % 1000 == k * 100)
						start(console);
					const bool isOn = (console.mRound != 0 && console.mRound == session.getRound() && session.isInRound() && console.mGame.getPhase() != Phase::OVER);
					if (isOn && (now + k * 5) % 17 == 0 && session.isEverybodyLoaded(now))
					{
						if (session.isHost())
							step(console, session.addStep(play(console), now));
						else
						{
							session.setInput(play(console));
							std::vector<n3ds::spynet::Frame> frames;
							bool any = false;
							for (int i = 0; i < (session.getNumWaiting() > 6 ? 2 : 1) && session.takeStep(frames); ++i)
							{
								step(console, frames);
								any = true;
							}
							stalled += any ? 0 : 1;
						}
					}
					if ((now + k * 7) % 25 == 0)
					{
						const std::vector<uint8_t> packet = session.makePacket(now);
						largest = std::max(largest, packet.size());
						bytes += packet.size();
						for (size_t to = 0; to < all.size(); ++to)
						{
							if (to == k)
								continue;
							if (roll(random, 100) >= 15)
								air.push_back({ now + 2 + ((roll(random, 20) == 0) ? 90 : roll(random, 12)), to, packet });
							if (roll(random, 10) == 0)
								air.push_back({ now + 60, to, packet });
						}
					}
				}
				for (size_t k = 0; k < air.size(); )
				{
					if (air[k].mTime > now)
					{
						++k;
						continue;
					}
					if (all[air[k].mTo].mIsOn)
						all[air[k].mTo].mSession.onPacket(air[k].mData.data(), air[k].mData.size(), now);
					air.erase(air.begin() + k);
				}
			}
		};
		run(4000);
		bool isAboard = true;
		for (const Console& console : all)
			isAboard = isAboard && console.mSession.isAboard();
		check(isAboard, who + ": everybody comes aboard");
		int over = 0;
		for (int round = 1; round <= 2; ++round)
		{
			all[0].mSession.setSettings(settings);
			all[0].mSession.startRound(round * 577);
			const size_t bytesBefore = bytes;
			const uint64_t timeBefore = now;
			run(1500);			// Until they've all loaded
			for (int k = 0; k < 60 * 12 && all[0].mGame.getPhase() != Phase::OVER; ++k)
			{
				run(1000);
				if (k == 0)
					continue;
				for (const Console& console : all)
					check(k != 2 || (console.mSession.getRoundSettings().mSpot == 17 && console.mSession.getRoundSettings().mMap == 9), who + ": all know the place");
				if (all[0].mGame.getPhase() == Phase::OVER)
					break;
				// Where they are over there, seen from here
				for (int i = 0; i < consoles && k > 3; ++i)
				{
					const Player& seen = all[0].mGame.getPlayers()[(size_t)all[(size_t)i].mSession.getMyIndex()];
					farAway += (std::fabs(seen.mX - all[(size_t)i].mX) > 110.0f && seen.mKind < 0) ? 1 : 0;
				}
			}
			RMX_LOG_INFO(who << ": " << (int)((bytes - bytesBefore) * 1000 / std::max<uint64_t>(now - timeBefore, 1)) << " bytes per second sent by all of them");
			run(3000);
			bool same = true;
			for (const Console& console : all)
				same = same && console.mGame.getPhase() == Phase::OVER && console.mGame.getChecksum() == all[0].mGame.getChecksum() && console.mGame.countFound() == all[0].mGame.countFound();
			over += same ? 1 : 0;
			all[0].mSession.endRound();
			run(500);
		}
		check(over == 2, who + ": two rounds, all end the same way");
		check(different == 0 && compared > 5000, who + ": the same in each of " + std::to_string(compared) + " steps");
		check(largest < 1450, who + ": the packets fit in, the largest one has " + std::to_string(largest) + " bytes");
		check(stalled * 12 < compared && lateness < (int64_t)compared * 20, who + ": hardly any waiting (" + std::to_string(stalled) + "), " + std::to_string(lateness * 17 / std::max(compared, 1)) + " ms behind");
		check(farAway == 0, who + ": everybody's where they are on their own console");
		if (consoles > 2)
		{
			all[0].mSession.startRound(4711);
			run(9000);
			const int gone = all[1].mSession.getMyIndex();
			all[1].mSession.leave();
			run(400);
			all[1].mIsOn = false;
			run(2000);
			check(!all[0].mGame.getPlayers()[(size_t)gone].mIsReal && !all[2].mGame.getPlayers()[(size_t)gone].mIsReal && different == 0, who + ": somebody leaves, and becomes a CPU everywhere");
		}
	}
}

void spyHunt()
{
	using namespace n3ds::spygame;
	{
		// What it brings: XP and rings, but no win as crew or spy, and it doesn't bring Wawario any closer
		Record record;
		Record::Result result;
		result.mIsHunt = true;
		result.mWon = true;
		result.mHuntXp = 31;
		const int dry = record.mDry;
		const uint32_t rings = record.onResult(7, result);
		check(record.mLastXp == 20 + 25 + 31 && rings == 60 + (uint32_t)(hats::getLevel(76) - 1) * 50 && record.mCrewWins + record.mSpyWins + record.mOtherWins == 0 && record.mDry == dry, "hide and seek brings XP and rings, and doesn't count as a win for the crew");
	}
	int places = 0;
	bool allFree = true;
	for (int map = 0; map < NUM_MAPS; ++map)
	{
		Game game;
		Setup setup;
		setup.mIsHunt = true;
		setup.mHasRoles = false;
		setup.mMap = map;
		setup.mPlayers = 10;
		setup.mSpies = 1;
		setup.mSeed = 5 + map;
		game.start(setup);
		std::vector<int> perRoom((size_t)getMap().getNumRooms(), 0);
		for (const Thing& thing : game.getThings())
			++perRoom[thing.mRoom];
		for (int room = 0; room < getMap().getNumRooms(); ++room)
		{
			allFree = allFree && (getMap().hasRoom(room) ? (perRoom[room] >= 2) : (perRoom[room] == 0));
			if (getMap().hasRoom(room) && perRoom[room] < 2)
				RMX_LOG_INFO("Map " << map << ", room " << room << ": only " << perRoom[room]);
		}
		places += (int)game.getThings().size();
	}
	check(allFree, "every room of all maps has at least two things to hide behind (" + std::to_string(places) + " in all)");

	const struct { int mPlayers, mSpies; } GROUPS[] = { { 6, 1 }, { 8, 1 }, { 10, 1 }, { 15, 2 }, { 20, 3 } };
	for (const auto& group : GROUPS)
	{
		const int NUM = 70;
		int allFound = 0;
		int enough = 0;
		int hidden = 0;
		int finds = 0;
		int64_t seconds = 0;
		int firstFind = 0;
		int neverHid = 0;
		int moves = 0;
		int disguises = 0;
		int whistles = 0;
		int stuck = 0;
		bool sane = true;
		int events[64] = { 0 };
		const auto before = std::chrono::steady_clock::now();
		int64_t ticks = 0;
		for (int seed = 1; seed <= NUM; ++seed)
		{
			Game game;
			Setup setup;
			setup.mIsHunt = true;
			setup.mHasRoles = false;
			setup.mAllBots = true;
			setup.mMap = seed % NUM_MAPS;
			setup.mPlayers = group.mPlayers;
			setup.mSpies = group.mSpies;
			setup.mSeed = (uint32_t)seed * 7919;
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			int first = 0;
			float walked[MAX_PLAYERS] = { 0 };
			while (game.getPhase() != Phase::OVER && game.getTick() < 60000)
			{
				game.update(inputs);
				EventInfo event;
				while (game.takeEvent(event))
				{
					++events[(int)event.mEvent];
					if (event.mEvent == Event::FOUND && first == 0)
						first = (int)game.getTick();
				}
				if (game.getPhaseTicks() == hunt::HIDE_TICKS)
				{
					for (int k = 0; k < game.getNumPlayers(); ++k)
						neverHid += (!game.getPlayer(k).mSeeks && game.getPlayer(k).mBehind < 0 && game.getPlayer(k).mDisguise == 0) ? 1 : 0;
				}
				for (int k = 0; k < game.getNumPlayers(); ++k)
				{
					const Player& player = game.getPlayer(k);
					sane = sane && !(player.mSeeks && (player.mBehind >= 0 || player.mDisguise != 0)) && player.mX > 0.0f && player.mX < (float)getMap().getWidth();
					if (player.mSeeks && game.getPhaseTicks() > hunt::HIDE_TICKS)
						walked[k] += std::fabs(player.mSpeedX);
				}
			}
			ticks += game.getTick();
			allFound += (game.getEnding() == Ending::ALL_FOUND) ? 1 : 0;
			hidden += game.countHidden();
			finds += game.getNumPlayers() - game.countHidden() - group.mSpies;
			firstFind += (first > 0) ? (first - hunt::HIDE_TICKS) / 60 : 200;
			seconds += (int64_t)game.getTick() / 60;
			enough += (game.countFound() >= game.getHuntGoal()) ? 1 : 0;
			for (int k = 0; k < game.getNumPlayers(); ++k)
			{
				if (game.getPlayer(k).mSoughtFirst && walked[k] < std::min(1500.0f, (float)(game.getTick() - hunt::HIDE_TICKS) / 60.0f * 25.0f))
				{
					++stuck;
					RMX_LOG_INFO("Seeker hardly walked: seed " << seed << ", map " << setup.mMap << ", " << walked[k] << " after " << game.getTick() / 60 << " s, " << game.countHidden() << " hidden, at " << game.getPlayer(k).mX << ", " << game.getPlayer(k).mY);
				}
			}
		}
		const int us = (int)(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - before).count() / std::max<int64_t>(ticks, 1));
		RMX_LOG_INFO(group.mPlayers << " with " << group.mSpies << ": all found " << allFound * 100 / NUM << " %, still hidden " << (float)hidden / (float)NUM << ", found " << (float)finds / (float)NUM << ", the first after " << firstFind / NUM << " s, " << seconds / NUM << " s in all, not in time " << (float)neverHid / (float)NUM
			<< ", searches " << events[(int)Event::SEARCHES] / NUM << ", empty " << events[(int)Event::EMPTY] / NUM << ", disguises " << events[(int)Event::DISGUISED] / NUM << ", whistles " << events[(int)Event::WHISTLE] / NUM << ", " << us << " us a tick");
		(void)moves; (void)disguises; (void)whistles;
		check(sane && stuck == 0, std::to_string(group.mPlayers) + " with " + std::to_string(group.mSpies) + " seekers: nobody gets lost");
		const int stillHidden = hidden * 100 / (NUM * (group.mPlayers - group.mSpies));
		check(enough * 100 / NUM >= 40 && enough * 100 / NUM <= 95 && stillHidden >= 15 && stillHidden <= 60, "... and both sides win often enough: the seekers in " + std::to_string(enough * 100 / NUM) + " %, whoever hides in " + std::to_string(stillHidden) + " %");
	}
}

static void spyHats()
{
	using namespace n3ds::spygame;
	bool allThere = true;
	bool drawn = true;
	std::set<std::string> names;
	std::set<int> levels;
	std::ofstream sheet(gOut + "/spy_hats.ppm", std::ios::binary);
	const int CELL = 34;
	std::vector<uint32_t> all(CELL * 8 * CELL * 3, 0xff907060);
	for (int hat = 1; hat < hats::NUM_HATS; ++hat)
	{
		const hats::Info& info = hats::getInfo(hat);
		names.insert(info.mName);
		if (info.mLevel > 0)
			levels.insert(info.mLevel);
		allThere = allThere && info.mWidth > 4 && info.mWidth <= hats::MAX_SIZE && info.mHeight > 4 && info.mHeight <= hats::MAX_SIZE && info.mDepth < 18 && strlen(info.mText) < 60 && !hats::getHint(hat).empty();
		for (int frame = 0; frame < 2; ++frame)
		{
			std::vector<uint32_t> pixels(info.mWidth * info.mHeight, 1);
			hats::paint(hat, frame, pixels.data());
			int count = 0;
			for (const uint32_t pixel : pixels)
			{
				drawn = drawn && (pixel == 0 || (pixel >> 24) == 0xff);
				count += (pixel != 0) ? 1 : 0;
			}
			drawn = drawn && count * 5 > (int)pixels.size();
			for (int k = 0; k < (int)pixels.size() && frame == 0; ++k)
			{
				if (pixels[k] != 0)
					all[(hat % 8 * CELL + 2 + k % info.mWidth) + (hat / 8 * CELL + 2 + k / info.mWidth) * CELL * 8] = pixels[k];
			}
		}
	}
	sheet << "P6\n" << CELL * 8 * 3 << " " << CELL * 3 * 3 << "\n255\n";
	for (int y = 0; y < CELL * 9; ++y)
	{
		for (int x = 0; x < CELL * 24; ++x)
		{
			const uint32_t pixel = all[x / 3 + y / 3 * CELL * 8];
			sheet << (char)pixel << (char)(pixel >> 8) << (char)(pixel >> 16);
		}
	}
	check(allThere && names.size() == hats::NUM_HATS - 1 && levels.size() == hats::NUM_HATS - 3, "all hats have a name, a picture and a level of their own");
	check(drawn, "... and every pixel of them has a color");

	bool rises = true;
	for (int level = 2; level < 60; ++level)
		rises = rises && hats::getLevel(hats::getXpFor(level)) == level && hats::getLevel(hats::getXpFor(level) - 1) == level - 1 && hats::getXpFor(level + 1) - hats::getXpFor(level) >= hats::getXpFor(level) - hats::getXpFor(level - 1);
	check(rises, "levels: 5 with " + std::to_string(hats::getXpFor(5)) + ", 10 with " + std::to_string(hats::getXpFor(10)) + ", 30 with " + std::to_string(hats::getXpFor(30)));

	Record record;
	const auto count = [&](int month)
	{
		int number = 0;
		for (int hat = 0; hat < hats::NUM_HATS; ++hat)
			number += hats::isUnlocked(hat, record, month) ? 1 : 0;
		return number;
	};
	check(count(6) == 1 && count(12) == 2 && hats::isUnlocked(hats::SANTA, record, 12), "at first there's no hat, except for one in December");
	int rounds = 0;
	while (!hats::isUnlocked(hats::GAMER, record, 6) && rounds < 100)
	{
		Record::Result result = makeResult(rounds % 4 == 0, rounds % 2 == 0, (rounds % 4 == 0) ? 3 : 0, 1);
		result.mJobs = 4;
		record.onResult(20270101 + rounds++ / 6, result);
	}
	check(rounds >= 3 && rounds <= 8, "the GAMER cap takes " + std::to_string(rounds) + " rounds");
	check(!hats::isUnlocked(hats::SPARK, record, 6) && !hats::isUnlocked(hats::GARLIC, record, 6), "the secret ones are still secret");
	Record::Result jester = makeResult(false, true);
	jester.mWasOther = true;
	record.onResult(20270103, jester);
	record.mVisits = 3;
	record.mHat = hats::GAMER;
	Record copy;
	copy.fromText(record.toText());
	check(hats::isUnlocked(hats::SPARK, copy, 6) && hats::isUnlocked(hats::GARLIC, copy, 6) && copy.mHat == hats::GAMER && copy.mXp == record.mXp, "... until they aren't, and all of it is kept");
	copy.fromText("eggspionage 1\ntotal=10 4 2 3 4\npaid=1 1\nvisits=1\ndry=2\n");
	check(copy.mXp > 300 && copy.mHat == 0 && hats::getLevel(copy.mXp) >= 5, "whoever has already played a lot starts at level " + std::to_string(hats::getLevel(copy.mXp)));
	int dressed = 0;
	bool same = true;
	for (int k = 0; k < 2000; ++k)
	{
		const int hat = hats::getForCpu(1234567u * (uint32_t)(k / 20 + 1), k % 20);
		same = same && hat == hats::getForCpu(1234567u * (uint32_t)(k / 20 + 1), k % 20) && hat < hats::GARLIC;
		dressed += (hat != 0) ? 1 : 0;
	}
	check(same && dressed > 400 && dressed < 900, std::to_string(dressed / 20) + " % of the CPUs wear something, but none of the secret ones");
}

static void spyRounds()
{
	using namespace n3ds::spygame;
	int crewWins = 0;
	int endings[6] = { 0 };
	int stuck = 0;
	int doubles = 0;
	int firstWait = 1 << 20;
	int captures = 0;
	int crowded = 0;
	int crowdedHall = 0;
	std::vector<int> playTimes;
	uint32_t lastCapture = 0;
	int tricks = 0;
	int longest = 0;
	int outside = 0;
	int meetings[3] = { 0 };
	int thrown[3] = { 0 };
	int tense[3] = { 0 };
	int swells = 0;
	int talks = 0;
	std::set<int> rooms;
	const int ROUNDS = 300;
	for (int seed = 1; seed <= ROUNDS; ++seed)
	{
		Game game;
		Setup setup;
		setup.mAllBots = true;
		setup.mSeed = (uint32_t)seed;
		game.start(setup);
		Input inputs[MAX_PLAYERS];
		float lastX[MAX_PLAYERS] = { 0.0f };
		int still[MAX_PLAYERS] = { 0 };
		int ticks = 0;
		Tension tension;
		int playing = 0;
		bool caught = false;
		int lastTense = 0;
		while (game.getPhase() != Phase::OVER && ++ticks < 30 * 60 * TICKS)
		{
			game.update(inputs);
			const int now = tension.update(game);
			if (game.getPhase() == Phase::TALKING)
			{
				talks += (game.getPhaseTicks() == 1) ? 1 : 0;
				++tense[now];
				swells += (now > lastTense) ? 1 : 0;
			}
			lastTense = now;
			playing += (game.getPhase() == Phase::PLAYING) ? 1 : 0;
			EventInfo info;
			while (game.takeEvent(info))
			{
				if (info.mEvent == Event::CAPTURE)
				{
					if (!caught && !game.getPlayer(info.mWho).mIsSpy && !game.isNeutral(info.mWho))		// (A sheriff may have known right away)
					{
						if (playing < 10 * TICKS)
							RMX_LOG_INFO("Early capture: seed " << seed << ", " << (int)game.getPlayer(info.mWho).mRole);
						firstWait = std::min(firstWait, playing);
					}
					caught = true;
					++captures;
					int around = 0;
					for (int k = 0; k < game.getNumPlayers(); ++k)
						around += (k != info.mWho && !game.getPlayer(k).mIsOut && game.getPlayer(k).getRoom() == game.getPlayer(info.mWho).getRoom()) ? 1 : 0;
					crowded += (around >= 4) ? 1 : 0;			// The spy, and at least three others
					crowdedHall += (around >= 4 && game.getPlayer(info.mWho).getRoom() == getMap().mHall) ? 1 : 0;
					doubles += (lastCapture != 0 && game.getTick() > lastCapture && game.getTick() - lastCapture < 40) ? 1 : 0;
					lastCapture = game.getTick();
				}
				tricks += (info.mEvent == Event::TRICK) ? 1 : 0;
				if (info.mEvent != Event::THROWN)
					continue;
				for (int spy = 0; spy < game.getNumPlayers(); ++spy)
				{
					if (!game.getPlayer(spy).mIsSpy || (game.getPlayer(spy).mIsOut && spy != info.mWho))
						continue;
					int witnesses = 0;
					for (int k = 0; k < game.getNumPlayers(); ++k)
						witnesses += (!game.getPlayer(k).mIsOut && game.hasWitnessed(k, spy)) ? 1 : 0;
					++meetings[std::min(witnesses, 2)];
					thrown[std::min(witnesses, 2)] += (spy == info.mWho) ? 1 : 0;
				}
			}
			if (game.getPhase() != Phase::PLAYING && playing > 0)
			{
				playTimes.push_back(playing);
				playing = 0;
				caught = false;
			}
			for (int k = 0; k < game.getNumPlayers(); ++k)
			{
				const Player& player = game.getPlayer(k);
				if (player.mX < 0.0f || player.mX > (float)getMap().getWidth() || player.mY < 0.0f || player.mY > (float)getFloor(getMap().mDecks - 1))
					++outside;
				rooms.insert(player.getRoom());
				const bool waits = (game.getPhase() != Phase::PLAYING || player.mStation >= 0 || player.mRepairs || player.mWatch != 0 || player.mVent >= 0 || player.mIsOut);
				still[k] = (waits || player.mX != lastX[k]) ? 0 : (still[k] + 1);
				lastX[k] = player.mX;
				if (still[k] == 20 * TICKS)
				{
					++stuck;
					RMX_LOG_INFO("Stuck: seed " << seed << ", player " << k << (player.mIsSpy ? " (spy)" : "") << " at " << player.mX << ", " << player.mY << " in " << getRoomName(player.getRoom()));
				}
			}
		}
		longest = std::max(longest, ticks / TICKS);
		++endings[(int)game.getEnding()];
		crewWins += game.hasCrewWon() ? 1 : 0;
	}
	const int percent = crewWins * 100 / ROUNDS;
	const auto getShare = [&](int k) { return thrown[k] * 100 / std::max(meetings[k], 1); };
	check(endings[0] == 0 && longest < 13 * 60, "all " + std::to_string(ROUNDS) + " rounds end, the longest after " + std::to_string(longest) + " s");
	check(percent >= 45 && percent <= 80, "the crew wins " + std::to_string(percent) + " % of them");
	check(endings[(int)Ending::WORK_DONE] > 0 && endings[(int)Ending::SPIES_OUT] > 0 && endings[(int)Ending::FEW_LEFT] > 0, "... in different ways");
	check(stuck <= 2 && outside == 0, "nobody gets stuck (" + std::to_string(stuck) + ") or leaves the ship");
	std::string unused;
	for (int k = 0; k < getMap().getNumRooms(); ++k)
		unused += (rooms.count(k) || !getMap().hasRoom(k)) ? std::string() : (std::string(", nobody was in: ") + getRoomName(k) + " " + std::to_string(k));
	check(unused.empty(), "all rooms are used" + unused);
	RMX_LOG_INFO("Endings: work " << endings[1] << ", spies out " << endings[2] << ", few left " << endings[3] << ", engine " << endings[4] << ", secret jobs " << endings[5]);
	check(tricks > ROUNDS / 2, "the spies do " + std::to_string(tricks) + " of their secret jobs");
	const int talking = tense[0] + tense[1] + tense[2];
	check(tense[0] * 100 / talking >= 30 && tense[2] * 100 / talking >= 10 && tense[2] * 100 / talking <= 40, "the meetings are calm for " + std::to_string(tense[0] * 100 / talking) + " %, tense for " + std::to_string(tense[2] * 100 / talking) + " %, and it swells " + std::to_string(swells * 10 / std::max(talks, 1)) + " times in ten of them");
	check(doubles > 10, "two spies strike together " + std::to_string(doubles) + " times");
	std::sort(playTimes.begin(), playTimes.end());
	const int shortOnes = (int)std::count_if(playTimes.begin(), playTimes.end(), [](int time) { return time < 20 * TICKS; });
	check(firstWait >= 10 * TICKS && crowded * 20 <= captures && crowdedHall * 50 <= captures && shortOnes * 5 <= (int)playTimes.size(),
		  "no capture right after a meeting (after " + std::to_string(firstWait / TICKS) + " s at the earliest), nor in a crowd (" + std::to_string(crowded) + " of " + std::to_string(captures) + ", in the hall " + std::to_string(crowdedHall) +
		  "), " + std::to_string(playTimes[playTimes.size() / 2] / TICKS) + " s to the next meeting, less than 20 s in " + std::to_string(shortOnes) + " of " + std::to_string(playTimes.size()));
	check(getShare(0) < 40 && getShare(1) > 42 && getShare(1) < 95 && getShare(2) >= ((meetings[2] < 40) ? 70 : 86), "(" + std::to_string(meetings[0]) + ", " + std::to_string(meetings[1]) + ", " + std::to_string(meetings[2]) + " meetings) seen by nobody, a spy is thrown out in " + std::to_string(getShare(0)) + " % of the meetings, by one in " + std::to_string(getShare(1)) + " %, by more in " + std::to_string(getShare(2)) + " %");

	// Other groups: the crew needs a chance in all of them, and nobody's forgotten in a big one
	{
		struct Group { int mPlayers; int mSpies; };
		for (const Group& group : { Group { 6, 1 }, Group { 8, 1 }, Group { 8, 2 }, Group { 15, 3 }, Group { 15, 4 }, Group { 20, 4 } })
		{
			const int NUM = 100;
			int wins = 0;
			int spies = 0;
			int most = 0;
			int unfinished = 0;
			int ends[(int)Ending::_NUM] = { 0 };
			std::set<int> characters;
			const auto before = std::chrono::steady_clock::now();
			int64_t all = 0;
			for (int seed = 1; seed <= NUM; ++seed)
			{
				Game game;
				Setup setup;
				setup.mAllBots = true;
				setup.mPlayers = group.mPlayers;
				setup.mSpies = group.mSpies;
				setup.mSeed = (uint32_t)seed;
				game.start(setup);
				Input inputs[MAX_PLAYERS];
				int ticks = 0;
				for (int k = 0; k < game.getNumPlayers(); ++k)
					characters.insert(game.getPlayer(k).mCharacter);
				while (game.getPhase() != Phase::OVER && ++ticks < 30 * 60 * TICKS)
				{
					game.update(inputs);
					EventInfo info;
					while (game.takeEvent(info)) {}
				}
				++ends[(int)game.getEnding()];
				wins += game.hasCrewWon() ? 1 : 0;
				spies += game.haveSpiesWon() ? 1 : 0;
				most = std::max(most, ticks / TICKS);
				unfinished += (game.getPhase() != Phase::OVER) ? 1 : 0;
				all += ticks;
			}
			const int us = (int)(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - before).count() / std::max<int64_t>(all, 1));
			check(unfinished == 0 && wins >= NUM * 20 / 100 && wins <= NUM * 88 / 100 && spies >= NUM * 5 / 100, std::to_string(group.mPlayers) + " with " + std::to_string(group.mSpies) + " spies: the crew wins " + std::to_string(wins * 100 / NUM) + " %, the longest round takes " + std::to_string(most) + " s (" + std::to_string(us) + " us a tick)");
			RMX_LOG_INFO("Endings: work " << ends[1] << ", spies out " << ends[2] << ", few left " << ends[3] << ", engine " << ends[4] << ", secret jobs " << ends[5]);
			check((int)characters.size() == MAX_PLAYERS, "... and everybody comes along some time");
		}
	}

	// How often does he come, and does everybody meet him sooner or later?
	{
		int visits[2] = { 0, 0 };
		for (int due = 0; due < 2; ++due)
		{
			for (int seed = 1; seed <= 60; ++seed)
			{
				Game game;
				Setup setup;
				setup.mAllBots = true;
				setup.mSeed = (uint32_t)(seed * 77);
				setup.mIsVisitDue = (due == 1);
				game.start(setup);
				Input inputs[MAX_PLAYERS];
				for (int k = 0; k < 15 * 60 * TICKS && game.getPhase() != Phase::OVER && !game.isWawarioAround(); ++k)
					game.update(inputs);
				visits[due] += game.isWawarioAround() ? 1 : 0;
			}
		}
		check(visits[0] >= 2 && visits[0] <= 15 && visits[1] >= 57, "Wawario comes in " + std::to_string(visits[0]) + " of 60 rounds, and in " + std::to_string(visits[1]) + " if he's due");
		Record record;
		record.fromText("eggspionage 1\ntotal=10 5 2 3 4\npaid=1 1\nvisits=0\n");
		Record fresh;
		fresh.fromText("eggspionage 1\ntotal=1 1 0 0 0\npaid=1 1\n");
		bool works = record.isVisitDue(1) && !fresh.isVisitDue(1);
		record.onVisit(1);
		record.onResult(1, makeResult(false, true));
		works = works && !record.isVisitDue(1) && !record.isVisitDue(2) && record.mVisits == 1;
		for (int k = 0; k < Record::VISIT_DUE_AFTER; ++k)
		{
			works = works && !record.isVisitDue(2);
			record.onResult(1, makeResult(false, true));
			Record copy;
			copy.fromText(record.toText());
			works = works && copy.mDry == record.mDry && copy.mDueDate == 1;
		}
		works = works && !record.isVisitDue(1) && record.isVisitDue(2);
		record.onResult(1, makeResult(false, true));
		works = works && !record.isVisitDue(1);
		record.onResult(1, makeResult(false, true));
		check(works && record.isVisitDue(1), "after eight rounds without him, he's due, after ten if that was already the case that day, and whoever has never met him gets him right away");
	}

	// Wawario: comes, does his thing, and stays until he's voted out. Nobody stays stuck, and both consoles see the same
	{
		static const char* const NAMES[(int)Gag::_NUM] = { "bonks", "squashes", "carries", "stinks", "spins", "helps", "shouts", "punches somebody into space" };
		for (int gag = 0; gag < (int)Gag::_NUM; ++gag)
		{
			int visits = 0, acts = 0, leaves = 0, launched = 0, moved = 0, wrong = 0, twice = 0, gone = 0, again = 0;
			for (int seed = 1; seed <= 25; ++seed)
			{
				Game game[2];
				Setup setup;
				setup.mAllBots = true;
				setup.mPlayers = 15;
				setup.mSpies = 3;
				setup.mSeed = (uint32_t)seed;
				setup.mWantsVisitor = true;
				setup.mWantsGag = gag;
				game[0].start(setup);
				game[1].start(setup);
				Input inputs[MAX_PLAYERS];
				int before = 0;
				float from = 0.0f;
				int target = -1;
				bool isDone = false;			// With the first one
				bool wantsMore = false;
				for (int ticks = 0; ticks < 70 * TICKS && game[0].getPhase() == Phase::PLAYING; ++ticks)
				{
					game[0].update(inputs);
					game[1].update(inputs);
					wrong += (game[0].getChecksum() != game[1].getChecksum()) ? 1 : 0;
					const Visitor& visitor = game[0].getVisitor();
					if (game[0].getPhase() == Phase::PLAYING && game[0].hasVisited())
						gone += (visitor.mStage == Visitor::AWAY || visitor.mX < 0.0f || visitor.mX > (float)getMap().getWidth()) ? 1 : 0;
					if (visitor.mStage != Visitor::AWAY && target < 0)
						target = visitor.mTarget;
					EventInfo info;
					while (game[1].takeEvent(info)) {}
					while (game[0].takeEvent(info))
					{
						if (isDone)
						{
							wantsMore = wantsMore || (info.mEvent == Event::VISIT);
							continue;
						}
						before += (info.mEvent == Event::VISIT) ? 1 : 0;
						if (info.mEvent == Event::VISITED)
						{
							++acts;
							from = game[0].getPlayer(target).mX;
						}
						launched += (info.mEvent == Event::LAUNCHED) ? 1 : 0;
						if (info.mEvent == Event::VISITOR_LEAVES)
						{
							++leaves;
							moved += (std::fabs(game[0].getPlayer(target).mX - from) > 60.0f) ? 1 : 0;
							isDone = true;
						}
					}
				}
				again += wantsMore ? 1 : 0;
				visits += before;
				twice += (before > 1) ? 1 : 0;
				if (game[0].getPhase() == Phase::PLAYING && target >= 0 && game[0].getVisitor().mStage != Visitor::ACTS && game[0].getPlayer(target).mStunTicks > 2)
					++wrong;
			}
			const bool special = (gag == (int)Gag::CARRY) ? (moved >= acts / 2) : (gag == (int)Gag::LAUNCH) ? (launched >= 5) : (launched == 0);
			check(visits > 15 && acts > 10 && twice == 0 && wrong == 0 && gone == 0 && again >= 3 && special, std::string("Wawario ") + NAMES[gag] + ": " + std::to_string(visits) + " visits, " + std::to_string(acts) + " times, " + std::to_string(launched) + " in space, " + std::to_string(moved) + " somewhere else, " + std::to_string(again) + " stay for another, " + std::to_string(gone) + " ticks without him, " + std::to_string(wrong) + " wrong");
		}
	}

	// Sometimes he grabs the microphone in a meeting, and then nobody else gets a word in
	{
		namespace wawaraps = n3ds::wawaraps;
		int bad = 0;
		std::set<std::string> titles;
		for (int k = 0; k < wawaraps::NUM_TRACKS; ++k)
		{
			const wawaraps::Track& track = wawaraps::getTrack(k);
			titles.insert(track.mTitle);
			int last = -1, names = 0;
			for (int line = 0; line < wawaraps::NUM_LINES; ++line)
			{
				const wawaraps::Line& words = track.mLines[line];
				bad += (words.mCount == 0 || words.mStart > words.mEnd || words.mEnd > track.mTicks || wawaraps::getLineAt(track, words.mEnd - 4) != line) ? 1 : 0;
				for (int i = 0; i < words.mCount; ++i)
				{
					const wawaraps::Syllable& syllable = track.mSyllables[words.mFirst + i];
					bad += ((int)syllable.mTicks <= last || syllable.mTicks < words.mStart || syllable.mTicks >= words.mEnd) ? 1 : 0;
					last = syllable.mTicks;
					names += (strchr(syllable.mText, '%') != nullptr) ? 1 : 0;
				}
			}
			bad += (names == 0 || wawaraps::getLineAt(track, track.mTicks) != -1) ? 1 : 0;
		}
		uint32_t heard = 0;
		for (int k = 0; k < wawaraps::NUM_TRACKS; ++k)
		{
			const int next = wawaraps::chooseTrack(heard, (uint32_t)k * 7919u);
			bad += (heard >> next & 1);
			heard |= 1u << next;
		}
		Record record;
		record.fromText("eggspionage 1\ntotal=10 5 2 3 4\npaid=1 1\nvisits=3\n");
		bad += (record.mRaps != 0) ? 1 : 0;
		record.mRaps = heard;
		Record copy;
		copy.fromText(record.toText());
		check(bad == 0 && titles.size() == (size_t)wawaraps::NUM_TRACKS && copy.mRaps == heard && copy.mVisits == 3, "all of Wawario's " + std::to_string(wawaraps::NUM_TRACKS) + " tracks have a victim and their words in order, and none comes twice before all have been heard");

		int verdicts = 0, cheers = 0, boos = 0, missing = 0, angry = 0, grateful = 0, unfair = 0, returns = 0, neither = 0;
		int meetings = 0, raps = 0, starts = 0, ends = 0, wrong = 0, spoke = 0, moved = 0, opinions = 0, booed = 0, silent = 0, clocks = 0;
		std::set<int> victims, tracks;
		for (int seed = 1; seed <= 150; ++seed)
		{
			// One human now and then, who has nothing to say, but tries to
			const bool hasHuman = (seed % 3 == 0);
			Game game[2];
			Setup setup;
			setup.mAllBots = !hasHuman;
			setup.mPlayers = (seed % 2 == 0) ? 20 : 10;
			setup.mSpies = (seed % 2 == 0) ? 4 : 2;
			setup.mSeed = (uint32_t)seed;
			setup.mWantsVisitor = true;
			setup.mWantsRap = (seed > 90);
			setup.mFirstRap = seed % wawaraps::NUM_TRACKS;
			for (Game& one : game)
				one.start(setup);
			Input inputs[MAX_PLAYERS];
			Phase phase = Phase::PLAYING;
			bool wasRapping = false;
			uint32_t liked = 0, hated = 0;
			size_t lines = 0;
			int left = 0;
			for (int ticks = 0; ticks < 900 * TICKS && game[0].getPhase() != Phase::OVER; ++ticks)
			{
				if (hasHuman && game[0].isRapping())
				{
					Command command;
					command.mKind = (ticks & 1) ? Command::SAY : (seed % 2 == 0 && game[0].getRap().mTicks > 300) ? Command::BOO : Command::NONE;
					command.mSay = Say::DENY;
					for (Game& one : game)
						one.apply(0, command);
				}
				for (Game& one : game)
					one.update(inputs);
				if (ticks % 30 == 0 || game[0].isRapping())
					wrong += (game[0].getChecksum() != game[1].getChecksum()) ? 1 : 0;
				if (game[0].getPhase() != phase)
				{
					phase = game[0].getPhase();
					meetings += (phase == Phase::TALKING && game[0].isWawarioAround() && !setup.mWantsRap) ? 1 : 0;
				}
				EventInfo info;
				while (game[1].takeEvent(info)) {}
				while (game[0].takeEvent(info))
				{
					raps += (info.mEvent == Event::RAP && !setup.mWantsRap) ? 1 : 0;
					starts += (info.mEvent == Event::RAP) ? 1 : 0;
					ends += (info.mEvent == Event::RAP_ENDS) ? 1 : 0;
					booed += (info.mEvent == Event::BOOED) ? 1 : 0;
					if (info.mEvent == Event::VERDICT)
					{
						const Rap& rap = game[0].getRap();
						++verdicts;
						for (int k = 0; k < game[0].getNumPlayers(); ++k)
						{
							const int cheered = (rap.mCheers >> k) & 1;
							const int jeered = (rap.mJeers >> k) & 1;
							cheers += cheered;
							boos += jeered;
							missing += (cheered + jeered != 1 && !game[0].getPlayer(k).mIsHuman) ? 1 : 0;
						}
						liked = (liked & ~rap.mJeers) | rap.mCheers;
						hated = (hated & ~rap.mCheers) | rap.mJeers;
					}
					else if (info.mEvent == Event::BOOED)
					{
						liked &= ~game[0].getRap().mJeers;
						hated |= game[0].getRap().mJeers;
					}
					else if (info.mEvent == Event::VISIT && !game[0].getHoles().empty() && (liked | hated) != 0)
					{
						// He's back, and he hasn't forgotten anything
						const Visitor& visitor = game[0].getVisitor();
						++returns;
						angry += (visitor.mMood == Visitor::ANGRY) ? 1 : 0;
						grateful += (visitor.mMood == Visitor::GRATEFUL) ? 1 : 0;
						unfair += (visitor.mMood == Visitor::ANGRY && ((hated >> info.mWho & 1) == 0 || visitor.mGag == Gag::HELP)) ? 1 : 0;
						unfair += (visitor.mMood == Visitor::GRATEFUL && ((liked >> info.mWho & 1) == 0 || visitor.mGag != Gag::HELP)) ? 1 : 0;
						neither += (visitor.mMood == Visitor::NORMAL) ? 1 : 0;		// Nobody he knows was around
					}
				}
				const bool isRapping = game[0].isRapping();
				if (isRapping && wasRapping)
				{
					spoke += (game[0].getLines().size() != lines) ? 1 : 0;
					moved += (game[0].getTalkingTicksLeft() != left) ? 1 : 0;
				}
				if (isRapping && !wasRapping)
				{
					victims.insert(game[0].getRap().mVictim);
					tracks.insert(game[0].getRap().mTrack);
					silent += game[0].getPlayer(game[0].getRap().mVictim).mIsOut ? 1 : 0;
				}
				if (!isRapping && wasRapping)
					clocks += (game[0].getPhase() != Phase::TALKING) ? 1 : 0;
				wasRapping = isRapping;
				lines = game[0].getLines().size();
				left = game[0].getTalkingTicksLeft();
				if (phase == Phase::VOTING && game[0].getPhaseTicks() == 1 && game[0].hasRapped())
					opinions += std::any_of(game[0].getLines().begin(), game[0].getLines().end(), [](const Line& line) { return line.mSay == Say::OPINION; }) ? 1 : 0;
			}
		}
		check(raps >= meetings * 20 / 100 && raps <= meetings * 40 / 100 && ends >= starts - 8 && wrong == 0 && spoke == 0 && moved == 0 && silent == 0 && clocks == 0 && booed > 0 && victims.size() > 8 && tracks.size() > 8 && opinions >= ends * 8 / 10,
			"Wawario raps in " + std::to_string(raps) + " of " + std::to_string(meetings) + " meetings, about " + std::to_string(victims.size()) + " different ones, with " + std::to_string(tracks.size()) + " tracks: nobody talks (" + std::to_string(spoke) + "), the clock stands still (" + std::to_string(moved) + "), " + std::to_string(booed) + " times he gets booed off, " + std::to_string(opinions) + " times they have an opinion, " + std::to_string(wrong) + " wrong");
		check(verdicts + booed >= ends && missing == 0 && boos > cheers * 2 && cheers > verdicts / 2 && returns > 4 && angry > grateful && grateful > 0 && unfair == 0 && neither <= returns / 3,
			"Everybody judges it: " + std::to_string(boos) + " boos and " + std::to_string(cheers) + " cheers for " + std::to_string(verdicts) + " tracks. When he comes back (" + std::to_string(returns) + " times), " + std::to_string(angry) + " who have booed regret it, and " + std::to_string(grateful) + " fans get help (" + std::to_string(unfair) + " unfair)");
	}

	// He can be voted out, too. And comes back, sometimes
	{
		int talks = 0, lost2 = 0;
		std::set<int> said;
		int meetings = 0, votes = 0, thrown = 0, returned = 0, again = 0, wrong = 0, lost = 0, holes[NUM_MAPS] = { 0 };
		std::set<int> places;
		for (int seed = 1; seed <= 280; ++seed)
		{
			Game game[2];
			Setup setup;
			setup.mAllBots = true;
			setup.mPlayers = (seed % 3 == 0) ? 20 : 10;
			setup.mSpies = (seed % 3 == 0) ? 4 : 2;
			setup.mSeed = (uint32_t)seed;
			setup.mMap = (seed + seed / 3) % NUM_MAPS;			// Each with both sizes
			setup.mWantsVisitor = true;
			for (Game& one : game)
				one.start(setup);
			Input inputs[MAX_PLAYERS];
			Phase phase = Phase::PLAYING;
			int visits = 0;
			for (int ticks = 0; ticks < 2700 * TICKS && game[0].getPhase() != Phase::OVER; ++ticks)
			{
				game[0].update(inputs);
				game[1].update(inputs);
				if (ticks % 30 == 0)
					wrong += (game[0].getChecksum() != game[1].getChecksum()) ? 1 : 0;
				EventInfo info;
				while (game[1].takeEvent(info)) {}
				while (game[0].takeEvent(info))
					visits += (info.mEvent == Event::VISIT) ? 1 : 0;
				if (game[0].getPhase() != phase)
				{
					phase = game[0].getPhase();
					if (phase == Phase::VOTING)
					{
						meetings += game[0].isWawarioAround() ? 1 : 0;
						for (const Line& line : game[0].getLines())
						{
							if (line.mSay != Say::WAWARIO)
								continue;
							++talks;
							said.insert(line.mExtra);
						}
						lost2 += (game[0].getWawarioStep() == 4) ? 1 : 0;
					}
					if (phase == Phase::REVEAL)
					{
						for (int k = 0; k < game[0].getNumPlayers(); ++k)
							votes += (game[0].getVote(k) == Game::WAWARIO_VOTE) ? 1 : 0;
						if (game[0].isWawarioThrown())
						{
							++thrown;
							returned += game[0].hasWawarioReturned() ? 1 : 0;
							lost += (game[0].getThrown() >= 0) ? 1 : 0;			// Not somebody else as well
						}
					}
				}
			}
			again += (visits > 1) ? 1 : 0;
			if (game[0].getPhase() != Phase::OVER)
				printf("        not over on map %d: seed %d, phase %d\n", setup.mMap, seed, (int)game[0].getPhase());
			wrong += (game[0].getPhase() != Phase::OVER) ? 1 : 0;
			for (const Game::Hole& hole : game[0].getHoles())
			{
				++holes[setup.mMap];
				places.insert(setup.mMap * 100 + hole.mRoom);
			}
		}
		check(thrown > 12 && thrown < meetings * 2 / 3 && returned > thrown / 4 && returned < thrown && again > 0 && wrong == 0 && lost == 0 && *std::min_element(holes, holes + OPEN_MAPS) > 0,
			  std::to_string(talks) + " times somebody talks to Wawario (" + std::to_string(said.size()) + " different things), " + std::to_string(lost2) + " meetings go completely off the rails. He gets voted out in " + std::to_string(thrown) + " of " + std::to_string(meetings) + " meetings (" + std::to_string(votes) + " votes), jumps back in " + std::to_string(returned) + " times (" + [&]() { std::string all; for (int k : holes) all += std::to_string(k) + " "; return all; }() + "for each map), through " + std::to_string(places.size()) + " different walls, and visits again " + std::to_string(again) + " times, " + std::to_string(wrong) + " wrong");
	}

	// Friends as the spies
	{
		bool good = true;
		int others = 0;
		for (int seed = 1; seed <= 60; ++seed)
		{
			Game game;
			Setup setup;
			setup.mRole = 3;
			setup.mHumans = 2 + seed % 3;
			setup.mPlayers = 15;
			setup.mSpies = 3;
			setup.mSeed = (uint32_t)seed;
			for (int k = 1; k < 4; ++k)
				setup.mOthers[k] = k;
			game.start(setup);
			int humans = 0;
			int spies = 0;
			for (int k = 0; k < game.getNumPlayers(); ++k)
			{
				spies += game.getPlayer(k).mIsSpy ? 1 : 0;
				humans += (game.getPlayer(k).mIsSpy && k < setup.mHumans) ? 1 : 0;
			}
			good = good && spies == 3 && humans == std::min(setup.mHumans, 3);
			others += (setup.mHumans == 4 && !game.getPlayer(0).mIsSpy) ? 1 : 0;
		}
		check(good && others > 0, "all of the friends are spies, or as many of them as there can be");
	}

	// The player: walks, jumps, takes the spring to the next deck and falls back through the trapdoor
	{
		Game game;
		Setup setup;
		setup.mRole = 2;
		game.start(setup);
		check(game.getPlayer(0).mIsSpy && game.getPlayer(0).mIsHuman && game.getPlayer(0).mCharacter == 0, "the player gets the part they want");
		Input inputs[MAX_PLAYERS];
		const Shaft& shaft = getMap().mShafts[1];			// In the Dining Hall, where everybody starts
		const auto walkTo = [&](float x)
		{
			for (int k = 0; k < 20 * TICKS && std::fabs(game.getPlayer(0).mX - x) > 9.0f; ++k)
			{
				inputs[0] = Input();
				inputs[0].mMove = (x > game.getPlayer(0).mX) ? 1 : -1;
				game.update(inputs);
			}
			inputs[0] = Input();
			for (int k = 0; k < 20; ++k)
				game.update(inputs);
		};
		walkTo((float)shaft.mTrapX);
		inputs[0].mDown = true;
		game.update(inputs);
		inputs[0] = Input();
		for (int k = 0; k < 2 * TICKS; ++k)
			game.update(inputs);
		check(game.getPhase() != Phase::PLAYING || (game.getPlayer(0).getDeck() == 1 && game.getPlayer(0).mOnGround), "a trapdoor leads down to the next deck");
		walkTo((float)shaft.mSpringX);
		inputs[0].mUp = true;
		game.update(inputs);
		inputs[0] = Input();
		for (int k = 0; k < 2 * TICKS; ++k)
			game.update(inputs);
		check(game.getPhase() != Phase::PLAYING || (game.getPlayer(0).getDeck() == 0 && game.getPlayer(0).mOnGround), "... and the spring back up");
	}

	// Somebody who tells one story after another, and accuses everyone, loses the others' trust. Even if they're innocent
	{
		float trust[2] = { 0.0f, 0.0f };
		int opinions[2] = { 0, 0 };
		for (int seed = 1; seed <= 120; ++seed)
		{
			const bool isTalkingNonsense = (seed & 1) != 0;
			Game game;
			Setup setup;
			setup.mRole = 1;
			setup.mSeed = (uint32_t)seed;
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			for (int k = 0; k < 5 * 60 * TICKS && game.getPhase() != Phase::TALKING && game.getPhase() != Phase::OVER; ++k)
				game.update(inputs);
			if (game.getPhase() != Phase::TALKING || game.getPlayer(0).mIsOut)
				continue;
			for (int k = 0; game.getPhase() == Phase::TALKING; ++k)
			{
				if (isTalkingNonsense && (k % 100) == 0)
				{
					const int who = 1 + (k / 200) % (game.getNumPlayers() - 1);
					if ((k / 100) % 2 == 0)
						game.say(0, Say::WHERE, -1, (k / 200) % getMap().getNumRooms());
					else if (!game.getPlayer(who).mIsOut)
						game.say(0, Say::WITNESS, who, -1);
				}
				else if (k == 0)
					game.say(0, Say::WHERE, -1, getMap().mHall);		// They haven't moved at all
				game.update(inputs);
			}
			for (int k = 1; k < game.getNumPlayers(); ++k)
			{
				if (game.getPlayer(k).mIsOut)
					continue;
				trust[isTalkingNonsense ? 1 : 0] += game.getTrust(k, 0);
				++opinions[isTalkingNonsense ? 1 : 0];
			}
		}
		const int honest = (int)(trust[0] * 100.0f) / std::max(opinions[0], 1);
		const int nonsense = (int)(trust[1] * 100.0f) / std::max(opinions[1], 1);
		check(honest > 60 && nonsense < 35, "the others trust an honest one to " + std::to_string(honest) + " %, and one who talks nonsense to " + std::to_string(nonsense) + " %");
	}

	// Suggesting to skip works, as long as nobody has seen anything
	{
		int votes[2] = { 0, 0 };
		int skips[2] = { 0, 0 };
		for (int seed = 1; seed <= 200; ++seed)
		{
			const bool suggests = (seed & 1) != 0;
			Game game;
			Setup setup;
			setup.mRole = 1;
			setup.mSeed = (uint32_t)(seed / 2 + 1);			// The same rounds, with and without
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			for (int k = 0; k < 5 * 60 * TICKS && game.getPhase() != Phase::TALKING && game.getPhase() != Phase::OVER; ++k)
				game.update(inputs);
			if (game.getPhase() != Phase::TALKING || game.getPlayer(0).mIsOut)
				continue;
			bool isKnown = false;
			for (int k = 1; k < game.getNumPlayers(); ++k)
			{
				for (int i = 1; i < game.getNumPlayers(); ++i)
					isKnown = isKnown || game.hasWitnessed(k, i);
			}
			if (isKnown)
				continue;
			game.say(0, Say::WHERE, -1, getMap().mHall);
			for (int k = 0; game.getPhase() == Phase::TALKING || game.getPhase() == Phase::VOTING; ++k)
			{
				if (suggests && (k == 5 * TICKS || k == 20 * TICKS))
					game.say(0, Say::SKIP, -1, -1);
				game.update(inputs);
			}
			for (int k = 1; k < game.getNumPlayers(); ++k)
			{
				if (game.getVote(k) == Game::NO_VOTE || game.getPlayer(k).mIsSpy)
					continue;
				++votes[suggests ? 1 : 0];
				skips[suggests ? 1 : 0] += (game.getVote(k) == Game::SKIP_VOTE) ? 1 : 0;
			}
		}
		const int without = skips[0] * 100 / std::max(votes[0], 1);
		const int with = skips[1] * 100 / std::max(votes[1], 1);
		check(with > without + 5 && with < 95 && without < 85, "without a witness, " + std::to_string(without) + " % of the crew skip the vote, and " + std::to_string(with) + " % if the player suggests it");
	}

	// The alibi gets checked: "I was with ..." is confirmed by a friend who was there, and nobody else
	{
		int confirmed[2] = { 0, 0 };
		int denied[2] = { 0, 0 };
		for (int seed = 1; seed <= 320; ++seed)
		{
			const bool isTrue = (seed & 1) != 0;
			Game game;
			Setup setup;
			setup.mRole = 1;
			setup.mSeed = (uint32_t)seed;
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			for (int k = 0; k < 5 * 60 * TICKS && game.getPhase() != Phase::TALKING && game.getPhase() != Phase::OVER; ++k)
				game.update(inputs);
			if (game.getPhase() != Phase::TALKING || game.getPlayer(0).mIsOut)
				continue;
			int friendly = -1;
			for (int k = 1; k < game.getNumPlayers() && friendly < 0; ++k)
			{
				const std::vector<Note>& notes = game.getNotes(k, 0);
				const bool wasThere = (!notes.empty() && notes.back().mTick + 2 * TICKS > game.getMeetingTick());
				const bool wasAway = notes.empty() || notes.back().mTick + 15 * TICKS < game.getMeetingTick();
				if (!game.getPlayer(k).mIsOut && !game.getPlayer(k).mIsSpy && (isTrue ? wasThere : wasAway))
					friendly = k;
			}
			if (friendly < 0)
				continue;
			game.say(0, Say::WITH, friendly, getMap().mHall);
			size_t lines = game.getLines().size();
			for (int k = 0; k < 12 * TICKS && game.getPhase() == Phase::TALKING; ++k)
			{
				game.update(inputs);
				for (; lines < game.getLines().size(); ++lines)
				{
					const Line& line = game.getLines()[lines];
					if (line.mFrom != friendly || line.mWho != 0)
						continue;
					confirmed[isTrue ? 0 : 1] += (line.mSay == Say::VOUCH || line.mSay == Say::SEENWORK) ? 1 : 0;
					denied[isTrue ? 0 : 1] += (line.mSay == Say::LIAR || line.mSay == Say::NOTWITHME) ? 1 : 0;
				}
			}
		}
		check(confirmed[0] > 8 && confirmed[0] > denied[0] * 4, "a true alibi is confirmed (" + std::to_string(confirmed[0]) + " times, " + std::to_string(denied[0]) + " not)");
		check(denied[1] > 8 && denied[1] > confirmed[1] * 4, "a made-up one isn't (" + std::to_string(denied[1]) + " times, " + std::to_string(confirmed[1]) + " it is)");
	}

	// Special roles: everybody has at most one of their own, the spies' ones stay with the spies, and all of them do something
	{
		int given[(int)Role::_NUM] = { 0 };
		int events[64] = { 0 };
		int robotnik = 0;
		int visits = 0;
		int looks = 0;
		int hidden = 0;
		bool right = true;
		bool stopped = true;
		for (int seed = 1; seed <= 200; ++seed)
		{
			Game game;
			Setup setup;
			setup.mAllBots = true;
			setup.mSeed = (uint32_t)(seed * 77);
			setup.mPlayers = (seed % 4 == 0) ? 15 : 10;
			setup.mSpies = (seed % 4 == 0) ? 3 : 2;
			game.start(setup);
			uint32_t taken = 0;
			for (int k = 0; k < game.getNumPlayers(); ++k)
			{
				const Player& player = game.getPlayer(k);
				++given[(int)player.mRole];
				const bool isForSpies = isSpyRole(player.mRole);
				right = right && (player.mRole == Role::NONE || (player.mIsSpy == isForSpies && (taken & (1u << (int)player.mRole)) == 0));
				taken |= (1u << (int)player.mRole);
			}
			right = right && (game.getRobotnik() < 0 || game.getPlayer(game.getRobotnik()).mIsSpy);
			robotnik += (game.getRobotnik() >= 0) ? 1 : 0;
			Input inputs[MAX_PLAYERS];
			int ticks = 0;
			while (game.getPhase() != Phase::OVER && ++ticks < 30 * 60 * TICKS)
			{
				game.update(inputs);
				EventInfo info;
				while (game.takeEvent(info))
				{
					++events[(int)info.mEvent];
					visits += (info.mEvent == Event::VENT && !game.getPlayer(info.mWho).mIsSpy) ? 1 : 0;
				}
				for (int k = 0; k < game.getNumPlayers() && game.getPhase() == Phase::PLAYING; ++k)
				{
					const Player& player = game.getPlayer(k);
					for (int i = 0; i < game.getNumPlayers() && player.mActiveTicks > 0; ++i)
					{
						const Player& other = game.getPlayer(i);
						if (i == k || other.mIsOut)
							continue;
						if (player.mLooksLike >= 0)
						{
							looks += (!other.mIsSpy && game.getLook(i, k) == player.mLooksLike) ? 1 : 0;
							right = right && (!other.mIsSpy || !player.mIsSpy || game.getLook(i, k) == k);
						}
						hidden += game.isInvisible(k) ? 1 : 0;
						right = right && !(game.isInvisible(k) && !other.mIsSpy && game.canSee(i, k));
					}
				}
			}
			stopped = stopped && (game.getPhase() == Phase::OVER);
		}
		check(right && stopped, "special roles are for the right ones, and nobody has the same");
		bool all = true;
		for (int k = 1; k < (int)Role::_NUM; ++k)
			all = all && (given[k] > 10);
		check(all && robotnik > 20 && robotnik < 70, "all of them come up, and Robotnik himself in " + std::to_string(robotnik) + " of 200 rounds");
		check(events[(int)Event::NOISE] > 5 && events[(int)Event::SHIELD] > 10 && events[(int)Event::SHIELDED] > 0 && visits > 20 && looks > 1000 && hidden > 1000,
			  "all of them get used: noise " + std::to_string(events[(int)Event::NOISE]) + ", shields " + std::to_string(events[(int)Event::SHIELD]) + " (" + std::to_string(events[(int)Event::SHIELDED]) + " times just in time), vents " + std::to_string(visits));
		static const struct { Event mEvent; const char* mName; } OTHERS[] = { { Event::ARREST, "arrests" }, { Event::ALERT, "alerts gone wrong" }, { Event::HEARTBREAK, "broken hearts" }, { Event::DOORS, "doors" }, { Event::BOMB, "bombs" }, { Event::BOOM, "booms" },
			{ Event::TELEPORT, "teleports" }, { Event::HYPNOTIZED, "hypnotized" }, { Event::HYSTERIA, "hysterias" }, { Event::CLEANED, "cleaned" }, { Event::HACKED, "hacked" }, { Event::SENSE, "sixth senses" }, { Event::EXAMINED, "examined" }, { Event::SWAPPED, "swapped" } };
		std::string text;
		bool each = true;
		for (const auto& other : OTHERS)
		{
			text += std::string(text.empty() ? "" : ", ") + other.mName + " " + std::to_string(events[(int)other.mEvent]);
			each = each && (events[(int)other.mEvent] > 0);
		}
		check(each, text);
	}

	// The illusioner (celi's idea): what the others see isn't there
	{
		const auto find = [&](Game& game, int seed, int map)
		{
			Setup setup;
			setup.mPlayers = 10;
			setup.mSpies = 2;
			setup.mRole = 2;
			setup.mWanted = Role::ILLUSIONER;
			setup.mMap = map;
			setup.mSeed = (uint32_t)seed;
			game.start(setup);
			const Input inputs[MAX_PLAYERS];
			for (int k = 0; k < 40 * TICKS && (game.getPhase() != Phase::PLAYING || game.getStartTicks() > 0 || game.getPlayer(0).mSkillTicks > 0); ++k)
				game.update(inputs);
			return game.getPhase() == Phase::PLAYING && game.getPlayer(0).mRole == Role::ILLUSIONER && !game.getPlayer(0).mIsOut;
		};
		const auto press = [&](Game& game, bool special, bool other)
		{
			Input inputs[MAX_PLAYERS];
			inputs[0].mSpecial = special;
			inputs[0].mOther = other;
			game.update(inputs);
		};
		const auto goTo = [&](Game& game, float x, int deck)
		{
			Player& me = game.editPlayer(0);
			me.mX = x;
			me.mY = (float)getFloor(deck, x);
			me.mSpeedX = 0.0f;
			me.mOnGround = true;
		};
		const Input none[MAX_PLAYERS];
		int tried = 0, chases = 0, bumps = 0, dazed = 0, locked = 0;
		int guards = 0, worked = 0, seenThere = 0, alibis = 0, onCams = 0, prints = 0;
		int runs = 0, vents = 0, witnesses = 0, friends = 0;
		int touches = 0, learned = 0, left = 0;
		size_t most = 0;
		for (int seed = 1; seed <= 48; ++seed)
		{
			const int map = seed % NUM_MAPS;
			Game game;
			if (!find(game, seed, map))
				continue;
			++tried;
			// 1. Somebody chases somebody
			for (int k = 0; k < 25 * TICKS && chases < seed && game.getPhase() == Phase::PLAYING && game.getIllusions().empty(); ++k)
			{
				for (int i = 1; i < game.getNumPlayers(); ++i)
				{
					const Player& other = game.getPlayer(i);
					if (other.mIsOut || other.mIsSpy || other.mRide >= 0 || !other.mOnGround)
						continue;
					goTo(game, other.mX + 20.0f, other.getDeck());
					if (game.canUseSkill(0))
						break;
				}
				press(game, game.canUseSkill(0), false);
			}
			if (!game.getIllusions().empty())
			{
				++chases;
				const int target = game.getIllusions()[0].mTarget;
				friends += (target >= 0 && game.getPlayer(target).mIsSpy) ? 1 : 0;
				EventInfo info;
				while (game.takeEvent(info)) {}
				bool bumped = false;
				int ticks = 0;
				for (; ticks < 30 * TICKS && !game.getIllusions().empty() && game.getPhase() == Phase::PLAYING; ++ticks)
				{
					game.update(none);
					most = std::max(most, game.getIllusions().size());
					while (game.takeEvent(info))
					{
						if (info.mEvent != Event::BUMPED)
							continue;
						bumped = true;
						dazed += (info.mWho == target && game.getPlayer(target).mDazeTicks > 0) ? 1 : 0;
					}
					locked = std::max(locked, (target >= 0) ? game.getPlayer(target).mDazeTicks : 0);
				}
				bumps += bumped ? 1 : 0;
				left += (ticks >= 30 * TICKS) ? 1 : 0;
			}
		}
		for (int seed = 1; seed <= 48; ++seed)
		{
			// 2. Somebody works. In front of a machine, while the illusioner is somewhere else
			const int map = seed % NUM_MAPS;
			Game game;
			if (!find(game, seed, map))
				continue;
			press(game, false, true);
			int which = -1;
			for (int k = 0; k < getMap().mStations.mCount && which < 0; ++k)
				which = (getMap().mStations[(k + seed) % getMap().mStations.mCount].mY == FLOOR_Y) ? (k + seed) % getMap().mStations.mCount : -1;
			if (which < 0)
				continue;
			const Station& station = getMap().mStations[which];
			goTo(game, (float)station.mX + 25.0f, station.mRoom / getMap().mPerDeck);
			press(game, true, false);
			const int far = getMap().mVents[0].mRoom;
			for (int k = 0; k < 3 * TICKS; ++k)
			{
				goTo(game, (float)getMap().mVents[0].mX, far / getMap().mPerDeck);
				press(game, game.getIllusions().empty() && game.canUseSkill(0), false);
			}
			if (game.getIllusions().empty() || game.getPhase() != Phase::PLAYING)
				continue;
			++guards;
			bool works = false, isSeen = false;
			for (int k = 0; k < 24 * TICKS && !game.getIllusions().empty() && game.getPhase() == Phase::PLAYING; ++k)
			{
				const Illusion& illusion = game.getIllusions()[0];
				if (illusion.isThere())
				{
					works = works || (illusion.mBody.mStation == which);
					onCams += (illusion.mAs != 0 || illusion.mBody.getRoom() != station.mRoom) ? 1 : 0;
					for (int i = 1; i < game.getNumPlayers(); ++i)
					{
						if (game.getPlayer(i).mWatch == 1)
							onCams += game.canSeeIllusion(i, illusion) ? 1 : 0;
						const std::vector<Note>& notes = game.getNotes(i, 0);
						isSeen = isSeen || (!notes.empty() && notes.back().mIsFake && notes.back().mRoom == station.mRoom);
					}
				}
				goTo(game, (float)getMap().mVents[0].mX, far / getMap().mPerDeck);
				game.update(none);
			}
			worked += works ? 1 : 0;
			seenThere += isSeen ? 1 : 0;
			alibis += (isSeen && game.getFreshAlibi(0) == station.mRoom) ? 1 : 0;
		}
		for (int seed = 1; seed <= 48; ++seed)
		{
			// 3. Somebody runs away
			const int map = seed % NUM_MAPS;
			Game game;
			if (!find(game, seed, map))
				continue;
			press(game, false, true);
			press(game, false, true);
			int as = -1;
			for (int k = 0; k < 12 * TICKS && game.getIllusions().empty() && game.getPhase() == Phase::PLAYING; ++k)
			{
				int next = 1 + (k / 40) % 9;
				const Player& other = game.getPlayer(next);
				if (other.mIsOut || other.mIsSpy || other.mRide >= 0)
					continue;
				goTo(game, other.mX - 30.0f, other.getDeck());
				press(game, (k / 40) >= 3, false);
			}
			if (game.getIllusions().empty() || game.getPhase() != Phase::PLAYING)
				continue;
			++runs;
			as = game.getIllusions()[0].mAs;
			friends += (as < 0 || game.getPlayer(as).mIsSpy) ? 1 : 0;
			bool climbs = false;
			const size_t before = game.getPrints().size();
			prints += (before > 400) ? 1 : 0;
			for (int k = 0; k < 25 * TICKS && !game.getIllusions().empty() && game.getPhase() == Phase::PLAYING; ++k)
			{
				if ((seed & 1) && k > 30 && game.getIllusions()[0].isThere() && game.getPlayer(0).mSkillTicks > 0)
				{
					// Somebody reaches for it. It's gone, and everybody who saw that knows
					int finder = -1;							// (Not the one who's in love with the spy, they'd never tell)
					for (int i = 1; i < game.getNumPlayers(); ++i)
						finder = (finder < 0 && i != as && game.getPlayer(i).mLover != 0 && !game.getPlayer(i).mIsSpy && !game.getPlayer(i).mIsOut && game.getPlayer(i).mVent < 0) ? i : finder;
					if (finder >= 0)
					{
						Player& detective = game.editPlayer(finder);
						const Illusion illusion = game.getIllusions()[0];
						detective.mRole = Role::DETECTIVE;
						detective.mStation = -1;
						detective.mRepairs = detective.mChecks = false;
						detective.mWatch = 0;
						detective.mSkillTicks = detective.mHackTicks = detective.mHypnoTicks = 0;
						detective.mX = illusion.mBody.mX - 20.0f;
						detective.mY = illusion.mBody.mY;
						detective.mIsHuman = true;
						if (game.canUseSkill(finder) && game.getIllusionInReach(finder) >= 0)
						{
							++touches;
							Input inputs[MAX_PLAYERS];
							inputs[finder].mSpecial = true;
							game.update(inputs);
							int room = -1;
							if (!game.knowsFake(finder, as, room) || room != illusion.mBody.getRoom())
								printf("        not learned on %s: seed %d, room %d, %d at %d, finder at %d, ride %d, vent %d, phase %d\n", getMap().mName, seed, room, illusion.mBody.getRoom(), (int)illusion.mBody.mX, (int)detective.mX, detective.mRide, detective.mVent, (int)game.getPhase());
							learned += (game.knowsFake(finder, as, room) && room == illusion.mBody.getRoom() && (game.getIllusions().empty() || !game.getIllusions()[0].isThere())) ? 1 : 0;
						}
						break;
					}
				}
				climbs = climbs || game.getIllusions()[0].mClimbs;
				const Illusion& now = game.getIllusions()[0];
				if (!(seed & 1) && now.isThere() && now.mBody.getDeck() == now.mGoalDeck && std::fabs(now.mBody.mX - now.mGoalX) < 60.0f)
				{
					// And somebody comes along at the right moment
					for (int i = 1; i < game.getNumPlayers(); ++i)
					{
						if (i == as || game.getPlayer(i).mIsSpy || game.getPlayer(i).mIsOut || game.getPlayer(i).mVent >= 0 || game.getPlayer(i).mRide >= 0)
							continue;
						game.editPlayer(i).mX = now.mGoalX + ((now.mGoalX > 200.0f) ? -40.0f : 40.0f);
						game.editPlayer(i).mY = (float)getFloor(now.mGoalDeck, game.getPlayer(i).mX);
						break;
					}
				}
				game.update(none);
			}
			vents += climbs ? 1 : 0;
			for (int i = 1; i < game.getNumPlayers(); ++i)
				witnesses += (climbs && game.hasWitnessed(i, as)) ? 1 : 0;
		}
		check(tried > 30 && chases > 25 && bumps * 3 > chases && dazed == bumps && locked <= DAZE_TICKS && most == 1 && left == 0 && friends == 0,
			  "a chaser catches somebody in " + std::to_string(bumps) + " of " + std::to_string(chases) + " tries, and nobody's dazed for long (" + std::to_string(dazed) + ", " + std::to_string(locked) + " ticks, " + std::to_string(most) + ", " + std::to_string(left) + ", " + std::to_string(friends) + ")");
		check(guards > 25 && worked * 10 > guards * 8 && seenThere > 3 && alibis == seenThere && onCams == 0,
			  "an alibi works at the machine in " + std::to_string(worked) + " of " + std::to_string(guards) + " tries, seen in " + std::to_string(seenThere) + ", and no camera shows it (" + std::to_string(onCams) + ")");
		check(runs > 20 && vents * 3 > runs && witnesses > 5, "a runaway gets to the vent in " + std::to_string(vents) + " of " + std::to_string(runs) + " tries (some of them are stopped), and " + std::to_string(witnesses) + " have seen it");
		check(touches > 5 && learned == touches, "detectives who look closely find out (" + std::to_string(learned) + " of " + std::to_string(touches) + ")");
	}

	// Each role on its own: it's the one that was wished for, and nobody's hopeless or always wins
	{
		std::string text;
		std::string unfair;
		std::string useless;
		bool right = true;
		bool fair = true;
		bool useful = true;
		int endings[(int)Ending::_NUM] = { 0 };
		const int ROLE_ROUNDS = 40;
		for (int k = 1; k < (int)Role::_NUM; ++k)
		{
			int wins = 0;
			int crew = 0;
			int uses = 0;
			int rounds = ROLE_ROUNDS;
			const auto isFairShare = [&]()
			{
				const int share = wins * 100 / rounds;
				return share >= (isNeutralRole((Role)k) ? 5 : isSpyRole((Role)k) ? 12 : 40) && share <= (isSpyRole((Role)k) ? 65 : 92);
			};
			for (int seed = 1; seed <= rounds; ++seed)
			{
				Game game;
				Setup setup;
				setup.mAllBots = true;
				setup.mWanted = (Role)k;
				setup.mSeed = (uint32_t)(seed * 531 + k);
				game.start(setup);
				right = right && game.getPlayer(0).mRole == (Role)k && game.getPlayer(0).mIsSpy == isSpyRole((Role)k);
				Input inputs[MAX_PLAYERS];
				for (int ticks = 0; game.getPhase() != Phase::OVER && ticks < 30 * 60 * TICKS; ++ticks)
				{
					game.update(inputs);
					EventInfo info;
					while (game.takeEvent(info))
						uses += (info.mWho == 0 && (info.mEvent == Event::SKILL || info.mEvent == Event::VENT || info.mEvent == Event::ARREST || info.mEvent == Event::NOISE)) ? 1 : 0;
				}
				if ((Role)k == Role::SHERIFF && game.getPlayer(0).mArrested >= 0)		// The event is about who gets arrested
					++uses;
				right = right && (game.getPhase() == Phase::OVER);
				++endings[(int)game.getEnding()];
				int winners = 0;
				for (int i = 0; i < game.getNumPlayers(); ++i)
					winners += game.hasWon(i) ? 1 : 0;
				right = right && (winners > 0);
				wins += game.hasWon(0) ? 1 : 0;
				crew += game.hasCrewWon() ? 1 : 0;
				if (seed == ROLE_ROUNDS && rounds == ROLE_ROUNDS && !isFairShare())
					rounds = ROLE_ROUNDS * 3;			// Maybe only bad luck, more of them will tell
			}
			text += std::string(text.empty() ? "" : ", ") + getRoleName((Role)k) + " " + std::to_string(wins * 100 / rounds) + " % (crew " + std::to_string(crew * 100 / rounds) + ", used " + std::to_string(uses) + ")";
			const bool isPassive = ((Role)k == Role::SWAPPER || (Role)k == Role::VIPER || (Role)k == Role::GUARDIAN || (Role)k == Role::JESTER || (Role)k == Role::VIGILANTE);
			useful = useful && (isPassive || uses > 3);
			useless += (isPassive || uses > 3) ? std::string() : (std::string(" ") + getRoleName((Role)k) + " " + std::to_string(uses));
			const bool isFair = isFairShare();
			fair = fair && isFair;
			if (!isFair)
				unfair += std::string(" ") + getRoleName((Role)k) + " " + std::to_string(wins * 100 / rounds) + " %";
		}
		check(right, "everybody gets the role they've wished for, and somebody wins each time");
		{
			// Without spies it's over, even if the Jester or the Glitch is still there
			int ended = 0, count = 0;
			for (const Role role : { Role::JESTER, Role::GLITCH, Role::MEDIC })
			{
				for (int seed = 1; seed <= 20; ++seed)
				{
					Game game;
					Setup setup;
					setup.mAllBots = true;
					setup.mWanted = role;
					setup.mSeed = (uint32_t)seed;
					setup.mMap = seed % NUM_MAPS;
					game.start(setup);
					const Input inputs[MAX_PLAYERS];
					for (int k = 0; k < 90 * TICKS && (game.getPhase() != Phase::PLAYING || k < 8 * TICKS); ++k)
						game.update(inputs);
					if (game.getPhase() != Phase::PLAYING)
						continue;
					for (int k = 0; k < game.getNumPlayers(); ++k)
					{
						if (game.getPlayer(k).mIsSpy)
							game.editPlayer(k).mIsOut = true;
					}
					++count;
					for (int k = 0; k < TICKS + 2; ++k)
						game.update(inputs);
					// Only the Glitch isn't done yet: nobody's safe from it
					bool hasGlitch = false;
					for (int k = 0; k < game.getNumPlayers(); ++k)
						hasGlitch = hasGlitch || (game.getPlayer(k).mRole == Role::GLITCH && !game.getPlayer(k).mIsOut);
					ended += (hasGlitch ? (game.getPhase() != Phase::OVER) : (game.getPhase() == Phase::OVER && game.getEnding() == Ending::SPIES_OUT && game.hasCrewWon())) ? 1 : 0;
				}
			}
			// Whoever's locked up can work, but not as a spy, and that moves the bar
			int working = 0;
			int moved = 0;
			for (const Role role : { Role::JESTER, Role::GLITCH, Role::MEDIC })
			{
				Game game;
				Setup setup;
				setup.mWanted = role;
				setup.mSeed = 77;
				game.start(setup);
				Input inputs[MAX_PLAYERS];
				for (int k = 0; k < 90 * TICKS && game.getPhase() != Phase::PLAYING; ++k)
					game.update(inputs);
				Player& me = game.editPlayer(0);
				me.mIsOut = true;
				me.mWasThrown = isNeutralRole(role);
				size_t job = 0;
				while (job + 1 < me.mJobs.size() && me.mJobs[job].mNext >= 0)		// Something that's done at one place
					++job;
				const Station& station = getMap().mStations[me.mJobs[job].mStation];
				me.mX = (float)station.mX;
				me.mY = (float)getStationY(station);
				me.mSpeedX = me.mSpeedY = 0.0f;
				const int before = game.getWorkPercent();
				inputs[0].mUse = true;
				game.update(inputs);
				inputs[0].mUse = false;
				working += (game.getPlayer(0).mStation >= 0) ? 1 : 0;
				Command command;
				command.mKind = Command::FINISH;
				game.apply(0, command);
				moved += (game.getWorkPercent() > before && game.getPlayer(0).mStation < 0) ? 1 : 0;
			}
			check(working == 3 && moved == 3, "locked up, the Jester, the Glitch and the Medic can work, too (" + std::to_string(working) + "), and that counts (" + std::to_string(moved) + ")");
			check(count >= 50 && ended == count, "without any spies it's over, unless the Glitch is still there (" + std::to_string(ended) + " of " + std::to_string(count) + ")");
		}
		check(fair, "who wins" + (fair ? std::string() : ", not fair for:" + unfair));
		check(useful, "all of the roles do something" + useless);
		check(endings[(int)Ending::JESTER] > 0 && endings[(int)Ending::GLITCH] > 0 && endings[(int)Ending::LOVERS] > 0, "jester " + std::to_string(endings[(int)Ending::JESTER]) + ", glitch " + std::to_string(endings[(int)Ending::GLITCH]) + ", lovers " + std::to_string(endings[(int)Ending::LOVERS]) + " of " + std::to_string(ROLE_ROUNDS * ((int)Role::_NUM - 1)) + " rounds");
	}

	// Whatever a player asks, there's an answer that fits
	{
		struct Asking { Say mSay; std::vector<Say> mAnswers; };
		const std::vector<Asking> QUESTIONS =
		{
			{ Say::ASK_JOB, { Say::MYJOB, Say::NOJOB } }, { Say::ASK_ROLE, { Say::MYROLE, Say::NOROLE } }, { Say::ASK_TRUST, { Say::ITRUST, Say::NOIDEA } },
			{ Say::ASK_ME, { Say::YESYOU, Say::NOTYOU } }, { Say::ASK_SAWME, { Say::SAWME, Say::NOTSEENYOU } }, { Say::ASK_YOU, { Say::DENY, Say::TRUSTME, Say::ASK_YOU, Say::HOHO } },
			{ Say::ASK_WAY, { Say::CAMEFROM, Say::GOINGTO, Say::MYJOB, Say::NOJOB, Say::DUNNO } },
			{ Say::ASK_VOTE, { Say::VOTEFOR, Say::SKIP, Say::NOIDEA } }, { Say::ASK_SKIP, { Say::VOTEFOR, Say::SKIP } },
			{ Say::ASK_PROOF, { Say::PROOF, Say::NOPROOF, Say::WITNESS, Say::VENTED, Say::SAW, Say::NEAR, Say::HEADING } }, { Say::ASK_ROLES, { Say::MYROLE, Say::NOROLE } }
		};
		for (const Asking& asking : QUESTIONS)
		{
			int asked = 0;
			int answered = 0;
			int late = 0;
			for (int seed = 1; seed <= 40; ++seed)
			{
				Game game;
				Setup setup;
				setup.mSeed = (uint32_t)(seed * 131);
				setup.mRole = 1;
				game.start(setup);
				Input inputs[MAX_PLAYERS];
				for (int k = 0; k < 4 * 60 * TICKS && game.getPhase() != Phase::TALKING && game.getPhase() != Phase::OVER; ++k)
					game.update(inputs);
				for (int k = 0; k < 9 * TICKS; ++k)
					game.update(inputs);
				int who = 1;
				while (who < game.getNumPlayers() - 1 && game.getPlayer(who).mIsOut)
					++who;
				if (game.getPhase() != Phase::TALKING || game.getPlayer(0).mIsOut || !game.say(0, asking.mSay, needsWho(asking.mSay) ? who : -1, -1))
					continue;
				++asked;
				const size_t lines = game.getLines().size();
				bool isAnswered = false;
				for (int k = 0; k < 12 * TICKS && !isAnswered && game.getPhase() == Phase::TALKING; ++k)
				{
					game.update(inputs);
					for (size_t n = lines; n < game.getLines().size(); ++n)
					{
						const Line& line = game.getLines()[n];
						const Say said = (line.mSay == Say::YES || line.mSay == Say::NO) ? (Say)(uint8_t)line.mExtra : (line.mSay == Say::CLAIM) ? Say::MYROLE : line.mSay;		// What it means
						isAnswered = isAnswered || ((line.mFrom == who || !needsWho(asking.mSay)) && std::find(asking.mAnswers.begin(), asking.mAnswers.end(), said) != asking.mAnswers.end());
					}
				}
				answered += isAnswered ? 1 : 0;
				(void)late;
			}
			Line line;
			line.mSay = asking.mSay;
			line.mWho = 1;
			const std::vector<std::string> names(MAX_PLAYERS, "TAILS");
			check(asked > 10 && answered * 10 >= asked * 9, "\"" + getText(line, names.data()) + "\" gets a fitting answer (" + std::to_string(answered) + " of " + std::to_string(asked) + ")");
		}
	}

	// No accusation and no defense is a dead end, and nobody goes on forever
	{
		const std::vector<std::string> names(MAX_PLAYERS, "TAILS");
		std::string missing, endless;
		int count = 0;
		for (int k = 1; k < (int)Say::_NUM; ++k)
		{
			Line line;
			line.mSay = (Say)k;
			line.mWho = 1;
			line.mPlace = 1;
			line.mExtra = 2;
			const bool isDefense = (line.mSay == Say::DENY || line.mSay == Say::VOUCH || line.mSay == Say::WASWITHME || line.mSay == Say::DOUBT || line.mSay == Say::CLEARED || line.mSay == Say::CORRECT || line.mSay == Say::EARLIER || line.mSay == Say::HONEST || line.mSay == Say::SORRY || line.mSay == Say::DARK || line.mSay == Say::COINCIDENCE || line.mSay == Say::NOPROOF || line.mSay == Say::WORKING || line.mSay == Say::ALONE);
			if (!isAccusation(line.mSay) && !isDefense)
				continue;
			++count;
			if (getComebacks(line).size() < 2)
				missing += " " + std::to_string(k) + " (" + getText(line, names.data()) + ")";
			line.mDepth = 5;
			for (const Say say : getComebacks(line))
				endless += (say != Say::FAIRPOINT && say != Say::WHATEVER) ? " " + std::to_string(k) : std::string();
		}
		check(count >= 40 && missing.empty(), "there's something to say about all " + std::to_string(count) + " accusations and defenses" + missing);
		check(endless.empty(), "but not forever" + endless);
	}

	// Detectives: the real one tells what they've found out, some spies only say so, and sometimes that's noticed
	{
		int real = 0, wrong = 0, fake = 0, caught = 0, proofs = 0, shown = 0, exhibits = 0, slips = 0, fakeWins = 0;
		for (int seed = 1; seed <= 390; ++seed)
		{
			Game game;
			Setup setup;
			setup.mAllBots = true;
			setup.mHasRoles = true;
			setup.mPlayers = 10;
			setup.mSpies = 2;
			setup.mMap = seed % NUM_MAPS;
			setup.mSeed = (uint32_t)(seed * 37);
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			bool isFake = false;
			for (int ticks = 0; game.getPhase() != Phase::OVER && ticks < 30 * 60 * TICKS; ++ticks)
			{
				const size_t before = game.getLines().size();
				game.update(inputs);
				if (game.getLines().size() != before + 1)
					continue;
				const Line& line = game.getLines().back();
				const Player& from = game.getPlayer(line.mFrom);
				if (line.mSay == Say::CULPRIT || line.mSay == Say::CLEARED)
				{
					if (from.mRole == Role::DETECTIVE)
					{
						++real;
						wrong += (from.mFindingWho != line.mWho) ? 1 : 0;
					}
					else
					{
						++fake;
						isFake = true;
						wrong += (!from.mIsSpy && !game.isNeutral(line.mFrom)) ? 1 : 0;
					}
				}
				if (line.mSay == Say::REALDET || line.mSay == Say::NOCLUES)
					++caught;
				exhibits += (line.mSay == Say::EXHIBIT) ? 1 : 0;
				slips += (line.mSay == Say::CORRECT || line.mSay == Say::EARLIER || line.mSay == Say::HONEST) ? 1 : 0;
				if (before > 0 && game.getLines()[before - 1].mSay == Say::ASK_EVIDENCE && game.getLines()[before - 1].mWho == line.mFrom)
					++shown;
				proofs += (line.mSay == Say::ASK_EVIDENCE) ? 1 : 0;
			}
			fakeWins += (isFake && !game.hasCrewWon()) ? 1 : 0;
		}
		check(real > 40 && fake > 15 && wrong == 0 && caught > 3 && caught < fake && fakeWins > 0, "detectives tell what they know " + std::to_string(real) + " times, " + std::to_string(fake) + " are made up, " + std::to_string(caught) + " times that's noticed (" + std::to_string(fakeWins) + " lost), " + std::to_string(wrong) + " wrong");
		check(proofs > 15 && shown * 10 >= proofs * 7 && exhibits > 10 && slips > 15, "proof is asked for " + std::to_string(proofs) + " times, and answered " + std::to_string(shown) + " times. " + std::to_string(exhibits) + " stories don't fit, " + std::to_string(slips) + " times it was only mixed up");
	}

	// "How do you know that it was me?" - told right to their face
	{
		int reasons = 0;
		int direct = 0;
		std::set<std::string> texts;
		const std::vector<std::string> names(MAX_PLAYERS, "TAILS");
		for (int seed = 1; seed <= 150; ++seed)
		{
			Game game;
			Setup setup;
			setup.mAllBots = true;
			setup.mSeed = (uint32_t)(seed * 19);
			setup.mHasRoles = (seed % 2 == 0);
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			for (int ticks = 0; game.getPhase() != Phase::OVER && ticks < 30 * 60 * TICKS; ++ticks)
			{
				const size_t before = game.getLines().size();
				game.update(inputs);
				if (game.getLines().size() != before + 1 || before == 0)
					continue;
				const Line& line = game.getLines().back();
				const Line& last = game.getLines()[before - 1];
				if ((last.mSay != Say::ASK_WHY && last.mSay != Say::ASK_EVIDENCE) || last.mWho != line.mFrom || line.mWho != last.mFrom)
					continue;
				++reasons;
				direct += line.mIsDirect ? 1 : 0;
				texts.insert(getText(line, names.data()));
			}
		}
		check(reasons > 20 && direct == reasons && texts.size() > 8, "\"How do you know?\" gets a reason, right to their face (" + std::to_string(direct) + " times, " + std::to_string(texts.size()) + " different ones)");
		int shown = 0;
		for (const std::string& text : texts)
		{
			if (++shown <= 10)
				RMX_LOG_INFO("  " << text);
		}
	}

	// A player does their jobs, one after another. The CPUs aren't after them more than after anybody else, and those who stand up for a spy are safer
	{
		int captures[2] = { 0, 0 };				// All of them, and the player
		float expected = 0.0f;
		int first = 0;
		int unreachable = 0;
		uint32_t shortest = 99999;
		int lifetime[2] = { 0, 0 };
		int rounds[2] = { 0, 0 };
		for (int seed = 1; seed <= 400; ++seed)
		{
			const bool isNice = (seed & 1) != 0;
			Game game;
			Setup setup;
			setup.mRole = 1;
			setup.mSeed = (uint32_t)((seed + 1) / 2);
			setup.mCharacter = seed / 2 % MAX_PLAYERS;
			game.start(setup);
			Input inputs[MAX_PLAYERS];
			int station = -1;
			int busy = 0;
			int walking = 0;
			uint32_t near[MAX_PLAYERS] = { 0 };
			size_t lines = 0;
			while (game.getPhase() != Phase::OVER && game.getTick() < 30 * 60 * TICKS)
			{
				const Player& me = game.getPlayer(0);
				inputs[0] = Input();
				if (game.getPhase() == Phase::PLAYING && !me.mIsOut)
				{
					if (me.mStation >= 0)
					{
						if (++busy > 9 * TICKS)
							game.finishWork(0);
						walking = 0;
					}
					else
					{
						busy = 0;
						station = -1;
						for (const Job& job : me.mJobs)
						{
							if (!job.mDone && station < 0)
								station = (job.mIsLoaded && job.mNext >= 0) ? job.mNext : job.mStation;
						}
						if (station >= 0)
						{
							inputs[0] = game.getWay(0, station);
							unreachable += (++walking == 40 * TICKS) ? 1 : 0;
						}
						if (game.getAction(0) == Game::Action::WORK || game.getAction(0) == Game::Action::REPORT)
							inputs[0].mUse = true;
					}
					// For how long has somebody been right there?
					for (int k = 1; k < game.getNumPlayers(); ++k)
					{
						const Player& other = game.getPlayer(k);
						const bool isClose = (other.mIsSpy && !other.mIsOut && other.mVent < 0 && other.getDeck() == me.getDeck() && std::fabs(other.mX - me.mX) < 34.0f);
						near[k] = isClose ? (near[k] + 1) : 0;
					}
				}
				if (game.getPhase() == Phase::TALKING && !me.mIsOut)
				{
					if (game.getLines().size() > lines && game.canSay(0))
					{
						lines = game.getLines().size();
						for (int k = 1; k < game.getNumPlayers(); ++k)
						{
							if (game.getPlayer(k).mIsSpy && !game.getPlayer(k).mIsOut && (lines % 3) == 1)
							{
								game.say(0, isNice ? Say::VOUCH : Say::SUSPECT, k, -1);
								break;
							}
						}
					}
				}
				else
					lines = 0;
				int crew = 0;
				for (int k = 0; k < game.getNumPlayers(); ++k)
					crew += (!game.getPlayer(k).mIsOut && !game.getPlayer(k).mIsSpy) ? 1 : 0;
				const bool wasIn = !me.mIsOut;
				game.update(inputs);
				EventInfo info;
				while (game.takeEvent(info))
				{
					if (info.mEvent != Event::CAPTURE || !wasIn)
						continue;
					++captures[0];
					expected += 1.0f / (float)crew;
					if (info.mWho == 0)
					{
						++captures[1];
						uint32_t longest = 0;
						for (int k = 1; k < game.getNumPlayers(); ++k)
							longest = std::max(longest, near[k]);
						shortest = std::min(shortest, longest);
						first += (game.getCapsules().size() == 1 && captures[0] == 0) ? 1 : 0;
					}
				}
			}
			if (game.getPlayer(0).mIsOut || game.getPhase() == Phase::OVER)
			{
				lifetime[isNice ? 1 : 0] += game.getPlayer(0).mIsOut ? 0 : 1;
				++rounds[isNice ? 1 : 0];
			}
		}
		const int share = (int)((float)captures[1] * 100.0f / expected);
		check(unreachable == 0, "all stations can be reached (" + std::to_string(unreachable) + " not)");
		check(share < 115, "the player gets locked up " + std::to_string(share) + " % as often as everybody else (" + std::to_string(captures[1]) + " of " + std::to_string(captures[0]) + ")");
		const int survived[2] = { lifetime[0] * 100 / std::max(rounds[0], 1), lifetime[1] * 100 / std::max(rounds[1], 1) };
		check(survived[1] > survived[0] + 5, "those who accuse a spy are still there at the end in " + std::to_string(survived[0]) + " % of the rounds, and those who trust them in " + std::to_string(survived[1]) + " %");
		RMX_LOG_INFO("The shortest warning: " << shortest << " ticks");
	}

	// All places can be reached from the floor, and nothing's in the way of something else
	for (int map = 0; map < NUM_MAPS; ++map)
	{
		useMap(map);
		std::string problems;
		std::vector<std::pair<int, int>> things;		// Deck and position
		for (const Station& station : getMap().mStations)
		{
			if (getRoomAt((float)station.mX, (float)getFloor(station.mRoom / getMap().mPerDeck)) != station.mRoom)
				problems += std::string(station.mName) + " is in the wrong room. ";
			if (station.mY == FLOOR_Y)
				things.emplace_back(station.mRoom / getMap().mPerDeck, station.mX);
			else
			{
				bool isStanding = false;
				for (const Platform& platform : getMap().mPlatforms)
					isStanding = isStanding || (platform.mRoom == station.mRoom && platform.mY == station.mY && station.mX % ROOM_WIDTH >= platform.mX + 14 && station.mX % ROOM_WIDTH <= platform.mX + platform.mWidth - 14);
				if (!isStanding || station.mY < FLOOR_Y - 76)
					problems += std::string(station.mName) + " can't be reached. ";
			}
		}
		for (const Vent& vent : getMap().mVents)
		{
			if (getRoomAt((float)vent.mX, (float)getFloor(vent.mRoom / getMap().mPerDeck)) != vent.mRoom || &getMap().mVents[getMap().mVents[getMap().mVents[vent.mNext].mNext].mNext] != &vent)
				problems += "A vent leads nowhere. ";
			things.emplace_back(vent.mRoom / getMap().mPerDeck, vent.mX);
		}
		for (const Shaft& shaft : getMap().mShafts)
		{
			things.emplace_back(shaft.mDeck, shaft.mSpringX);
			things.emplace_back(shaft.mDeck - 1, shaft.mTrapX);
		}
		for (const Lever& lever : getMap().mLevers)
			things.emplace_back(lever.mRoom / getMap().mPerDeck, lever.mX);
		for (int deck = 1; deck < getMap().mDecks; ++deck)
		{
			bool hasWay = false;
			for (const Shaft& shaft : getMap().mShafts)
				hasWay = hasWay || (shaft.mDeck == deck);
			if (!hasWay)
				problems += "No way up from deck " + std::to_string(deck) + ". ";
		}
		things.emplace_back(getMap().mHall / getMap().mPerDeck, getMap().mButtonX);
		things.emplace_back(getRepairRoom(Sabotage::LIGHTS) / getMap().mPerDeck, getRepairX(Sabotage::LIGHTS));
		things.emplace_back(getRepairRoom(Sabotage::ENGINE) / getMap().mPerDeck, getRepairX(Sabotage::ENGINE));
		for (size_t k = 0; k < things.size(); ++k)
		{
			for (size_t i = 0; i < k; ++i)
			{
				if (things[k].first == things[i].first && std::abs(things[k].second - things[i].second) < 44)
					problems += "Too close on deck " + std::to_string(things[k].first) + ": " + std::to_string(things[i].second) + " and " + std::to_string(things[k].second) + ". ";
			}
		}
		check(problems.empty(), std::string("a fine place: ") + getMap().mName + ". " + problems);
	}

	useMap(0);

	std::string names[MAX_PLAYERS] = { "SONIC", "TAILS" };
	Line line;
	line.mSay = Say::HEADING;
	line.mWho = 1;
	line.mPlace = 9;
	check(getText(line, names) == "I saw TAILS heading for the Armory!", "a sentence: " + getText(line, names));
	{
		Line all;
		all.mSay = Say::WITHALL;
		all.mPlace = 0;
		all.mCompany = 0x0e;
		const std::string some = getText(all, names);
		all.mCompany |= Line::EVERYBODY;
		const std::string everybody = getText(all, names);
		check(some.find(" and ") != std::string::npos && everybody.find("We were all in ") == 0 && everybody.find(" and ") == std::string::npos, some + "  -  " + everybody);
	}

	Record record;
	uint32_t rings = 0;
	int levelUps = 0;
	const auto play = [&](uint32_t date, const Record::Result& result)
	{
		const int level = hats::getLevel(record.mXp);
		const uint32_t all = record.onResult(date, result);
		levelUps += hats::getLevel(record.mXp) - level;
		return all - (uint32_t)(hats::getLevel(record.mXp) - level) * 50;		// Those are extra
	};
	for (int k = 0; k < 5; ++k)
		rings += play(20261228, makeResult(k == 0, true, 2, 1));
	const uint32_t lost = play(20261228, makeResult(false, false));
	const uint32_t next = play(20261229, makeResult(false, true));
	check(levelUps >= 2, "... and each level brings some more: " + std::to_string(levelUps));
	check(rings == 80 + 60 + 60 && lost == 0 && next == 60, "the first three wins of a day bring rings");
	Record again;
	again.fromText(record.toText());
	check(again.toText() == record.toText() && again.mPlayed == 7 && again.mCrewWins == 5 && again.mSpyWins == 1, "the record is kept");
	again.fromText("something else");
	check(again.mPlayed == 0, "... and a broken file is a fresh start");
}

static void quizShow()
{
	using namespace n3ds;
	// Every question there is: it has to fit, and make sense
	const auto findProblem = [](const quiz::Question& question) -> std::string
	{
		if (question.mText.empty() || question.mText.length() > 80)
			return "question length: " + question.mText;
		if (question.mNote.empty() || question.mNote.length() > 62)
			return "note length: " + question.mNote;
		if (question.mCorrect < -1 || question.mCorrect >= 4 || (question.mCorrect == -1) != (question.mKind == quiz::Kind::GAG))
			return "right answer: " + question.mText;
		for (int k = 0; k < 4; ++k)
		{
			if (question.mAnswers[k].empty() || question.mAnswers[k].length() > 28)
				return "answer length: " + question.mAnswers[k];
			for (int j = 0; j < k; ++j)
			{
				if (question.mAnswers[j] == question.mAnswers[k])
					return "same answer twice: " + question.mText;
			}
		}
		for (const std::string* text : { &question.mText, &question.mNote, &question.mAnswers[0], &question.mAnswers[1], &question.mAnswers[2], &question.mAnswers[3] })
		{
			for (const char character : *text)
			{
				if (character < 32 || character > 126)
					return "letters: " + *text;
			}
		}
		return "";
	};
	std::string problems;
	std::set<std::string> texts;
	int perDifficulty[3] = { 0 };
	for (int k = 0; k < quiz::getNumTexts(); ++k)
	{
		const quiz::Question question = quiz::getText(k);
		const std::string problem = findProblem(question);
		problems += problem.empty() ? "" : (problem + "; ");
		if (!texts.insert(question.mText).second)
			problems += "twice: " + question.mText + "; ";
		++perDifficulty[question.mDifficulty];
	}
	for (int k = 0; k < quiz::getNumGags(); ++k)
		problems += findProblem(quiz::getGag(k));
	for (int k = 0; k < quiz::getNumTricks(); ++k)
	{
		problems += findProblem(quiz::getTrick(k));
		if (!texts.insert(quiz::getTrick(k).mText).second)
			problems += "twice: " + quiz::getTrick(k).mText + "; ";
	}
	check(problems.empty(), "all " + std::to_string(quiz::getNumTexts()) + " questions fit (" + std::to_string(perDifficulty[0]) + " easy, " + std::to_string(perDifficulty[1]) + " medium, " + std::to_string(perDifficulty[2]) + " hard): " + problems);

	// Three years of daily shows
	static const int DAYS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	std::map<std::string, int> lastSeen;
	std::map<int, int> rightPlaces;
	std::set<int> kinds;
	int number = 0;
	int soonest = 9999;
	bool different = true;
	std::string previous;
	for (int year = 2026; year <= 2028; ++year)
	{
		for (int month = 1; month <= 12; ++month)
		{
			for (int day = 1; day <= DAYS[month - 1]; ++day, ++number)
			{
				const std::vector<quiz::Question> show = quiz::makeDailyShow((uint32_t)(year * 10000 + month * 100 + day));
				if ((int)show.size() != quiz::DAILY_QUESTIONS)
					problems += "size; ";
				std::string all;
				for (const quiz::Question& question : show)
				{
					problems += findProblem(question);
					kinds.insert((int)question.mKind);
					++rightPlaces[question.mCorrect];
					all += question.mText + question.mAnswers[0];
					if (question.mKind == quiz::Kind::TEXT)
					{
						const auto it = lastSeen.find(question.mText);
						if (it != lastSeen.end())
							soonest = std::min(soonest, number - it->second);
						lastSeen[question.mText] = number;
					}
				}
				different &= (all != previous);
				previous = all;
			}
		}
	}
	check(problems.empty() && different, std::to_string(number) + " daily shows, all of them fine: " + problems);
	check((int)lastSeen.size() == quiz::getNumTexts() && soonest >= 7, "... all questions are used, and none comes again within " + std::to_string(soonest) + " days");
	check((int)kinds.size() == quiz::NUM_KINDS && rightPlaces[0] > 2000 && rightPlaces[1] > 2000 && rightPlaces[2] > 2000 && rightPlaces[3] > 2000, "... with all kinds, and the right answer is anywhere");
	const std::vector<quiz::Question> once = quiz::makeDailyShow(20261226);
	const std::vector<quiz::Question> again = quiz::makeDailyShow(20261226);
	bool same = true;
	for (int k = 0; k < quiz::DAILY_QUESTIONS; ++k)
	{
		same &= (once[k].mText == again[k].mText && once[k].mAnswers[2] == again[k].mAnswers[2] && once[k].mCorrect == again[k].mCorrect);
		printf("    %d. %s  [%s | %s | %s | %s]  %s\n", k + 1, once[k].mText.c_str(), once[k].mAnswers[0].c_str(), once[k].mAnswers[1].c_str(), once[k].mAnswers[2].c_str(), once[k].mAnswers[3].c_str(), (once[k].mCorrect < 0) ? "all" : once[k].mAnswers[once[k].mCorrect].c_str());
	}
	check(same, "the same show for everybody");

	// What's right: the generated ones against the game's order and the badniks' own list
	{
		int seen = 0;
		int mischiefs[4] = { 0 };
		int sums = 0, unchecked = 0;
		for (uint32_t seed = 1; seed <= 100; ++seed)
		{
			quiz::EndlessShow show(seed);
			std::set<std::string> ids;
			for (int k = 0; k < 60; ++k)
			{
				const quiz::Question question = show.next();
				problems += findProblem(question);
				++seen;
				if (k < 40 && !ids.insert(std::to_string((int)question.mKind) + "/" + std::to_string(question.mSubject)).second)
					problems += "again: " + question.mText + "; ";
				const std::string right = question.mAnswers[std::max(question.mCorrect, 0)];
				if ((question.mKind == quiz::Kind::BADNIK || question.mKind == quiz::Kind::SHADOW) && right != badniks::getInfo(question.mSubject).mName)
					problems += "badnik; ";
				if (question.mKind == quiz::Kind::PLACE && right != challenges::getZoneName((uint8_t)(question.mSubject >> 8)))
					problems += "place " + right + "/" + challenges::getZoneName((uint8_t)(question.mSubject >> 8)) + "; ";
				if (question.mKind == quiz::Kind::CLUE && (right != badniks::getInfo(question.mSubject).mName || question.mText.find(right) != std::string::npos))
					problems += "clue: " + question.mText + "; ";
				if (question.mKind == quiz::Kind::RESIDENT)
				{
					const int zone = badniks::getInfo(question.mSubject).mZone;
					for (int j = 0; j < badniks::NUM_BADNIKS; ++j)
					{
						for (int i = 0; i < 4; ++i)
						{
							if (question.mAnswers[i] == badniks::getInfo(j).mName && (badniks::getInfo(j).mZone == zone) != (i == question.mCorrect))
								problems += "resident: " + question.mText + "; ";
						}
					}
				}
				if (question.mKind == quiz::Kind::FIRST)
				{
					static const char* const ORDER[10] = { "Angel Island", "Hydrocity", "Marble Garden", "Carnival Night", "IceCap", "Launch Base", "Mushroom Hill", "Flying Battery", "Sandopolis", "Lava Reef" };
					const bool last = (question.mText.find("last") != std::string::npos);
					const int rightPlace = (int)(std::find(ORDER, ORDER + 10, right) - ORDER);
					for (const std::string& answer : question.mAnswers)
					{
						const int place = (int)(std::find(ORDER, ORDER + 10, answer) - ORDER);
						if (place > 9 || (last ? (place > rightPlace) : (place < rightPlace)))
							problems += "first: " + question.mText + "; ";
					}
				}
				if (question.mMischief == quiz::Mischief::LIE ? (question.mLie < 0 || question.mLie == question.mCorrect) : (question.mLie != -1))
					problems += "a lie that's true: " + question.mText + "; ";
				if (question.mMischief != quiz::Mischief::NONE)
				{
					++mischiefs[(int)question.mMischief];
					quiz::Question swapped = question;
					quiz::swapAnswers(swapped);
					bool allMoved = true;
					for (int j = 0; j < 4; ++j)
						allMoved &= (swapped.mAnswers[j] != question.mAnswers[j]);
					if (!allMoved || swapped.mAnswers[swapped.mCorrect] != right)
						problems += "swapped: " + question.mText + "; ";
				}
				// The math, once more and by itself
				int a = 0, b = 0, c = 0, d = 0;
				if (question.mKind == quiz::Kind::MATH)
				{
					int result = -1;
					const char* text = question.mText.c_str();
					int row[5] = { 0 };
					if (sscanf(text, "How much is %d + %d x %d - %d?", &a, &b, &c, &d) == 4)				result = a + b * c - d;
					else if (sscanf(text, "No paper, no calculator: how much is %d x %d?", &a, &b) == 2)	result = a * b;
					else if (sscanf(text, "Super with %d rings. How many are left after 1 minute and %d seconds?", &a, &b) == 2)  result = a - 60 - b;
					else if (sscanf(text, "%d times my secret number, plus %d, is %d.", &a, &b, &c) == 3)	result = ((c - b) % a == 0) ? (c - b) / a : -1;
					else if (sscanf(text, "%d badniks, %d feet", &a, &b) == 2)								result = (b - 2 * a) / 2;
					else if (sscanf(text, "%d badniks, and %d%% of them", &a, &b) == 2)						result = (a * (100 - b) % 100 == 0) ? a * (100 - b) / 100 : -1;
					else if (sscanf(text, "I give 1/%d of my %d rings away, then 1/%d", &a, &b, &c) == 3)	result = (b % a == 0 && (b - b / a) % c == 0) ? (b - b / a) - (b - b / a) / c : -1;
					else if (sscanf(text, "My airship does %d km an hour. How far does it get in %d", &a, &b) == 2)  result = (a * b % 60 == 0) ? a * b / 60 : -1;
					else if (sscanf(text, "What comes next? %d, %d, %d, %d, %d", &row[0], &row[1], &row[2], &row[3], &row[4]) == 5)
						result = (row[2] - row[1] == 2 * (row[1] - row[0])) ? row[4] + 5 * (row[1] - row[0]) : row[4] * 2 + (row[1] - 2 * row[0]);
					else
						++unchecked;
					if (result != -1 || (sscanf(text, "I give 1/%d", &a) == 1))
					{
						++sums;
						if (atoi(right.c_str()) != result)
							problems += "math: " + question.mText + " " + right + "; ";
					}
				}
				if (question.mKind == quiz::Kind::ODD)
				{
					std::set<int> homes;
					int odd = -1;
					for (int j = 0; j < badniks::NUM_BADNIKS; ++j)
					{
						for (int i = 0; i < 4; ++i)
						{
							if (question.mAnswers[i] != badniks::getInfo(j).mName)
								continue;
							if (i == question.mCorrect)
								odd = badniks::getInfo(j).mZone;
							else
								homes.insert(badniks::getInfo(j).mZone);
						}
					}
					if (homes.size() != 1 || homes.count(odd))
						problems += "odd one; ";
				}
				if (question.mKind == quiz::Kind::ANAGRAM)
				{
					const size_t from = question.mText.find('"') + 1;
					std::string letters = question.mText.substr(from, question.mText.find('"', from) - from), name;
					for (const char character : right)
					{
						if (character != ' ')
							name += (char)toupper(character);
					}
					if (letters == name || !std::is_permutation(letters.begin(), letters.end(), name.begin(), name.end()))
						problems += "anagram " + letters + "; ";
				}
				if (question.mKind == quiz::Kind::HOME && right != challenges::getZoneName(badniks::getInfo(question.mSubject).mZone))
					problems += "home; ";
				if (question.mKind == quiz::Kind::ORDER)
				{
					for (const std::string& answer : question.mAnswers)
					{
						if (question.mText.find(answer) != std::string::npos)
							problems += "gives it away: " + question.mText + "; ";
					}
				}
			}
		}
		check(problems.empty(), std::to_string(seen) + " endless questions: " + problems.substr(0, 300));
		check(sums > 150 && mischiefs[1] > 200 && mischiefs[2] > 200 && mischiefs[3] > 200, "... with " + std::to_string(sums) + " sums done again (" + std::to_string(unchecked) + " others), and the host cheats " + std::to_string(mischiefs[1] + mischiefs[2] + mischiefs[3]) + " times");

		// Many shows in a row: none of the written questions again before all of its difficulty were there
		std::map<std::string, int> asked;
		uint32_t textsSeen[3] = { 0, 0, 0 };
		bool fresh = true;
		for (uint32_t number = 0; number < 200; ++number)
		{
			quiz::EndlessShow show(number * 77 + 5, textsSeen);
			for (int k = 0; k < 15; ++k)
			{
				const quiz::Question question = show.next();
				if (question.mKind == quiz::Kind::TEXT)
					fresh = fresh && (asked[question.mText]++ < (int)(show.getTextsSeen()[question.mDifficulty] + perDifficulty[question.mDifficulty] - 1) / perDifficulty[question.mDifficulty]);
			}
			std::copy(show.getTextsSeen(), show.getTextsSeen() + 3, textsSeen);
		}
		check(fresh && (int)asked.size() == quiz::getNumTexts(), "one endless show after another: " + std::to_string(asked.size()) + " different texts");
	}
	check(quiz::getSeconds(true, 9) == 20.0f && quiz::getSeconds(false, 0) == 20.0f && quiz::getSeconds(false, 500) == 10.0f, "time for an answer");
	check(quiz::getPoints(20.0f, 20.0f, 0) == 200 && quiz::getPoints(0.0f, 20.0f, 0) == 100 && quiz::getPoints(-5.0f, 20.0f, 100) == 200, "points for an answer");

	// The show of the day pays once
	fake::setTime(2026, 12, 26, 12, 0);
	const uint32_t xpBefore = challenges::get().mXp;
	const uint32_t vouchersBefore = journal::get().mVouchers;
	const uint64_t interestBefore = ringbank::get().getInterest();
	quiz::Reward reward;
	check(quiz::get().mDate == 20261226 && quiz::get().mAnswered == 0 && !quiz::finish(reward), "a new show, nothing to pay yet");
	for (int k = 0; k < 4; ++k)
		quiz::onAnswer(true, 200);
	quiz::onJoker(1);
	quiz::Record copy;
	copy.fromText(quiz::get().toText());
	check(copy.mAnswered == 4 && copy.mRight == 4 && copy.mResults == 15 && copy.mPoints == 800 && copy.mStreak == 4 && copy.mJokers == 2 && !copy.mPaid, "left in the middle, it goes on there later");
	for (int k = 4; k < 10; ++k)
		quiz::onAnswer(true, 200);
	quiz::onAnswer(true, 200);
	check(quiz::finish(reward) && reward.mXp == 75 && reward.mRings == 100 && reward.mVouchers == 1 && quiz::get().mPoints == 2000, "ten of ten: 75 XP, 100 rings and a voucher");
	check(!quiz::finish(reward) && challenges::get().mXp == xpBefore + 75 && journal::get().mVouchers >= vouchersBefore + 1 && ringbank::get().getInterest() >= interestBefore + 100, "... only once");
	fake::setTime(2026, 12, 27, 0, 5);
	check(quiz::get().mAnswered == 0 && !quiz::get().mPaid && quiz::get().mPerfect == 1 && quiz::get().mShows == 1, "a new day, a new show");
	check(quiz::onEndless(12) && !quiz::onEndless(11) && quiz::get().mBestEndless == 12 && quiz::get().mTotalRight == 33, "the endless record");
	check(quiz::getReward(0).mXp == 0 && quiz::getReward(9).mVouchers == 0 && quiz::getReward(9).mXp == 45, "less for less");

	// The file may say anything
	copy.fromText("quiz 1\ntoday=20261227 99 65535 9999999 99 255 1\ntotal=1 2 3 -5 -5\n");
	check(copy.mAnswered == 10 && copy.mRight == 10 && copy.mPoints == 3000 && copy.mJokers == 3 && copy.mBestDaily == 0 && copy.mBestEndless == 0, "an edited file");
	copy.fromText("something else\n");
	check(copy.mDate == 0 && copy.mShows == 0, "no quiz file at all");
}

static void quizReload()
{
	using namespace n3ds;
	fake::setTime(2026, 12, 26, 12, 0);
	mkdir("sdmc:/3ds", 0777);
	mkdir("sdmc:/3ds/sonic3air", 0777);
	mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
	FILE* file = fopen("sdmc:/3ds/sonic3air/savedata/3ds_quiz.txt", "wb");
	fputs("quiz 1\ntoday=20261226 7 91 900 2 1 0\ntotal=3 1 55 1700 21\n", file);
	fclose(file);
	const quiz::Record& record = quiz::get();
	check(record.mAnswered == 7 && record.mRight == 5 && record.mPoints == 900 && record.mBestEndless == 21 && record.mTotalRight == 55, "the quiz goes on after a restart");
}

static void actMachine()
{
	using namespace n3ds;
	using machine::Rank;
	machine::Result good;
	good.mWidth = 8800;			// 105 seconds are fine for it
	good.mSeconds = 90;
	good.mRings = 60;
	check([] { machine::Result act; act.mWidth = 8800; const int alone = machine::getGoodSeconds(act); act.mHasBoss = true; return alone == 105 && machine::getGoodSeconds(act) == 150; }(), "a longer act and a boss give more time");
	check(machine::getPoints(good) == 100 && machine::getRank(good) == Rank::S, "fast, rich and not hurt is an S");
	machine::Result lost = good;
	lost.mLives = 1;
	check(machine::getRank(lost) == Rank::A, "no S with a life lost");
	machine::Result bad;
	bad.mWidth = 8800;
	bad.mSeconds = 600;
	bad.mHits = 9;
	bad.mLives = 5;
	check(machine::getPoints(bad) == 0 && machine::getRank(bad) == Rank::C, "slow, poor and hurt is a C");
	machine::Result slow = good;
	slow.mSeconds = 157;
	check(machine::getPoints(slow) < 80 && machine::getPoints(slow) > 60, "a bit too slow costs some points");
	check(machine::getTogether(Rank::S, Rank::S) == Rank::S && machine::getTogether(Rank::S, Rank::A) == Rank::A && machine::getTogether(Rank::C, Rank::A) == Rank::B, "two acts together");

	machine::Records records;
	machine::Reward reward = records.onAct(good, 20261227);
	check(reward.mIsFirstToday && reward.mRings == 2 * 460 && reward.mXp == 50, "the first act of the day brings twice as much");
	reward = records.onAct(good, 20261227);
	check(!reward.mIsFirstToday && reward.mRings == 460 && reward.mXp == 25, "the second one doesn't");
	good.mRings = 5000;
	check(records.onAct(good, 20261227).mRings == 700, "not more than 300 rings of an act count");
	int boxes = 0;
	for (int k = 3; k < 30; ++k)
		boxes += (int)records.onAct(bad, 20261227).mBoxes;
	check(boxes == 3 && records.mActs == 30 && records.getActsToBox() == 10, "a Bonus Box for each tenth act");
	check(records.onAct(bad, 0).mIsFirstToday == false, "without a date, nothing is the first of the day");

	reward = records.onZone(3, Rank::B, 20261227);
	check(reward.mIsNewMedal && reward.mBoxes == 1 && reward.mVouchers == 1 && reward.mRings == 750 && records.getNumMedals() == 1, "a zone's first medal");
	reward = records.onZone(3, Rank::B, 20261227);
	check(!reward.mIsNewMedal && reward.mBoxes == 0 && reward.mVouchers == 0 && reward.mRings == 750, "the same one again");
	reward = records.onZone(3, Rank::S, 20261228);
	check(reward.mIsNewMedal && reward.mBoxes == 0 && reward.mVouchers == 1 && records.mMedals[3] == 4 && records.getNumMedals() == 1, "a better one, on the next day");
	records.onZone(3, Rank::C, 20261228);
	check(records.mMedals[3] == 4, "a worse one doesn't replace it");
	records.onZone(77, Rank::S, 20261228);
	check(records.getNumMedals() == 1, "a zone that isn't there has no medal");

	reward = records.onGauntlet(0, 20261227);
	check(reward.mRings == 0 && !reward.mIsRecord && reward.mVouchers == 0, "a gauntlet without a single act");
	reward = records.onGauntlet(5, 20261227);
	check(reward.mRings == 1500 && reward.mXp == 75 && reward.mIsRecord && reward.mVouchers == 2, "five in a row");
	reward = records.onGauntlet(4, 20261227);
	check(reward.mRings == 1000 && !reward.mIsRecord && reward.mVouchers == 0 && records.mGauntletBest == 5, "four after that aren't a record");
	check(records.onGauntlet(500, 20261228).mRings == 21000 && records.mGauntletBest == 500, "there's a limit for the rings, but not for the record");

	machine::Result duel;
	duel.mIsDuel = true;
	duel.mSeconds = 140;
	duel.mHits = 2;
	check(machine::getRank(duel) == Rank::S, "a quick duel is an S, no matter how few rings there are");
	duel.mSeconds = 260;
	duel.mLives = 1;
	check(machine::getRank(duel) == Rank::B || machine::getRank(duel) == Rank::C, "a slow one with a life lost isn't");
	reward = records.onDuel(200, Rank::A, 20261228);
	check(reward.mRings == 2000 && reward.mXp == 100 && reward.mVouchers == 1 && reward.mBoxes == 1 && !reward.mIsRecord && records.mDuelBest == 200, "Mecha Sonic, for the first time");
	reward = records.onDuel(150, Rank::S, 20261228);
	check(reward.mRings == 750 && reward.mVouchers == 0 && reward.mBoxes == 0 && reward.mIsRecord && records.mDuelBest == 150, "faster, but on the same day");
	reward = records.onDuel(300, Rank::C, 20261229);
	check(reward.mRings == 1000 && reward.mVouchers == 1 && !reward.mIsRecord && records.mDuelBest == 150 && records.mDuels == 3, "slower, on the next day");

	machine::Records copy;
	copy.fromText(records.toText());
	check(copy.mDuels == 3 && copy.mDuelBest == 150 && copy.mDuelDate == 20261229, "the duels are saved, too");
	check(copy.toText() == records.toText() && copy.mMedals[3] == 4 && copy.mActs == 31 && copy.mGauntletBest == 500, "saved and loaded again");
	copy.fromText("acts=12\nmedals=9x4\nsomething=5\nbest");
	check(copy.mActs == 12 && copy.mMedals[0] == 0 && copy.mMedals[1] == 0 && copy.mMedals[2] == 4 && copy.mGauntletBest == 0, "a damaged file");
}

static void actMachineReload()
{
	using namespace n3ds;
	fake::setTime(2026, 12, 27, 12, 0);
	mkdir("sdmc:/3ds", 0777);
	mkdir("sdmc:/3ds/sonic3air", 0777);
	mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
	FILE* file = fopen("sdmc:/3ds/sonic3air/savedata/3ds_machine.txt", "wb");
	fputs("acts=9\nzones=2\nbest=4\nfirst=20261227\nmedals=00200000\n", file);
	fclose(file);
	const uint64_t rings = ringbank::get().getTotal(0);
	const uint32_t before = journal::get().mBonusBoxes;
	machine::Result result;
	result.mWidth = 5500;
	result.mSeconds = 70;
	result.mRings = 20;
	const machine::Reward reward = machine::payAct(result);
	check(machine::get().mActs == 10 && machine::get().mGauntletBest == 4 && machine::get().mMedals[2] == 2, "the machine's records are still there after a restart");
	check(reward.mBoxes == 1 && journal::get().mBonusBoxes == before + 1, "the tenth act's Bonus Box");
	check(reward.mRings > 0 && ringbank::get().getTotal(0) == rings + reward.mRings, "the rings are in the bank");
}

static void unlockNews()
{
	using namespace n3ds;
	using Kind = unlocks::News::Kind;
	unlocks::News news;
	unlocks::State state;
	{
		// Someone who already has a lot
		unlocks::Log log;
		state.mBalance = 25000;
		state.mVaults = 0x03;
		state.mPrizes = 6;
		state.mMedalLevel = 12;
		state.mBadniks = 3;
		state.mEmeralds = 7;
		check(!log.take(state, news) && !log.take(state, news), "what's there already isn't news");
		state.mEmeralds = 0;
		check(!log.take(state, news), "the emeralds are in a save");
		state.mEmeralds = 7;
		check(log.take(state, news) && news.mKind == Kind::EMERALDS && !log.take(state, news), "the next seven are news again");
	}
	unlocks::Log log;
	state = unlocks::State();
	check(!log.take(state, news), "nothing at the start");
	state.mBalance = 290;
	check(!log.take(state, news), "290 rings aren't enough for anything");
	state.mBalance = 310;
	check(log.take(state, news) && news.mKind == Kind::UPGRADE && news.mValue == (int)ringbank::Upgrade::BADNIK_RADAR, "the radar can be bought");
	check(!log.take(state, news), "told only once");
	state.mBalance = 0;
	log.take(state, news);
	state.mBalance = 310;
	check(!log.take(state, news), "also not again after the rings were gone");
	state.mBalance = 10500;
	check(log.take(state, news) && news.mKind == Kind::VAULT && news.mValue == 2, "with a lot at once, only the best vault");
	check(log.take(state, news) && news.mKind == Kind::UPGRADE && news.mValue == (int)ringbank::Upgrade::SAVINGS, "and the best upgrade that doesn't need the radar");
	check(!log.take(state, news), "that's all");
	state.mUpgrades = 0x01;
	state.mBadniks = 1;
	check(log.take(state, news) && news.mKind == Kind::PET, "the first badnik can be a pet");
	check(log.take(state, news) && news.mKind == Kind::UPGRADE && news.mValue == (int)ringbank::Upgrade::GOLD_DETECTOR, "with the radar, there's more to buy");
	state.mPrizes = 3;
	check(log.take(state, news) && news.mKind == Kind::THEME && news.mValue == ringbank::getPrize(0).mValue, "the first prize, a theme");
	check(log.take(state, news) && news.mKind == Kind::PRANK && news.mValue == ringbank::getPrize(2).mValue && !log.take(state, news), "the box is no news, the prank is");
	state.mMedalLevel = 9;
	check(!log.take(state, news), "level 9 brings no challenge");
	state.mMedalLevel = 10;
	check(log.take(state, news) && news.mKind == Kind::CHALLENGE && news.mValue == 3, "the Expert challenge at level 10");

	check(log.onSparkFound(20261228) && !log.onSparkFound(20261228) && log.onSparkFound(20261229) && log.getSparks() == 3, "a gift from the spark once a day");
	unlocks::Log copy;
	copy.fromText(log.toText());
	check(copy.toText() == log.toText() && copy.getSparks() == 3 && !copy.take(state, news), "all of it is remembered");
	check(log.hasPrank(friends::PRANK_WAWARIO) && log.hasPrank(friends::SHOWN_WAWARIO_BOSS) && !log.hasPrank(friends::PRANK_KICK) && !log.hasPrank(friends::SHOWN_WAWARIO_TAXES) && !log.hasPrank(friends::SHOWN_WAWARIO_WINDOW), "most of Wawario's pranks have to be won from him");
	check(!log.hasPrank(friends::SHOWN_WAWARIO_PIN) && log.hasPrank(friends::SHOWN_NO_AIR), "so does the bowling, but not the countdown");
	check(!log.onWawarioBeaten(0x0300) && !log.hasPrank(friends::SHOWN_WAWARIO_TAXES), "a mini boss isn't enough");
	check(log.onWawarioBeaten(0x0301) && !log.onWawarioBeaten(0x0301) && log.hasPrank(friends::SHOWN_WAWARIO_TAXES) && !log.hasPrank(friends::PRANK_KICK), "beaten in Carnival Night, that's his taxes");
	check(log.take(state, news) && news.mKind == Kind::PRANK && news.mValue == friends::SHOWN_WAWARIO_TAXES, "and that's news");
	check(log.take(state, news) && news.mKind == Kind::TITLE_PROGRESS && news.mValue == 1 && !log.take(state, news), "one of three zones on the way to the title match, told once");
	check(!log.onWawarioBeaten(0x0301) && log.take(state, news) && news.mKind == Kind::TITLE_SAME_ZONE && news.mValue == 1 && !log.take(state, news), "the same zone again doesn't count, and that's said");
	check(!log.onWawarioBeaten(0x0500) && log.take(state, news) && news.mKind == Kind::TITLE_MINI_BOSS && !log.take(state, news), "neither does a mini boss");
	check(log.onWawarioBeaten(0x0001) && log.onWawarioBeaten(0x0601) && log.onWawarioBeaten(0x1700) && log.onWawarioBeaten(0xffff) && !log.onWawarioBeaten(0x0b01), "the other zones count, too");
	check(log.onWawarioBeaten(0x0501) && log.hasPrank(friends::SHOWN_WAWARIO_PIN), "and in Ice Cap, there's bowling");
	copy.fromText(log.toText());
	check(copy.hasPrank(friends::PRANK_KICK) && copy.hasPrank(friends::SHOWN_WAWARIO_WINDOW) && copy.getWawarioWins() == log.getWawarioWins(), "the wins are remembered");
	check(copy.take(state, news) && news.mValue == friends::PRANK_KICK && copy.take(state, news) && news.mValue == friends::SHOWN_WAWARIO_WINDOW && copy.take(state, news) && news.mValue == friends::SHOWN_WAWARIO_PIN, "three more pranks to tell about");
	check(copy.take(state, news) && news.mKind == Kind::TITLE_OPEN && !copy.take(state, news), "and the title match is open");
	check(!copy.onWawarioBeaten(0x0301) && !copy.take(state, news), "after that, nobody counts anymore");
	copy.fromText("");
	check(!copy.take(state, news) && !copy.take(state, news), "an empty file is a new start");
}

static void boxingMatch()
{
	using namespace n3ds;
	// Many fights, by somebody who's good at it, by somebody who's learning, and by somebody who does nothing at all
	const int SKILLS[3] = { 95, 40, -1 };
	int wins[3] = { 0, 0, 0 }, most = 0;
	int sways = 0, catches = 0, agains = 0, longest = 0;
	bool fair = true, over = true, whole = true, angry = true;
	const int FIGHTS = 120;
	for (int kind = 0; kind < 3; ++kind)
	{
		for (int seed = 1; seed <= FIGHTS; ++seed)
		{
			boxing::Match match;
			match.start((uint32_t)(seed * 77 + kind), false);
			boxing::Bot bot;
			bot.start((uint32_t)seed, std::max(SKILLS[kind], 0));
			std::vector<boxing::Event> events;
			int ticks = 0, lastWind = 0, finale = 0, volleys = 0;
			std::set<int> passed;
			while (match.getPhase() != boxing::Phase::WON && match.getPhase() != boxing::Phase::LOST && ++ticks < 60 * 60 * 20)
			{
				events.clear();
				const bool wasAside = (match.getBoxer() == boxing::Boxer::SWAY);
				const bool wasDown = (match.getPhase() == boxing::Phase::HE_IS_DOWN);
				match.step((SKILLS[kind] < 0) ? boxing::Buttons() : bot.think(match), events);
				// His bar is full again before the next round begins
				if (wasDown && match.getPhase() == boxing::Phase::ROUND)
					angry = angry && match.getHisHealth() == match.getHisMaxHealth();
				for (const boxing::Event& event : events)
				{
					if (event.mType == boxing::Event::Type::SWAY)
						++sways;
					else if (event.mType == boxing::Event::Type::COUNTER && wasAside)
						++catches;
					else if (event.mType == boxing::Event::Type::ULTIMATE)
						finale = ticks;
					else if (event.mType == boxing::Event::Type::PASSED)
						passed.insert((int)match.getMove());
					else if (event.mType == boxing::Event::Type::AGAIN)
						++agains;
					else if (event.mType == boxing::Event::Type::BALL_BACK && match.isUltimate() && match.getPassed() == boxing::NUM_ULTIMATE)
						++volleys;
					else if (event.mType == boxing::Event::Type::KNOCKOUT)
					{
						// Every single one dodged, and then back into his face
						whole = whole && finale > 0 && (int)passed.size() == boxing::NUM_ULTIMATE && volleys >= boxing::NUM_VOLLEYS;
						longest = std::max(longest, ticks - finale);
					}
					if (event.mType == boxing::Event::Type::WIND)
						lastWind = ticks;
					else if (event.mType == boxing::Event::Type::SWING)
						fair = fair && (ticks - lastWind >= 14);		// There has to be something to see first
				}
				fair = fair && match.getHealth() >= 0 && match.getHealth() <= boxing::MAX_HEALTH && match.getRings() >= 0 && match.getRings() <= boxing::MAX_RINGS && match.getHisHealth() <= match.getHisMaxHealth();
			}
			over = over && ticks < 60 * 60 * 20;
			most = std::max(most, ticks);
			wins[kind] += (match.getPhase() == boxing::Phase::WON) ? 1 : 0;
		}
	}
	printf("boxing: won %d, %d and %d of %d, the longest took %d s\n", wins[0], wins[1], wins[2], FIGHTS, most / 60);
	printf("boxing: swayed %d times, caught %d times; in the finale %d moves had to be dodged again, the longest finale took %d s\n", sways, catches, agains, longest / 60);
	check(whole, "nobody beats him without dodging everything he has and sending the last one back");
	check(angry, "his bar is full before the next round");
	check(sways > FIGHTS && catches > FIGHTS / 4, "he sways aside, and can be caught at it");
	check(over, "every match is over at some point");
	check(fair, "every punch can be seen coming, and all the numbers stay where they belong");
	check(wins[0] >= FIGHTS * 9 / 10 && wins[1] > FIGHTS / 10 && wins[1] < FIGHTS * 9 / 10 && wins[2] == 0, "who knows how it's done wins, who doesn't do anything loses");

	// The huge ball at the end: who waits for the flash gets it, who just goes on punching doesn't
	int timed = 0, mashed = 0;
	for (int kind = 0; kind < 2; ++kind)
	{
		for (int seed = 1; seed <= 20; ++seed)
		{
			boxing::Match match;
			match.start((uint32_t)(seed * 31), false);
			boxing::Bot bot;
			bot.start((uint32_t)seed, 97);
			std::vector<boxing::Event> events;
			int flash = -1, balls = 0;
			for (int ticks = 0; ticks < 60 * 60 * 10 && balls < 20 && match.getPhase() != boxing::Phase::KNOCKOUT && match.getPhase() != boxing::Phase::LOST; ++ticks)
			{
				boxing::Buttons buttons = bot.think(match);
				if (match.isLastBall())
				{
					buttons = boxing::Buttons();
					buttons.mPunchLeft = (kind == 0) ? (flash == 14) : (ticks % 6 == 0);		// Less than a quarter of a second later
				}
				events.clear();
				match.step(buttons, events);
				flash = (flash >= 0) ? (flash + 1) : -1;
				for (const boxing::Event& event : events)
				{
					if (event.mType == boxing::Event::Type::TELL)
						flash = 0;
					else if (event.mType == boxing::Event::Type::WIND && match.isLastBall())
						++balls;
				}
			}
			if (match.getPhase() == boxing::Phase::KNOCKOUT)
				++(kind == 0 ? timed : mashed);
		}
	}
	printf("boxing: the last ball was sent home by %d of 20 who waited for the flash, and by %d of 20 who just punched on\n", timed, mashed);
	check(timed == 20 && mashed <= 2, "the last ball is about timing, not about buttons");

	// His charged punches: two or three, never the same glove three times, and nobody has to be faster than half a second
	int charges = 0, twice = 0, withBall = 0, notOpen = 0, shortest = 999, sameThree = 0, punished = 0, others = 0;
	for (int seed = 1; seed <= 40; ++seed)
	{
		boxing::Match match;
		match.start((uint32_t)(seed * 131), false);
		boxing::Bot bot;
		bot.start((uint32_t)seed, 90);
		std::vector<boxing::Event> events;
		int sides = 0, count = 0;
		for (int ticks = 0; ticks < 60 * 60 * 10 && match.getPhase() != boxing::Phase::WON && match.getPhase() != boxing::Phase::LOST; ++ticks)
		{
			events.clear();
			match.step(bot.think(match), events);
			for (const boxing::Event& event : events)
			{
				if (event.mType == boxing::Event::Type::WIND && event.mValue == (int)boxing::Hit::BALL && match.getMove() == boxing::Move::CHARGE)
				{
					++withBall;
					notOpen += (match.getRound() == 2 && count == 3) ? 0 : 1;
				}
				if (event.mType != boxing::Event::Type::WIND || event.mValue != (int)boxing::Hit::CHARGE)
					continue;
				if (match.getStrikeIndex() == 0)
				{
					++charges;
					sides = count = 0;
				}
				sides += event.mSide;
				if (++count == 3 && std::abs(sides) == 3)
					++sameThree;
				shortest = std::min(shortest, match.getBoxerLength());
				if (count == 1)
					twice += (match.getNumStrikes() == 2) ? 1 : 0;
			}
		}
		// Somebody who only ever hits his gloves gets one back. Somebody who waits doesn't
		for (int kind = 0; kind < 2; ++kind)
		{
			match.start((uint32_t)(seed * 77), false);
			for (int ticks = 0; ticks < 60 * 60; ++ticks)
			{
				events.clear();
				boxing::Buttons buttons;
				buttons.mPunchLeft = (kind == 0 && ticks % 16 == 0);
				match.step(buttons, events);
				for (const boxing::Event& event : events)
					if (event.mType == boxing::Event::Type::PUNISH)
						++(kind == 0 ? punished : others);
			}
		}
	}
	printf("boxing: %d times charged punches, %d times only two, %d times with a ball, the shortest one takes %d ticks; he punished hammering %d times, and waiting %d times\n", charges, twice, withBall, shortest, punished, others);
	check(charges >= 40 && twice >= 15 && twice < charges / 2 && withBall >= 10 && notOpen == 0 && sameThree == 0 && shortest >= 30, "his charged punches can be seen coming");
	check(punished >= 40 && others == 0, "he only punishes who keeps hitting his gloves");

	// Never the same fight twice: what he does first, and what he does most
	std::set<std::string> beginnings;
	std::set<int> favorites;
	int likes = 0, all = 0;
	for (int seed = 1; seed <= 200; ++seed)
	{
		boxing::Match match;
		match.start((uint32_t)seed * 7919, false);
		favorites.insert((int)match.getFavorite());
		boxing::Bot bot;
		bot.start((uint32_t)seed, 100);
		std::vector<boxing::Event> events;
		std::string beginning;
		for (int ticks = 0; match.getRound() == 0 && ticks < 60 * 300; ++ticks)
		{
			events.clear();
			match.step(bot.think(match), events);
			for (const boxing::Event& event : events)
			{
				if (event.mType != boxing::Event::Type::WIND || match.getStrikeIndex() != 0)
					continue;
				if (beginning.size() < 15)
					beginning += std::to_string((int)match.getMove()) + ((event.mSide < 0) ? "l " : "r ");
				likes += (match.getMove() == match.getFavorite()) ? 1 : 0;
				++all;
			}
		}
		beginnings.insert(beginning);
	}
	printf("boxing: %d different beginnings in 200 fights, %d favorites in round 1, used for %d of %d moves\n", (int)beginnings.size(), (int)favorites.size(), likes, all);
	check(beginnings.size() >= 150 && favorites.size() >= 4, "he doesn't fight the same way twice");

	int bells = 0;
	for (int seed = 1; seed <= 40; ++seed)
	{
		boxing::Match match;
		match.start((uint32_t)seed, true);
		std::vector<boxing::Event> events;
		int ticks = 0;
		boxing::Buttons buttons;
		buttons.mBlock = true;
		const auto isOver = [&]()  { return match.getPhase() == boxing::Phase::WON || match.getPhase() == boxing::Phase::LOST || match.getPhase() == boxing::Phase::BELL; };
		while (!isOver() && ++ticks < 60 * 60 * 5)
			match.step(buttons, events);
		over = over && isOver() && ticks < 60 * 130;
		bells += (match.getPhase() == boxing::Phase::BELL) ? 1 : 0;
	}
	printf("boxing: %d of 40 short ones made it to the bell by only blocking\n", bells);
	check(over, "a short match really is short");

	// What happens before the first bell: as long as its song, and the first time there's no way around it
	for (int k = 0; k < 2; ++k)
	{
		boxing::Match match;
		match.start(5, false, 0, false, k == 1);
		std::vector<boxing::Event> events;
		boxing::Buttons buttons;
		int ticks = 0;
		while (match.getPhase() == boxing::Phase::ENTRANCE && ticks < 9999)
		{
			buttons.mPunchLeft = (++ticks % 3 == 0);
			match.step(buttons, events);
		}
		check((k == 0) ? (ticks >= boxing::INTRO_TICKS && ticks < boxing::INTRO_TICKS + 3) : (ticks > 30 && ticks < 40), "the intro takes " + std::to_string(ticks) + " ticks when somebody wants to skip it");
	}
	boxing::Record old;
	check(boxing::getRecord().mIntros == 0 && old.fromText("boxing 1\nbest=3 4 5000 6 20270101\n") && old.mWins == 3 && old.mIntros == 0, "records from before the intro are still fine");
	boxing::onIntroSeen();
	check(boxing::getRecord().mIntros == 1, "once it's been watched it can be skipped");

	// The record, the voucher, and the prank that comes with it
	check(!unlocks::hasPrank(friends::SHOWN_WAWARIO_RING) && unlocks::getNumWawarioWins() == 0, "nobody may be sent into the ring by somebody who hasn't won there");
	boxing::Match match;
	boxing::Bot bot;
	for (int seed = 1; match.getPhase() != boxing::Phase::WON && seed < 20; ++seed)
	{
		match.start((uint32_t)seed, false);
		bot.start((uint32_t)seed, 100);
		std::vector<boxing::Event> events;
		for (int ticks = 0; match.getPhase() != boxing::Phase::WON && match.getPhase() != boxing::Phase::LOST && ticks < 60 * 60 * 20; ++ticks)
			match.step(bot.think(match), events);
	}
	bool isBest = false;
	check(boxing::onOver(match, isBest) && isBest && !boxing::onOver(match, isBest) && !isBest && boxing::getRecord().mWins == 2, "one voucher a day for winning");
	check(unlocks::hasPrank(friends::SHOWN_WAWARIO_RING), "and the prank is theirs");
	boxing::Record record;
	check(record.fromText(boxing::getRecord().toText()) && record.mWins == 2 && record.mBestTicks == match.getTicks() && record.mPaidOn == boxing::getRecord().mPaidOn && record.mIntros == 1, "all of it gets saved");
	unlocks::onWawarioBeaten(0x0001);
	unlocks::onWawarioBeaten(0x0001);
	unlocks::onWawarioBeaten(0x0301);
	check(unlocks::getNumWawarioWins() == 2, "two fights in the same zone are one zone");
}

static void melonMachine()
{
	using namespace n3ds;
	bool inside = true, rests = true, apart = true;
	int over = 0, largest = 0, robotniks = 0, points = 0;
	const int GAMES = 24;
	for (int seed = 1; seed <= GAMES; ++seed)
	{
		melon::Game game;
		game.start((uint32_t)seed);
		std::vector<melon::Event> events;
		int ticks = 0;
		while (!game.isOver() && ++ticks < 60 * 60 * 30)
		{
			if (game.canDrop() && ticks % 50 == 0)
			{
				// Half of them play: next to one of the same kind that nothing lies on
				float aim = (float)((ticks * 37 + seed * 11) % melon::TANK_WIDTH);
				if (seed & 1)
				{
					float top = 1000.0f;
					for (const melon::Ball& ball : game.getBalls())
					{
						if (ball.mKind == game.getHeld() && ball.mY < top)
						{
							bool isFree = true;
							for (const melon::Ball& other : game.getBalls())
								isFree = isFree && (&other == &ball || other.mY > ball.mY || std::fabs(other.mX - ball.mX) > other.getSize() + 6.0f);
							if (isFree)
							{
								top = ball.mY;
								aim = ball.mX;
							}
						}
					}
				}
				game.setAim(aim);
				game.drop();
			}
			if (ticks % 2000 == 0)
				game.kick();
			events.clear();
			game.step(events);
			for (const melon::Ball& ball : game.getBalls())
				inside = inside && ball.mX >= 0.0f && ball.mX <= (float)melon::TANK_WIDTH && ball.mY <= (float)melon::TANK_HEIGHT && ball.mY > -200.0f && ball.mX == ball.mX;
		}
		over += game.isOver() ? 1 : 0;
		largest = std::max(largest, game.getLargest());
		robotniks += game.getRobotniks();
		points += game.getPointsSoFar();
		printf("melon: game %d: %d points, %d drops, largest %s, %d s\n", seed, game.getPointsSoFar(), game.getDrops(), melon::getName(game.getLargest()), ticks / 60);
	}
	check(inside, "nothing leaves the tank");
	check(over == GAMES, "every game ends");
	check(largest >= 7 && points > GAMES * 200, "the larger ones get made");

	// A full tank comes to rest, and nothing is inside of something else then
	melon::Game game;
	game.start(5);
	std::vector<melon::Event> events;
	for (int ticks = 0; ticks < 1400; ++ticks)
	{
		if (ticks < 900 && ticks % 45 == 0)
		{
			game.setAim((float)((ticks * 13) % melon::TANK_WIDTH));
			game.drop();
		}
		events.clear();
		game.step(events);
	}
	const std::vector<melon::Ball> before = game.getBalls();
	for (int ticks = 0; ticks < 300; ++ticks)
		game.step(events);
	rests = (before.size() == game.getBalls().size());
	for (size_t k = 0; k < before.size() && rests; ++k)
		rests = std::hypot(before[k].mX - game.getBalls()[k].mX, before[k].mY - game.getBalls()[k].mY) < 0.5f;
	for (const melon::Ball& ball : game.getBalls())
	{
		for (const melon::Ball& other : game.getBalls())
			apart = apart && (&other == &ball || std::hypot(other.mX - ball.mX, other.mY - ball.mY) > ball.getSize() + other.getSize() - 3.0f);
	}
	check(rests, "it comes to rest");
	check(apart, "glass doesn't go through glass");
	melon::Game copy;
	check(copy.fromText(game.toText()) && copy.toText() == game.toText() && copy.getBalls().size() == game.getBalls().size(), "a game can wait for later");
	check(!copy.fromText("") && !copy.fromText("1 2 3") && !copy.fromText("5 40 99 0 3 0 0 0 0") && !copy.fromText("5 40 1 0 3 0 0 0 0 77:5:5"), "nonsense isn't a game");

	// Two Robotniks don't fit in one tank
	check(copy.fromText("5 40 1 0 3 0 10 2 50 10:530:1100 10:980:1100"), "two of him");
	events.clear();
	for (int k = 0; k < 30; ++k)
		copy.step(events);
	check(!events.empty() && events[0].mType == melon::Event::Type::BLOWN_UP && copy.getBalls().empty() && copy.getPointsSoFar() == 1000, "and they're gone");

	fake::setTime(2027, 1, 1, 12, 0);
	check(melon::onRobotnik() && !melon::onRobotnik(), "a voucher for the first one of the day");
	check(melon::onOver(game) && !melon::onOver(game) && melon::getRecord().mBest == game.getPointsSoFar() && melon::getRecord().mGames == 2, "the best game counts");
	melon::keepGame(game);
	melon::Record record;
	check(record.fromText(melon::getRecord().toText()) && record.mGame == game.toText() && record.mBest == game.getPointsSoFar() && record.mLargest == melon::ROBOTNIK && record.mRobotniks == 2, "all of it is remembered");
}

static void capsuleMachine()
{
	using namespace n3ds;
	bool textsFit = true;
	for (int k = 0; k < capsules::NUM_FIGURES; ++k)
	{
		const capsules::Info info = capsules::getInfo(k);
		textsFit &= (nullptr != info.mName && std::string(info.mName).length() <= 18 && nullptr != info.mNote && std::string(info.mNote).length() <= 48);
	}
	check(textsFit && capsules::NUM_FIGURES == 48 && capsules::NUM_SHELVES == 4, "every figure has a name and a note that fit, and they fill four shelves");

	uint32_t seed = 99;
	const auto next = [&seed]() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; };
	uint32_t most = 0, least = 0xffffffff, total = 0, allGoldMost = 0;
	bool neverTooManyDoubles = true, onceEach = true, boxesRight = true, ringsRight = true;
	for (int run = 0; run < 200; ++run)
	{
		capsules::Collection collection;
		int doubles = 0, allDone = 0, allGold = 0, boxes = 0;
		uint32_t complete = 0;
		for (int k = 0; k < 20000 && allGold == 0; ++k)
		{
			const int kinds = collection.getNumKinds();
			const capsules::Capsule capsule = collection.open(next());
			doubles = capsule.mIsNew ? 0 : (doubles + 1);
			neverTooManyDoubles &= (kinds == capsules::NUM_FIGURES || doubles <= capsules::SURE_AFTER);
			onceEach &= (capsule.mIsNew == (collection.getCount(capsule.mFigure) == 1)) && (collection.getNumKinds() == kinds + (capsule.mIsNew ? 1 : 0));
			boxes += capsule.mHasBox ? 1 : 0;
			ringsRight &= (capsule.mIsNew && !capsule.mIsGold && !capsule.mAllDone) ? (capsule.mRings == 0) : (capsule.mRings >= 50);
			if (capsule.mAllDone)
			{
				++allDone;
				complete = collection.getOpened();
			}
			allGold += capsule.mAllGold ? 1 : 0;
		}
		onceEach &= (allDone == 1 && allGold == 1 && collection.getNumGold() == capsules::NUM_FIGURES);
		boxesRight &= (boxes == capsules::NUM_FIGURES / capsules::BOX_EVERY);
		most = std::max(most, complete);
		least = std::min(least, complete);
		total += complete;
		allGoldMost = std::max(allGoldMost, collection.getOpened());
	}
	printf("  all figures after %u to %u capsules, %u on average; all in gold after %u at most\n", least, most, total / 200, allGoldMost);
	check(neverTooManyDoubles, "never more than three doubles in a row while some are missing");
	check(onceEach && boxesRight && ringsRight, "new ones, doubles, bonus boxes and the two full collections are counted right");
	check(most <= 48 * 4 && total / 200 > 70, "the shelves get full, but not right away");

	capsules::Collection collection;
	for (int k = 0; k < 60; ++k)
		collection.open(next());
	capsules::Collection copy;
	copy.fromText(collection.toText());
	bool same = (copy.getOpened() == 60 && copy.getNumKinds() == collection.getNumKinds() && copy.getNumGold() == collection.getNumGold());
	for (int k = 0; k < capsules::NUM_FIGURES; ++k)
		same &= (copy.getCount(k) == collection.getCount(k) && copy.hasGold(k) == collection.hasGold(k));
	check(same && collection.toText().length() < 2000, "the collection comes back from its file");
	copy.fromText("capsules 1\nopened=5 -7\nfigure=99 1 1\nfigure=-1 4 0\nfigure=3 -5 1\nfigure=4 2 1\nfigure=5 1");
	check(copy.getNumKinds() == 1 && copy.getNumGold() == 1 && copy.getCount(4) == 2, "a broken file does no harm");
	copy.fromText("nonsense");
	check(copy.getNumKinds() == 0 && copy.getOpened() == 0, "and one that isn't even a collection is ignored");

	// For real: vouchers go, and what's in the capsules comes
	std::vector<capsules::Capsule> bought;
	const uint32_t before = journal::get().mVouchers;
	if (before > 0)
		journal::useVoucher((int)before);
	check(!capsules::buy(1, bought) && bought.empty() && capsules::get().getOpened() == 0, "no voucher, no capsule");
	journal::addVouchers(12);
	check(!capsules::buy(13, bought) && journal::get().mVouchers == 12, "not enough of them, so none is taken");
	const uint64_t rings = ringbank::get().getInterest();
	check(capsules::buy(10, bought) && bought.size() == 10 && journal::get().mVouchers == 2 && capsules::get().getOpened() == 10, "ten at once for ten vouchers");
	uint32_t sum = 0;
	for (const capsules::Capsule& capsule : bought)
		sum += capsule.mRings;
	check(ringbank::get().getInterest() == rings + sum, "the rings are in the bank");
	check(capsules::buy(1, bought) && bought.size() == 1 && journal::get().mVouchers == 1, "and a single one");
}

static void capsulesReload()
{
	using namespace n3ds;
	mkdir("sdmc:/3ds", 0777);
	mkdir("sdmc:/3ds/sonic3air", 0777);
	mkdir("sdmc:/3ds/sonic3air/savedata", 0777);
	FILE* file = fopen("sdmc:/3ds/sonic3air/savedata/3ds_capsules.txt", "wb");
	fputs("capsules 1\nopened=9 1\nfigure=0 3 0\nfigure=46 1 1\n", file);
	fclose(file);
	check(capsules::get().getOpened() == 9 && capsules::get().getCount(0) == 3 && capsules::get().hasGold(46), "the figures are still there after a restart");
}

static void packedPictures()
{
	using namespace n3ds;
	uint32_t seed = 12345;
	const auto next = [&seed]() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; };
	const auto roundTrip = [](const std::vector<uint32_t>& pixels, size_t& outSize)
	{
		std::vector<uint8_t> data;
		if (!packedpicture::pack(pixels.data(), pixels.size(), data))
		{
			outSize = 0;
			return data.empty();
		}
		outSize = data.size();
		std::vector<uint32_t> result(pixels.size() + 1, 0x12345678);
		return packedpicture::unpack(data, result.data(), pixels.size()) && std::equal(pixels.begin(), pixels.end(), result.begin()) && result.back() == 0x12345678;
	};
	size_t size = 0;
	for (int numColors : { 1, 2, 16, 255, 256, 257, 5000 })
	{
		std::vector<uint32_t> colors(numColors);
		for (uint32_t& color : colors)
			color = next();
		bool allFine = true;
		for (size_t numPixels : { (size_t)256, (size_t)1021, (size_t)20000 })
		{
			std::vector<uint32_t> pixels(numPixels);
			for (size_t k = 0; k < numPixels; ++k)
				pixels[k] = ((k / 37) % 3 == 0) ? 0 : colors[(k < (size_t)numColors * 2) ? (k % numColors) : (next() % numColors)];
			allFine = allFine && roundTrip(pixels, size);
		}
		char text[80];
		snprintf(text, sizeof(text), "pictures with %d colors come back the same", numColors);
		check(allFine, text);
	}
	std::vector<uint32_t> sprite(128 * 128, 0);
	for (int y = 30; y < 100; ++y)
		for (int x = 40; x < 90; ++x)
			sprite[x + y * 128] = 0xff000000 | (((x / 6 + y / 5) % 12) * 0x101820);
	check(roundTrip(sprite, size) && size > 0 && size < 128 * 128 * 4 / 20, "a sprite gets more than 20 times smaller");
	std::vector<uint32_t> small(100, 7);
	check(roundTrip(small, size) && size == 0, "tiny ones stay as they are");

	std::vector<uint8_t> data;
	std::vector<uint32_t> result(sprite.size());
	check(packedpicture::pack(sprite.data(), sprite.size(), data) && !packedpicture::unpack(data, result.data(), sprite.size() - 1), "a wrong size gets noticed");
	data.resize(data.size() / 2);
	check(!packedpicture::unpack(data, result.data(), result.size()) && !packedpicture::unpack({}, result.data(), result.size()), "broken data gets noticed");

	// The ones with 8 bits per pixel
	bool allFine = true;
	int numPacked = 0;
	for (int numColors : { 1, 2, 15, 16, 17, 60, 256 })
	{
		for (int style = 0; style < 4; ++style)
		{
			for (size_t width : { (size_t)1, (size_t)4, (size_t)13, (size_t)48, (size_t)300 })
			{
				std::vector<uint8_t> pixels(width * 67);
				for (size_t k = 0; k < pixels.size(); ++k)
				{
					const size_t x = k % width, y = k / width;
					pixels[k] = (uint8_t)((style == 0) ? (next() % numColors) : (style == 1) ? ((k / 400) % numColors) : (style == 2) ? ((x / 3) % numColors) : ((x * x + y * y < 900) ? ((x / 5 + y / 4) % numColors) : 0));
				}
				std::vector<uint8_t> packed, unpacked(pixels.size() + 1, 0x5a);
				if (!packedpicture::packIndexed(pixels.data(), width, pixels.size(), packed))
				{
					allFine = allFine && packed.empty();
					continue;
				}
				++numPacked;
				allFine = allFine && packed.size() <= pixels.size() * 3 / 4 && packedpicture::unpackIndexed(packed, unpacked.data(), width, pixels.size()) && std::equal(pixels.begin(), pixels.end(), unpacked.begin()) && unpacked.back() == 0x5a;
				allFine = allFine && !packedpicture::unpackIndexed(packed, unpacked.data(), width, pixels.size() - 1);
				// Whatever is broken in there, it never gets out of the picture
				for (int k = 0; k < 20; ++k)
				{
					std::vector<uint8_t> broken = packed;
					broken[next() % broken.size()] = (uint8_t)next();
					broken.resize(1 + next() % broken.size());
					packedpicture::unpackIndexed(broken, unpacked.data(), width, pixels.size());
					allFine = allFine && unpacked.back() == 0x5a;
				}
			}
		}
	}
	check(allFine && numPacked > 90, "pictures with 8 bits per pixel come back the same, and broken ones don't do any harm");
}

int main(int argc, char** argv)
{
	if (argc < 3)
	{
		printf("Usage: hosttest <scenario> <output folder>\n");
		return 2;
	}
	const std::string scenario = argv[1];
	gOut = argv[2];

	static const std::map<std::string, void(*)()> SCENARIOS =
	{
		{ "clock24", clock24 }, { "clock12", clock12 }, { "idle", idleRedraws }, { "timeofday", timeOfDay }, { "nightmode", nightMode },
		{ "taps", taps }, { "greeting", greeting }, { "birthday", greetingBirthday }, { "unusualname", greetingUnusualName },
		{ "filewriter", fileWriter }, { "bugreport", bugReport }, { "boxing", boxingMatch }, { "shopreload", shopReload }, { "shopshields", shopShields }, { "postcards", postcards }, { "postcardsall", postcardsAll }, { "rewards", rewards }, { "rewardsreload", rewardsReload }, { "postcardswap", postcardSwap }, { "postcardswapreload", postcardSwapReload }, { "challenges", challenges }, { "challengeslots", challengesSlots }, { "challengetypes", challengeTypes }, { "challengetypes2", challengeTypes2 }, { "challengetypes3", challengeTypes3 }, { "challengegeneration", challengeGeneration }, { "challengeswap", challengeSwap }, { "nearby", nearbyLink }, { "ghostswap", ghostSwap }, { "team", teamChallenge }, { "teamreload", teamReload }, { "chaos", chaosChallenge }, { "chaosreload", chaosReload }, { "friends", friendsNearby }, { "race", liveRace }, { "coop", coopEvents }, { "looks", looks }, { "modfaces", modFaces }, { "online", onlineMode }, { "passersby", passersbyLog }, { "passersbyreload", passersbyReload }, { "ringbank", ringBank }, { "ringbankreload", ringBankReload }, { "heists", heistRules }, { "ringrush", ringRushRules }, { "goldvaults", goldVaults }, { "features", featureSwitches }, { "badniks", badniksRadar }, { "badniksreload", badniksReload }, { "flickbook", flickbookRules }, { "pets", petRules }, { "petsreload", petsReload }, { "spygame", spyRounds }, { "spymaps", spyMaps }, { "spyhats", spyHats }, { "spyhunt", spyHunt }, { "goalhunt", goalHunt }, { "taxes", taxDay }, { "raidcrew", raidCrew }, { "spynet", spyParties }, { "spyguests", spyGuests }, { "songlayers", songLayers }, { "quiz", quizShow }, { "quizreload", quizReload }, { "machine", actMachine }, { "machinereload", actMachineReload }, { "unlocks", unlockNews }, { "capsules", capsuleMachine }, { "melon", melonMachine }, { "capsulesreload", capsulesReload }, { "zonehunt", zoneHunt }, { "nickname", nickname }, { "nicknamereload", nicknameReload }, { "challengelights", challengeLights }, { "editedfiles", editedFiles }, { "modserver", modServer }, { "updater", updaterInfo }, { "memorypool", memoryPool }, { "packedpictures", packedPictures }, { "uninstall", uninstallMod }, { "downloads", brokenDownloads }, { "queue", downloadQueue }, { "gamebanana", gameBanana },
	};
	const auto it = SCENARIOS.find(scenario);
	if (it == SCENARIOS.end())
	{
		printf("Unknown scenario '%s'\n", scenario.c_str());
		return 2;
	}
	it->second();
	printf("  %d checks, %d failed\n", gChecks, gFailures);
	fflush(stdout);
	_exit(gFailures == 0 ? 0 : 1);		// Without waiting for the writer thread, which runs forever (detached, like on the 3DS)
}
