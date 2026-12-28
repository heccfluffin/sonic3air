/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pictures of a badnik as a pet, in other colors and with something on its head
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSGearRadar.h"

#include "oxygen/platform/3ds/N3DSPet.h"


namespace n3ds
{
	namespace gear
	{
		uint32 getPetSwatch(pet::Color color);			// 0 for the badnik's own color

		// Facing to the left, like all badniks
		class PetPicture
		{
		public:
			void set(const pet::Look& look, bool onlyBody = false);
			bool prepare();				// One frame each time. True if something is new
			void release();
			void recolorFrame(Bitmap& bitmap) const;		// Another picture of the same badnik
			inline const pet::Look& getLook() const		{ return mLook; }
			inline bool isReady() const					{ return mPrepared > 0 && !mFrames[0].empty(); }
			inline const Bitmap& getFrame(int frame) const	{ return mFrames[getIndex(frame)]; }
			inline Vec2i getOrigin(int frame) const		{ return mOrigins[getIndex(frame)]; }		// The badnik's own middle
			inline int getBottom() const				{ return mBottom; }		// Of what touches the ground, from the origin
			inline Vec2i getBodySize() const			{ return mBodySize; }	// Without a hat
			bool isOwnColor(pet::Color color) const;		// Whether the badnik has it anyway, without any paint

		private:
			inline int getIndex(int frame) const		{ return (frame < mPrepared && !mFrames[frame].empty()) ? frame : 0; }

		private:
			pet::Look mLook;
			BadnikPicture mBadnik;
			bool mOnlyBody = false;
			int mPrepared = 0;
			Bitmap mFrames[2];
			Vec2i mOrigins[2];
			Vec2i mHead;
			Vec2i mBodySize;
			int mBottom = 0;
			float mHue = 0.0f;			// The one most of it has
			bool mIsGray = false;
		};

		// Small things to draw, also in the act
		enum class PetThing { HEART, HEART_SMALL, SLEEP, SURPRISE, NOTE, RING, STAR, BUBBLE, SHIELD, _NUM };
		const Bitmap& getPetThing(PetThing thing);
		Bitmap makeHatIcon(pet::Hat hat);				// Empty for none
		Bitmap makeHalfSize(const Bitmap& bitmap);
		Bitmap makeSpark(int frame);					// See "n3dsspark"
	}
}

#endif
