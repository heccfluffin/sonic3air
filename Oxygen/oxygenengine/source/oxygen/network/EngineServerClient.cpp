/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"
#include "oxygen/network/EngineServerClient.h"

#include "oxygen_netcore/serverclient/NetplaySetupPackets.h"
#include "oxygen_netcore/serverclient/ProtocolVersion.h"

#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSGameBanana.h"
	#include "oxygen/platform/3ds/N3DSInternet.h"
	#include "oxygen/platform/3ds/N3DSOnline.h"
#endif


EngineServerClient::SocketUsage EngineServerClient::getSocketUsage()
{
#if defined(PLATFORM_WEB)

	// Emscripten does not support UDP, so we need to use WebSockets
	return SocketUsage::WEBSOCKETS;

#else

	// UDP is the default, but TCP can be selected for testing; this should work for all platforms that support UDP as well
	//return SocketUsage::TCP;
	return SocketUsage::UDP;

#endif
}

bool EngineServerClient::resolveGameServerHostName(const std::string& hostName, std::string& outServerIP, bool useIPv6)
{
	return Sockets::resolveToIP(hostName, outServerIP, useIPv6);
}


EngineServerClient::EngineServerClient() :
	mConnectionManager((getSocketUsage() == SocketUsage::UDP) ? &mUDPSocket : nullptr, nullptr, *this, network::HIGHLEVEL_PROTOCOL_VERSION_RANGE)
{
#if defined(DEBUG) && 0
	// Just for testing / debugging
	mConnectionManager.mDebugSettings.mSendingPacketLoss = 0.2f;
	mConnectionManager.mDebugSettings.mReceivingPacketLoss = 0.2f;
	mConnectionManager.mDebugSettings.mReceivingDelayAverage = 0.2f;
	mConnectionManager.mDebugSettings.mReceivingDelayVariance = 0.2f;
#endif
}

EngineServerClient::~EngineServerClient()
{
}

bool EngineServerClient::setupClient(bool useIPv6)
{
	mUseIPv6 = useIPv6;
	Sockets::startupSockets();

#if defined(PLATFORM_3DS)
	// Without the 3DS socket service, any socket call would fail with an error popup, so just play offline
	if (!Sockets::isInitialized())
		return false;
#endif

	if (getSocketUsage() == SocketUsage::UDP)
	{
		// Setup socket & connection manager
		if (!mUDPSocket.bindToAnyPort(mUseIPv6 ? Sockets::ProtocolFamily::IPv6 : Sockets::ProtocolFamily::IPv4))
		{
		#if defined(PLATFORM_3DS)
			// No network on the 3DS (no Wi-Fi, or socket service unavailable): just play offline
			RMX_LOG_WARNING("Socket bind to any port failed, online features are unavailable");
			return false;
		#else
			RMX_ERROR("Socket bind to any port failed", return false);
		#endif
		}
	}

	mConnectionState = ConnectionState::NOT_CONNECTED;
	return true;
}

void EngineServerClient::shutdownClient()
{
	if (nullptr != mListener)
		mListener->onShutdown();

	mNetplayManager.closeConnections();
	mConnectionManager.terminateAllConnections();
}

#if defined(PLATFORM_3DS)
void EngineServerClient::releaseNetwork()
{
	if (!Sockets::isInitialized())
		return;
	mConnectionManager.terminateAllConnections();
	mServerConnection.clear();
	mUDPSocket.close();
	Sockets::shutdownSockets();
	mConnectionState = ConnectionState::NOT_CONNECTED;
	if (!Sockets::isInitialized())		// Else a download or so is still about to end: it's tried again in the next round
		RMX_LOG_INFO("Network: closed, for local wireless");
}

void EngineServerClient::renewNetwork()
{
	n3ds::online::interrupt();
	n3ds::gamebanana::setPaused(true);
	releaseNetwork();
	if (Sockets::isInitialized())
		n3ds::internet::askForNewSockets();		// Something is still about to end
	else
		Sockets::startupSockets();
	n3ds::gamebanana::setPaused(false);
}
#endif

void EngineServerClient::updateClient(float timeElapsed)
{
	// First update the server connection
	if (mServerConnection.getState() != NetConnection::State::EMPTY)
	{
		if (mServerConnection.getState() == NetConnection::State::DISCONNECTED)
		{
			// Try connecting once again after 30 seconds
			mConnectionState = ConnectionState::FAILED;
			if (ConnectionManager::getCurrentTimestamp() > mLastConnectionAttemptTimestamp + 30000)
			{
				startConnectingToServer();
			}
		}
		else
		{
			// Check for new packets
			mConnectionManager.updateConnectionManager();
		}

		switch (mConnectionState)
		{
			case ConnectionState::CONNECTING:
			{
				// Wait until connected
				if (mServerConnection.getState() == NetConnection::State::CONNECTED)
				{
					mServerConnection.sendRequest(mGetServerFeaturesRequest);
					mConnectionState = ConnectionState::WAIT_FOR_FEATURES;
				}
				break;
			}

			case ConnectionState::WAIT_FOR_FEATURES:
			{
				switch (mGetServerFeaturesRequest.getState())
				{
					case highlevel::RequestBase::State::SUCCESS:
					{
						// Ready for actual online feature use
						mConnectionState = ConnectionState::READY;
						break;
					}

					case highlevel::RequestBase::State::FAILED:
					{
						// That failed...
						mServerConnection.clear();
						mConnectionState = ConnectionState::FAILED;
						break;
					}

					default:
						break;
				}
				break;
			}

			default:
				break;
		}
	}

	// Now update netplay
	mNetplayManager.updateConnections(timeElapsed);
}

void EngineServerClient::connectToServer()
{
	if (mConnectionState == ConnectionState::NOT_CONNECTED || mConnectionState == ConnectionState::FAILED)
	{
		// Start connecting now
		startConnectingToServer();
	}
}

void EngineServerClient::disconnectFromServer()
{
	mServerConnection.disconnect(NetConnection::DisconnectReason::MANUAL_LOCAL);
}

const network::GetServerFeaturesRequest::Response& EngineServerClient::getServerFeatures() const
{
	return mGetServerFeaturesRequest.mResponse;
}

bool EngineServerClient::onReceivedPacket(ReceivedPacketEvaluation& evaluation)
{
	switch (evaluation.mPacketType)
	{
		case network::ConnectToNetplayPacket::PACKET_TYPE:
		{
			// Pass on to netplay
			return NetplayManager::instance().onReceivedGameServerPacket(evaluation);
		}
	}

	// Pass to listener
	if (nullptr == mListener)
		return false;
	return mListener->onReceivedPacket(evaluation);
}

void EngineServerClient::startConnectingToServer()
{
#if defined(PLATFORM_3DS)
	// Opened only when it's needed, see "releaseNetwork"
	if ((!Sockets::isInitialized() || !mUDPSocket.isValid()) && !setupClient(mUseIPv6))
	{
		mLastConnectionAttemptTimestamp = ConnectionManager::getCurrentTimestamp();
		mConnectionState = ConnectionState::FAILED;
		return;
	}
#endif

	SocketAddress serverAddress;
	{
		const Configuration::GameServerBase& config = Configuration::instance().mGameServerBase;
		std::string serverIP;
		if (!resolveGameServerHostName(config.mServerHostName, serverIP, mUseIPv6))
		{
			mConnectionState = ConnectionState::FAILED;
			return;
		}

		switch (getSocketUsage())
		{
			case SocketUsage::UDP:			serverAddress.set(serverIP, (uint16)config.mServerPortUDP);  break;
			case SocketUsage::TCP:			serverAddress.set(serverIP, (uint16)config.mServerPortTCP);  break;
			case SocketUsage::WEBSOCKETS:	serverAddress.set(serverIP, (uint16)config.mServerPortWSS);  break;
		}
	}

	mServerConnection.startConnectTo(mConnectionManager, serverAddress);
	mLastConnectionAttemptTimestamp = ConnectionManager::getCurrentTimestamp();
	mConnectionState = ConnectionState::CONNECTING;
}
