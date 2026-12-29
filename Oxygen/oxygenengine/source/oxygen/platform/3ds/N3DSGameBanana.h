/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: browsing and installing Sonic 3 A.I.R. mods from GameBanana (gamebanana.com), right in the Mods menu.
*	Uses GameBanana's public API (no account needed): lists sorted by downloads, date or likes, search, a mod's details with its
*	files, preview pictures. A mod's .zip is downloaded to the SD card and unpacked by the same code as the Wi-Fi install
*	(see N3DSModServer). Everything that waits for the network runs in a thread of its own; the menu asks for things and checks
*	the state each frame.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace gamebanana
	{
		enum class Listing
		{
			RECOMMENDED,	// Tried out on this port, see getRecommendedNote. All on one page
			POPULAR,		// Most downloaded
			NEWEST,
			TOP_RATED,		// Most liked
			SEARCH
		};

		struct ModSummary
		{
			uint32_t mId = 0;
			std::string mName;
			std::string mAuthor;
			std::string mCategory;
			std::string mThumbnailUrl;		// Small preview picture (100 pixels wide), or empty
			int mLikes = 0;
			int mViews = 0;
			int64_t mDateAdded = 0;			// Unix time
			int64_t mDateUpdated = 0;
			bool mHasFiles = true;
			bool mObsolete = false;
			std::string mNote;				// Only in the recommended ones: what's good to know, or empty
			std::string mSite;				// Only if it isn't on GameBanana: where it comes from, see elsewhere::Mod
		};

		struct FileInfo
		{
			uint32_t mId = 0;
			std::string mName;				// Like "my_mod_v2.zip"
			std::string mUrl;
			std::string mDescription;
			uint64_t mSize = 0;
			int mDownloads = 0;
			int64_t mDateAdded = 0;
			bool mFlagged = false;			// GameBanana's virus scan or file check didn't say "clean" / "ok"
		};

		struct Requirement
		{
			std::string mName;				// As the author wrote it, like "v26.03.28.0" for the game itself
			uint32_t mModId = 0;			// If it's another mod on GameBanana
			bool mIsGame = false;			// Sonic 3 A.I.R. itself
		};

		struct ModDetails
		{
			uint32_t mId = 0;
			std::string mName;
			std::string mAuthor;
			std::string mCategory;
			std::string mVersion;
			std::string mSite;				// Only if it isn't on GameBanana
			std::string mSummary;			// The one-line description
			std::string mText;				// The full description, as plain text
			int mLikes = 0;
			int mViews = 0;
			int mDownloads = 0;
			int64_t mDateAdded = 0;
			int64_t mDateUpdated = 0;
			bool mObsolete = false;
			std::vector<FileInfo> mFiles;
			std::vector<Requirement> mRequirements;
			std::vector<std::string> mImageUrls;	// Preview pictures (220 pixels wide)
		};

		enum class Load
		{
			IDLE,
			LOADING,
			READY,
			FAILED
		};

		// Mods to download, one after another, while the player goes on browsing
		struct QueueItem
		{
			enum class Stage : uint8_t
			{
				WAITING,
				DOWNLOADING,
				DOWNLOADED,				// Gets unpacked as soon as the browser is open
				UNPACKING,
				INSTALLED,
				FAILED
			};
			uint32_t mNumber = 0;			// To tell it apart from the others
			Stage mStage = Stage::WAITING;
			FileInfo mFile;
			std::string mName;				// Of the mod
			uint32_t mModId = 0;
			int64_t mModUpdated = 0;
			bool mOnlyPictures = false;		// Doesn't get installed: only the character's pictures, for Eggspionage
			std::string mAuthor;
			uint64_t mBytes = 0;
			uint64_t mTotalBytes = 0;
			int mFilesDone = 0;
			int mFilesTotal = 0;
			std::string mMessage;			// Once it's done
			std::vector<std::string> mWarnings;

			inline bool isRunning() const	{ return (mStage == Stage::DOWNLOADING || mStage == Stage::UNPACKING); }
			inline bool isDone() const		{ return (mStage == Stage::INSTALLED || mStage == Stage::FAILED); }
		};
		static const size_t MAX_QUEUE = 20;

		struct State
		{
			// The list of mods
			Load mListLoad = Load::IDLE;
			std::string mListError;
			Listing mListing = Listing::POPULAR;
			std::string mSearch;
			int mPage = 1;
			int mTotalMods = 0;				// In the whole listing (all pages)
			int mPerPage = 15;
			std::vector<ModSummary> mMods;

			// One mod's details
			Load mDetailsLoad = Load::IDLE;
			std::string mDetailsError;
			ModDetails mDetails;

			// Installing, in the order the player chose them
			std::vector<QueueItem> mQueue;

			int getNumPending() const;		// Waiting, running, or not unpacked yet
			const QueueItem* getRunning() const;
			const QueueItem* findInQueue(uint32_t fileId) const;		// Only waiting or running ones
		};

		struct Thumbnail
		{
			std::string mUrl;
			bool mFailed = false;			// Couldn't load or decode it (like a WebP picture)
			int mWidth = 0;
			int mHeight = 0;
			std::vector<uint32_t> mPixels;	// RGBA, one byte each, R in the lowest one (like rmx::Bitmap)
		};

		// A mod installed from here: noted in a little file in its folder ("3ds_gamebanana.txt"), so the browser can tell it's there
		// and whether GameBanana has a newer version
		struct InstalledMod
		{
			uint32_t mModId = 0;
			uint32_t mFileId = 0;
			int64_t mModUpdated = 0;		// The mod's "updated" date on GameBanana when it was installed
			std::string mFolder;
		};

		// The mods folder and a folder for temporary files (both ending with '/'), then the thread waits for requests
		void start(const std::string& modsDirectory, const std::string& workDirectory);
		void stop();		// Cancels what's running, waits for the thread to end

		// When the browser gets closed: the downloads go on, and wait on the SD card until it's open again. Only then they get unpacked,
		// as that takes a lot of memory, and could replace a mod that's in use. Returns right away
		void leave();
		bool isUsingNetwork();
		int getNumPending();				// Waiting, running, or not unpacked yet
		int getNumDownloaded();				// Not unpacked yet
		// About once per frame while the browser is closed. Downloads pause while local wireless is needed. True once, when the last one is there
		bool updateBackground(bool isWirelessNeeded);

		// At exit: a mod that's just being unpacked gets finished, or it would be half there (or an update would have removed the
		// older version already). Everything else doesn't matter, a download gets cancelled.
		void finishUnpacking();

		State getState();

		void requestList(Listing listing, const std::string& search, int page);		// Replaces a list request that's still waiting
		void requestDetails(uint32_t modId);
		void requestThumbnail(const std::string& url, int maxWidth);
		void clearThumbnailRequests();
		void setPaused(bool paused);		// While paused, nothing uses the network. Waits until that's the case, a download has to start over later
		bool takeThumbnail(Thumbnail& outThumbnail);

		// Puts it at the end of the queue. The number of it there, or 0 if the queue is full or has this file already
		uint32_t requestInstall(const FileInfo& file, const std::string& modName, uint32_t modId = 0, int64_t modUpdated = 0, bool onlyPictures = false, const std::string& author = std::string());
		void removeFromQueue(uint32_t number);		// Also cancels its download. One that's being unpacked stays, or the mod would be half there
		void retryInstall(uint32_t number);			// A failed one: back to the end of the queue
		bool getInstalledMod(uint32_t modId, InstalledMod& outMod);		// Once the thread has looked at the mods folder
		std::string getPicturesDirectory();			// Where those of the characters are
		bool takeInstalledMod(std::string& outFolder);		// Once for each successful install, for the game to turn it on; empty after several mods at once (see modserver::InstallResult)

		// The pieces, also used by the host test
		void setBaseUrl(const std::string& baseUrl);		// Default "https://gamebanana.com"; the host and emulator tests use a local server
		const char* getRecommendedNote(uint32_t modId);		// Maybe an empty text; nullptr if it isn't one of the recommended ones
		std::string getListUrl(Listing listing, const std::string& search, int page);
		std::string getDetailsUrl(uint32_t modId);
		bool parseRecommended(const std::string& json, std::vector<ModSummary>& outMods, std::string& outError);
		bool parseModList(const std::string& json, std::vector<ModSummary>& outMods, int& outTotal, std::string& outError);
		bool parseModDetails(const std::string& json, ModDetails& outDetails, std::string& outError);
		std::string htmlToText(const std::string& html);
		std::string toDisplayText(const std::string& utf8);		// Only characters the game's fonts have
		const char* getFileProblem(const FileInfo& file);		// Why the 3DS can't install this file (like a .rar), or nullptr
		bool decodeJpeg(const std::string& data, int maxWidth, Thumbnail& outThumbnail);
		bool readInstalledNote(const std::string& modFolderPath, InstalledMod& outMod);
		bool writeInstalledNote(const std::string& modFolderPath, const InstalledMod& mod);
	}
}

#endif
