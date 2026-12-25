/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a badnik of the collection as a pet: its friendship, its color and what it wears
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSBadniks.h"


namespace n3ds
{
	namespace pet
	{
		enum class Color : uint8_t { NORMAL = 0, RED, ORANGE, YELLOW, GREEN, TEAL, BLUE, PURPLE, PINK, SNOW, SHADOW, GOLD, _NUM };		// The last one only for those that were caught golden
		enum class Hat : uint8_t { NONE = 0, BOW, PARTY, FLOWER, TOP_HAT, CROWN, SANTA, _NUM };
		static const int NUM_COLORS = (int)Color::_NUM;
		static const int NUM_HATS = (int)Hat::_NUM;
		static const int MAX_LEVEL = 5;
		const char* getColorName(Color color);
		const char* getHatName(Hat hat);
		int getHatLevel(Hat hat);			// From which level on it's there; 0 for the one that's only there in December

		// What it learns: from level 2, 3 and 4 on
		static const int LEVEL_FINDS_RINGS = 2;
		static const int LEVEL_KNOWS_TRICK = 3;
		static const int LEVEL_SAVES_RINGS = 4;

		int getLevel(uint32_t friendship);
		uint32_t getFriendshipFor(int level);

		// How it looks, as others see it, too
		struct Look
		{
			int mKind = -1;					// Which badnik, -1 for none
			Color mColor = Color::NORMAL;
			Hat mHat = Hat::NONE;
			uint8_t mLevel = 1;

			inline bool isValid() const  { return mKind >= 0; }
			inline bool operator==(const Look& other) const  { return mKind == other.mKind && mColor == other.mColor && mHat == other.mHat && mLevel == other.mLevel; }
			inline bool operator!=(const Look& other) const  { return !(*this == other); }
			uint16_t pack() const;			// For the friends' notes: 0 for none
			static Look unpack(uint16_t data);
		};
		bool canFly(int kind);				// Or swim, that's nearly the same

		// All of them keep their friendship, also while another one is out
		enum class Care : uint8_t { MEAL = 0, STROKE, GAME, WALK, VISIT, _NUM };

		class Keeper
		{
		public:
			struct Pet
			{
				uint32_t mFriendship = 0;
				Color mColor = Color::NORMAL;
				Hat mHat = Hat::NONE;
			};

		public:
			inline int getCurrent() const				{ return mCurrent; }
			inline const Pet& getPet(int kind) const	{ return mPets[kind]; }
			inline bool isFollowing() const				{ return mFollows; }
			Look getLook() const;
			bool adopt(int kind, const badniks::Collection& collection);		// Only one that was caught
			void setFollowing(bool follow)				{ mFollows = follow; }
			bool setColor(Color color, const badniks::Collection& collection);
			bool setHat(Hat hat, int month);

			uint32_t care(Care kind, uint32_t date);	// Returns how much friendship that made: each kind only counts so often a day
			bool visit(uint64_t friendId, uint32_t date);		// A friend's pet came by; once a day for each of them
			int getMealsLeft(uint32_t date) const;
			int getDaysAway(uint32_t date) const;		// Since it was last looked after; 0 if it never was
			void validate(const badniks::Collection& collection, int month);		// The file may say anything, and Santa's hat goes in January

			std::string toText() const;
			void fromText(const std::string& text);

		private:
			void startDay(uint32_t date);

		private:
			int mCurrent = -1;
			bool mFollows = true;
			Pet mPets[badniks::NUM_BADNIKS];
			uint32_t mDate = 0;					// YYYYMMDD of what's counted here
			int mCounts[(int)Care::_NUM] = { 0 };
			uint64_t mVisitors[3] = { 0 };
		};

		// The one of this player; main thread only
		const Keeper& get();
		bool adopt(int kind);
		void setFollowing(bool follow);
		bool setColor(Color color);
		bool setHat(Hat hat);
		bool isHatThere(Hat hat);			// With the level it has, on this day
		uint32_t care(Care kind);			// Saved a bit later
		bool visit(uint64_t friendId);
		int getMealsLeft();
		int getDaysAway();
		void update(float timeElapsed);		// Saves
		void save();							// Also at exit
	}
}

#endif
