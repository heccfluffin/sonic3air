/*
*	FLICKBOOK: things to show in a picture, painted by a script
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>


namespace n3ds
{
	namespace flickbook
	{
		static const int ITEM_SIZE = 34;

		int getNumItems();
		int findItem(const std::string& text);			// What a text is about, or -1
		bool hasWord(const std::string& text, const char* words);		// One of "words|like these", in lower case, as a whole word or with an s
		void paintItem(uint32_t* outPixels, int item);	// ITEM_SIZE x ITEM_SIZE of them, ABGR8888. What's empty stays 0
	}
}

#endif
