/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: HTTPS requests (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSHttp.h"
#include "oxygen_netcore/network/Sockets.h"

#include <curl/curl.h>
#include <cstdio>
#include <cstdlib>
#include <sys/socket.h>
#include <unistd.h>

#if !defined(N3DS_HOST_TEST)
	#include <3ds.h>
	#include "cacert_pem.h"		// Embedded by the build (net/cacert.pem)
#endif


namespace n3ds
{
	namespace http
	{
		namespace
		{
			// Says what's asking, without anything about the player
			const char* const USER_AGENT = "SonicAIR-3DS/1.0 (unofficial Nintendo 3DS port of Sonic 3 A.I.R.)";

			const int RECEIVE_BUFFER = 32 * 1024;		// The most that's known to work on the 3DS
			const int MAX_ATTEMPTS = 5;					// Without getting any further

			thread_local CURL* gHandle = nullptr;		// Reused, so the next request to the same server can skip the TLS handshake (slow on the 3DS)
			thread_local uint32_t gGeneration = 0;		// The sockets service may have been restarted since then

			struct Transfer
			{
				std::string* mBody = nullptr;
				FILE* mFile = nullptr;
				size_t mMaxBytes = 0;
				Progress* mProgress = nullptr;
				const std::vector<uint8_t>* mPost = nullptr;
				long mPostSeconds = 20;
				uint64_t mOffset = 0;			// How much of the file is there already
				bool mTooBig = false;
				bool mWriteFailed = false;
			};

			size_t writeCallback(char* data, size_t size, size_t count, void* user)
			{
				Transfer& transfer = *(Transfer*)user;
				const size_t bytes = size * count;
				if (nullptr != transfer.mFile)
				{
					if (fwrite(data, 1, bytes, transfer.mFile) != bytes)
					{
						transfer.mWriteFailed = true;
						return 0;
					}
				}
				else if (nullptr != transfer.mBody)
				{
					if (transfer.mBody->size() + bytes > transfer.mMaxBytes)
					{
						transfer.mTooBig = true;
						return 0;
					}
					transfer.mBody->append(data, bytes);
				}
				return bytes;
			}

			int progressCallback(void* user, curl_off_t totalDown, curl_off_t nowDown, curl_off_t totalUp, curl_off_t nowUp)
			{
				Transfer& transfer = *(Transfer*)user;
				if (nullptr != transfer.mProgress)
				{
					transfer.mProgress->mBytes = (nullptr != transfer.mPost) ? (uint64_t)nowUp : (transfer.mOffset + (uint64_t)nowDown);
					if (nullptr != transfer.mPost)
						transfer.mProgress->mTotalBytes = (uint64_t)totalUp;
					else if (totalDown > 0 || transfer.mOffset == 0)
						transfer.mProgress->mTotalBytes = transfer.mOffset + (uint64_t)totalDown;
					if (transfer.mProgress->mCancel)
						return 1;		// Aborts the transfer
				}
				if (Sockets::isClosingWanted())
					return 1;
				return 0;
			}

			int socketCallback(void*, curl_socket_t socket, curlsocktype)
			{
				// Without this, the server may only send a few KB before it has to wait for an answer: the farther away it is, the slower it gets
				int before = 0;
				socklen_t length = sizeof(before);
				getsockopt(socket, SOL_SOCKET, SO_RCVBUF, &before, &length);
				int size = RECEIVE_BUFFER;
				const bool success = (before >= size) || (setsockopt(socket, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size)) == 0);
				static std::atomic<bool> isLogged(false);
				if (!isLogged.exchange(true))
					RMX_LOG_INFO("HTTPS: receive buffer " << before << (success ? ", now " : ", can't be ") << std::max(before, size) << " bytes");
				return CURL_SOCKOPT_OK;
			}

			// The connection got lost on the way, so the rest can be asked for with a new one
			bool canGoOn(CURLcode code)
			{
				return (code == CURLE_PARTIAL_FILE || code == CURLE_RECV_ERROR || code == CURLE_SEND_ERROR || code == CURLE_GOT_NOTHING || code == CURLE_OPERATION_TIMEDOUT ||
						code == CURLE_COULDNT_CONNECT || code == CURLE_COULDNT_RESOLVE_HOST || code == CURLE_SSL_CONNECT_ERROR || code == CURLE_HTTP2 || code == CURLE_HTTP2_STREAM);
			}

			// Its connections are gone together with the service that they belonged to. Closing them in a polite way would be a crash
			void forgetOldHandle()
			{
				if (gGeneration != Sockets::getGeneration())
					gHandle = nullptr;
				gGeneration = Sockets::getGeneration();
			}

			CURL* getHandle()
			{
				static const bool ready = []()		// Once, whichever thread comes first
				{
				#if !defined(N3DS_HOST_TEST)
					// devkitPro's mbedTLS gets its random numbers from the system's SSL service, which has to run for that
					const ::Result result = sslcInit(0);
					if (R_FAILED(result))
						RMX_LOG_INFO("HTTPS: sslcInit failed (" << rmx::hexString((uint32)result, 8) << "), secure connections won't work");
				#endif
					return (curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK);
				}();
				if (!ready)
					return nullptr;
				if (nullptr == gHandle)
					gHandle = curl_easy_init();
				else
					curl_easy_reset(gHandle);		// Keeps the open connections, forgets the options
				return gHandle;
			}

			Result perform(const std::string& url, Transfer& transfer, CURLcode* outCode = nullptr)
			{
				Result result;
				Sockets::Use use;		// Until it's done, the sockets service can't end
				if (!use.isValid())
				{
					result.mError = "Not connected to the Internet.";
					return result;
				}
				forgetOldHandle();
				CURL* curl = getHandle();
				if (nullptr == curl)
				{
					result.mError = "Couldn't start a connection (out of memory?).";
					return result;
				}

				char errorBuffer[CURL_ERROR_SIZE] = { 0 };
				curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
				curl_easy_setopt(curl, CURLOPT_USERAGENT, USER_AGENT);
				curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);		// Downloads go through a redirect to the file server
				curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
				if (nullptr == transfer.mFile)
					curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");	// gzip for the JSON answers, much less to receive
				curl_easy_setopt(curl, CURLOPT_SOCKOPTFUNCTION, &socketCallback);
				if (transfer.mOffset > 0)
					curl_easy_setopt(curl, CURLOPT_RESUME_FROM_LARGE, (curl_off_t)transfer.mOffset);
				curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 20L);
				curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1L);		// Give up if nothing arrives for 30 seconds
				curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);
				curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
				curl_easy_setopt(curl, CURLOPT_BUFFERSIZE, 64L * 1024);
				curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorBuffer);
				curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &writeCallback);
				curl_easy_setopt(curl, CURLOPT_WRITEDATA, &transfer);
				curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, &progressCallback);
				curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &transfer);
				curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
				curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
				curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
			#if defined(N3DS_HOST_TEST)
				if (const char* caFile = getenv("N3DS_TEST_CA_FILE"))
					curl_easy_setopt(curl, CURLOPT_CAINFO, caFile);
			#else
				curl_blob caBlob;
				caBlob.data = (void*)cacert_pem;
				caBlob.len = (size_t)cacert_pem_size;
				caBlob.flags = CURL_BLOB_NOCOPY;
				curl_easy_setopt(curl, CURLOPT_CAINFO_BLOB, &caBlob);
			#endif

				curl_slist* headers = nullptr;
				if (nullptr != transfer.mPost)
				{
					headers = curl_slist_append(headers, "Content-Type: application/octet-stream");
					headers = curl_slist_append(headers, "Expect:");		// With more than 1 MB, it would ask first and wait for the answer
					curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
					curl_easy_setopt(curl, CURLOPT_POST, 1L);
					curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)transfer.mPost->size());
					curl_easy_setopt(curl, CURLOPT_POSTFIELDS, (const char*)transfer.mPost->data());
					curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);		// What's in it is only for this server
					curl_easy_setopt(curl, CURLOPT_TIMEOUT, transfer.mPostSeconds);
				}

				const CURLcode code = curl_easy_perform(curl);
				curl_slist_free_all(headers);
				if (nullptr != outCode)
					*outCode = code;
				curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &result.mStatusCode);

				if (code == CURLE_OK && result.mStatusCode >= 200 && result.mStatusCode < 300)
				{
					result.mSuccess = true;
					return result;
				}

				if (code == CURLE_OK)
				{
					result.mError = (result.mStatusCode == 404) ? "Not found on the server (maybe it was removed)." :
									(result.mStatusCode == 429) ? "The server says we asked too often - wait a minute and try again." :
									(result.mStatusCode >= 500) ? "The server has problems right now (error " + std::to_string(result.mStatusCode) + "). Try again later." :
									"The server answered with error " + std::to_string(result.mStatusCode) + ".";
				}
				else if (transfer.mTooBig)
				{
					result.mError = "The answer was unexpectedly big.";
				}
				else if (transfer.mWriteFailed)
				{
					result.mError = "Writing to the SD card failed - is it full?";
				}
				else if (code == CURLE_ABORTED_BY_CALLBACK)
				{
					result.mError = "Cancelled.";
				}
				else if (code == CURLE_COULDNT_RESOLVE_HOST || code == CURLE_COULDNT_CONNECT)
				{
					result.mError = "Couldn't reach the server. Is the 3DS connected to the Internet?";
				}
				else if (code == CURLE_OPERATION_TIMEDOUT)
				{
					result.mError = "The connection timed out. Try again (the Wi-Fi might be weak here).";
				}
				else if (code == CURLE_PEER_FAILED_VERIFICATION || code == CURLE_SSL_CACERT_BADFILE || code == CURLE_SSL_CONNECT_ERROR)
				{
					result.mError = "The secure connection failed. Is the 3DS's clock set right? (" + std::string(errorBuffer[0] ? errorBuffer : curl_easy_strerror(code)) + ")";
				}
				else
				{
					result.mError = std::string("Connection problem: ") + (errorBuffer[0] ? errorBuffer : curl_easy_strerror(code));
				}
				if (code != CURLE_OK && code != CURLE_ABORTED_BY_CALLBACK)
					closeConnections();		// Start over with a fresh connection next time
				return result;
			}
		}

		Result get(const std::string& url, std::string& outBody, Progress* progress, size_t maxBytes)
		{
			outBody.clear();
			Transfer transfer;
			transfer.mBody = &outBody;
			transfer.mMaxBytes = maxBytes;
			transfer.mProgress = progress;
			return perform(url, transfer);
		}

		Result download(const std::string& url, const std::string& filePath, Progress* progress)
		{
			Result result;
			FILE* file = fopen(filePath.c_str(), "wb");
			if (nullptr == file)
			{
				result.mError = "Couldn't write to the SD card.";
				return result;
			}
			setvbuf(file, nullptr, _IOFBF, 64 * 1024);
			Transfer transfer;
			transfer.mFile = file;
			transfer.mProgress = progress;
			for (int attempts = 0; true; )
			{
				CURLcode code = CURLE_OK;
				result = perform(url, transfer, &code);
				if (result.mSuccess || transfer.mWriteFailed)
					break;

				// Keep what's there. As long as it gets any further, it goes on
				const long position = ftell(file);
				const uint64_t received = (position > 0) ? (uint64_t)position : 0;
				if (code == CURLE_RANGE_ERROR && transfer.mOffset > 0)
				{
					// This server only sends it as a whole
					if (fseek(file, 0, SEEK_SET) != 0 || ftruncate(fileno(file), 0) != 0)
						break;
					transfer.mOffset = 0;
					attempts = MAX_ATTEMPTS;
					continue;
				}
				attempts = (received >= transfer.mOffset + 64 * 1024) ? 1 : (attempts + 1);
				if (!canGoOn(code) || received == 0 || attempts > MAX_ATTEMPTS)
					break;
				transfer.mOffset = received;
				RMX_LOG_INFO("HTTPS: the connection got lost after " << received << " bytes, going on from there");
				for (int k = 0; k < attempts * 10 && !(nullptr != progress && progress->mCancel); ++k)
					usleep(100 * 1000);
			}
			if (fclose(file) != 0 && result.mSuccess)
			{
				result.mSuccess = false;
				result.mError = "Writing to the SD card failed - is it full?";
			}
			if (!result.mSuccess)
				unlink(filePath.c_str());
			return result;
		}

		Result post(const std::string& url, const std::vector<uint8_t>& data, std::string& outBody, Progress* progress, size_t maxBytes, long seconds)
		{
			outBody.clear();
			Transfer transfer;
			transfer.mBody = &outBody;
			transfer.mMaxBytes = maxBytes;
			transfer.mProgress = progress;
			transfer.mPost = &data;
			transfer.mPostSeconds = seconds;
			return perform(url, transfer);
		}

		void closeConnections()
		{
			if (nullptr == gHandle)
				return;
			Sockets::Use use(true);
			if (use.isValid())
				forgetOldHandle();
			if (use.isValid() && nullptr != gHandle)
				curl_easy_cleanup(gHandle);
			gHandle = nullptr;
		}

		std::string urlEncode(const std::string& text)
		{
			static const char* const HEX = "0123456789ABCDEF";
			std::string result;
			for (const char c : text)
			{
				const unsigned char u = (unsigned char)c;
				if ((u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9') || u == '-' || u == '_' || u == '.' || u == '~')
				{
					result += c;
				}
				else
				{
					result += '%';
					result += HEX[u >> 4];
					result += HEX[u & 15];
				}
			}
			return result;
		}
	}
}

#endif
