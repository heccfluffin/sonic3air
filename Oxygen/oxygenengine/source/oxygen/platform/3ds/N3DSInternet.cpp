/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: gets the console back into the Wi-Fi (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSInternet.h"
#include "oxygen/platform/3ds/N3DSFriends.h"

#include <3ds.h>
#include <atomic>
#include <unistd.h>


namespace n3ds
{
	namespace internet
	{
		namespace
		{
			std::atomic<bool> gWanted(false);
			std::atomic<bool> gRunning(false);
			std::atomic<bool> gNeedsNewSockets(false);
			std::atomic<uint32> gLastAnswer(0);		// Seconds * 2, and 1 if it was connected
			const int CONNECT_TIME = 20 * 1000;		// Trying all of the 3DS's three connections takes a while

			uint32 getSeconds()
			{
				return (uint32)((osGetTime() / 1000) & 0x7fffffff);
			}

			void wait(int milliseconds)
			{
				for (; milliseconds > 0 && gWanted; milliseconds -= 50)
					svcSleepThread(50 * 1000 * 1000);
			}

			bool connect()
			{
				acuConfig config;
				memset(&config, 0, sizeof(config));
				Result result = ACU_CreateDefaultConfig(&config);
				if (R_FAILED(result))
				{
					RMX_LOG_INFO("Internet: no settings for a connection, " << rmx::hexString((uint32)result, 8));
					return false;
				}
				Handle done = 0;
				if (R_FAILED(svcCreateEvent(&done, RESET_ONESHOT)))
					return false;
				result = ACU_ConnectAsync(&config, done);
				if (R_SUCCEEDED(result))
				{
					int time = 0;
					while (gWanted && time < CONNECT_TIME && R_DESCRIPTION(svcWaitSynchronization(done, 100 * 1000 * 1000LL)) == RD_TIMEOUT)
						time += 100;
				}
				svcCloseHandle(done);
				u32 wifi = 0;
				const bool success = R_SUCCEEDED(ACU_GetWifiStatus(&wifi)) && (wifi != 0);
				RMX_LOG_INFO("Internet: asked for a connection, " << rmx::hexString((uint32)result, 8) << (success ? ", connected" : ", still offline"));
				return success;
			}

			void threadFunc(void*)
			{
				bool registered = false;
				if (R_SUCCEEDED(srvIsServiceRegistered(&registered, "ac:u")) && registered && R_SUCCEEDED(acInit()))
				{
					while (gWanted)
					{
						// Ending this session could end the connection, so it stays open. And if the connection gets lost, it's needed again
						if (isConnected() || !aptIsActive() || friends::isRadioOn())
						{
							wait(1000);
							continue;
						}
						if (connect())
						{
							// Its address takes a moment
							for (int k = 0; k < 30 && gWanted && !isConnected(); ++k)
								wait(100);
							if (gWanted && !isConnected())
								gNeedsNewSockets = true;
							wait(3000);
						}
						else
						{
							wait(8000);
						}
					}
					acExit();
				}
				gRunning = false;
			}
		}

		bool isConnected()
		{
			const long address = gethostid();
			const bool connected = (address != 0 && address != -1);
			gLastAnswer = getSeconds() * 2 + (connected ? 1 : 0);
			return connected;
		}

		bool wasConnected()
		{
			const uint32 answer = gLastAnswer;
			const uint32 age = getSeconds() - answer / 2;
			return (answer != 0 && age <= 3) ? ((answer & 1) != 0) : isConnected();
		}

		void request()
		{
			gWanted = true;
			if (gRunning)
				return;
			gRunning = true;
			s32 priority = 0x30;
			svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
			if (nullptr == threadCreate(&threadFunc, nullptr, 0x4000, std::min<s32>(priority + 1, 0x3f), -2, true))
				gRunning = false;
		}

		void release()
		{
			gWanted = false;
			gNeedsNewSockets = false;
		}

		bool needsNewSockets()
		{
			return gNeedsNewSockets.exchange(false);
		}

		void askForNewSockets()
		{
			gNeedsNewSockets = true;
		}
	}
}

#endif
