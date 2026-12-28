/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the challenge calendar (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSCalendar.h"
#include "sonic3air/menu/N3DSChaosIcons.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace
	{
		const int GRID_X = 14;
		const int GRID_Y = 46;
		const int CELL_WIDTH = 34;
		const int CELL_HEIGHT = 26;
		const int DETAILS_X = 262;
		const int DETAILS_WIDTH = 126;
		const int DAYS_BACK = 100;				// That's as far as it goes in both directions
		const int DAYS_AHEAD = 366;

		const char* const MONTHS[12] = { "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER" };
		const char* const WEEKDAYS[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };

		enum class Kind : uint8 { CHAOS, MADE, SUPER, HOLIDAY, DOOM };

		Kind getKind(const chaos::Daily& daily)
		{
			return daily.mIsDoom ? Kind::DOOM : daily.isHoliday() ? Kind::HOLIDAY : daily.mIsSuper ? Kind::SUPER : daily.mIsMade ? Kind::MADE : Kind::CHAOS;
		}

		Color getKindColor(Kind kind)
		{
			switch (kind)
			{
				case Kind::MADE:	return Color(0.35f, 0.85f, 0.75f);
				case Kind::SUPER:	return Color(1.0f, 0.85f, 0.2f);
				case Kind::HOLIDAY:	return Color(1.0f, 0.55f, 0.75f);
				case Kind::DOOM:	return Color(1.0f, 0.25f, 0.18f);
				default:			return Color(0.45f, 0.65f, 1.0f);
			}
		}

		Color shade(const Color& color, float brightness, float alpha)
		{
			return Color(color.r * brightness, color.g * brightness, color.b * brightness, alpha);
		}

		String getInDays(int days)
		{
			return (days == 0) ? String("TODAY") : (days == 1) ? String("TOMORROW") : (days == -1) ? String("YESTERDAY") : (days > 0) ? String(0, "IN %d DAYS", days) : String(0, "%d DAYS AGO", -days);
		}

		// From several at once, one after the other
		void drawArrow(Drawer& drawer, int x, int y, int direction, const Color& color)
		{
			for (int k = 0; k < 5; ++k)
				drawer.drawRect(Recti(x + direction * k, y - 4 + k, 1, 9 - k * 2), color);
		}

		void drawCheck(Drawer& drawer, int x, int y, const Color& color)
		{
			static const int8 POINTS[7][2] = { { 0, 3 }, { 1, 4 }, { 2, 5 }, { 3, 4 }, { 4, 3 }, { 5, 2 }, { 6, 1 } };
			for (const auto& point : POINTS)
				drawer.drawRect(Recti(x + point[0] - 1, y + point[1] - 1, 3, 4), Color(0.0f, 0.1f, 0.0f, color.a));
			for (const auto& point : POINTS)
				drawer.drawRect(Recti(x + point[0], y + point[1], 1, 2), color);
		}

		std::string getTitle(const chaos::Daily& daily)
		{
			if (daily.isHoliday())
				return chaos::getGreeting(daily.mHoliday);
			if (daily.mIsMade)
				return madeact::makeName(daily.mTheme, daily.mSeed);
			return String(0, "%s %d", challenges::getZoneName(daily.mZone), daily.mAct + 1).toStdString();
		}
	}


	void ChallengeCalendar::open()
	{
		mToday = chaos::get().mDate;
		mSelected = mToday;
		mTime = 0.0f;
		mSelectedTime = 0.0f;
		mPageOffset = 0.0f;
		setMonth((int)(mToday / 10000), (int)(mToday / 100 % 100));
	}

	void ChallengeCalendar::update(float timeElapsed)
	{
		mTime += timeElapsed;
		mSelectedTime += timeElapsed;
		mPageOffset -= clamp(mPageOffset, -timeElapsed * 5.0f, timeElapsed * 5.0f);
	}

	bool ChallengeCalendar::isAllowed(uint32 date) const
	{
		const int days = chaos::getDaysBetween(mToday, date);
		return (days >= -DAYS_BACK && days <= DAYS_AHEAD);
	}

	void ChallengeCalendar::setMonth(int year, int month)
	{
		mYear = year;
		mMonth = month;
		mDays.clear();
		const uint32 first = (uint32)(year * 10000 + month * 100 + 1);
		const int offset = chaos::getWeekday(first);
		const int length = chaos::getMonthLength(year, month);
		mDays.resize((size_t)length);
		for (int k = 0; k < length; ++k)
		{
			mDays[(size_t)k].mDaily = chaos::getForDate(first + (uint32)k);
			mDays[(size_t)k].mColumn = (offset + k) % 7;
			mDays[(size_t)k].mRow = (offset + k) / 7;
		}
	}

	ChallengeCalendar::Result ChallengeCalendar::moveBy(int days)
	{
		const uint32 date = chaos::addDays(mSelected, days);
		if (!isAllowed(date))
			return Result::REFUSED;
		mSelected = date;
		mSelectedTime = 0.0f;
		if ((int)(date / 100) == mYear * 100 + mMonth)
			return Result::MOVED;
		setMonth((int)(date / 10000), (int)(date / 100 % 100));
		mPageOffset = (days > 0) ? 1.0f : -1.0f;
		return Result::TURNED;
	}

	ChallengeCalendar::Result ChallengeCalendar::turnPage(int months)
	{
		int month = mYear * 12 + (mMonth - 1) + months;
		const int year = month / 12;
		month = month % 12 + 1;
		uint32 date = (uint32)(year * 10000 + month * 100 + std::min((int)(mSelected % 100), chaos::getMonthLength(year, month)));
		if ((uint32)(year * 100 + month) == mToday / 100)
			date = mToday;
		if (!isAllowed(date))
		{
			// At least a part of that month may be
			date = (months > 0) ? (uint32)(year * 10000 + month * 100 + 1) : (uint32)(year * 10000 + month * 100 + chaos::getMonthLength(year, month));
			if (!isAllowed(date))
				return Result::REFUSED;
		}
		mSelected = date;
		mSelectedTime = 0.0f;
		setMonth(year, month);
		mPageOffset = (months > 0) ? 1.0f : -1.0f;
		return Result::TURNED;
	}

	String ChallengeCalendar::getNextSpecial()
	{
		// It's asked for each frame, but the answer only changes once a day
		static uint32 asked = 0;
		static String answer;
		const uint32 today = chaos::get().mDate;
		if (asked == today)
			return answer;
		asked = today;
		answer = "WHAT'S NEXT?";
		for (int k = 1; k < 40; ++k)
		{
			const chaos::Daily daily = chaos::getForDate(chaos::addDays(today, k));
			const Kind kind = getKind(daily);
			if (kind == Kind::DOOM || kind == Kind::HOLIDAY || kind == Kind::SUPER)
			{
				answer = String((kind == Kind::DOOM) ? "DOOM " : (kind == Kind::SUPER) ? "SUPER " : "HOLIDAY ") + getInDays(k);
				break;
			}
		}
		return answer;
	}

	void ChallengeCalendar::renderDay(Drawer& drawer, const Day& day, float alpha)
	{
		const chaos::Daily& daily = day.mDaily;
		const Kind kind = getKind(daily);
		const int slide = roundToInt(mPageOffset * std::fabs(mPageOffset) * 250.0f);
		const Recti cell(GRID_X + day.mColumn * CELL_WIDTH + slide, GRID_Y + day.mRow * CELL_HEIGHT, CELL_WIDTH - 2, CELL_HEIGHT - 2);
		const bool isPast = (daily.mDate < mToday);
		const bool isToday = (daily.mDate == mToday);
		const bool isSelected = (daily.mDate == mSelected);
		const float light = isPast ? 0.4f : 1.0f;
		const Color color = getKindColor(kind);

		drawer.drawRect(cell, shade(color, (kind == Kind::CHAOS) ? (0.35f * light) : (0.5f * light), alpha));
		drawer.pushScissor(cell);
		// The picture says what makes this day special: the danger, the holiday, or Robotnik himself
		const float shake = (kind == Kind::DOOM && !isPast) ? std::sin(mTime * 23.0f + (float)day.mRow) : 0.0f;
		if (kind == Kind::DOOM)
			chaosicons::drawRobotnik(drawer, cell.x + 13 + roundToInt(shake), cell.y + 6, alpha * (isPast ? 0.5f : 1.0f));
		else
			chaosicons::draw(drawer, daily.mModifiers[(kind == Kind::HOLIDAY) ? 0 : std::min(1, daily.mNumModifiers - 1)], cell.x, cell.y + 1, alpha, isPast ? 0.35f : 0.9f);
		drawer.popScissor();

		// Its number, on a small tab in its color
		const String number(0, "%d", (int)(daily.mDate % 100));
		drawer.drawRect(Recti(cell.x, cell.y, 13, 9), shade(color, isToday ? 1.0f : 0.45f * light, alpha));
		drawer.printText(global::mOxyfontTiny, Recti(cell.x + 7, cell.y, 0, 9), number, 5, isToday ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(1.0f, 1.0f, 1.0f, alpha * (isPast ? 0.6f : 0.95f)));
		if (kind != Kind::CHAOS)
			drawer.drawRect(Recti(cell.x, cell.y + cell.height - 2, cell.width, 2), shade(color, light * (kind == Kind::SUPER ? (0.8f + 0.2f * std::sin(mTime * 5.0f + (float)day.mColumn)) : 1.0f), alpha));
		if (daily.mBeaten)
			drawCheck(drawer, cell.x + cell.width - 9, cell.y + 1, Color(0.4f, 1.0f, 0.45f, alpha));

		if (isSelected || isToday)
		{
			const float pulse = 0.65f + 0.35f * std::sin(mTime * 6.0f);
			const Color frame = isSelected ? Color(1.0f, 1.0f, 1.0f, alpha) : Color(1.0f, 0.85f, 0.2f, alpha * pulse);
			const int out = isSelected ? (1 + (((int)(mTime * 3.0f)) & 1)) : 1;
			const Recti outer(cell.x - out, cell.y - out, cell.width + out * 2, cell.height + out * 2);
			drawer.drawRect(Recti(outer.x, outer.y, outer.width, 1), frame);
			drawer.drawRect(Recti(outer.x, outer.y + outer.height - 1, outer.width, 1), frame);
			drawer.drawRect(Recti(outer.x, outer.y, 1, outer.height), frame);
			drawer.drawRect(Recti(outer.x + outer.width - 1, outer.y, 1, outer.height), frame);
		}
	}

	void ChallengeCalendar::renderDetails(Drawer& drawer, const Day& day, float alpha, PictureFunction getPicture)
	{
		const chaos::Daily& daily = day.mDaily;
		const Kind kind = getKind(daily);
		const Color color = getKindColor(kind);
		const int days = chaos::getDaysBetween(mToday, daily.mDate);
		const int middle = DETAILS_X + DETAILS_WIDTH / 2;

		// Where it takes place, slowly passing by
		const Recti picture(DETAILS_X, 34, DETAILS_WIDTH, 50);
		drawer.drawRect(picture, Color(0.05f, 0.05f, 0.1f, alpha));
		const uint64 key = getPicture(daily.mZone, daily.mAct);
		if (key != 0)
		{
			const Color tint = (kind == Kind::DOOM) ? Color(0.9f, 0.35f, 0.3f, alpha) : (kind == Kind::SUPER) ? Color(1.0f, 0.95f, 0.7f, alpha) : Color(0.9f, 0.9f, 0.9f, alpha);
			drawer.pushScissor(picture);
			drawer.drawSprite(Vec2i(picture.x - 90 + roundToInt(std::sin(mTime * 0.4f) * 60.0f), picture.y - 34), key, key, tint);
			drawer.popScissor();
		}
		const String date(0, "%s, %d %s", WEEKDAYS[day.mColumn], (int)(daily.mDate % 100), String(MONTHS[mMonth - 1]).getSubString(0, 3).toStdString().c_str());
		drawer.drawRect(Recti(picture.x, picture.y, picture.width, 11), Color(0.0f, 0.0f, 0.0f, alpha * 0.65f));
		drawer.printText(global::mOxyfontTiny, Recti(picture.x + 4, picture.y + 1, 0, 9), date, 1, Color(1.0f, 1.0f, 1.0f, alpha));
		drawer.printText(global::mOxyfontTiny, Recti(picture.x + picture.width - 4, picture.y + 1, 0, 9), getInDays(days), 3, (days == 0) ? Color(1.0f, 0.85f, 0.2f, alpha) : Color(0.75f, 0.8f, 0.9f, alpha));

		static const char* const KINDS[5] = { "CHAOS CHALLENGE", "MADE-UP ACT", "SUPER CHALLENGE", "HOLIDAY", "DOOM CHALLENGE" };
		drawer.drawRect(Recti(picture.x, picture.y + picture.height - 12, picture.width, 12), shade(color, 0.35f, alpha * 0.9f));
		drawer.printText(global::mOxyfontSmall, Recti(middle, picture.y + picture.height - 11, 0, 10), KINDS[(int)kind], 5, Color(color.r, color.g, color.b, alpha));

		String title(getTitle(daily));
		title.upperCase();
		int y = picture.y + picture.height + 4;
		drawer.printText((global::mOxyfontRegular.getWidth(title) <= DETAILS_WIDTH) ? global::mOxyfontRegular : (global::mOxyfontSmall.getWidth(title) <= DETAILS_WIDTH) ? global::mOxyfontSmall : global::mOxyfontTiny,
						 Recti(middle, y, 0, 10), title, 5, Color(1.0f, 1.0f, 1.0f, alpha));
		y += 14;

		// What's different that day; they come one after the other
		const bool isCrowded = (daily.mNumModifiers > 3);
		for (int k = 0; k < daily.mNumModifiers; ++k)
		{
			const float in = saturate((mSelectedTime - (float)k * 0.05f) * 8.0f);
			const int x = DETAILS_X + roundToInt((1.0f - in) * 20.0f);
			String name(chaos::getName(daily.mModifiers[k]));
			if (isCrowded)
			{
				// Too many for the pictures: a line in the color of its kind
				drawer.drawRect(Recti(x, y + 1, 4, 9), chaosicons::getColor(daily.mModifiers[k], alpha * in));
				drawer.printText(global::mOxyfontSmall, Recti(x + 9, y, 0, 10), name, 1, Color(0.95f, 0.95f, 1.0f, alpha * in));
				y += 13;
			}
			else
			{
				chaosicons::draw(drawer, daily.mModifiers[k], x + 1, y + 1, alpha * in);
				if (global::mOxyfontSmall.getWidth(name) <= DETAILS_WIDTH - 38)
				{
					drawer.printText(global::mOxyfontSmall, Recti(x + 39, y + 8, 0, 10), name, 1, Color(0.95f, 0.95f, 1.0f, alpha * in));
				}
				else
				{
					const std::string text = name.toStdString();
					const size_t space = text.rfind(' ');
					drawer.printText(global::mOxyfontSmall, Recti(x + 39, y + 2, 0, 10), text.substr(0, space), 1, Color(0.95f, 0.95f, 1.0f, alpha * in));
					if (space != std::string::npos)
						drawer.printText(global::mOxyfontSmall, Recti(x + 39, y + 13, 0, 10), text.substr(space + 1), 1, Color(0.95f, 0.95f, 1.0f, alpha * in));
				}
				y += 27;
			}
		}

		// What it's worth
		y = 184;
		String reward(0, "+%u XP   +%u VOUCHER%s", (unsigned)daily.getXp(), (unsigned)daily.getVouchers(), (daily.getVouchers() == 1) ? "" : "S");
		drawer.printText(global::mOxyfontTiny, Recti(middle, y, 0, 9), reward, 5, Color(1.0f, 0.85f, 0.3f, alpha));
		const String stone = (daily.getSuperEmeralds() > 0) ? String("+1 SUPER EMERALD") : (daily.getEmeralds() == 1) ? String("+1 CHAOS EMERALD") : String(0, "+%u CHAOS EMERALDS", (unsigned)daily.getEmeralds());
		drawer.printText(global::mOxyfontTiny, Recti(middle, y + 10, 0, 9), stone, 5, Color(0.45f, 1.0f, 0.6f, alpha));
		if (daily.mBeaten)
			drawer.printText(global::mOxyfontSmall, Recti(middle, y + 22, 0, 10), "BEATEN!", 5, Color(0.4f, 1.0f, 0.45f, alpha));
		else if (days == 0)
			drawer.printText(global::mOxyfontSmall, Recti(middle, y + 22, 0, 10), "A: Go for it!", 5, Color(1.0f, 1.0f, 1.0f, alpha * (0.7f + 0.3f * std::sin(mTime * 6.0f))));
		else if (days < 0)
			drawer.printText(global::mOxyfontTiny, Recti(middle, y + 23, 0, 9), "Not beaten", 5, Color(0.6f, 0.6f, 0.7f, alpha));
	}

	void ChallengeCalendar::render(Drawer& drawer, float alpha, PictureFunction getPicture)
	{
		drawer.drawRect(Recti(0, 0, 400, 240), Color(0.0f, 0.0f, 0.0f, 0.6f * alpha));
		const Recti box(6, 6, 388, 228);
		drawer.drawRect(Recti(box.x - 2, box.y - 2, box.width + 4, box.height + 4), Color(0.6f, 0.8f, 1.0f, alpha));
		drawer.drawRect(box, Color(0.02f, 0.08f, 0.28f, alpha));
		drawer.drawRect(Recti(box.x, box.y, box.width, 22), Color(0.05f, 0.18f, 0.55f, alpha));
		// Rings hold the pages together
		for (int k = 0; k < 9; ++k)
		{
			const int x = box.x + 22 + k * 43;
			drawer.drawRect(Recti(x, 1, 4, 11), Color(0.35f, 0.25f, 0.05f, alpha));
			drawer.drawRect(Recti(x + 1, 1, 2, 10), Color(1.0f, 0.85f, 0.25f, alpha));
		}

		const int centerX = GRID_X + CELL_WIDTH * 7 / 2;
		const String title(0, "%s %d", MONTHS[mMonth - 1], mYear);
		drawer.printText(global::mSonicFontB, Recti(centerX, 14, 0, 10), title, 5, Color(1.0f, 1.0f, 1.0f, alpha));
		const int half = global::mSonicFontB.getWidth(title) / 2 + 12 + (int)(mTime * 2.5f) % 2;
		drawArrow(drawer, centerX - half, 19, -1, Color(1.0f, 0.85f, 0.2f, alpha));
		drawArrow(drawer, centerX + half, 19, 1, Color(1.0f, 0.85f, 0.2f, alpha));
		drawer.printText(global::mOxyfontTiny, Recti(box.x + box.width - 8, 15, 0, 9), "L / R: Month   B: Back", 3, Color(0.85f, 0.9f, 1.0f, alpha));
		for (int k = 0; k < 7; ++k)
			drawer.printText(global::mOxyfontTiny, Recti(GRID_X + k * CELL_WIDTH + CELL_WIDTH / 2 - 1, 34, 0, 9), WEEKDAYS[k], 5, (k == 6) ? Color(1.0f, 0.6f, 0.6f, alpha) : Color(0.65f, 0.8f, 1.0f, alpha));

		drawer.pushScissor(Recti(GRID_X - 4, GRID_Y - 3, CELL_WIDTH * 7 + 6, CELL_HEIGHT * 6 + 4));
		const Day* selected = nullptr;
		for (const Day& day : mDays)
		{
			if (day.mDaily.mDate == mSelected)
				selected = &day;
			else
				renderDay(drawer, day, alpha);
		}
		if (nullptr != selected)
			renderDay(drawer, *selected, alpha);
		drawer.popScissor();
		drawer.drawRect(Recti(DETAILS_X - 5, 32, 1, 196), Color(0.6f, 0.8f, 1.0f, alpha * 0.4f));
		if (nullptr != selected)
			renderDetails(drawer, *selected, alpha, getPicture);

		// The colors, and how it's going so far
		static const char* const NAMES[5] = { "CHAOS", "MADE-UP", "SUPER", "HOLIDAY", "DOOM" };
		int x = GRID_X;
		for (int k = 0; k < 5; ++k)
		{
			drawer.drawRect(Recti(x, 206, 5, 6), shade(getKindColor((Kind)k), 1.0f, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(x + 8, 204, 0, 9), NAMES[k], 1, Color(0.8f, 0.85f, 0.95f, alpha));
			x += 8 + global::mOxyfontTiny.getWidth(NAMES[k]) + 8;
		}
		const chaos::Daily& now = chaos::get();
		int beaten = 0;
		for (const Day& day : mDays)
			beaten += day.mDaily.mBeaten ? 1 : 0;
		const bool isGoing = (now.mLastBeaten != 0 && chaos::getDaysBetween(now.mLastBeaten, now.mDate) <= 1);
		const unsigned streak = isGoing ? (unsigned)now.mStreak : 0;
		String text(0, "Beaten this month: %d     In a row: %u day%s", beaten, streak, (streak == 1) ? "" : "s");
		drawer.printText(global::mOxyfontTiny, Recti(GRID_X, 214, 0, 9), text, 1, Color(1.0f, 0.85f, 0.3f, alpha));
	}
}

#endif
