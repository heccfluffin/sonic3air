/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the card of the pinned daily challenge (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSPinnedChallenge.h"
#include "sonic3air/menu/SharedResources.h"
#include "sonic3air/menu/N3DSChaosIcons.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/helper/Utils.h"
#include "oxygen/platform/3ds/N3DSChallenges.h"
#include "oxygen/platform/3ds/N3DSFeatures.h"


namespace n3ds
{
	namespace pinnedchallenge
	{
		namespace
		{
			const int BAR_HEIGHT = 7;		// With the space above it
			const int SLANT_ROWS = 10;

			const challenges::Challenge* getPinned()
			{
				if (!features::isOn(features::Feature::CHALLENGES))
					return nullptr;
				const challenges::Data& data = challenges::get();
				if (data.mPinned < 0 || data.mPinned >= data.mCount || data.mChallenges[data.mPinned].mDone)
					return nullptr;
				return &data.mChallenges[data.mPinned];
			}

			void splitText(std::vector<std::string_view>& lines, const std::string& text)
			{
				utils::splitTextIntoLines(lines, text, global::mOxyfontTiny, CARD_WIDTH - 16);
				if (lines.size() > 3)
					lines.resize(3);
			}
		}

		int getCardHeight()
		{
			const challenges::Challenge* challenge = getPinned();
			if (nullptr == challenge)
				return 0;
			const std::string text = challenges::describe(*challenge);
			std::vector<std::string_view> lines;
			splitText(lines, text);
			return 26 + (int)lines.size() * 10 + ((challenges::getProgressShare(*challenge) >= 0.0f) ? BAR_HEIGHT : 0);
		}

		void drawCard(Drawer& drawer, int x, int bottom, float alpha)
		{
			const challenges::Challenge* challenge = getPinned();
			if (nullptr == challenge)
				return;
			const int index = challenges::get().mPinned;
			const std::string text = challenges::describe(*challenge);
			std::vector<std::string_view> lines;
			splitText(lines, text);

			const int height = getCardHeight();
			const Recti card(x - 2, bottom - height, CARD_WIDTH, height + 2);
			const Color frameColor(34.0f / 255.0f, 34.0f / 255.0f, 34.0f / 255.0f, alpha * 0.92f);
			drawer.drawRect(Recti(card.x, card.y, card.width, card.height - SLANT_ROWS), frameColor);
			for (int k = 0; k < SLANT_ROWS; ++k)
				drawer.drawRect(Recti(card.x, card.y + card.height - SLANT_ROWS + k, card.width - 1 - k, 1), frameColor);

			// Which one it is, and Robotnik's monitor icon
			chaosicons::drawRobotnik(drawer, card.x + 5, card.y + 4, alpha);
			String slot(challenges::getSlotName(index));
			slot.upperCase();
			drawer.printText(global::mOxyfontSmall, Recti(card.x + 25, card.y + 3, 0, 10), slot, 1, Color(1.0f, 0.7f, 0.6f, alpha));
			drawer.printText(global::mOxyfontTiny, Recti(card.x + 25, card.y + 13, 0, 10), String(0, "%d XP", challenges::getXpFor(index)), 1, Color(1.0f, 0.85f, 0.2f, alpha));
			const std::string progress = challenges::describeProgress(*challenge);
			if (!progress.empty())
				drawer.printText(global::mOxyfontTiny, Recti(card.x + card.width - 5, card.y + 13, 0, 10), progress, 3, Color(0.6f, 0.9f, 1.0f, alpha));

			for (size_t k = 0; k < lines.size(); ++k)
				drawer.printText(global::mOxyfontTiny, Recti(card.x + 6, card.y + 23 + (int)k * 10, 0, 10), lines[k], 1, Color(1.0f, 1.0f, 1.0f, alpha));

			// How far along it is
			const float share = challenges::getProgressShare(*challenge);
			if (share >= 0.0f)
			{
				const Recti bar(card.x + 6, bottom - 8, CARD_WIDTH - 24, 4);
				drawer.drawRect(bar, Color(0.0f, 0.0f, 0.0f, alpha * 0.8f));
				const int filled = (share > 0.0f) ? std::max(roundToInt((float)(bar.width - 2) * share), 1) : 0;
				if (filled > 0)
					drawer.drawRect(Recti(bar.x + 1, bar.y + 1, filled, bar.height - 2), Color(0.4f, 0.85f, 1.0f, alpha));
			}
		}
	}
}

#endif
