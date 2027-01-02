/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: bug reports. A photo taken with L + R, the 10 seconds before it as a clip, what the player writes about it, and the
*	end of the log, sent to the same small server as the online mode (see sonic3air/build/_3ds/online) - and only when they press SEND.
*
*	Each photo gets a "moment" next to it on the SD card: where in the game that was, and the clip. Only the newest few are kept, and it's
*	deleted once it's been sent. A report that didn't get through is kept until it does; the PHOTOS page also gives it to a phone.
*
*	All of these files are the same: "S3AR", version (1), and then chunks of 4 letters, size (4 bytes, little endian), and the data:
*		TEXT	what the player wrote
*		INFO	where it happened, as lines of "name=value"
*		SHOT	the photo, a PNG
*		CLIP	width, height, number of frames (2 bytes each), 2 bytes for each frame with the milliseconds it was shown, and then all frames as
*				RGB565, each XOR the one before, compressed by zlib
*		LOG		the end of the log, without the names of friends and without network addresses
*		LOGB	the same of the last time the game ran, if it didn't end properly
*	sonic3air/build/_3ds/online/tools/read_report.py turns one into a text, a picture and a video.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSScreenshot.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace bugreport
	{
		typedef std::vector<uint8_t> Data;

		static const char* const FOLDER = "sdmc:/3ds/sonic3air/reports/";
		static const size_t MAX_TEXT = 500;			// Letters
		static const size_t MAX_SIZE = 4 * 1024 * 1024;		// What the server takes

		// ----- The files -----

		Data makeFile();
		void addChunk(Data& file, const char* id, const void* data, size_t size);
		bool getChunk(const Data& file, const char* id, Data& outData);		// False if there's none, or the file is damaged

		static const int CLIP_WIDTH = 200;
		static const int CLIP_HEIGHT = 120;
		struct Frame
		{
			const uint16_t* mPixels = nullptr;
			uint16_t mMilliseconds = 0;
		};
		bool encodeClip(const std::vector<Frame>& frames, Data& outClip);
		int getClipMilliseconds(const Data& clip);

		// "names" are those of friends and the player's own
		std::string cleanLog(const std::string& log, const std::vector<std::string>& names);

		// ----- Recording -----

		// Where the player is right now, in lines of "name=value". Only asked when a photo is taken
		void setDescriber(std::string (*describer)());

		// With every frame that's shown, as with the screenshots
		void onPresent(const void* pixels, int width, int height, int pitchBytes);
		// "path" is that of the photo, once it's saved. Main thread
		void onPhotoSaved(const std::string& path);
		// If memory gets short, there are no clips for a while
		void freeMemory();

		// ----- The page -----

		struct Page
		{
			bool mIsReady = false;					// It knows which photos there are
			std::vector<std::string> mPhotos;		// Newest first, only the names
			int mIndex = 0;							// Which one is chosen; "mPhotos.size()" for none
			screenshot::Small mSmall;				// The chosen one. "mNumber" goes up with each that's loaded, its width is 0 without one
			int mClipMilliseconds = 0;				// 0 if it doesn't have one
			int mNumWaiting = 0;					// Reports that didn't get through yet
		};
		void openPage();							// Reads the folders again
		void closePage();
		const Page& getPage();
		void choose(int index);

		enum class State { IDLE, PACKING, SENDING, SENT, FAILED };
		State getState();
		bool isKept();				// After a failed one: it's on the SD card, for the next time
		float getProgress();						// From 0 to 1, while sending
		std::string getMessage();					// For the player, after SENT or FAILED

		void setServer(const std::string& address);
		struct Wishes
		{
			std::string mText;
			bool mWithClip = true;
			bool mWithLog = true;
			std::vector<std::string> mNames;		// To be taken out of the log
		};
		bool send(const Wishes& wishes);			// With the chosen photo. False if it's still at the last one
		bool sendWaiting();							// The ones that didn't get through
		void forgetResult();						// Back to IDLE

		// The clip is always deleted once it's in a report. The photo is the player's, so they get asked, until the page closes or the next report
		bool isAskingAboutPhoto();
		void answerAboutPhoto(bool deleteIt);

		void update(bool canUseInternet);			// Main thread, each frame. Without it (local wireless), sending gets cancelled
		bool isUsingNetwork();
		void requestStop();
		void stop();
	}
}

#endif
