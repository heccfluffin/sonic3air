/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the GameBanana mod browser in the Mods menu (the network side is in N3DSGameBanana).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSGameBanana.h"

#include <map>
#include <memory>

class Drawer;


class GameBananaBrowser
{
public:
	void open(const std::string& modsDirectory, const std::string& workDirectory);
	void close();
	void showDownloads();		// Right after opening it
	inline bool isOpen() const  { return mOpen; }
	inline bool isDownloading() const  { return mState.getNumPending() > 0; }

	void update(float timeElapsed);
	void render(Drawer& drawer);

	// Mods that got installed, for the Mods menu to turn on (once each)
	bool takeInstalledMod(std::string& outFolder);
	inline int getInstalls() const  { return mInstalls; }

private:
	struct Picture
	{
		DrawerTexture mTexture;
		bool mRequested = false;
		bool mLoaded = false;
		bool mFailed = false;
		float mAge = 0.0f;			// For a short fade-in
	};

	enum class View
	{
		LIST,
		DETAILS,
		DOWNLOADS
	};

private:
	void updateList(float timeElapsed);
	void updateDetails(float timeElapsed);
	void updateDownloads(float timeElapsed);
	void updateLeaving();
	void openDownloads();
	void leave();
	void receivePictures(float timeElapsed);
	void goOnline();
	void requestPage(n3ds::gamebanana::Listing listing, int page);
	void askForSearch();
	void openDetails(const n3ds::gamebanana::ModSummary& mod);
	const n3ds::gamebanana::Requirement* getNextNeeded() const;		// The first mod it needs that isn't installed (or just the first one)
	void startInstall(bool onlyPictures = false);
	Picture* getPicture(const std::string& url, int maxWidth);

	void renderList(Drawer& drawer, float alpha);
	void renderDetails(Drawer& drawer, float alpha);
	void renderDownloads(Drawer& drawer, float alpha);
	void renderDownloadsButton(Drawer& drawer, int x, int y, int width, float alpha);
	void renderLeaving(Drawer& drawer, float alpha);
	void renderPicture(Drawer& drawer, const std::string& url, int x, int y, int width, int height, float alpha);
	void wrapDescription();

private:
	bool mOpen = false;
	float mRetryTime = 0.0f;
	float mOfflineTime = 0.0f;
	float mTime = 0.0f;
	bool mOnline = true;
	int mInstalls = 0;
	n3ds::gamebanana::State mState;
	View mView = View::LIST;

	// List
	n3ds::gamebanana::Listing mListing = n3ds::gamebanana::Listing::RECOMMENDED;
	std::string mSearch;
	int mPage = 1;
	int mSelected = 0;
	int mScroll = 0;
	float mScrollAnimated = 0.0f;

	// Details
	n3ds::gamebanana::ModSummary mDetailsMod;		// What's known from the list already, while the details load
	int mSelectedFile = 0;
	int mDescriptionScroll = 0;
	std::vector<std::wstring> mDescriptionLines;
	std::vector<n3ds::gamebanana::ModSummary> mCameFrom;	// The mods it went through, following what they need
	uint32_t mWrappedFor = 0;
	bool mConfirmFlagged = false;					// Asked once more for a file GameBanana's check didn't call clean
	int mPictureIndex = 0;							// Which of the mod's preview pictures is shown
	float mPictureTime = 0.0f;

	// Downloads
	View mViewBefore = View::LIST;
	int mSelectedDownload = 0;
	int mDownloadScroll = 0;
	float mQueuedTime = 0.0f;						// Since something was put into the queue
	bool mLeaving = false;							// Asks, because there are still some

	std::map<std::string, std::unique_ptr<Picture>> mPictures;
};

#endif
