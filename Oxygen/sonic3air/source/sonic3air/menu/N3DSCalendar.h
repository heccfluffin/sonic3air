/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the challenge calendar. Each day's Chaos Challenge, also of those that are still to come
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSChaos.h"

#include <rmxmedia.h>
#include <vector>

class Drawer;


namespace n3ds
{
	class ChallengeCalendar
	{
	public:
		typedef uint64 (*PictureFunction)(uint8 zone, uint8 act);		// A zone's picture as a sprite, or 0

		enum class Result : uint8 { STAYS, MOVED, TURNED, REFUSED };

		void open();
		void update(float timeElapsed);
		Result moveBy(int days);			// Goes on into the next month
		Result turnPage(int months);
		void render(Drawer& drawer, float alpha, PictureFunction getPicture);

		inline bool isTodaySelected() const	{ return mSelected == mToday; }

		// Like "DOOM IN 3 DAYS": the next special day after today, for the card in the menu
		static String getNextSpecial();

	private:
		struct Day
		{
			chaos::Daily mDaily;
			int mColumn = 0;
			int mRow = 0;
		};

		void setMonth(int year, int month);
		bool isAllowed(uint32 date) const;
		void renderDay(Drawer& drawer, const Day& day, float alpha);
		void renderDetails(Drawer& drawer, const Day& day, float alpha, PictureFunction getPicture);

		std::vector<Day> mDays;
		int mYear = 0;
		int mMonth = 0;
		uint32 mToday = 0;
		uint32 mSelected = 0;
		float mTime = 0.0f;
		float mPageOffset = 0.0f;			// While a page is turned: from 1 or -1 to 0
		float mSelectedTime = 0.0f;
	};
}

#endif
