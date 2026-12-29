/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the GameBanana mod browser in the Mods menu (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/mods/N3DSGameBananaBrowser.h"
#include "sonic3air/version.inc"

#include "oxygen/helper/Utils.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/InputManager.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/network/EngineServerClient.h"
#include "oxygen/platform/3ds/N3DSInternet.h"
#include "oxygen/platform/3ds/N3DSGuests.h"
#include "oxygen/platform/3ds/N3DSModsElsewhere.h"
#include "oxygen_netcore/network/Sockets.h"

#include <3ds.h>
#include <ctime>


namespace
{
	using namespace n3ds::gamebanana;

	const int ROW_HEIGHT = 35;
	const int VISIBLE_ROWS = 5;
	const int LIST_TOP = 27;
	const int THUMB_WIDTH = 64;
	const int THUMB_HEIGHT = 35;
	const int SCREEN_HEIGHT = 224;		// The game's screen (like the Mega Drive's), shown scaled up on the 3DS
	const int FOOTER_Y = SCREEN_HEIGHT - 13;
	const size_t MAX_PICTURES = 60;
	const int VISIBLE_DOWNLOADS = 4;
	const int DOWNLOAD_ROW_HEIGHT = 31;

	const char* const LISTING_NAMES[] = { "Recommended", "Popular", "New", "Top", "Search" };

	Color withAlpha(Color color, float alpha)
	{
		color.a *= alpha;
		return color;
	}

	// Shortened with "..." to fit the width
	std::string fitText(Font& font, const std::string& text, int maxWidth)
	{
		if (font.getWidth(text) <= maxWidth)
			return text;
		std::string result = text;
		while (!result.empty() && font.getWidth(result + "...") > maxWidth)
			result.pop_back();
		while (!result.empty() && result.back() == ' ')
			result.pop_back();
		return result + "...";
	}

	std::string formatCount(int value)
	{
		if (value >= 1000000)
			return std::to_string(value / 1000000) + "." + std::to_string(value / 100000 % 10) + "M";
		if (value >= 10000)
			return std::to_string(value / 1000) + "k";
		if (value >= 1000)
			return std::to_string(value / 1000) + "." + std::to_string(value / 100 % 10) + "k";
		return std::to_string(value);
	}

	std::string formatSize(uint64_t bytes)
	{
		if (bytes >= 1024 * 1024)
			return std::to_string((int)(bytes / (1024 * 1024))) + "." + std::to_string((int)(bytes % (1024 * 1024) * 10 / (1024 * 1024))) + " MB";
		return std::to_string((int)((bytes + 1023) / 1024)) + " KB";
	}

	std::string formatDate(int64_t unixTime)
	{
		if (unixTime <= 0)
			return "";
		static const char* const MONTHS[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
		const time_t t = (time_t)unixTime;
		const tm* date = gmtime(&t);
		if (nullptr == date)
			return "";
		return std::to_string(date->tm_mday) + " " + MONTHS[date->tm_mon % 12] + " " + std::to_string(date->tm_year + 1900);
	}

	float getFraction(const QueueItem& item)
	{
		if (item.mStage == QueueItem::Stage::DOWNLOADING)
			return (item.mTotalBytes > 0) ? saturate((float)((double)item.mBytes / (double)item.mTotalBytes)) : 0.0f;
		if (item.mStage == QueueItem::Stage::UNPACKING)
			return (item.mFilesTotal > 0) ? saturate((float)item.mFilesDone / (float)item.mFilesTotal) : 0.0f;
		return item.isDone() ? 1.0f : 0.0f;
	}

	void drawPanelFrame(Drawer& drawer, const Recti& rect, float alpha)
	{
		drawer.drawRect(Rectf(rect), Color(0.07f, 0.10f, 0.22f, 0.97f * alpha));
		drawer.drawRect(Rectf((float)rect.x, (float)rect.y, (float)rect.width, 2.0f), Color(1.0f, 0.82f, 0.2f, alpha));
		drawer.drawRect(Rectf((float)rect.x, (float)(rect.y + rect.height - 2), (float)rect.width, 2.0f), Color(1.0f, 0.82f, 0.2f, alpha));
	}

	void drawProgressBar(Drawer& drawer, const Recti& rect, float fraction, float alpha)
	{
		drawer.drawRect(Rectf(rect), Color(0.16f, 0.2f, 0.36f, alpha));
		const float width = (float)rect.width * clamp(fraction, 0.0f, 1.0f);
		if (width > 0.0f)
			drawer.drawRect(Rectf((float)rect.x, (float)rect.y, width, (float)rect.height), Color(1.0f, 0.8f, 0.2f, alpha));
	}
}


void GameBananaBrowser::open(const std::string& modsDirectory, const std::string& workDirectory)
{
	mOpen = true;
	mTime = 0.0f;
	mInstalls = 0;
	mView = View::LIST;
	mSelected = 0;
	mScroll = 0;
	mScrollAnimated = 0.0f;
	mConfirmFlagged = false;
	mSelectedDownload = 0;
	mDownloadScroll = 0;
	mQueuedTime = 10.0f;
	mLeaving = false;

	Sockets::startupSockets();
#if defined(N3DS_GAMEBANANA_TEST_URL)
	// Only for tests in the emulator, which has no Wi-Fi of its own: a local stand-in for GameBanana
	setBaseUrl(N3DS_GAMEBANANA_TEST_URL);
	mOnline = true;
#else
	mOnline = n3ds::internet::isConnected();
#endif
	mRetryTime = 0.0f;
	mOfflineTime = 0.0f;
	start(modsDirectory, workDirectory);
	n3ds::guests::prepare(getPicturesDirectory());
	mState = getState();
	if (mOnline && mState.mMods.empty())
		requestPage(mListing, 1);
	RMX_LOG_INFO("GameBanana: browser opened" << (mOnline ? "" : " (not connected)"));
}

void GameBananaBrowser::close()
{
	if (!mOpen)
		return;
	mOpen = false;
	n3ds::gamebanana::leave();
	mPictures.clear();
	RMX_LOG_INFO("GameBanana: browser closed");
}

bool GameBananaBrowser::takeInstalledMod(std::string& outFolder)
{
	if (!n3ds::gamebanana::takeInstalledMod(outFolder))
		return false;
	++mInstalls;
	return true;
}

void GameBananaBrowser::update(float timeElapsed)
{
	if (!mOpen)
		return;
	mTime += timeElapsed;
	mQueuedTime += timeElapsed;
	mState = getState();
	receivePictures(timeElapsed);

	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	if (mTime < 0.2f)
		return;

	if (mLeaving)
	{
		updateLeaving();
		return;
	}
	if (mView == View::DOWNLOADS)
	{
		updateDownloads(timeElapsed);
		return;
	}

	if (!mOnline)
	{
	#if !defined(N3DS_GAMEBANANA_TEST_URL)
		// After local wireless was used, the 3DS doesn't always get back into the Wi-Fi by itself
		mOfflineTime += timeElapsed;
		mRetryTime += timeElapsed;
		if (mRetryTime >= 1.0f)
		{
			mRetryTime = 0.0f;
			if (n3ds::internet::needsNewSockets())
				EngineServerClient::instance().renewNetwork();
			mOnline = n3ds::internet::isConnected();
			if (mOnline)
			{
				goOnline();
				return;
			}
			n3ds::internet::request();
		}
	#endif
		if (keys.A.justPressed())
		{
		#if !defined(N3DS_GAMEBANANA_TEST_URL)
			mOnline = n3ds::internet::isConnected();
			mOfflineTime = 0.0f;
		#endif
			if (mOnline)
				goOnline();
			else
				GameMenuBase::playMenuSound(0xb2);
		}
		else if (keys.B.justPressed() || keys.Back.justPressed())
		{
			leave();
		}
		return;
	}

#if !defined(N3DS_GAMEBANANA_TEST_URL)
	// Did the connection get lost in between?
	mRetryTime += timeElapsed;
	if (mRetryTime >= 2.0f)
	{
		mRetryTime = 0.0f;
		if (!n3ds::internet::isConnected())
		{
			RMX_LOG_INFO("GameBanana: the connection got lost");
			mOnline = false;
			mOfflineTime = 0.0f;
			n3ds::internet::request();
			return;
		}
	}
#endif

	if (mView == View::DETAILS)
		updateDetails(timeElapsed);
	else
		updateList(timeElapsed);
}

void GameBananaBrowser::goOnline()
{
	// Whatever was there before can stay
	RMX_LOG_INFO("GameBanana: online after " << roundToInt(mOfflineTime) << " seconds");
	if (mState.mListLoad != Load::READY || mState.mMods.empty())
		requestPage(mListing, 1);
}

void GameBananaBrowser::requestPage(Listing listing, int page)
{
	mListing = listing;
	mPage = std::max(page, 1);
	mSelected = 0;
	mScroll = 0;
	mScrollAnimated = 0.0f;
	requestList(listing, mSearch, mPage);
	mState = getState();
}

void GameBananaBrowser::askForSearch()
{
	// The system keyboard (it takes over both screens until it's closed)
	SwkbdState keyboard;
	swkbdInit(&keyboard, SWKBD_TYPE_WESTERN, 2, 48);
	swkbdSetHintText(&keyboard, "Search Sonic 3 A.I.R. mods on GameBanana");
	swkbdSetInitialText(&keyboard, mSearch.c_str());
	swkbdSetValidation(&keyboard, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
	char buffer[160] = { 0 };
	const SwkbdButton button = swkbdInputText(&keyboard, buffer, sizeof(buffer));
	if (button == SWKBD_BUTTON_CONFIRM && buffer[0] != 0)
	{
		mSearch = toDisplayText(buffer);
		GameMenuBase::playMenuSound(0x63);
		requestPage(Listing::SEARCH, 1);
	}
	else if (mListing == Listing::SEARCH && mSearch.empty())
	{
		// Nothing searched for yet: back to the popular ones
		requestPage(Listing::POPULAR, 1);
	}
}

void GameBananaBrowser::updateList(float timeElapsed)
{
	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	const int count = (int)mState.mMods.size();
	const bool ready = (mState.mListLoad == Load::READY);

	if (keys.B.justPressed() || keys.Back.justPressed())
	{
		leave();
		return;
	}
	if (keys.Start.justPressed())
	{
		openDownloads();
		return;
	}

	// L / R: which list
	if (keys.L.justPressed() || keys.R.justPressed())
	{
		const int listings = 5;
		const int next = ((int)mListing + (keys.R.justPressed() ? 1 : listings - 1)) % listings;
		GameMenuBase::playMenuSound(0x5b);
		if ((Listing)next == Listing::SEARCH && mSearch.empty())
		{
			mListing = Listing::SEARCH;
			askForSearch();
		}
		else
		{
			requestPage((Listing)next, 1);
		}
		return;
	}

	if (keys.Y.justPressed())
	{
		askForSearch();
		return;
	}

	if (mState.mListLoad == Load::FAILED && keys.A.justPressed())
	{
		GameMenuBase::playMenuSound(0x63);
		requestPage(mListing, mPage);
		return;
	}

	if (ready && count > 0)
	{
		if (keys.Up.justPressedOrRepeat() && mSelected > 0)
		{
			--mSelected;
			GameMenuBase::playMenuSound(0x5b);
		}
		else if (keys.Down.justPressedOrRepeat() && mSelected < count - 1)
		{
			++mSelected;
			GameMenuBase::playMenuSound(0x5b);
		}
		else if (keys.A.justPressed())
		{
			GameMenuBase::playMenuSound(0x63);
			mCameFrom.clear();
			openDetails(mState.mMods[mSelected]);
			return;
		}
	}

	// Left / right: pages
	const int pages = std::max(1, (mState.mTotalMods + mState.mPerPage - 1) / std::max(mState.mPerPage, 1));
	if (keys.Left.justPressed() && mPage > 1)
	{
		GameMenuBase::playMenuSound(0x5b);
		requestPage(mListing, mPage - 1);
		return;
	}
	if (keys.Right.justPressed() && (mPage < pages || !ready))
	{
		if (ready)
		{
			GameMenuBase::playMenuSound(0x5b);
			requestPage(mListing, mPage + 1);
		}
		return;
	}

	// Scrolling follows the selection
	if (mSelected < mScroll)
		mScroll = mSelected;
	else if (mSelected >= mScroll + VISIBLE_ROWS)
		mScroll = mSelected - VISIBLE_ROWS + 1;
	mScrollAnimated += ((float)mScroll - mScrollAnimated) * std::min(1.0f, timeElapsed * 14.0f);

	// The pictures for this page
	if (ready)
	{
		for (int i = 0; i < count; ++i)
		{
			const int row = i - mScroll;
			if (row >= -2 && row < VISIBLE_ROWS + 4)
				getPicture(mState.mMods[i].mThumbnailUrl, THUMB_WIDTH);
		}
	}
}

void GameBananaBrowser::openDetails(const ModSummary& mod)
{
	mDetailsMod = mod;
	mView = View::DETAILS;
	mSelectedFile = 0;
	mDescriptionScroll = 0;
	mPictureIndex = 0;
	mPictureTime = 0.0f;
	mDescriptionLines.clear();
	mWrappedFor = 0;
	mConfirmFlagged = false;
	requestDetails(mod.mId);
	mState = getState();
}

const Requirement* GameBananaBrowser::getNextNeeded() const
{
	const Requirement* first = nullptr;
	for (const Requirement& requirement : mState.mDetails.mRequirements)
	{
		InstalledMod installed;
		if (requirement.mModId == 0 || requirement.mModId == mState.mDetails.mId)
			continue;
		if (!getInstalledMod(requirement.mModId, installed))
			return &requirement;
		first = (nullptr == first) ? &requirement : first;
	}
	return first;
}

void GameBananaBrowser::updateDetails(float timeElapsed)
{
	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	const bool ready = (mState.mDetailsLoad == Load::READY && mState.mDetails.mId == mDetailsMod.mId);

	if (keys.B.justPressed() || keys.Back.justPressed())
	{
		GameMenuBase::playMenuSound(0xad);
		if (mCameFrom.empty())
		{
			mView = View::LIST;
		}
		else
		{
			const ModSummary last = mCameFrom.back();
			mCameFrom.pop_back();
			openDetails(last);
		}
		return;
	}

	if (keys.Start.justPressed())
	{
		openDownloads();
		return;
	}

	if (mState.mDetailsLoad == Load::FAILED && keys.A.justPressed())
	{
		GameMenuBase::playMenuSound(0x63);
		requestDetails(mDetailsMod.mId);
		return;
	}
	if (!ready)
		return;

	wrapDescription();
	const ModDetails& details = mState.mDetails;

	// The preview pictures: one after another every few seconds, or with L / R
	const int pictures = (int)details.mImageUrls.size();
	if (pictures > 0)
	{
		mPictureTime += timeElapsed;
		if (pictures > 1 && (keys.L.justPressed() || keys.R.justPressed()))
		{
			mPictureIndex = (mPictureIndex + (keys.R.justPressed() ? 1 : pictures - 1)) % pictures;
			mPictureTime = 0.0f;
			GameMenuBase::playMenuSound(0x5b);
		}
		else if (pictures > 1 && mPictureTime >= 4.0f)
		{
			mPictureIndex = (mPictureIndex + 1) % pictures;
			mPictureTime = 0.0f;
		}
		mPictureIndex = std::min(mPictureIndex, pictures - 1);
		getPicture(details.mImageUrls[mPictureIndex], 160);
		getPicture(details.mImageUrls[(mPictureIndex + 1) % pictures], 160);		// The next one, so it's there in time
	}

	// Up / down: the description, left / right: which file
	const int maxScroll = std::max(0, (int)mDescriptionLines.size() - 6);
	if (keys.Up.justPressedOrRepeat() && mDescriptionScroll > 0)
		--mDescriptionScroll;
	else if (keys.Down.justPressedOrRepeat() && mDescriptionScroll < maxScroll)
		++mDescriptionScroll;

	const int files = (int)details.mFiles.size();
	if (files > 1 && (keys.Left.justPressed() || keys.Right.justPressed()))
	{
		mSelectedFile = (mSelectedFile + (keys.Right.justPressed() ? 1 : files - 1)) % files;
		mConfirmFlagged = false;
		GameMenuBase::playMenuSound(0x5b);
	}

	const Requirement* needed = getNextNeeded();
	if (keys.X.justPressed() && nullptr != needed)
	{
		GameMenuBase::playMenuSound(0x63);
		ModSummary mod;
		mod.mId = needed->mModId;
		mod.mName = needed->mName;
		mCameFrom.push_back(mDetailsMod);
		openDetails(mod);
		return;
	}

	if (keys.Y.justPressed() && files > 0 && n3ds::guests::hasPictures(details.mId))
	{
		n3ds::guests::removePicturesFrom(details.mId);
		GameMenuBase::playMenuSound(0xad);
	}
	else if ((keys.A.justPressed() || keys.Y.justPressed()) && files > 0)
	{
		const FileInfo& file = details.mFiles[mSelectedFile];
		if (nullptr != mState.findInQueue(file.mId))
		{
			openDownloads();
		}
		else if (nullptr != getFileProblem(file))
		{
			GameMenuBase::playMenuSound(0xb2);		// The reason is shown right there
		}
		else if (file.mFlagged && !mConfirmFlagged)
		{
			mConfirmFlagged = true;		// Once more to really install it
			GameMenuBase::playMenuSound(0x5b);
		}
		else
		{
			const n3ds::elsewhere::Mod* const known = n3ds::elsewhere::find(details.mId);
			startInstall(keys.Y.justPressed() || (nullptr != known && known->mOnlyPictures));
		}
	}
}

void GameBananaBrowser::startInstall(bool onlyPictures)
{
	const ModDetails& details = mState.mDetails;
	if (mSelectedFile < 0 || mSelectedFile >= (int)details.mFiles.size())
		return;
	const n3ds::elsewhere::Mod* const mod = onlyPictures ? nullptr : n3ds::elsewhere::find(details.mId);
	if (nullptr != mod)
	{
		// What it needs comes first, those are hard to find otherwise
		InstalledMod installed;
		const n3ds::elsewhere::Mod* needed = n3ds::elsewhere::find(mod->mNeeds);
		if (nullptr != needed && !getInstalledMod(needed->mId, installed))
			requestInstall(n3ds::elsewhere::getDetails(*needed).mFiles[0], needed->mName, needed->mId, needed->mDate);		// Nothing happens if it's in the queue already
	}
	const bool success = (requestInstall(details.mFiles[mSelectedFile], details.mName, details.mId, details.mDateUpdated, onlyPictures, details.mAuthor) != 0);
	GameMenuBase::playMenuSound(success ? 0x63 : 0xb2);
	if (success)
		mQueuedTime = 0.0f;
	mConfirmFlagged = false;
	mState = getState();
}

void GameBananaBrowser::leave()
{
	GameMenuBase::playMenuSound(0xad);
	mLeaving = true;
	n3ds::gamebanana::leave();		// So nothing else starts to unpack
	updateLeaving();
}

void GameBananaBrowser::updateLeaving()
{
	// A mod that's just being unpacked would be half there. Everything else goes on without the browser
	mState = getState();
	const QueueItem* running = mState.getRunning();
	if (nullptr != running && running->mStage == QueueItem::Stage::UNPACKING)
		return;
	mLeaving = false;
	const int pending = mState.getNumPending();
	if (pending > 0)
		n3ds::gear::showNotice((pending == 1) ? std::string("1 download") : std::to_string(pending) + " downloads", "Going on in the background!");
	close();
}

void GameBananaBrowser::showDownloads()
{
	mState = getState();
	openDownloads();
}

void GameBananaBrowser::openDownloads()
{
	GameMenuBase::playMenuSound(0x63);
	mViewBefore = mView;
	mView = View::DOWNLOADS;
	mConfirmFlagged = false;
	// The one that's running, or else the last one
	mSelectedDownload = std::max((int)mState.mQueue.size() - 1, 0);
	for (int k = 0; k < (int)mState.mQueue.size(); ++k)
	{
		if (mState.mQueue[k].isRunning())
			mSelectedDownload = k;
	}
}

void GameBananaBrowser::updateDownloads(float timeElapsed)
{
	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	if (keys.B.justPressed() || keys.Back.justPressed() || keys.Start.justPressed())
	{
		GameMenuBase::playMenuSound(0xad);
		mView = mViewBefore;
		return;
	}

	const int count = (int)mState.mQueue.size();
	mSelectedDownload = clamp(mSelectedDownload, 0, std::max(count - 1, 0));
	if (count > 0)
	{
		const QueueItem& item = mState.mQueue[mSelectedDownload];
		if (keys.Up.justPressedOrRepeat() && mSelectedDownload > 0)
		{
			--mSelectedDownload;
			GameMenuBase::playMenuSound(0x5b);
		}
		else if (keys.Down.justPressedOrRepeat() && mSelectedDownload < count - 1)
		{
			++mSelectedDownload;
			GameMenuBase::playMenuSound(0x5b);
		}
		else if (keys.A.justPressed() && item.mStage == QueueItem::Stage::FAILED)
		{
			GameMenuBase::playMenuSound(0x63);
			retryInstall(item.mNumber);
			mSelectedDownload = count - 1;
		}
		else if (keys.X.justPressed())
		{
			const bool possible = (item.mStage != QueueItem::Stage::UNPACKING);
			GameMenuBase::playMenuSound(possible ? 0xad : 0xb2);
			if (possible)
				removeFromQueue(item.mNumber);
		}
		mState = getState();
	}
	if (mSelectedDownload < mDownloadScroll)
		mDownloadScroll = mSelectedDownload;
	else if (mSelectedDownload >= mDownloadScroll + VISIBLE_DOWNLOADS)
		mDownloadScroll = mSelectedDownload - VISIBLE_DOWNLOADS + 1;
	mDownloadScroll = clamp(mDownloadScroll, 0, std::max((int)mState.mQueue.size() - VISIBLE_DOWNLOADS, 0));
}

GameBananaBrowser::Picture* GameBananaBrowser::getPicture(const std::string& url, int maxWidth)
{
	if (url.empty())
		return nullptr;
	auto it = mPictures.find(url);
	if (it == mPictures.end())
	{
		if (mPictures.size() >= MAX_PICTURES)
		{
			// Make room: the ones of other pages go first (they're loaded again if needed)
			for (auto it2 = mPictures.begin(); it2 != mPictures.end() && mPictures.size() >= MAX_PICTURES / 2; )
			{
				bool used = false;
				for (const ModSummary& mod : mState.mMods)
					used = used || (mod.mThumbnailUrl == it2->first);
				if (!used && it2->second->mRequested && (it2->second->mLoaded || it2->second->mFailed))
					it2 = mPictures.erase(it2);
				else
					++it2;
			}
		}
		it = mPictures.emplace(url, std::make_unique<Picture>()).first;
	}
	Picture& picture = *it->second;
	if (!picture.mRequested)
	{
		picture.mRequested = true;
		requestThumbnail(url, maxWidth);
	}
	return &picture;
}

void GameBananaBrowser::receivePictures(float timeElapsed)
{
	Thumbnail thumbnail;
	int received = 0;
	while (received < 3 && takeThumbnail(thumbnail))		// A few per frame, to keep it smooth
	{
		++received;
		const auto it = mPictures.find(thumbnail.mUrl);
		if (it == mPictures.end())
			continue;
		Picture& picture = *it->second;
		if (thumbnail.mFailed || thumbnail.mPixels.empty())
		{
			picture.mFailed = true;
			continue;
		}
		Bitmap& bitmap = picture.mTexture.accessBitmap();
		bitmap.create(thumbnail.mWidth, thumbnail.mHeight);
		memcpy(bitmap.getData(), thumbnail.mPixels.data(), thumbnail.mPixels.size() * sizeof(uint32));
		picture.mTexture.bitmapUpdated();
		picture.mLoaded = true;
		picture.mAge = 0.0f;
	}
	for (auto& pair : mPictures)
		pair.second->mAge += timeElapsed;
}

void GameBananaBrowser::wrapDescription()
{
	const ModDetails& details = mState.mDetails;
	if (mWrappedFor == details.mId)
		return;
	mWrappedFor = details.mId;
	mDescriptionLines.clear();
	std::string text = details.mText;
	if (text.empty())
		text = details.mSummary;
	if (text.empty())
		text = "(No description)";
	std::string needs;
	for (const Requirement& requirement : details.mRequirements)
	{
		InstalledMod installed;
		needs += "Needs: " + requirement.mName;
		if (requirement.mIsGame)
		{
			// Usually the game's version, and this port has that of the original it's made from
			const size_t digit = requirement.mName.find_first_of("0123456789");
			const uint32 version = (digit == std::string::npos) ? 0 : utils::getVersionNumberFromString(requirement.mName.substr(digit));
			needs += (version == 0) ? " (Sonic 3 A.I.R. itself)" : (version <= BUILD_NUMBER) ? " (Sonic 3 A.I.R. itself, you have it)" : " (a newer Sonic 3 A.I.R. than this one!)";
		}
		else if (requirement.mModId != 0)
		{
			needs += getInstalledMod(requirement.mModId, installed) ? " (installed)" : " (press X to see it)";
		}
		needs += '\n';
	}
	if (!needs.empty())
		text = needs + '\n' + text;
	// Line by line, so empty lines stay
	size_t start = 0;
	while (start <= text.size())
	{
		const size_t end = text.find('\n', start);
		const std::string line = text.substr(start, (end == std::string::npos) ? std::string::npos : end - start);
		if (line.empty())
		{
			mDescriptionLines.emplace_back();
		}
		else
		{
			std::vector<std::wstring> wrapped;
			global::mOxyfontSmall.wordWrapText(wrapped, 376, String(line));
			for (std::wstring& part : wrapped)
				mDescriptionLines.push_back(part);
		}
		if (end == std::string::npos || mDescriptionLines.size() > 400)
			break;
		start = end + 1;
	}
}

void GameBananaBrowser::render(Drawer& drawer)
{
	if (!mOpen)
		return;
	const float alpha = std::min(mTime / 0.15f, 1.0f);
	drawer.drawRect(Rectf(0.0f, 0.0f, 400.0f, (float)SCREEN_HEIGHT), Color(0.0f, 0.0f, 0.0f, 0.7f * alpha));
	drawPanelFrame(drawer, Recti(0, 0, 400, SCREEN_HEIGHT), alpha);

	if (mView == View::DOWNLOADS)
		renderDownloads(drawer, alpha);
	else if (mView == View::DETAILS && mOnline)
		renderDetails(drawer, alpha);
	else
		renderList(drawer, alpha);

	if (mLeaving)
		renderLeaving(drawer, alpha);
}

void GameBananaBrowser::renderPicture(Drawer& drawer, const std::string& url, int x, int y, int width, int height, float alpha)
{
	const auto it = url.empty() ? mPictures.end() : mPictures.find(url);
	const Picture* picture = (it == mPictures.end()) ? nullptr : it->second.get();
	if (nullptr != picture && picture->mLoaded)
	{
		const float fade = std::min(picture->mAge / 0.2f, 1.0f);
		drawer.drawRect(Rectf((float)x, (float)y, (float)width, (float)height), Color(0.12f, 0.16f, 0.3f, alpha));
		drawer.drawRect(Rectf((float)x, (float)y, (float)width, (float)height), const_cast<DrawerTexture&>(picture->mTexture), Color(1.0f, 1.0f, 1.0f, alpha * fade));
	}
	else
	{
		drawer.drawRect(Rectf((float)x, (float)y, (float)width, (float)height), Color(0.12f, 0.16f, 0.3f, alpha));
		const bool failed = (nullptr == picture) ? url.empty() : picture->mFailed;
		if (failed)
			drawer.printText(global::mOxyfontTiny, Recti(x, y, width, height), "no picture", 5, Color(0.45f, 0.5f, 0.65f, alpha));
		else
			drawer.printText(global::mOxyfontTiny, Recti(x, y, width, height), std::string((int)(mTime * 3.0f) % 3 + 1, '.'), 5, Color(0.6f, 0.65f, 0.8f, alpha));
	}
}

void GameBananaBrowser::renderList(Drawer& drawer, float alpha)
{
	const Color white(1.0f, 1.0f, 1.0f, alpha);
	const Color gray(0.62f, 0.68f, 0.82f, alpha);
	const Color yellow(1.0f, 0.85f, 0.3f, alpha);

	// Header: title and the lists to choose from
	if (mState.mQueue.empty())
		drawer.printText(global::mSonicFontB, Recti(8, 7, 0, 10), "GAMEBANANA", 1, yellow);
	else
		renderDownloadsButton(drawer, 6, 5, 104, alpha);
	int tabX = 392;
	for (int i = 4; i >= 0; --i)
	{
		std::string name = LISTING_NAMES[i];
		if (i == (int)Listing::SEARCH && !mSearch.empty())
			name = "\"" + fitText(global::mOxyfontSmall, mSearch, 60) + "\"";
		const int width = global::mOxyfontSmall.getWidth(name) + 10;
		tabX -= width;
		const bool active = (i == (int)mListing);
		if (active)
			drawer.drawRect(Rectf((float)tabX, 5.0f, (float)width, 15.0f), Color(1.0f, 0.82f, 0.2f, 0.9f * alpha));
		drawer.printText(global::mOxyfontSmall, Recti(tabX, 5, width, 15), name, 5, active ? Color(0.1f, 0.1f, 0.15f, alpha) : gray);
		tabX -= 2;
	}
	if (tabX >= 138)
		drawer.printText(global::mOxyfontTiny, Recti(tabX - 26, 5, 24, 15), "L / R", 6, gray);
	drawer.drawRect(Rectf(6.0f, 24.0f, 388.0f, 1.0f), Color(0.3f, 0.4f, 0.7f, alpha));

	if (!mOnline)
	{
		const bool waiting = (mOfflineTime < 20.0f);
		drawer.printText(global::mOxyfontRegular, Recti(24, 60, 0, 10), waiting ? (std::string("Going online") + std::string(1 + (int)(mTime * 2.5f) % 3, '.')) : std::string("The 3DS isn't connected to the Internet."), 1, white);
		if (!waiting)
		{
		drawer.printText(global::mOxyfontSmall, Recti(24, 86, 0, 10), "Turn on wireless (the switch or the HOME Menu) and make sure", 1, gray);
		drawer.printText(global::mOxyfontSmall, Recti(24, 100, 0, 10), "there's an Internet connection set up in System Settings.", 1, gray);
		}
		drawer.printText(global::mOxyfontSmall, Recti(24, 130, 0, 10), "A: try again        B: back", 1, yellow);
		return;
	}

	const std::vector<ModSummary>& mods = mState.mMods;
	if (mState.mListLoad == Load::LOADING || (mState.mListLoad == Load::IDLE && mods.empty()))
	{
		const std::string what = (mListing == Listing::SEARCH) ? "Searching for \"" + mSearch + "\"" : std::string("Loading ") + LISTING_NAMES[(int)mListing] + " mods";
		drawer.printText(global::mOxyfontRegular, Recti(0, 100, 400, 20), what + std::string((int)(mTime * 3.0f) % 4, '.'), 5, white);
		drawer.printText(global::mOxyfontSmall, Recti(0, 124, 400, 14), "from gamebanana.com", 5, gray);
	}
	else if (mState.mListLoad == Load::FAILED)
	{
		drawer.printText(global::mOxyfontRegular, Recti(24, 70, 0, 10), "Couldn't load the mods.", 1, white);
		std::vector<std::wstring> lines;
		global::mOxyfontSmall.wordWrapText(lines, 352, String(mState.mListError));
		for (size_t i = 0; i < lines.size() && i < 4; ++i)
			drawer.printText(global::mOxyfontSmall, Recti(24, 94 + (int)i * 13, 0, 10), WString(lines[i]), 1, gray);
		drawer.printText(global::mOxyfontSmall, Recti(24, 160, 0, 10), "A: try again        B: back", 1, yellow);
	}
	else if (mods.empty())
	{
		drawer.printText(global::mOxyfontRegular, Recti(0, 100, 400, 20), (mListing == Listing::SEARCH) ? "Nothing found for \"" + mSearch + "\"." : std::string("No mods here."), 5, white);
		drawer.printText(global::mOxyfontSmall, Recti(0, 124, 400, 14), "Y: search for something else", 5, gray);
	}
	else
	{
		// The mods, with a little scrolling
		for (int i = 0; i < (int)mods.size(); ++i)
		{
			const float rowY = (float)LIST_TOP + ((float)i - mScrollAnimated) * (float)ROW_HEIGHT;
			if (rowY < (float)LIST_TOP - ROW_HEIGHT + 4 || rowY > (float)(LIST_TOP + VISIBLE_ROWS * ROW_HEIGHT) - 4)
				continue;
			const int y = roundToInt(rowY);
			if (y < LIST_TOP - 2 || y + ROW_HEIGHT > LIST_TOP + VISIBLE_ROWS * ROW_HEIGHT + 2)
				continue;		// Only whole rows (nothing clips the drawing here)
			const ModSummary& mod = mods[i];
			const bool selected = (i == mSelected);
			if (selected)
			{
				drawer.drawRect(Rectf(4.0f, (float)y, 392.0f, (float)ROW_HEIGHT - 2), Color(0.25f, 0.34f, 0.66f, 0.85f * alpha));
				drawer.drawRect(Rectf(4.0f, (float)y, 2.0f, (float)ROW_HEIGHT - 2), Color(1.0f, 0.82f, 0.2f, alpha));
			}
			renderPicture(drawer, mod.mThumbnailUrl, 9, y + 1, THUMB_WIDTH, THUMB_HEIGHT - 2, alpha);

			const int textX = 9 + THUMB_WIDTH + 8;
			const std::string likes = mod.mSite.empty() ? formatCount(mod.mLikes) + " likes" : mod.mSite;
			const int likesWidth = global::mOxyfontSmall.getWidth(likes);
			drawer.printText(global::mOxyfontRegular, Recti(textX, y + 3, 0, 10), fitText(global::mOxyfontRegular, mod.mName, 384 - textX - likesWidth - 8), 1, selected ? Color(1.0f, 1.0f, 0.85f, alpha) : white);
			drawer.printText(global::mOxyfontSmall, Recti(392 - likesWidth, y + 4, 0, 10), likes, 1, Color(1.0f, 0.62f, 0.7f, alpha));

			std::string info = "by " + mod.mAuthor;
			if (!mod.mNote.empty())
				info = mod.mNote + "  -  " + info;
			else if (!mod.mCategory.empty())
				info += "  -  " + mod.mCategory;
			// Already there? Then whether GameBanana has a newer version than the one installed
			InstalledMod installed;
			std::string note = mod.mObsolete ? "outdated" : !mod.mHasFiles ? "no download here" : !mod.mSite.empty() ? std::string() : formatCount(mod.mViews) + " views";
			Color noteColor = mod.mObsolete || !mod.mHasFiles ? Color(1.0f, 0.6f, 0.4f, alpha) : gray;
			if (getInstalledMod(mod.mId, installed))
			{
				const bool update = (mod.mDateUpdated > installed.mModUpdated + 60);
				note = update ? "UPDATE!" : "INSTALLED";
				noteColor = update ? Color(1.0f, 0.85f, 0.2f, alpha) : Color(0.5f, 1.0f, 0.55f, alpha);
			}
			const int noteWidth = note.empty() ? 0 : global::mOxyfontSmall.getWidth(note);
			drawer.printText(global::mOxyfontSmall, Recti(textX, y + 19, 0, 10), fitText(global::mOxyfontSmall, info, std::min(384 - noteWidth, noteWidth == 0 ? 390 : 300) - textX), 1, gray);
			drawer.printText(global::mOxyfontSmall, Recti(392 - noteWidth, y + 19, 0, 10), note, 1, noteColor);
		}

		// Scroll indicator
		if ((int)mods.size() > VISIBLE_ROWS)
		{
			const float total = (float)mods.size();
			const float barHeight = (float)(VISIBLE_ROWS * ROW_HEIGHT) * (float)VISIBLE_ROWS / total;
			const float barY = (float)LIST_TOP + (float)(VISIBLE_ROWS * ROW_HEIGHT) * mScrollAnimated / total;
			drawer.drawRect(Rectf(397.0f, barY, 2.0f, barHeight), Color(1.0f, 0.82f, 0.2f, 0.6f * alpha));
		}
	}

	// Footer: page and controls
	drawer.drawRect(Rectf(6.0f, (float)FOOTER_Y - 3, 388.0f, 1.0f), Color(0.3f, 0.4f, 0.7f, alpha));
	const int pages = std::max(1, (mState.mTotalMods + mState.mPerPage - 1) / std::max(mState.mPerPage, 1));
	if (mState.mListLoad == Load::READY && mListing == Listing::RECOMMENDED)
		drawer.printText(global::mOxyfontSmall, Recti(8, FOOTER_Y, 0, 10), "Tried out on this port", 1, Color(0.5f, 1.0f, 0.55f, alpha));
	else if (mState.mListLoad == Load::READY && !mods.empty())
		drawer.printText(global::mOxyfontSmall, Recti(8, FOOTER_Y, 0, 10), "Page " + std::to_string(mPage) + " of " + std::to_string(pages) + "  (left / right)", 1, gray);
	drawer.printText(global::mOxyfontSmall, Recti(392, FOOTER_Y, 0, 10), "A: details   Y: search   B: back", 3, yellow);
}

void GameBananaBrowser::renderDetails(Drawer& drawer, float alpha)
{
	const Color white(1.0f, 1.0f, 1.0f, alpha);
	const Color gray(0.62f, 0.68f, 0.82f, alpha);
	const Color yellow(1.0f, 0.85f, 0.3f, alpha);
	const bool ready = (mState.mDetailsLoad == Load::READY && mState.mDetails.mId == mDetailsMod.mId);
	const ModDetails& details = mState.mDetails;

	// Top: picture, name, numbers
	const int pictures = ready ? (int)details.mImageUrls.size() : 0;
	const std::string pictureUrl = (pictures > 0) ? details.mImageUrls[std::min(mPictureIndex, pictures - 1)] : std::string();
	renderPicture(drawer, ready ? pictureUrl : mDetailsMod.mThumbnailUrl, 8, 8, 144, 81, alpha);
	if (pictures > 1)
	{
		// Which picture, and that L / R show the others
		const std::string counter = "L " + std::to_string(std::min(mPictureIndex, pictures - 1) + 1) + "/" + std::to_string(pictures) + " R";
		const int width = global::mOxyfontTiny.getWidth(counter) + 6;
		drawer.drawRect(Rectf((float)(152 - width), 79.0f, (float)width, 10.0f), Color(0.0f, 0.0f, 0.0f, 0.6f * alpha));
		drawer.printText(global::mOxyfontTiny, Recti(152 - width, 79, width, 10), counter, 5, Color(1.0f, 1.0f, 1.0f, alpha));
	}

	const std::string& name = ready ? details.mName : mDetailsMod.mName;
	std::vector<std::wstring> nameLines;
	global::mOxyfontRegular.wordWrapText(nameLines, 232, String(name));
	int y = 9;
	for (size_t i = 0; i < nameLines.size() && i < 2; ++i, y += 15)
		drawer.printText(global::mOxyfontRegular, Recti(160, y, 0, 10), WString(nameLines[i]), 1, white);
	drawer.printText(global::mOxyfontSmall, Recti(160, y + 2, 0, 10), fitText(global::mOxyfontSmall, "by " + (ready ? details.mAuthor : mDetailsMod.mAuthor), 232), 1, gray);
	y += 16;

	if (!ready)
	{
		if (mState.mDetailsLoad == Load::FAILED)
		{
			std::vector<std::wstring> lines;
			global::mOxyfontSmall.wordWrapText(lines, 376, String(mState.mDetailsError));
			for (size_t i = 0; i < lines.size() && i < 3; ++i)
				drawer.printText(global::mOxyfontSmall, Recti(12, 104 + (int)i * 13, 0, 10), WString(lines[i]), 1, gray);
			drawer.printText(global::mOxyfontSmall, Recti(392, FOOTER_Y, 0, 10), "A: try again   B: back", 3, yellow);
		}
		else
		{
			drawer.printText(global::mOxyfontRegular, Recti(0, 130, 400, 20), "Loading the details" + std::string((int)(mTime * 3.0f) % 4, '.'), 5, white);
			drawer.printText(global::mOxyfontSmall, Recti(392, FOOTER_Y, 0, 10), "B: back", 3, yellow);
		}
		return;
	}

	std::string line1 = details.mSite.empty() ? details.mCategory : (details.mSite.find("WIP") != std::string::npos) ? "work in progress" : "not on GameBanana";
	if (!details.mVersion.empty())
		line1 += (line1.empty() ? "" : "  -  ") + std::string("version ") + details.mVersion;
	drawer.printText(global::mOxyfontSmall, Recti(160, y, 0, 10), fitText(global::mOxyfontSmall, line1, 232), 1, gray);
	y += 13;
	drawer.printText(global::mOxyfontSmall, Recti(160, y, 0, 10), !details.mSite.empty() ? "from " + details.mSite :
					 formatCount(details.mLikes) + " likes   " + formatCount(details.mDownloads) + " downloads   " + formatCount(details.mViews) + " views", 1, Color(1.0f, 0.62f, 0.7f, alpha));
	y += 13;
	InstalledMod installed;
	const bool isInstalled = getInstalledMod(details.mId, installed);
	if (isInstalled && details.mDateUpdated > installed.mModUpdated + 60)
		drawer.printText(global::mOxyfontSmall, Recti(160, y, 0, 10), "Update available! (" + formatDate(details.mDateUpdated) + ")", 1, Color(1.0f, 0.85f, 0.2f, alpha));
	else if (isInstalled)
		drawer.printText(global::mOxyfontSmall, Recti(160, y, 0, 10), "Installed - updated " + formatDate(details.mDateUpdated), 1, Color(0.5f, 1.0f, 0.55f, alpha));
	else
		drawer.printText(global::mOxyfontSmall, Recti(160, y, 0, 10), "Updated " + formatDate(details.mDateUpdated), 1, gray);
	if (details.mObsolete)
		drawer.printText(global::mOxyfontSmall, Recti(392, y, 0, 10), "marked outdated", 3, Color(1.0f, 0.6f, 0.4f, alpha));
	else if (nullptr != getRecommendedNote(details.mId))
		drawer.printText(global::mOxyfontSmall, Recti(392, y, 0, 10), "recommended", 3, Color(0.5f, 1.0f, 0.55f, alpha));

	// Middle: the description, scrollable
	const int descTop = 95;
	const int descLines = 6;
	drawer.drawRect(Rectf(6.0f, (float)descTop - 3, 388.0f, 1.0f), Color(0.3f, 0.4f, 0.7f, alpha));
	for (int i = 0; i < descLines && mDescriptionScroll + i < (int)mDescriptionLines.size(); ++i)
		drawer.printText(global::mOxyfontSmall, Recti(12, descTop + i * 12, 0, 10), WString(mDescriptionLines[mDescriptionScroll + i]), 1, Color(0.86f, 0.9f, 1.0f, alpha));
	if ((int)mDescriptionLines.size() > descLines)
	{
		const float total = (float)mDescriptionLines.size();
		const float height = (float)(descLines * 12);
		drawer.drawRect(Rectf(396.0f, (float)descTop + height * (float)mDescriptionScroll / total, 2.0f, height * (float)descLines / total), Color(1.0f, 0.82f, 0.2f, 0.6f * alpha));
	}

	// Bottom: the file to install
	const int fileTop = descTop + descLines * 12 + 4;
	drawer.drawRect(Rectf(6.0f, (float)fileTop, 388.0f, 1.0f), Color(0.3f, 0.4f, 0.7f, alpha));
	if (details.mFiles.empty())
	{
		drawer.printText(global::mOxyfontSmall, Recti(12, fileTop + 6, 0, 10), "No downloads on GameBanana for this one (maybe it's hosted elsewhere).", 1, Color(1.0f, 0.6f, 0.4f, alpha));
		drawer.printText(global::mOxyfontSmall, Recti(392, FOOTER_Y, 0, 10), "Up / down: scroll   B: back", 3, yellow);
		return;
	}
	const FileInfo& file = details.mFiles[std::clamp(mSelectedFile, 0, (int)details.mFiles.size() - 1)];
	std::string fileLabel = (details.mFiles.size() > 1) ? "File " + std::to_string(mSelectedFile + 1) + " of " + std::to_string(details.mFiles.size()) + ": " : std::string("File: ");
	fileLabel += file.mName + "  (" + formatSize(file.mSize) + ((mSelectedFile == 0 && details.mFiles.size() > 1) ? ", newest" : "") +
				 ((isInstalled && installed.mFileId == file.mId) ? ", installed" : "") + ")";
	drawer.printText(global::mOxyfontSmall, Recti(12, fileTop + 5, 0, 10), fitText(global::mOxyfontSmall, fileLabel, 376), 1, white);

	const char* problem = getFileProblem(file);
	std::string status;
	Color statusColor = gray;
	if (nullptr != problem)
	{
		status = problem;
		statusColor = Color(1.0f, 0.6f, 0.4f, alpha);
	}
	else if (file.mFlagged)
	{
		status = mConfirmFlagged ? "GameBanana's file check didn't call this file clean. Press A again to install it anyway." : "Careful: GameBanana's file check didn't call this file clean.";
		statusColor = Color(1.0f, 0.6f, 0.4f, alpha);
	}
	else if (!file.mDescription.empty())
	{
		status = file.mDescription;
	}
	if (!status.empty())
	{
		std::vector<std::wstring> lines;
		global::mOxyfontSmall.wordWrapText(lines, 376, String(status));
		for (size_t i = 0; i < lines.size() && i < ((nullptr != problem || file.mFlagged) ? 2 : 1); ++i)
			drawer.printText(global::mOxyfontSmall, Recti(12, fileTop + 18 + (int)i * 11, 0, 10), WString(lines[i]), 1, statusColor);
	}

	const bool isInQueue = (nullptr != mState.findInQueue(file.mId));
	if (nullptr == problem && !isInQueue)
	{
		const bool hasPictures = n3ds::guests::hasPictures(details.mId);
		drawer.printText(global::mOxyfontSmall, Recti(392, FOOTER_Y - 15, 0, 10), hasPictures ? "In Eggspionage's crew!   Y: remove those pictures" : "Y: only the character's pictures, for Eggspionage", 3, Color(0.5f, 1.0f, 0.55f, alpha));
	}
	renderDownloadsButton(drawer, 6, FOOTER_Y - 2, 104, alpha);
	const n3ds::elsewhere::Mod* const known = n3ds::elsewhere::find(details.mId);
	std::string controls = isInQueue ? "A: downloads   " : (nullptr != known && known->mOnlyPictures) ? "" : (nullptr == problem) ? ((isInstalled && installed.mFileId == file.mId) ? "A: install again   " : isInstalled ? "A: update   " : "A: install   ") : "";
	if (details.mFiles.size() > 1)
		controls += isInQueue ? "< >: file   " : "Left / right: file   ";
	if (nullptr != getNextNeeded())
		controls += "X: needed mod   ";
	controls += "B: back";
	drawer.printText(global::mOxyfontSmall, Recti(392, FOOTER_Y, 0, 10), controls, 3, yellow);
}

void GameBananaBrowser::renderDownloadsButton(Drawer& drawer, int x, int y, int width, float alpha)
{
	// How far the downloads are, all of them together
	if (mState.mQueue.empty())
		return;
	const int pending = mState.getNumPending();
	const QueueItem* running = mState.getRunning();
	const float fraction = (pending == 0) ? 1.0f : (nullptr == running) ? 0.0f : getFraction(*running);
	const bool done = (pending == 0);
	const float flash = saturate(1.0f - mQueuedTime * 1.5f);
	drawer.drawRect(Rectf((float)x, (float)y, (float)width, 15.0f), Color(0.16f + 0.5f * flash, 0.2f + 0.45f * flash, 0.36f + 0.2f * flash, alpha));
	drawer.drawRect(Rectf((float)x, (float)y + 12.0f, (float)width * fraction, 3.0f), done ? Color(0.4f, 0.9f, 0.5f, alpha) : Color(1.0f, 0.8f, 0.2f, alpha));
	std::string text = "START: ";
	if (done)
		text += "downloads done";
	else if (nullptr != running && running->mStage == QueueItem::Stage::UNPACKING)
		text += std::to_string(pending) + ", unpacking";
	else
		text += std::to_string(pending) + ((pending == 1) ? " download, " : " downloads, ") + std::to_string((int)(fraction * 100.0f)) + "%";
	drawer.printText(global::mOxyfontTiny, Recti(x, y - 1, width, 14), text, 5, Color(1.0f, 1.0f, 1.0f, alpha));
}

void GameBananaBrowser::renderDownloads(Drawer& drawer, float alpha)
{
	const Color white(1.0f, 1.0f, 1.0f, alpha);
	const Color gray(0.62f, 0.68f, 0.82f, alpha);
	const Color yellow(1.0f, 0.85f, 0.3f, alpha);
	const Color green(0.5f, 1.0f, 0.55f, alpha);
	const Color red(1.0f, 0.6f, 0.5f, alpha);
	const std::vector<QueueItem>& queue = mState.mQueue;

	drawer.printText(global::mSonicFontB, Recti(8, 7, 0, 10), "DOWNLOADS", 1, yellow);
	const int pending = mState.getNumPending();
	const std::string summary = queue.empty() ? std::string() : (pending == 0) ? std::string("All done") : std::to_string(queue.size() - pending) + " of " + std::to_string(queue.size()) + " done";
	drawer.printText(global::mOxyfontSmall, Recti(392, 6, 0, 10), summary, 3, gray);
	drawer.drawRect(Rectf(6.0f, 24.0f, 388.0f, 1.0f), Color(0.3f, 0.4f, 0.7f, alpha));

	if (queue.empty())
	{
		drawer.printText(global::mOxyfontRegular, Recti(0, 84, 400, 20), "Nothing to download yet.", 5, white);
		drawer.printText(global::mOxyfontSmall, Recti(0, 108, 400, 14), "Pick a mod and press A, as many as you like. They come one after", 5, gray);
		drawer.printText(global::mOxyfontSmall, Recti(0, 121, 400, 14), "another, and you can go on browsing.", 5, gray);
	}

	for (int row = 0; row < VISIBLE_DOWNLOADS && mDownloadScroll + row < (int)queue.size(); ++row)
	{
		const int index = mDownloadScroll + row;
		const QueueItem& item = queue[index];
		const int y = LIST_TOP + row * DOWNLOAD_ROW_HEIGHT;
		if (index == mSelectedDownload)
		{
			drawer.drawRect(Rectf(4.0f, (float)y, 392.0f, (float)DOWNLOAD_ROW_HEIGHT - 2), Color(0.25f, 0.34f, 0.66f, 0.85f * alpha));
			drawer.drawRect(Rectf(4.0f, (float)y, 2.0f, (float)DOWNLOAD_ROW_HEIGHT - 2), Color(1.0f, 0.82f, 0.2f, alpha));
		}
		std::string status;
		Color color = gray;
		switch (item.mStage)
		{
			case QueueItem::Stage::WAITING:		status = "waiting (" + formatSize(item.mFile.mSize) + ")";  break;
			case QueueItem::Stage::DOWNLOADING:	status = formatSize(item.mBytes) + " of " + formatSize(item.mTotalBytes);  color = yellow;  break;
			case QueueItem::Stage::DOWNLOADED:	status = "downloaded";  color = yellow;  break;
			case QueueItem::Stage::UNPACKING:	status = (item.mFilesTotal == 0) ? std::string("checking the file") : "unpacking, " + std::to_string(item.mFilesDone) + " of " + std::to_string(item.mFilesTotal);  color = yellow;  break;
			case QueueItem::Stage::INSTALLED:	status = item.mOnlyPictures ? "pictures only" : "installed";  color = green;  break;
			case QueueItem::Stage::FAILED:		status = "didn't work";  color = red;  break;
		}
		const int statusWidth = global::mOxyfontSmall.getWidth(status);
		drawer.printText(global::mOxyfontRegular, Recti(12, y + 4, 0, 10), fitText(global::mOxyfontRegular, item.mName, 368 - statusWidth), 1, white);
		drawer.printText(global::mOxyfontSmall, Recti(390, y + 5, 0, 10), status, 3, color);
		if (item.isRunning())
			drawProgressBar(drawer, Recti(12, y + 22, 378, 5), getFraction(item), alpha);
		else
			drawer.drawRect(Rectf(12.0f, (float)y + 24.0f, 378.0f, 1.0f), Color(color.r, color.g, color.b, 0.35f * alpha));
	}
	if ((int)queue.size() > VISIBLE_DOWNLOADS)
	{
		const float height = (float)(VISIBLE_DOWNLOADS * DOWNLOAD_ROW_HEIGHT);
		drawer.drawRect(Rectf(397.0f, (float)LIST_TOP + height * (float)mDownloadScroll / (float)queue.size(), 2.0f, height * (float)VISIBLE_DOWNLOADS / (float)queue.size()), Color(1.0f, 0.82f, 0.2f, 0.6f * alpha));
	}

	// All about the selected one
	std::string controls;
	if (mSelectedDownload < (int)queue.size())
	{
		const QueueItem& item = queue[mSelectedDownload];
		int y = LIST_TOP + VISIBLE_DOWNLOADS * DOWNLOAD_ROW_HEIGHT + 4;
		drawer.drawRect(Rectf(6.0f, (float)y - 3, 388.0f, 1.0f), Color(0.3f, 0.4f, 0.7f, alpha));
		std::vector<std::pair<std::string, Color>> texts;
		if (item.mStage == QueueItem::Stage::INSTALLED)
			texts.emplace_back(item.mOnlyPictures ? item.mMessage : "It's on the SD card, and gets turned on when you leave the browser.", green);
		else if (item.mStage == QueueItem::Stage::FAILED)
			texts.emplace_back(item.mMessage, red);
		else if (item.mStage == QueueItem::Stage::UNPACKING)
			texts.emplace_back("Unpacking to the SD card. This one can't be stopped any more.", gray);
		else
			texts.emplace_back(item.mFile.mName, gray);
		for (const std::string& warning : item.mWarnings)
			texts.emplace_back(warning, Color(1.0f, 0.85f, 0.45f, alpha));
		for (const auto& pair : texts)
		{
			std::vector<std::wstring> lines;
			global::mOxyfontSmall.wordWrapText(lines, 376, String(pair.first));
			for (size_t i = 0; i < lines.size() && y < FOOTER_Y - 12; ++i, y += 12)
				drawer.printText(global::mOxyfontSmall, Recti(12, y, 0, 10), WString(lines[i]), 1, pair.second);
		}
		if (item.mStage == QueueItem::Stage::FAILED)
			controls += "A: try again   ";
		if (item.mStage != QueueItem::Stage::UNPACKING)
			controls += item.isDone() ? "X: remove from the list   " : "X: cancel   ";
	}
	drawer.drawRect(Rectf(6.0f, (float)FOOTER_Y - 3, 388.0f, 1.0f), Color(0.3f, 0.4f, 0.7f, alpha));
	drawer.printText(global::mOxyfontSmall, Recti(392, FOOTER_Y, 0, 10), controls + "B: back", 3, yellow);
}

void GameBananaBrowser::renderLeaving(Drawer& drawer, float alpha)
{
	drawer.drawRect(Rectf(0.0f, 0.0f, 400.0f, (float)SCREEN_HEIGHT), Color(0.0f, 0.0f, 0.0f, 0.55f * alpha));
	const Recti box(50, 66, 300, 88);
	drawPanelFrame(drawer, box, alpha);
	const QueueItem* running = mState.getRunning();
	drawer.printText(global::mOxyfontRegular, Recti(box.x, box.y + 14, box.width, 10), "Just a moment!", 5, Color(1.0f, 1.0f, 1.0f, alpha));
	drawer.printText(global::mOxyfontSmall, Recti(box.x, box.y + 36, box.width, 10), "This mod still gets unpacked to the SD card:", 5, Color(0.7f, 0.76f, 0.9f, alpha));
	if (nullptr != running)
	{
		drawer.printText(global::mOxyfontSmall, Recti(box.x, box.y + 50, box.width, 10), fitText(global::mOxyfontSmall, running->mName, box.width - 24), 5, Color(1.0f, 0.85f, 0.3f, alpha));
		drawProgressBar(drawer, Recti(box.x + 20, box.y + 68, box.width - 40, 5), getFraction(*running), alpha);
	}
}

#endif
