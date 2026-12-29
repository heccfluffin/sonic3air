/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: browsing and installing mods from GameBanana (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSGameBanana.h"
#include "oxygen/platform/3ds/N3DSInternet.h"
#include "oxygen/platform/3ds/N3DSHttp.h"
#include "oxygen/platform/3ds/N3DSGuests.h"
#include "oxygen/platform/3ds/N3DSModsElsewhere.h"
#include "oxygen/platform/3ds/N3DSModServer.h"

#include <3ds.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <dirent.h>
#include <map>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>
#include <turbojpeg.h>

#if defined(N3DS_HOST_TEST)
	#include <json/json.h>
#endif


namespace n3ds
{
	namespace gamebanana
	{
		namespace
		{
			const uint32_t GAME_ID = 6878;						// "Sonic 3 A.I.R." on GameBanana
			const int PER_PAGE = 15;							// What the search gives, so all listings page the same way
			const uint64_t MAX_DOWNLOAD_SIZE = 400ull * 1024 * 1024;

			std::string gBaseUrl = "https://gamebanana.com";
			std::string gModsDirectory;
			std::string gWorkDirectory;

			struct ListRequest
			{
				Listing mListing = Listing::POPULAR;
				std::string mSearch;
				int mPage = 1;
			};

			struct ThumbnailRequest
			{
				std::string mUrl;
				int mMaxWidth = 100;
			};

			struct Shared
			{
				LightLock mLock;
				LightEvent mWake;
				LightEvent mWakeQueue;
				State mState;

				bool mHasListRequest = false;
				ListRequest mListRequest;
				uint32_t mDetailsRequest = 0;
				std::deque<ThumbnailRequest> mThumbnailRequests;
				std::deque<Thumbnail> mThumbnails;
				uint32_t mLastNumber = 0;
				std::deque<std::string> mInstalled;
				std::map<uint32_t, InstalledMod> mInstalledMods;		// By GameBanana mod ID
			};
			Shared gShared;
			bool gSharedReady = false;
			http::Progress gDownloadProgress;
			http::Progress gBrowseProgress;

			volatile bool gStopRequested = false;
			volatile bool gThreadRunning = false;
			volatile bool gQueueThreadRunning = false;
			volatile bool gPaused = false;
			volatile bool gBusy = false;
			volatile bool gQueueBusy = false;
			volatile bool gScanNeeded = false;
			volatile bool gBrowsing = false;		// The browser is open
			volatile bool gDownloading = false;

			struct Locked
			{
				Locked()  { LightLock_Lock(&gShared.mLock); }
				~Locked() { LightLock_Unlock(&gShared.mLock); }
			};

			void initShared()
			{
				if (!gSharedReady)
				{
					LightLock_Init(&gShared.mLock);
					LightEvent_Init(&gShared.mWake, RESET_ONESHOT);
					LightEvent_Init(&gShared.mWakeQueue, RESET_ONESHOT);
					gSharedReady = true;
				}
			}

			bool endsWithLower(const std::string& text, const char* suffix)
			{
				const size_t length = strlen(suffix);
				if (text.length() < length)
					return false;
				for (size_t i = 0; i < length; ++i)
				{
					if (tolower((unsigned char)text[text.length() - length + i]) != suffix[i])
						return false;
				}
				return true;
			}

			// --- JSON helpers ---

			// Mods that ran in long tests with this port, and that it was made faster for. Only their numbers on GameBanana: everything
			// else comes from there, and the mods stay as their authors made them
			struct Recommended
			{
				uint32_t mModId;
				const char* mNote;
			};
			const Recommended RECOMMENDED_MODS[] =
			{
				{ 650382, "Amy, Mighty and Ray" },
				{ 500302, "Amy" },
				{ 690867, "Metal Sonic" },
				{ 592613, "Eggman" },
				{ 594614, "Rouge" },
				{ 649183, "Cream" },
				{ 646931, "Fang" },
				{ 667056, "Mecha Sonic" },
				{ 401677, "Shadow" },
				{ 580185, "needed for the two below" },
				{ 596251, "Blaze, with the framework" },
				{ 532047, "get the \"SCF port\" file" },
				{ 567177, "Tangle, for Eggspionage (Y)" },
				{ 567739, "Whisper, for Eggspionage (Y)" },
				{ 569060, "Lanolin, for Eggspionage (Y)" },
				{ 356612, "Marine, for Eggspionage (Y)" }
			};

			bool parseJson(const std::string& text, Json::Value& outRoot, std::string& outError, bool isList = false)
			{
				Json::CharReaderBuilder builder;
				std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
				std::string errors;
				if (!reader->parse(text.data(), text.data() + text.size(), &outRoot, &errors) || !(outRoot.isObject() || (isList && outRoot.isArray())))
				{
					outError = "GameBanana sent something unexpected (not the usual answer).";
					return false;
				}
				if (outRoot.isArray())
					return true;
				if (outRoot.isMember("_sErrorCode") || outRoot.isMember("_sErrorMessage"))
				{
					outError = "GameBanana says: " + toDisplayText(outRoot.get("_sErrorMessage", outRoot.get("_sErrorCode", "error")).asString());
					return false;
				}
				return true;
			}

			std::string getString(const Json::Value& value, const char* key)
			{
				const Json::Value& member = value[key];
				return member.isString() ? member.asString() : std::string();
			}

			int64_t getNumber(const Json::Value& value, const char* key)
			{
				const Json::Value& member = value[key];
				if (member.isIntegral())
					return member.asInt64();
				if (member.isDouble())
					return (int64_t)member.asDouble();
				if (member.isString())
					return strtoll(member.asCString(), nullptr, 10);
				return 0;
			}

			// A preview picture's address in the wanted size ("_sFile100", "_sFile220" or "_sFile530")
			std::string getImageUrl(const Json::Value& image, const char* sizeKey)
			{
				const std::string base = getString(image, "_sBaseUrl");
				std::string file = getString(image, sizeKey);
				if (file.empty())
					file = getString(image, "_sFile");
				return (base.empty() || file.empty()) ? std::string() : base + "/" + file;
			}

			// --- The thread ---

			void setListState(Load load, const std::string& error, const ListRequest& request, std::vector<ModSummary>* mods, int total)
			{
				Locked lock;
				if (gShared.mHasListRequest)
					return;		// A newer request is waiting already, this one is outdated
				State& state = gShared.mState;
				state.mListLoad = load;
				state.mListError = error;
				state.mListing = request.mListing;
				state.mSearch = request.mSearch;
				state.mPage = request.mPage;
				if (nullptr != mods)
				{
					state.mMods.swap(*mods);
					state.mTotalMods = total;
				}
			}

			void doList(const ListRequest& request)
			{
				std::string body;
				const http::Result result = http::get(getListUrl(request.mListing, request.mSearch, request.mPage), body, &gBrowseProgress);
				std::vector<ModSummary> mods;
				int total = 0;
				std::string error = result.mError;
				bool parsed = false;
				if (result.mSuccess && request.mListing == Listing::RECOMMENDED)
				{
					parsed = parseRecommended(body, mods, error);
					if (parsed)
					{
						for (ModSummary& mod : elsewhere::getList())
							mods.push_back(std::move(mod));
					}
					total = (int)mods.size();
				}
				else if (result.mSuccess)
				{
					parsed = parseModList(body, mods, total, error);
					if (parsed && request.mListing == Listing::SEARCH && request.mPage <= 1)
					{
						const std::vector<ModSummary> found = elsewhere::search(request.mSearch);
						mods.insert(mods.begin(), found.begin(), found.end());
						total = std::max(total, (int)mods.size());
					}
				}
				if (parsed)
					setListState(Load::READY, "", request, &mods, total);
				else
					setListState(Load::FAILED, error, request, nullptr, 0);
			}

			void doDetails(uint32_t modId)
			{
				ModDetails details;
				std::string error;
				bool success = true;
				if (const elsewhere::Mod* mod = elsewhere::find(modId))
				{
					details = elsewhere::getDetails(*mod);		// Known already
				}
				else
				{
					std::string body;
					const http::Result result = http::get(getDetailsUrl(modId), body, &gBrowseProgress);
					error = result.mError;
					success = result.mSuccess && parseModDetails(body, details, error);
				}
				Locked lock;
				if (gShared.mDetailsRequest != 0)
					return;		// Outdated
				if (success)
				{
					details.mId = modId;
					const elsewhere::Mod* needed = elsewhere::find(elsewhere::findNeededBy(modId));
					if (nullptr != needed && details.mRequirements.empty())
					{
						Requirement requirement;
						requirement.mName = needed->mName;
						requirement.mModId = needed->mId;
						details.mRequirements.push_back(requirement);
					}
					gShared.mState.mDetails = details;
					gShared.mState.mDetailsLoad = Load::READY;
				}
				else
				{
					gShared.mState.mDetailsError = error;
					gShared.mState.mDetailsLoad = Load::FAILED;
				}
			}

			void doThumbnail(const ThumbnailRequest& request)
			{
				Thumbnail thumbnail;
				thumbnail.mUrl = request.mUrl;
				std::string body;
				const http::Result result = http::get(request.mUrl, body, &gBrowseProgress, 2 * 1024 * 1024);
				if (!result.mSuccess || !decodeJpeg(body, request.mMaxWidth, thumbnail))
					thumbnail.mFailed = true;
				thumbnail.mUrl = request.mUrl;
				Locked lock;
				gShared.mThumbnails.push_back(std::move(thumbnail));
			}

			QueueItem* findItem(uint32_t number)		// With the lock
			{
				for (QueueItem& item : gShared.mState.mQueue)
				{
					if (item.mNumber == number)
						return &item;
				}
				return nullptr;
			}

			void setInstallProgress(int done, int total)
			{
				Locked lock;
				for (QueueItem& item : gShared.mState.mQueue)
				{
					if (item.mStage != QueueItem::Stage::UNPACKING)
						continue;
					item.mFilesDone = done;
					item.mFilesTotal = total;
				}
			}

			const char* const INSTALLED_NOTE = "3ds_gamebanana.txt";

			// Which mods in the mods folder came from GameBanana (a note in each of their folders)
			std::string readModId(const std::string& modFolderPath)
			{
				std::string json;
				if (FILE* file = fopen((modFolderPath + "/mod.json").c_str(), "rb"))
				{
					// It's at the beginning, with the name and the author
					json.resize(4096);
					json.resize(fread(&json[0], 1, json.size(), file));
					fclose(file);
				}
				return elsewhere::readUniqueId(json);
			}

			void scanInstalledMods()
			{
				std::map<uint32_t, InstalledMod> found;
				if (DIR* dir = opendir(gModsDirectory.substr(0, gModsDirectory.size() - 1).c_str()))
				{
					std::vector<std::string> folders;
					while (const dirent* entry = readdir(dir))
					{
						if (entry->d_name[0] != '.')
							folders.emplace_back(entry->d_name);
					}
					closedir(dir);
					for (const std::string& folder : folders)
					{
						InstalledMod mod;
						if (readInstalledNote(gModsDirectory + folder, mod))
						{
							mod.mFolder = folder;
							found[mod.mModId] = mod;
						}
						else if (const elsewhere::Mod* known = elsewhere::findByUniqueId(readModId(gModsDirectory + folder)))
						{
							// Without the browser, like over Wi-Fi. Those have no newer versions
							mod.mModId = known->mId;
							mod.mModUpdated = known->mDate;
							mod.mFolder = folder;
							if (found.count(mod.mModId) == 0)
								found[mod.mModId] = mod;
						}
					}
				}
				Locked lock;
				gShared.mInstalledMods.swap(found);
			}

			void finishInstall(uint32_t number, bool success, const std::string& message, const std::vector<std::string>& warnings, const std::vector<std::string>& folders)
			{
				RMX_LOG_INFO("GameBanana: " << message);
				Locked lock;
				if (QueueItem* item = findItem(number))		// Not if the player took it out
				{
					item->mStage = success ? QueueItem::Stage::INSTALLED : QueueItem::Stage::FAILED;
					item->mMessage = message;
					item->mWarnings = warnings;
				}
				if (success)
					gShared.mInstalled.insert(gShared.mInstalled.end(), folders.begin(), folders.end());
			}

			void takePictures(const QueueItem& item, const std::string& zipPath, const std::string& onlyFolder)
			{
				const std::string directory = gWorkDirectory + "gamebanana_pictures/";
				const modserver::InstallResult unpacked = modserver::unpackPictures(zipPath, item.mFile.mName, directory, &setInstallProgress, onlyFolder);
				if (!unpacked.mSuccess)
				{
					finishInstall(item.mNumber, false, unpacked.mMessage, {}, {});
					return;
				}
				int found = 0;
				std::vector<std::string> stored;
				std::string problem;
				try
				{
					for (const std::string& folder : unpacked.mFolders)
						found += guests::takePictures(folder, getPicturesDirectory(), item.mModId, item.mAuthor, &stored);
				}
				catch (const std::bad_alloc&)
				{
					problem = "There isn't enough memory for these pictures right now. With fewer mods turned on, there is.";
				}
				modserver::removeUnpacked(directory);
				if (!stored.empty())
				{
					std::string names;
					for (const std::string& name : stored)
						names += (names.empty() ? "" : ", ") + name;
					finishInstall(item.mNumber, true, names + (stored.size() == 1 ? " is" : " are") + " in Eggspionage's crew now! Only the pictures are on the SD card, not the mod" + (item.mAuthor.empty() ? "." : ", made by " + item.mAuthor + "."), {}, {});
				}
				else
					finishInstall(item.mNumber, false, !problem.empty() ? problem : (found > 0) ? "Somebody with that name is in the crew already." : "There's no character in this mod with pictures for Eggspionage.", {}, {});
			}

			std::string getDownloadPath(uint32_t number)
			{
				return gWorkDirectory + "gamebanana_download_" + std::to_string(number) + ".bin";		// .zip, .rar or .7z: told by its first bytes
			}

			// Those of the last time, if the game was closed before they were unpacked
			void removeOldDownloads()
			{
				std::vector<std::string> names;
				if (DIR* dir = opendir(gWorkDirectory.substr(0, gWorkDirectory.size() - 1).c_str()))
				{
					while (const dirent* entry = readdir(dir))
					{
						const std::string name = entry->d_name;
						if (name.compare(0, 19, "gamebanana_download") == 0 && endsWithLower(name, ".bin"))
							names.push_back(name);
					}
					closedir(dir);
				}
				for (const std::string& name : names)
					unlink((gWorkDirectory + name).c_str());
			}

			bool isOffline()
			{
			#if defined(N3DS_HOST_TEST) || defined(N3DS_GAMEBANANA_TEST_URL)
				return false;
			#else
				return !internet::isConnected();
			#endif
			}

			void doDownload(const QueueItem& item)
			{
				const FileInfo& file = item.mFile;
				if (const char* problem = getFileProblem(file))
				{
					finishInstall(item.mNumber, false, problem, {}, {});
					return;
				}

				RMX_LOG_INFO("GameBanana: downloading " << file.mName << " (" << file.mSize << " bytes) for \"" << item.mName << "\"");
				const std::string zipPath = getDownloadPath(item.mNumber);
				mkdir(gWorkDirectory.substr(0, gWorkDirectory.size() - 1).c_str(), 0777);
				const elsewhere::Mod* const other = elsewhere::find(item.mModId);
				std::string url = file.mUrl;
				http::Result result;
				result.mSuccess = true;
				if (nullptr != other && nullptr != other->mPageUrl)
				{
					// The page first: the address behind its button is another one each time
					std::string page;
					result = http::get(url, page, &gDownloadProgress, 2 * 1024 * 1024);
					url = result.mSuccess ? elsewhere::findDownloadLink(page) : std::string();
					if (url.empty() && (result.mSuccess || result.mStatusCode != 0) && !gPaused && !gStopRequested)
					{
						finishInstall(item.mNumber, false, std::string("The link on ") + other->mSite + " seems to have stopped working, so this mod can't be downloaded here right now.", {}, {});
						return;
					}
					gDownloadProgress.mBytes = 0;
					gDownloadProgress.mTotalBytes = file.mSize;
				}
				if (result.mSuccess)
					result = http::download(url, zipPath, &gDownloadProgress);
				if (!result.mSuccess && !gStopRequested && (gPaused || isOffline()))
				{
					// Again when it's back
					Locked lock;
					if (QueueItem* current = findItem(item.mNumber))
						current->mStage = QueueItem::Stage::WAITING;
					return;
				}
				if (!result.mSuccess)
				{
					finishInstall(item.mNumber, false, (result.mError == "Cancelled.") ? "Download cancelled." : "The download failed: " + result.mError, {}, {});
					return;
				}

				{
					Locked lock;
					QueueItem* current = findItem(item.mNumber);
					if (nullptr == current)
					{
						unlink(zipPath.c_str());		// Taken out in the last moment
						return;
					}
					current->mStage = QueueItem::Stage::DOWNLOADED;
				}
			}

			void doUnpack(const QueueItem& item)
			{
				const FileInfo& file = item.mFile;
				const std::string zipPath = getDownloadPath(item.mNumber);
				const elsewhere::Mod* const other = elsewhere::find(item.mModId);
				if (nullptr != other)
				{
					const std::string problem = elsewhere::checkFile(*other, zipPath);
					if (!problem.empty())
					{
						unlink(zipPath.c_str());
						finishInstall(item.mNumber, false, problem, {}, {});
						return;
					}
				}
				if (item.mOnlyPictures)
				{
					takePictures(item, zipPath, (nullptr != other && nullptr != other->mOnlyFolder) ? other->mOnlyFolder : "");
					unlink(zipPath.c_str());
					return;
				}
				const modserver::InstallResult installed = modserver::installZip(zipPath, file.mName, gModsDirectory, gWorkDirectory + "gamebanana_install/", &setInstallProgress,
																				 (nullptr != other && nullptr != other->mOnlyFolder) ? other->mOnlyFolder : "");
				unlink(zipPath.c_str());
				if (installed.mSuccess && item.mModId != 0)
				{
					// Noted in its folder, for "installed" and "update available" in the browser
					InstalledMod note;
					note.mModId = item.mModId;
					note.mFileId = file.mId;
					note.mModUpdated = item.mModUpdated;
					for (const std::string& folder : installed.mFolders)
					{
						note.mFolder = folder;
						writeInstalledNote(gModsDirectory + folder, note);
						Locked lock;
						for (auto it = gShared.mInstalledMods.begin(); it != gShared.mInstalledMods.end(); )
							it = (it->second.mFolder == note.mFolder) ? gShared.mInstalledMods.erase(it) : std::next(it);		// Replaced
						gShared.mInstalledMods[item.mModId] = note;
					}
				}
				finishInstall(item.mNumber, installed.mSuccess, installed.mMessage, installed.mWarnings, installed.mTurnOnAll ? installed.mFolders : std::vector<std::string>(1, installed.mFolder));
			}

			// The downloads have a thread of their own, so the player can go on browsing, or do something else
			void queueThreadFunc(void*)
			{
				bool wasOffline = false;
				while (true)
				{
					const bool canDownload = !gPaused && !(wasOffline && isOffline());
					QueueItem next;
					{
						Locked lock;
						if (gStopRequested || (!gBrowsing && gShared.mState.getNumPending() == 0))
						{
							gQueueThreadRunning = false;		// Decided while locked, so whoever needs it again knows
							break;
						}
						// What's there gets unpacked first
						for (const QueueItem::Stage stage : { QueueItem::Stage::DOWNLOADED, QueueItem::Stage::WAITING })
						{
							if (next.mNumber != 0 || !((stage == QueueItem::Stage::DOWNLOADED) ? gBrowsing : canDownload))
								continue;
							for (QueueItem& item : gShared.mState.mQueue)
							{
								if (item.mStage != stage)
									continue;
								next = item;
								gQueueBusy = true;
								if (stage == QueueItem::Stage::DOWNLOADED)
								{
									item.mStage = QueueItem::Stage::UNPACKING;
									break;
								}
								gDownloading = true;
								item.mStage = QueueItem::Stage::DOWNLOADING;
								gDownloadProgress.mBytes = 0;
								gDownloadProgress.mTotalBytes = item.mFile.mSize;
								gDownloadProgress.mCancel = (bool)gStopRequested || (bool)gPaused;
								break;
							}
						}
					}
					if (next.mNumber != 0)
					{
						if (next.mStage == QueueItem::Stage::DOWNLOADED)
						{
							doUnpack(next);
						}
						else
						{
							doDownload(next);
							wasOffline = isOffline();
						}
					}
					else
					{
						http::closeConnections();
						gDownloading = false;
						gQueueBusy = false;
						LightEvent_WaitTimeout(&gShared.mWakeQueue, (wasOffline ? 1000 : 250) * 1000 * 1000LL);
					}
				}
				http::closeConnections();
				gDownloading = false;
				gQueueBusy = false;
			}

			bool startThread(ThreadFunc function)
			{
				s32 mainPriority = 0x30;
				svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
				const s32 priority = std::min<s32>(mainPriority + 2, 0x3f);		// Below the workers that decode the music: threads with the same priority don't share a core, so it would stop meanwhile
				// The New 3DS's extra core if possible (TLS handshakes and JPEG decoding need some computing), else the system core
				for (const int core : { 2, 1, -2 })
				{
					if (nullptr != threadCreate(function, nullptr, 0x10000, priority, core, true))
						return true;
				}
				RMX_LOG_INFO("GameBanana: couldn't start a thread");
				return false;
			}

			void threadFunc(void*)
			{
				while (true)
				{
					if (gScanNeeded)
					{
						gScanNeeded = false;
						scanInstalledMods();
					}
					{
						Locked lock;
						if (gStopRequested || !gBrowsing)
						{
							gBusy = true;
							gThreadRunning = false;
							break;
						}
					}
					// Most important first: details, then the list, then pictures
					uint32_t detailsId = 0;
					bool hasList = false;
					ListRequest listRequest;
					bool hasThumbnail = false;
					ThumbnailRequest thumbnailRequest;
					gBusy = true;
					if (gPaused)
					{
						http::closeConnections();
					}
					else
					{
						Locked lock;
						if (gShared.mDetailsRequest != 0)
						{
							detailsId = gShared.mDetailsRequest;
							gShared.mDetailsRequest = 0;
						}
						else if (gShared.mHasListRequest)
						{
							hasList = true;
							listRequest = gShared.mListRequest;
							gShared.mHasListRequest = false;
						}
						else if (!gShared.mThumbnailRequests.empty())
						{
							hasThumbnail = true;
							thumbnailRequest = gShared.mThumbnailRequests.front();
							gShared.mThumbnailRequests.pop_front();
						}
					}

					if (detailsId != 0)
						doDetails(detailsId);
					else if (hasList)
						doList(listRequest);
					else if (hasThumbnail)
						doThumbnail(thumbnailRequest);
					else
					{
						gBusy = false;
						LightEvent_WaitTimeout(&gShared.mWake, 250 * 1000 * 1000LL);
					}
				}
				http::closeConnections();
				gBusy = false;
			}

			void wake()
			{
				LightEvent_Signal(&gShared.mWake);
			}

			// One character (code point) as something the game's fonts can show
			void appendDisplayChar(std::string& out, uint32_t c)
			{
				if (c == '\t')
				{
					out += ' ';
				}
				else if (c == '\n' || (c >= 0x20 && c < 0x7f))
				{
					out += (char)c;
				}
				else if (c >= 0xc0 && c <= 0xff)
				{
					// Latin-1 letters without their accents
					static const char* const LATIN = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
					out += LATIN[c - 0xc0];
				}
				else
				{
					switch (c)
					{
						case 0xa0:  out += ' ';  break;
						case 0xa9:  out += "(c)";  break;
						case 0xae:  out += "(R)";  break;
						case 0xb0:  out += " deg";  break;
						case 0x2018: case 0x2019: case 0x201a: case 0x2032:  out += '\'';  break;
						case 0x201c: case 0x201d: case 0x201e: case 0x2033:  out += '"';  break;
						case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: case 0x2015: case 0x2212:  out += '-';  break;
						case 0x2022: case 0x25cf: case 0x25aa:  out += '*';  break;
						case 0x2026:  out += "...";  break;
						case 0x2122:  out += "(TM)";  break;
						case 0x2190:  out += "<-";  break;
						case 0x2192:  out += "->";  break;
						default:  break;		// Emoji, other scripts: left out
					}
				}
			}
		}

		void start(const std::string& modsDirectory, const std::string& workDirectory)
		{
			initShared();
			if (gBrowsing)
				return;
			gModsDirectory = modsDirectory;
			gWorkDirectory = workDirectory;
			if (!gQueueThreadRunning && getNumPending() == 0)
				removeOldDownloads();
			bool needsThread = false;
			bool needsQueueThread = false;
			{
				Locked lock;
				State state;
				state.mQueue.swap(gShared.mState.mQueue);		// Those go on
				if (gStopRequested || std::none_of(state.mQueue.begin(), state.mQueue.end(), [](const QueueItem& item) { return !item.isDone(); }))
					state.mQueue.clear();
				gShared.mState = state;
				gShared.mHasListRequest = false;
				gShared.mDetailsRequest = 0;
				gShared.mThumbnailRequests.clear();
				gShared.mThumbnails.clear();
				gStopRequested = false;
				gPaused = false;
				gBrowsing = true;
				gScanNeeded = true;
				gBrowseProgress.mCancel = false;
				needsThread = !gThreadRunning;
				needsQueueThread = !gQueueThreadRunning;
				gThreadRunning = true;
				gQueueThreadRunning = true;
			}
			if (needsThread && !startThread(&threadFunc))
				gThreadRunning = false;
			if (needsQueueThread && !startThread(&queueThreadFunc))
				gQueueThreadRunning = false;
			LightEvent_Signal(&gShared.mWakeQueue);
		}

		void leave()
		{
			if (!gSharedReady)
				return;
			{
				Locked lock;
				gBrowsing = false;
				gShared.mHasListRequest = false;
				gShared.mDetailsRequest = 0;
				gShared.mThumbnailRequests.clear();
			}
			gBrowseProgress.mCancel = true;
			wake();
			LightEvent_Signal(&gShared.mWakeQueue);
		}

		bool isUsingNetwork()
		{
			return gThreadRunning || gBusy || gDownloading;
		}

		int getNumPending()
		{
			if (!gSharedReady)
				return 0;
			Locked lock;
			return gShared.mState.getNumPending();
		}

		int getNumDownloaded()
		{
			if (!gSharedReady)
				return 0;
			Locked lock;
			const std::vector<QueueItem>& queue = gShared.mState.mQueue;
			return (int)std::count_if(queue.begin(), queue.end(), [](const QueueItem& item) { return item.mStage == QueueItem::Stage::DOWNLOADED; });
		}

		bool updateBackground(bool isWirelessNeeded)
		{
			static bool wasLoading = false;
			if (!gSharedReady || gBrowsing)
			{
				wasLoading = false;
				return false;
			}
			const int numLoading = getNumPending() - getNumDownloaded();
			if (isWirelessNeeded && !gPaused && numLoading > 0)
			{
				gPaused = true;					// Doesn't wait for it, see "isUsingNetwork"
				gDownloadProgress.mCancel = true;
			}
			else if (!isWirelessNeeded && gPaused)
			{
				gPaused = false;
				LightEvent_Signal(&gShared.mWakeQueue);
			}
			const bool isReady = (wasLoading && numLoading == 0 && getNumDownloaded() > 0);
			wasLoading = (numLoading > 0);
			return isReady;
		}

		void finishUnpacking()
		{
			if (!gQueueThreadRunning)
				return;
			gStopRequested = true;
			gDownloadProgress.mCancel = true;
			LightEvent_Signal(&gShared.mWakeQueue);
			for (int k = 0; k < 12000 && gQueueThreadRunning; ++k)		// Up to a minute, for a really big mod
			{
				bool unpacking = false;
				{
					Locked lock;
					const QueueItem* running = gShared.mState.getRunning();
					unpacking = (nullptr != running && running->mStage == QueueItem::Stage::UNPACKING);
				}
				if (!unpacking && k >= 200)		// A second for the download to notice
					break;
				svcSleepThread(5 * 1000 * 1000);
			}
		}

		void stop()
		{
			if (!gThreadRunning && !gQueueThreadRunning)
				return;
			finishUnpacking();
			gStopRequested = true;
			gBrowseProgress.mCancel = true;
			wake();
			for (int k = 0; k < 1000 && (gThreadRunning || gQueueThreadRunning || gBusy || gQueueBusy); ++k)		// Up to 5 seconds for a request to finish
				svcSleepThread(5 * 1000 * 1000);
			gBrowsing = false;
		}

		State getState()
		{
			if (!gSharedReady)
				return State();
			Locked lock;
			State state = gShared.mState;
			for (QueueItem& item : state.mQueue)
			{
				if (item.mStage != QueueItem::Stage::DOWNLOADING)
					continue;
				item.mBytes = gDownloadProgress.mBytes;
				const uint64_t total = gDownloadProgress.mTotalBytes;
				if (total > 0)
					item.mTotalBytes = total;
			}
			return state;
		}

		int State::getNumPending() const
		{
			return (int)std::count_if(mQueue.begin(), mQueue.end(), [](const QueueItem& item) { return !item.isDone(); });
		}

		const QueueItem* State::getRunning() const
		{
			for (const QueueItem& item : mQueue)
			{
				if (item.isRunning())
					return &item;
			}
			return nullptr;
		}

		const QueueItem* State::findInQueue(uint32_t fileId) const
		{
			for (const QueueItem& item : mQueue)
			{
				if (item.mFile.mId == fileId && !item.isDone())
					return &item;
			}
			return nullptr;
		}

		void requestList(Listing listing, const std::string& search, int page)
		{
			initShared();
			{
				Locked lock;
				gShared.mListRequest.mListing = listing;
				gShared.mListRequest.mSearch = search;
				gShared.mListRequest.mPage = std::max(page, 1);
				gShared.mHasListRequest = true;
				State& state = gShared.mState;
				state.mListLoad = Load::LOADING;
				state.mListing = listing;
				state.mSearch = search;
				state.mPage = std::max(page, 1);
				state.mPerPage = PER_PAGE;
				gShared.mThumbnailRequests.clear();		// The old page's pictures aren't needed any more
			}
			wake();
		}

		void requestDetails(uint32_t modId)
		{
			initShared();
			{
				Locked lock;
				gShared.mDetailsRequest = modId;
				gShared.mState.mDetailsLoad = Load::LOADING;
				gShared.mState.mDetails = ModDetails();
				gShared.mState.mDetails.mId = modId;
			}
			wake();
		}

		void requestThumbnail(const std::string& url, int maxWidth)
		{
			if (url.empty())
				return;
			initShared();
			{
				Locked lock;
				for (const ThumbnailRequest& request : gShared.mThumbnailRequests)
				{
					if (request.mUrl == url)
						return;
				}
				ThumbnailRequest request;
				request.mUrl = url;
				request.mMaxWidth = maxWidth;
				gShared.mThumbnailRequests.push_back(request);
			}
			wake();
		}

		void setPaused(bool paused)
		{
			gPaused = paused;
			if (!paused)
				return;
			gDownloadProgress.mCancel = true;
			for (int k = 0; k < 1000 && (gBusy || gDownloading); ++k)		// Up to 5 seconds
				svcSleepThread(5 * 1000 * 1000);
		}

		void clearThumbnailRequests()
		{
			if (!gSharedReady)
				return;
			Locked lock;
			gShared.mThumbnailRequests.clear();
		}

		bool takeThumbnail(Thumbnail& outThumbnail)
		{
			if (!gSharedReady)
				return false;
			Locked lock;
			if (gShared.mThumbnails.empty())
				return false;
			outThumbnail = std::move(gShared.mThumbnails.front());
			gShared.mThumbnails.pop_front();
			return true;
		}

		std::string getPicturesDirectory()	{ return gWorkDirectory + "guests/"; }

		uint32_t requestInstall(const FileInfo& file, const std::string& modName, uint32_t modId, int64_t modUpdated, bool onlyPictures, const std::string& author)
		{
			initShared();
			uint32_t number = 0;
			{
				Locked lock;
				std::vector<QueueItem>& queue = gShared.mState.mQueue;
				if (file.mId != 0 && nullptr != gShared.mState.findInQueue(file.mId))
					return 0;
				if (queue.size() >= MAX_QUEUE)
				{
					// The oldest one that's done makes room
					const auto it = std::find_if(queue.begin(), queue.end(), [](const QueueItem& item) { return item.isDone(); });
					if (it == queue.end())
						return 0;
					queue.erase(it);
				}
				QueueItem item;
				item.mNumber = number = ++gShared.mLastNumber;
				item.mFile = file;
				item.mName = modName;
				item.mModId = modId;
				item.mModUpdated = modUpdated;
				item.mOnlyPictures = onlyPictures;
				item.mAuthor = author;
				item.mTotalBytes = file.mSize;
				queue.push_back(item);
			}
			LightEvent_Signal(&gShared.mWakeQueue);
			return number;
		}

		void removeFromQueue(uint32_t number)
		{
			if (!gSharedReady)
				return;
			Locked lock;
			std::vector<QueueItem>& queue = gShared.mState.mQueue;
			for (auto it = queue.begin(); it != queue.end(); ++it)
			{
				if (it->mNumber != number)
					continue;
				if (it->mStage == QueueItem::Stage::UNPACKING)
					return;
				if (it->mStage == QueueItem::Stage::DOWNLOADING)
					gDownloadProgress.mCancel = true;
				if (it->mStage == QueueItem::Stage::DOWNLOADED)
					unlink(getDownloadPath(number).c_str());
				queue.erase(it);
				return;
			}
		}

		void retryInstall(uint32_t number)
		{
			if (!gSharedReady)
				return;
			{
				Locked lock;
				std::vector<QueueItem>& queue = gShared.mState.mQueue;
				for (auto it = queue.begin(); it != queue.end(); ++it)
				{
					if (it->mNumber != number || it->mStage != QueueItem::Stage::FAILED)
						continue;
					QueueItem item = *it;
					item.mNumber = ++gShared.mLastNumber;
					item.mStage = QueueItem::Stage::WAITING;
					item.mBytes = 0;
					item.mFilesDone = item.mFilesTotal = 0;
					item.mMessage.clear();
					item.mWarnings.clear();
					queue.erase(it);
					queue.push_back(item);
					break;
				}
			}
			LightEvent_Signal(&gShared.mWakeQueue);
		}

		bool takeInstalledMod(std::string& outFolder)
		{
			if (!gSharedReady)
				return false;
			Locked lock;
			if (gShared.mInstalled.empty())
				return false;
			outFolder = gShared.mInstalled.front();
			gShared.mInstalled.pop_front();
			return true;
		}

		bool getInstalledMod(uint32_t modId, InstalledMod& outMod)
		{
			if (!gSharedReady || modId == 0)
				return false;
			Locked lock;
			const auto it = gShared.mInstalledMods.find(modId);
			if (it == gShared.mInstalledMods.end())
				return false;
			outMod = it->second;
			return true;
		}

		bool readInstalledNote(const std::string& modFolderPath, InstalledMod& outMod)
		{
			FILE* file = fopen((modFolderPath + "/" + INSTALLED_NOTE).c_str(), "rb");
			if (nullptr == file)
				return false;
			char line[128];
			InstalledMod mod;
			while (fgets(line, sizeof(line), file))
			{
				unsigned int value = 0;
				long long date = 0;
				if (sscanf(line, "mod=%u", &value) == 1)			mod.mModId = value;
				else if (sscanf(line, "file=%u", &value) == 1)		mod.mFileId = value;
				else if (sscanf(line, "updated=%lld", &date) == 1)	mod.mModUpdated = date;
			}
			fclose(file);
			if (mod.mModId == 0)
				return false;
			outMod = mod;
			return true;
		}

		bool writeInstalledNote(const std::string& modFolderPath, const InstalledMod& mod)
		{
			FILE* file = fopen((modFolderPath + "/" + INSTALLED_NOTE).c_str(), "wb");
			if (nullptr == file)
				return false;
			if (const elsewhere::Mod* other = elsewhere::find(mod.mModId))
				fprintf(file, "# Installed from %s by the 3DS port's mod browser\n", other->mSite);
			else
				fprintf(file, "# Installed from GameBanana by the 3DS port's mod browser (https://gamebanana.com/mods/%u)\n", (unsigned)mod.mModId);
			fprintf(file, "mod=%u\nfile=%u\nupdated=%lld\n",
					(unsigned)mod.mModId, (unsigned)mod.mFileId, (long long)mod.mModUpdated);
			return (fclose(file) == 0);
		}

		void setBaseUrl(const std::string& baseUrl)
		{
			gBaseUrl = baseUrl;
		}

		const char* getRecommendedNote(uint32_t modId)
		{
			for (const Recommended& mod : RECOMMENDED_MODS)
			{
				if (mod.mModId == modId)
					return mod.mNote;
			}
			if (const elsewhere::Mod* mod = elsewhere::find(modId))
				return mod->mNote;
			return nullptr;
		}

		std::string getListUrl(Listing listing, const std::string& search, int page)
		{
			const std::string pageText = std::to_string(std::max(page, 1));
			if (listing == Listing::SEARCH)
			{
				return gBaseUrl + "/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match&_idGameRow=" + std::to_string(GAME_ID) +
					   "&_sSearchString=" + http::urlEncode(search) + "&_nPage=" + pageText;
			}
			if (listing == Listing::RECOMMENDED)
			{
				std::string numbers;
				for (const Recommended& mod : RECOMMENDED_MODS)
					numbers += (numbers.empty() ? "" : ",") + std::to_string(mod.mModId);
				return gBaseUrl + "/apiv11/Mod/Multi?_csvRowIds=" + numbers +
					   "&_csvProperties=_idRow,_sName,_aSubmitter,_nLikeCount,_nViewCount,_tsDateUpdated,_tsDateAdded,_aPreviewMedia,_aRootCategory,_bIsObsolete";
			}
			const char* sort = (listing == Listing::NEWEST) ? "Generic_Newest" : (listing == Listing::TOP_RATED) ? "Generic_MostLiked" : "Generic_MostDownloaded";
			return gBaseUrl + "/apiv11/Mod/Index?_nPage=" + pageText + "&_nPerpage=" + std::to_string(PER_PAGE) +
				   "&_aFilters%5BGeneric_Game%5D=" + std::to_string(GAME_ID) + "&_sSort=" + sort;
		}

		std::string getDetailsUrl(uint32_t modId)
		{
			return gBaseUrl + "/apiv11/Mod/" + std::to_string(modId) +
				   "?_csvProperties=_sName,_aSubmitter,_sText,_sDescription,_aFiles,_nDownloadCount,_nLikeCount,_nViewCount,_sVersion,"
				   "_tsDateUpdated,_tsDateAdded,_aPreviewMedia,_aRootCategory,_bIsObsolete";
		}

		namespace
		{
			ModSummary readSummary(const Json::Value& record)
			{
				ModSummary mod;
				mod.mId = (uint32_t)getNumber(record, "_idRow");
				mod.mName = toDisplayText(getString(record, "_sName"));
				mod.mAuthor = toDisplayText(getString(record["_aSubmitter"], "_sName"));
				mod.mCategory = toDisplayText(getString(record["_aRootCategory"], "_sName"));
				mod.mLikes = (int)getNumber(record, "_nLikeCount");
				mod.mViews = (int)getNumber(record, "_nViewCount");
				mod.mDateAdded = getNumber(record, "_tsDateAdded");
				mod.mDateUpdated = std::max(getNumber(record, "_tsDateUpdated"), mod.mDateAdded);
				mod.mHasFiles = !record.isMember("_bHasFiles") || record["_bHasFiles"].asBool();
				mod.mObsolete = record["_bIsObsolete"].isBool() && record["_bIsObsolete"].asBool();
				const Json::Value& images = record["_aPreviewMedia"]["_aImages"];
				if (images.isArray() && !images.empty())
					mod.mThumbnailUrl = getImageUrl(images[0], "_sFile100");
				return mod;
			}
		}

		bool parseRecommended(const std::string& json, std::vector<ModSummary>& outMods, std::string& outError)
		{
			outMods.clear();
			Json::Value root;
			if (!parseJson(json, root, outError, true))
				return false;
			if (!root.isArray())
			{
				outError = "GameBanana sent a list without mods in it.";
				return false;
			}
			// In the order from here. One that's gone from GameBanana is simply left out
			for (const Recommended& recommended : RECOMMENDED_MODS)
			{
				for (const Json::Value& record : root)
				{
					if (!record.isObject() || (uint32_t)getNumber(record, "_idRow") != recommended.mModId)
						continue;
					outMods.push_back(readSummary(record));
					outMods.back().mNote = recommended.mNote;
					break;
				}
			}
			return true;
		}

		bool parseModList(const std::string& json, std::vector<ModSummary>& outMods, int& outTotal, std::string& outError)
		{
			outMods.clear();
			outTotal = 0;
			Json::Value root;
			if (!parseJson(json, root, outError))
				return false;
			const Json::Value& records = root["_aRecords"];
			if (!records.isArray())
			{
				outError = "GameBanana sent a list without mods in it.";
				return false;
			}
			for (const Json::Value& record : records)
			{
				if (!record.isObject() || getString(record, "_sModelName") != "Mod")
					continue;
				const ModSummary mod = readSummary(record);
				if (mod.mId != 0)
					outMods.push_back(mod);
			}
			outTotal = (int)getNumber(root["_aMetadata"], "_nRecordCount");
			return true;
		}

		bool parseModDetails(const std::string& json, ModDetails& outDetails, std::string& outError)
		{
			outDetails = ModDetails();
			Json::Value root;
			if (!parseJson(json, root, outError))
				return false;
			outDetails.mName = toDisplayText(getString(root, "_sName"));
			outDetails.mAuthor = toDisplayText(getString(root["_aSubmitter"], "_sName"));
			outDetails.mCategory = toDisplayText(getString(root["_aRootCategory"], "_sName"));
			outDetails.mVersion = toDisplayText(getString(root, "_sVersion"));
			outDetails.mSummary = toDisplayText(getString(root, "_sDescription"));
			outDetails.mText = toDisplayText(htmlToText(getString(root, "_sText")));
			outDetails.mLikes = (int)getNumber(root, "_nLikeCount");
			outDetails.mViews = (int)getNumber(root, "_nViewCount");
			outDetails.mDownloads = (int)getNumber(root, "_nDownloadCount");
			outDetails.mDateAdded = getNumber(root, "_tsDateAdded");
			outDetails.mDateUpdated = std::max(getNumber(root, "_tsDateUpdated"), outDetails.mDateAdded);
			outDetails.mObsolete = root["_bIsObsolete"].isBool() && root["_bIsObsolete"].asBool();

			// Pairs of a name and an address
			const Json::Value& requirements = root["_aRequirements"];
			if (requirements.isArray())
			{
				for (const Json::Value& entry : requirements)
				{
					if (!entry.isArray() || entry.size() < 1 || !entry[0u].isString() || outDetails.mRequirements.size() >= 6)
						continue;
					Requirement requirement;
					requirement.mName = toDisplayText(entry[0u].asString());
					std::string url = (entry.size() >= 2 && entry[1u].isString()) ? entry[1u].asString() : std::string();
					for (char& c : url)
						c = (char)tolower((unsigned char)c);
					const char* const MOD_ADDRESS = "gamebanana.com/mods/";
					const size_t pos = url.find(MOD_ADDRESS);
					if (pos != std::string::npos)
						requirement.mModId = (uint32_t)strtoul(url.c_str() + pos + strlen(MOD_ADDRESS), nullptr, 10);
					requirement.mIsGame = (url.find("eukaryot/sonic3air") != std::string::npos || url.find("sonic3air.org") != std::string::npos);
					if (requirement.mModId == 0 && !requirement.mIsGame)
						requirement.mModId = elsewhere::findNeeded(requirement.mName, url);
					if (!requirement.mName.empty())
						outDetails.mRequirements.push_back(requirement);
				}
			}

			const Json::Value& files = root["_aFiles"];
			if (files.isArray())
			{
				for (const Json::Value& entry : files)
				{
					FileInfo file;
					file.mId = (uint32_t)getNumber(entry, "_idRow");
					file.mName = getString(entry, "_sFile");
					file.mUrl = getString(entry, "_sDownloadUrl");
					file.mDescription = toDisplayText(getString(entry, "_sDescription"));
					file.mSize = (uint64_t)getNumber(entry, "_nFilesize");
					file.mDownloads = (int)getNumber(entry, "_nDownloadCount");
					file.mDateAdded = getNumber(entry, "_tsDateAdded");
					const std::string av = getString(entry, "_sAvResult");
					const std::string analysis = getString(entry, "_sAnalysisResult");
					file.mFlagged = (!av.empty() && av != "clean") || (!analysis.empty() && analysis != "ok");
					if (!file.mUrl.empty())
						outDetails.mFiles.push_back(file);
				}
				// Newest first, that's usually the one to get
				std::stable_sort(outDetails.mFiles.begin(), outDetails.mFiles.end(), [](const FileInfo& a, const FileInfo& b) { return a.mDateAdded > b.mDateAdded; });
			}

			const Json::Value& images = root["_aPreviewMedia"]["_aImages"];
			if (images.isArray())
			{
				for (const Json::Value& image : images)
				{
					const std::string url = getImageUrl(image, "_sFile220");
					if (!url.empty() && outDetails.mImageUrls.size() < 8)
						outDetails.mImageUrls.push_back(url);
				}
			}
			return true;
		}

		std::string htmlToText(const std::string& html)
		{
			std::string text;
			text.reserve(html.size());
			for (size_t i = 0; i < html.size(); )
			{
				const char c = html[i];
				if (c == '<')
				{
					const size_t end = html.find('>', i);
					if (end == std::string::npos)
						break;
					std::string tag = html.substr(i + 1, end - i - 1);
					for (char& t : tag)
						t = (char)tolower((unsigned char)t);
					const bool closing = !tag.empty() && tag[0] == '/';
					std::string name = tag.substr(closing ? 1 : 0);
					name = name.substr(0, name.find_first_of(" /\t\n"));
					if (name == "br" || name == "p" || name == "div" || name == "h1" || name == "h2" || name == "h3" || name == "h4" || name == "ul" || name == "ol" || name == "tr" || name == "blockquote")
						text += '\n';
					else if (name == "li" && !closing)
						text += "\n- ";
					else if (name == "img" && !closing)
						text += "[picture]";
					i = end + 1;
				}
				else if (c == '&')
				{
					const size_t end = html.find(';', i);
					if (end != std::string::npos && end - i <= 8)
					{
						const std::string entity = html.substr(i + 1, end - i - 1);
						uint32_t code = 0;
						if (entity == "amp")		code = '&';
						else if (entity == "lt")	code = '<';
						else if (entity == "gt")	code = '>';
						else if (entity == "quot")	code = '"';
						else if (entity == "apos")	code = '\'';
						else if (entity == "nbsp")	code = ' ';
						else if (entity == "hellip")	code = 0x2026;
						else if (entity == "mdash" || entity == "ndash")	code = '-';
						else if (entity == "rsquo" || entity == "lsquo")	code = '\'';
						else if (entity == "rdquo" || entity == "ldquo")	code = '"';
						else if (!entity.empty() && entity[0] == '#')
							code = (uint32_t)((entity.size() > 1 && (entity[1] == 'x' || entity[1] == 'X')) ? strtoul(entity.c_str() + 2, nullptr, 16) : strtoul(entity.c_str() + 1, nullptr, 10));
						if (code != 0)
						{
							// Back to UTF-8, "toDisplayText" handles the rest
							if (code < 0x80)
								text += (char)code;
							else if (code < 0x800)
							{
								text += (char)(0xc0 | (code >> 6));
								text += (char)(0x80 | (code & 0x3f));
							}
							else if (code < 0x10000)
							{
								text += (char)(0xe0 | (code >> 12));
								text += (char)(0x80 | ((code >> 6) & 0x3f));
								text += (char)(0x80 | (code & 0x3f));
							}
							i = end + 1;
							continue;
						}
					}
					text += c;
					++i;
				}
				else
				{
					text += (c == '\r' || c == '\n' || c == '\t') ? ' ' : c;
					++i;
				}
			}

			// Tidy up: spaces at line starts and ends, at most one empty line in a row
			std::string result;
			std::string line;
			int emptyLines = 1;		// No empty lines at the start
			const auto flushLine = [&]()
			{
				size_t first = line.find_first_not_of(' ');
				if (first == std::string::npos)
				{
					if (emptyLines++ == 0)
						result += '\n';
				}
				else
				{
					size_t last = line.find_last_not_of(' ');
					std::string cleaned;
					for (size_t k = first; k <= last; ++k)
					{
						if (line[k] == ' ' && !cleaned.empty() && cleaned.back() == ' ')
							continue;
						cleaned += line[k];
					}
					result += cleaned + '\n';
					emptyLines = 0;
				}
				line.clear();
			};
			for (const char c : text)
			{
				if (c == '\n')
					flushLine();
				else
					line += c;
			}
			flushLine();
			while (!result.empty() && result.back() == '\n')
				result.pop_back();
			return result;
		}

		std::string toDisplayText(const std::string& utf8)
		{
			std::string out;
			out.reserve(utf8.size());
			for (size_t i = 0; i < utf8.size(); )
			{
				const unsigned char c = (unsigned char)utf8[i];
				uint32_t code = c;
				int extra = 0;
				if (c >= 0xf0)		{ code = c & 0x07; extra = 3; }
				else if (c >= 0xe0)	{ code = c & 0x0f; extra = 2; }
				else if (c >= 0xc0)	{ code = c & 0x1f; extra = 1; }
				else if (c >= 0x80)	{ ++i; continue; }		// Stray byte
				if (i + extra >= utf8.size() && extra > 0)
					break;		// Cut off in the middle of a character
				for (int k = 1; k <= extra; ++k)
					code = (code << 6) | ((unsigned char)utf8[i + k] & 0x3f);
				i += 1 + extra;
				if (code == '\r')
					continue;
				appendDisplayChar(out, code);
			}
			return out;
		}

		const char* getFileProblem(const FileInfo& file)
		{
			const std::string& name = file.mName;
			if (!endsWithLower(name, ".zip") && !endsWithLower(name, ".rar") && !endsWithLower(name, ".7z"))
				return "This file isn't a .zip, .rar or .7z, so it's not a mod the 3DS can install.";
			if (file.mSize > MAX_DOWNLOAD_SIZE)
				return "This file is too big for the 3DS (over 400 MB).";
			return nullptr;
		}

		bool decodeJpeg(const std::string& data, int maxWidth, Thumbnail& outThumbnail)
		{
			if (data.size() < 4 || (unsigned char)data[0] != 0xff || (unsigned char)data[1] != 0xd8)
				return false;		// Not a JPEG (GameBanana has a few WebP pictures)
			tjhandle handle = tjInitDecompress();
			if (nullptr == handle)
				return false;
			int width = 0, height = 0, subsampling = 0, colorspace = 0;
			bool success = false;
			if (tjDecompressHeader3(handle, (const unsigned char*)data.data(), (unsigned long)data.size(), &width, &height, &subsampling, &colorspace) == 0 && width > 0 && height > 0)
			{
				// libjpeg can scale down while decoding (1/2, 1/4, 1/8), much faster than decoding all
				int scaledWidth = width, scaledHeight = height;
				int numFactors = 0;
				const tjscalingfactor* factors = tjGetScalingFactors(&numFactors);
				for (int k = 0; k < numFactors; ++k)
				{
					const int w = TJSCALED(width, factors[k]);
					const int h = TJSCALED(height, factors[k]);
					if (factors[k].num <= factors[k].denom && w >= maxWidth && w < scaledWidth)
					{
						scaledWidth = w;
						scaledHeight = h;
					}
				}
				if (scaledWidth <= 2048 && scaledHeight <= 2048)
				{
					outThumbnail.mPixels.resize((size_t)scaledWidth * scaledHeight);
					if (tjDecompress2(handle, (const unsigned char*)data.data(), (unsigned long)data.size(), (unsigned char*)outThumbnail.mPixels.data(), scaledWidth, 0, scaledHeight, TJPF_RGBA, TJFLAG_FASTDCT) == 0)
					{
						outThumbnail.mWidth = scaledWidth;
						outThumbnail.mHeight = scaledHeight;
						success = true;
					}
				}
			}
			tjDestroy(handle);
			if (!success)
				outThumbnail.mPixels.clear();
			return success;
		}
	}
}

#endif
