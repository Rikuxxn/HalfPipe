//=============================================================================
//
// 通信マネージャー [NetWorkManager.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************

#define ENET_IMPLEMENTATION 
#include "enet.h" 

#include "NetworkManager.h"


//=============================================================================
// コンストラクタ
//=============================================================================
CNetworkManager::CNetworkManager() : 
	m_Host					(nullptr), 
	m_ServerPeer			(nullptr), 
	m_IsConnected			(false), 
	m_IsJoined				(false),
	m_IsGameReady			(false),
	m_IsTutorialSkipped		(false),
	m_IsGameFinish			(false),
	m_HasPlayerLeft			(false),
	m_LocalPlayerId			(255),
	m_LeftPlayerId			(255)

{ 
	std::memset(m_PlayerStates, 0, sizeof(m_PlayerStates));
	std::memset(m_HasPlayerState, 0, sizeof(m_HasPlayerState)); 
} 

//=============================================================================
// デストラクタ
//=============================================================================
CNetworkManager::~CNetworkManager()
{ 
	Uninit();
} 

//=============================================================================
// 初期化処理
//=============================================================================
bool CNetworkManager::Init(void)
{ 
	if (enet_initialize() != 0) 
	{ 
		MessageBox(nullptr, "[Network] enet 初期化に失敗", "警告！", MB_ICONWARNING);
		return false; 
	}
	
	OutputDebugStringA("[Network] ENet 初期化済み\n");

	return true; 
} 

//=============================================================================
// 終了処理
//=============================================================================
void CNetworkManager::Uninit(void)
{ 
	// サーバーから切断する
	Disconnect();

	if (m_Host)
	{ 
		enet_host_destroy(m_Host); 
		m_Host = nullptr; 
	} 
	
	m_ServerPeer = nullptr;
	m_IsConnected = false;
	m_IsJoined = false;
	m_IsGameReady = false;
	m_IsGameFinish = false;
	 m_IsRoundFinish = false;
	m_IsTutorialSkipped = false;
	m_LocalPlayerId = 255;

	if (enet_linked_version() != 0)
	{
		enet_deinitialize(); 
	} 
}

//=============================================================================
// 接続
//=============================================================================
bool CNetworkManager::Connect(const char* addressString, uint16_t port)
{
	m_IsGameInProgress = false;
	if (m_Host)
	{
		return false;
	} 
	
	m_Host = enet_host_create( nullptr, 1, 2, 0, 0);
	
	if (!m_Host)
	{
		MessageBox(nullptr, "[Network] クライアントの生成に失敗\n", "警告！", MB_ICONWARNING);

		return false;
	} 
	
	ENetAddress address{};
	address.port = port;
	
	if (enet_address_set_host(&address, addressString) != 0) 
	{ 
		char debugMsg[256];

		sprintf_s(
			debugMsg,
			"[Network] 無効なサーバーアドレス : %s\n",
			addressString);

		OutputDebugStringA(debugMsg);

		//std::printf( "[Network] Invalid server address: %s\n", addressString);
		enet_host_destroy(m_Host);
		m_Host = nullptr; 
		
		return false;
	}
	
	m_ServerPeer = enet_host_connect(m_Host, &address, 2, 0); 
	
	if (!m_ServerPeer)
	{ 
		OutputDebugStringA("[Network] 接続失敗\n");
		enet_host_destroy(m_Host);
		m_Host = nullptr; 
		
		return false; 
	} 
	
	char debugMsg[256];

	sprintf_s(
		debugMsg,
		"[Network] 接続中 %s:%u...\n",
		addressString,
		port);

	OutputDebugStringA(debugMsg);

	//std::printf( "[Network] Connecting to %s:%u...\n", addressString, port); 
	
	return true;
} 

//=============================================================================
// LAN内のServerを探して接続
//=============================================================================
bool CNetworkManager::FindLANServer(uint16_t port)
{
	// すでに接続済みなら検索しない
	if (m_Host)
	{
		return false;
	}

	SOCKET socketHandle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

	if (socketHandle == INVALID_SOCKET)
	{
		OutputDebugStringA("[Network] Discovery Socketの生成に失敗\n");

		return false;
	}

	//=========================================================
	// Broadcastを許可
	//=========================================================

	BOOL broadcastEnable = TRUE;

	setsockopt(
		socketHandle,
		SOL_SOCKET,
		SO_BROADCAST,
		reinterpret_cast<const char*>(&broadcastEnable),
		sizeof(broadcastEnable)
	);

	//=========================================================
	// 受信タイムアウト
	//=========================================================

	DWORD timeout = 1000; // 1秒

	setsockopt(
		socketHandle,
		SOL_SOCKET,
		SO_RCVTIMEO,
		reinterpret_cast<const char*>(&timeout),
		sizeof(timeout)
	);

	//=========================================================
	// Broadcast先
	//=========================================================

	sockaddr_in broadcastAddress{};

	broadcastAddress.sin_family = AF_INET;
	broadcastAddress.sin_port = htons(22335);
	broadcastAddress.sin_addr.s_addr = htonl(INADDR_BROADCAST);

	//broadcastAddress.sin_family = AF_INET;
	//broadcastAddress.sin_port = htons(22334);

	//inet_pton(
	//	AF_INET,
	//	"10.70.21.139",
	//	&broadcastAddress.sin_addr
	//);

	//char debug[256];

	//sprintf_s(
	//	debug,
	//	"[Client] Broadcast IP: %s Port: %u\n",
	//	inet_ntoa(broadcastAddress.sin_addr),
	//	ntohs(broadcastAddress.sin_port)
	//);

	//OutputDebugStringA(debug);

	const char* message = "RIKU_GAME_DISCOVER";

	//=========================================================
	// Discovery送信
	//=========================================================

	int sendResult = sendto(
		socketHandle,
		message,
		static_cast<int>(strlen(message)),
		0,
		reinterpret_cast<sockaddr*>(&broadcastAddress),
		sizeof(broadcastAddress)
	);

	char msg[256];

	sprintf_s(
		msg,
		"[Client] Discovery sendResult = %d, Error = %d\n",
		sendResult,
		sendResult == SOCKET_ERROR
		? WSAGetLastError()
		: 0
	);

	OutputDebugStringA(msg);

	if (sendResult == SOCKET_ERROR)
	{
		OutputDebugStringA("[Network] LANサーバー検索の送信に失敗\n");

		closesocket(socketHandle);

		return false;
	}

	OutputDebugStringA("[Network] LANサーバーを検索中...\n");

	//=========================================================
	// Serverからの返答を待つ
	//=========================================================

	char buffer[256]{};

	sockaddr_in serverAddress{};
	int serverAddressSize = sizeof(serverAddress);

	int receiveResult = recvfrom(
		socketHandle,
		buffer,
		sizeof(buffer) - 1,
		0,
		reinterpret_cast<sockaddr*>(&serverAddress),
		&serverAddressSize
	);

	closesocket(socketHandle);

	if (receiveResult == SOCKET_ERROR)
	{
		OutputDebugStringA("[Network] LANサーバーが見つかりませんでした\n");

		return false;
	}

	buffer[receiveResult] = '\0';

	//=========================================================
	// Serverからの応答確認
	//=========================================================

	if (strcmp(buffer, "RIKU_GAME_SERVER") != 0)
	{
		OutputDebugStringA("[Network] 不正なDiscovery応答\n");

		return false;
	}

	//=========================================================
	// 送信元IPを取得
	//=========================================================

	char serverIP[INET_ADDRSTRLEN]{};

	inet_ntop(
		AF_INET,
		&serverAddress.sin_addr,
		serverIP,
		sizeof(serverIP)
	);

	char debugMsg[256];

	sprintf_s(
		debugMsg,
		"[Network] LANサーバー発見 : %s:%u\n",
		serverIP,
		port
	);

	OutputDebugStringA(debugMsg);

	//=========================================================
	// 既存のENet接続を利用
	//=========================================================

	return Connect(serverIP, port);
}

//=============================================================================
// サーバーから切断
//=============================================================================

bool CNetworkManager::IsServerGameInProgress(void) const
{
	SOCKET socketHandle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (socketHandle == INVALID_SOCKET)
	{
		return false;
	}

	BOOL broadcastEnable = TRUE;
	setsockopt(
		socketHandle,
		SOL_SOCKET,
		SO_BROADCAST,
		reinterpret_cast<const char*>(&broadcastEnable),
		sizeof(broadcastEnable));

	DWORD timeout = 300;
	setsockopt(
		socketHandle,
		SOL_SOCKET,
		SO_RCVTIMEO,
		reinterpret_cast<const char*>(&timeout),
		sizeof(timeout));

	sockaddr_in broadcastAddress{};
	broadcastAddress.sin_family = AF_INET;
	broadcastAddress.sin_port = htons(22335);
	broadcastAddress.sin_addr.s_addr = htonl(INADDR_BROADCAST);

	const char* request = "RIKU_GAME_STATUS";
	const int sendResult = sendto(
		socketHandle,
		request,
		static_cast<int>(strlen(request)),
		0,
		reinterpret_cast<sockaddr*>(&broadcastAddress),
		sizeof(broadcastAddress));

	char response[64]{};
	int addressSize = sizeof(sockaddr_in);
	sockaddr_in serverAddress{};
	const int receiveResult = sendResult == SOCKET_ERROR
		? SOCKET_ERROR
		: recvfrom(
			socketHandle,
			response,
			static_cast<int>(sizeof(response) - 1),
			0,
			reinterpret_cast<sockaddr*>(&serverAddress),
			&addressSize);

	closesocket(socketHandle);
	if (receiveResult == SOCKET_ERROR)
	{
		return false;
	}

	response[receiveResult] = '\0';
	return strcmp(response, "RIKU_GAME_SERVER_BUSY") == 0;
}
void CNetworkManager::Disconnect(void)
{
    if (m_Host)
    {
        if (m_ServerPeer)
        {
            // サーバーに切断を通知
            enet_peer_disconnect(m_ServerPeer, 0);

            ENetEvent event{};

            // 最大1秒間、切断イベントを待つ
            int elapsed = 0;

            while (elapsed < 1000)
            {
                int result = enet_host_service(
                    m_Host,
                    &event,
                    100);

                if (result > 0)
                {
                    if (event.type == ENET_EVENT_TYPE_RECEIVE)
                    {
                        enet_packet_destroy(event.packet);
                    }
                    else if (event.type == ENET_EVENT_TYPE_DISCONNECT)
                    {
                        break;
                    }
                }

                elapsed += 100;
            }

            // Peerをリセット
            enet_peer_reset(m_ServerPeer);
            m_ServerPeer = nullptr;
        }

        // ENetHostを破棄
        enet_host_destroy(m_Host);
        m_Host = nullptr;
    }

    // 接続状態をリセット
    m_IsConnected = false;
    m_IsJoined = false;
    m_IsGameReady = false;
    m_IsGameFinish = false;
	 m_IsRoundFinish = false;
    m_IsGameInProgress = false;
	m_IsTutorialSkipped = false;

    m_LocalPlayerId = 255;

    // プレイヤー状態をリセット
    for (uint8_t i = 0; i < Network::MAX_PLAYERS; ++i)
    {
		m_PlayerStates[i] = {};
        m_HasPlayerState[i] = false;

        m_PlayerStates[i] = {};

		m_PlayerReady[i] = false;
		m_PlayerSkipWaiting[i] = false;
    }

    m_ActivePlayerIds.clear();
	m_HasPlayerLeft = false;
	m_LeftPlayerId = 255;
	 m_PlayerScores.clear();
	m_IsPlayerScoresReceived = false;
	 while (!m_PlayerReadyQueue.empty()) m_PlayerReadyQueue.pop();
	while (!m_PlayerLeftQueue.empty()) m_PlayerLeftQueue.pop();
	 while (!m_PlayerSkipQueue.empty()) m_PlayerSkipQueue.pop();
	 while (!m_PointCircleScoredQueue.empty()) m_PointCircleScoredQueue.pop();

	OutputDebugStringA("[Network] サーバーから切断しました\n");
}

//=============================================================================
// 更新
//=============================================================================
void CNetworkManager::Update(void)
{ 
	if (!m_Host)
	{
		 return; 
	}

	ENetEvent event{};

	while (enet_host_service(m_Host, &event, 0) > 0) 
	{ 
	switch (event.type)
	{ 
	case ENET_EVENT_TYPE_CONNECT: 
		OnConnect(event.peer); 
		break; 

	case ENET_EVENT_TYPE_RECEIVE: 
		OnReceive( event.peer, event.packet); 
		enet_packet_destroy(event.packet); 
		break; 

	case ENET_EVENT_TYPE_DISCONNECT:
		OnDisconnect(event.peer); 
		break; 

	default: 
		break; 
	} 
	}
}

//=============================================================================
// 接続時
//=============================================================================
void CNetworkManager::OnConnect(ENetPeer* peer)
{ 
	if (peer == m_ServerPeer)
	{
		OutputDebugStringA("[Network] サーバーに接続しました\n");
	}
}

//=============================================================================
// 受信
//=============================================================================
void CNetworkManager::OnReceive( ENetPeer* peer, ENetPacket* packet)
{ 
	if (!packet)
	{ 
		return; 
	} 
	
	if (packet->dataLength < sizeof(Network::PacketHeader))
	{
		return; 
	}
	
	Network::PacketHeader header{};
	std::memcpy( &header, packet->data, sizeof(header)); 
	
	if (header.type == Network::PacketType::Welcome)
	{
		if (packet->dataLength < sizeof(Network::WelcomePacket))
		{
			return;
		}

		Network::WelcomePacket welcome{};
		std::memcpy(&welcome, packet->data, sizeof(welcome));
		m_LocalPlayerId = welcome.playerId;
		m_IsConnected = true;

		char debugMsg[256];

		sprintf_s(
			debugMsg,
			"[Network] 割り当てられたプレイヤーID = %u\n",
			m_LocalPlayerId);

		OutputDebugStringA(debugMsg);

		//std::printf( "[Network] Assigned PlayerID = %u\n", m_LocalPlayerId); 
	}
	else if (header.type == Network::PacketType::Snapshot)
	{
		if (packet->dataLength < sizeof(Network::SnapshotPacket))
		{
			return;
		}

		Network::SnapshotPacket snapshot{};
		std::memcpy(&snapshot, packet->data, sizeof(snapshot));

		if (snapshot.playerCount > Network::MAX_PLAYERS)
		{
			return;
		}

		std::memset(m_HasPlayerState, 0, sizeof(m_HasPlayerState));
		m_ActivePlayerIds.clear();

		for (uint8_t i = 0; i < snapshot.playerCount; ++i)
		{
			const Network::PlayerState& state = snapshot.players[i];
			if (state.playerId >= Network::MAX_PLAYERS)
			{
				continue;
			}
			m_PlayerStates[state.playerId] = state;
			m_HasPlayerState[state.playerId] = true;
			m_ActivePlayerIds.push_back(state.playerId);
		}
	}
	else if (header.type == Network::PacketType::JoinAccepted)
	{
		if (packet->dataLength < sizeof(Network::JoinAcceptedPacket))
		{
			return;
		}

		Network::JoinAcceptedPacket response{};
		std::memcpy(&response, packet->data, sizeof(response));
		if (response.playerId >= Network::MAX_PLAYERS)
		{
			return;
		}

		if (m_LocalPlayerId >= Network::MAX_PLAYERS || m_LocalPlayerId != response.playerId)
		{
			return;
		}

		m_LocalPlayerId = response.playerId;
		m_IsJoined = true;

		OutputDebugStringA("[Network] Join accepted\n");
	}


	else if (header.type == Network::PacketType::JoinRejected)
	{
		if (packet->dataLength < sizeof(Network::JoinRejectedPacket))
		{
			return;
		}

		Network::JoinRejectedPacket response{};

		std::memcpy(
			&response,
			packet->data,
			sizeof(response)
		);

		m_IsJoined = false;

		if (response.reason == static_cast<uint8_t>(Network::JoinRejectReason::ServerFull))
		{
			OutputDebugStringA("[Network] サーバーが満員です\n");
		}
	}
	else if (header.type == Network::PacketType::PlayerReady)
	{
		if (packet->dataLength < sizeof(Network::PlayerReadyPacket))
		{
			return;
		}

		Network::PlayerReadyPacket readyPacket{};
		std::memcpy(&readyPacket, packet->data, sizeof(readyPacket));

		const uint8_t playerId = readyPacket.playerId;

		if (playerId >= Network::MAX_PLAYERS)
		{
			return;
		}

		// プレイヤーの準備状態を保存
		m_PlayerReady[readyPacket.playerId] = readyPacket.isReady;

		// ゲーム側に通知するためのキューに入れる
		m_PlayerReadyQueue.push({
			readyPacket.playerId,
			readyPacket.isReady
			});
	}
	else if (header.type == Network::PacketType::PlayerSkipWaiting)
	{
		if (packet->dataLength < sizeof(Network::PlayerSkipPacket))
		{
			return;
		}

		Network::PlayerSkipPacket skipPacket{};
		std::memcpy(&skipPacket, packet->data, sizeof(skipPacket));

		const uint8_t playerId = skipPacket.playerId;

		if (playerId >= Network::MAX_PLAYERS)
		{
			return;
		}

		// プレイヤーのスキップ状態を保存
		m_PlayerSkipWaiting[skipPacket.playerId] = skipPacket.isSkipWaiting;

		// ゲーム側に通知するためのキューに入れる
		m_PlayerSkipQueue.push({
			skipPacket.playerId,
			skipPacket.isSkipWaiting
			});
	}
	else if (header.type == Network::PacketType::TutorialSkip)
	{
		// チュートリアルスキップを受信
		m_IsTutorialSkipped = true;

		std::printf("[Network] チュートリアルスキップ\n");
	}
	else if (header.type == Network::PacketType::GameStart)
	{
		if (packet->dataLength < sizeof(Network::GameStartPacket))
		{
			return;
		}

		// ゲーム開始通知を受信
		m_IsGameReady = true;
		m_IsGameInProgress = true;

		std::printf("[Network] ゲーム開始\n");
	}
	else if (header.type == Network::PacketType::RoundFinish)
	{
		if (packet->dataLength < sizeof(Network::RoundFinishPacket)) return;
		m_IsRoundFinish = true;
	}
	else if (header.type == Network::PacketType::GameFinish)
	{
		if (packet->dataLength < sizeof(Network::GameFinishPacket))
		{
			return;
		}

		// ゲーム終了通知を受信
		m_IsGameFinish = true;
		m_IsGameInProgress = false;

		std::printf("[Network] ゲーム終了\n");
	}
	else if (header.type == Network::PacketType::PlayerLeft)
	{
		if (packet->dataLength < sizeof(Network::PlayerLeftPacket))
		{
			return;
		}
	
		Network::PlayerLeftPacket leftPacket{};
	
		std::memcpy(&leftPacket, packet->data, sizeof(leftPacket));
	
		const uint8_t playerId = leftPacket.playerId;
	
		if (playerId >= Network::MAX_PLAYERS)
		{
			return;
		}
	
		// 状態キャッシュを無効化
		m_HasPlayerState[playerId] = false;
		m_PlayerReady[playerId] = false;
		m_PlayerSkipWaiting[playerId] = false;
		m_ActivePlayerIds.erase(
			std::remove(m_ActivePlayerIds.begin(), m_ActivePlayerIds.end(), playerId),
			m_ActivePlayerIds.end());
	
		char debugMsg[256];

		sprintf_s(
			debugMsg,
			"[Network] Player %u がゲームを離れました\n",
			playerId);

		OutputDebugStringA(debugMsg);

		// ゲーム側でプレイヤーを削除できるように記録する
		m_LeftPlayerId = playerId;
		m_PlayerLeftQueue.push(playerId);
		m_HasPlayerLeft = true;
	}
	else if (header.type == Network::PacketType::PointCircleScored)
	{
		if (packet->dataLength < sizeof(Network::PointCircleScoredPacket))
		{
			return;
		}

		Network::PointCircleScoredPacket input{};
		std::memcpy(&input, packet->data, sizeof(input));

		PointCircleScoredInfo info{};
		info.BasketId = input.basketId;
		info.CircleId = input.circleId;

		// 削除通知をキューに追加
		m_PointCircleScoredQueue.push(info);
	}
	else if (header.type == Network::PacketType::PlayerScore)
	{
		if (packet->dataLength < sizeof(Network::PlayerScorePacket))
		{
			return;
		}

		Network::PlayerScorePacket scorePacket{};
		if (m_IsPlayerScoresReceived) m_PreviousPlayerScores = m_PlayerScores;

		std::memcpy(
			&scorePacket,
			packet->data,
			sizeof(scorePacket)
		);

		m_PlayerScores.clear();

		for (uint8_t i = 0; i < scorePacket.playerCount; ++i)
		{
			m_PlayerScores.push_back(scorePacket.players[i]);
		}

		m_IsPlayerScoresReceived = true;
	}
}

//=============================================================================
// 切断
//=============================================================================
void CNetworkManager::OnDisconnect(ENetPeer* peer)
{
	if (peer != m_ServerPeer)
	{
		return;
	}

	m_ServerPeer = nullptr;

	// 接続状態をリセット
	m_IsConnected = false;
	m_IsJoined = false;
	m_IsGameReady = false;
	m_IsGameFinish = false;
	 m_IsRoundFinish = false;
	m_IsGameInProgress = false;
	m_IsTutorialSkipped = false;

	// ローカルプレイヤーIDを初期化
	m_LocalPlayerId = 255;

	// プレイヤー情報を初期化
	for (uint8_t i = 0; i < Network::MAX_PLAYERS; ++i)
	{
		m_HasPlayerState[i] = false;
		m_PlayerStates[i] = {};
		m_PlayerReady[i] = false;
		m_PlayerSkipWaiting[i] = false;
		//m_PlayerGoalReached[i] = false;
	}

	// 参加プレイヤー情報を初期化
	m_ActivePlayerIds.clear();
	while (!m_PlayerLeftQueue.empty()) m_PlayerLeftQueue.pop();
	m_HasPlayerLeft = false;
	m_LeftPlayerId = 255;

	// 受信キューを初期化
	while (!m_PlayerReadyQueue.empty()) m_PlayerReadyQueue.pop();
	while (!m_PlayerSkipQueue.empty()) m_PlayerSkipQueue.pop();
	while (!m_PointCircleScoredQueue.empty()) m_PointCircleScoredQueue.pop();
	m_IsPlayerScoresReceived = false;

	OutputDebugStringA("[Network] サーバーから切断されました\n");
}

//=============================================================================
// プレイヤー入力を送る
//=============================================================================
void CNetworkManager::SendPlayerInput(float moveX, float moveY, float moveZ)
{ 	
	if (!m_ServerPeer) 
	{ 
		return; 
	}
	
	if (!m_IsConnected) 
	{ 
		return; 
	} 
	
	static uint32_t sequence = 0; 
	Network::PlayerInputPacket packet{}; 
	packet.header.type = Network::PacketType::PlayerInput; 
	packet.header.size = sizeof(packet);
	packet.moveX = moveX; 
	packet.moveY = moveY; 
	packet.moveZ = moveZ; 
	packet.sequence = sequence++; 
	ENetPacket* enetPacket = enet_packet_create(&packet, sizeof(packet), 0);
	
	if (!enetPacket) 
	{ 
		return;
	} 
	
	enet_peer_send( m_ServerPeer, 0, enetPacket); enet_host_flush(m_Host); 
}

//=============================================================================
// プレイヤートランスフォームを送る
//=============================================================================
void CNetworkManager::SendPlayerTransform(const D3DXVECTOR3& position, const D3DXVECTOR3& rotation, const D3DXQUATERNION& quaternion)
{
	if (!m_ServerPeer)
	{
		return;
	}

	Network::PlayerTransformPacket packet{};

	packet.header.type = Network::PacketType::PlayerTransform;
	packet.header.size = sizeof(packet);

	packet.posX = position.x;
	packet.posY = position.y;
	packet.posZ = position.z;

	packet.rotX = rotation.x;
	packet.rotY = rotation.y;
	packet.rotZ = rotation.z;

	packet.quatX = quaternion.x;
	packet.quatY = quaternion.y;
	packet.quatZ = quaternion.z;
	packet.quatW = quaternion.w;

	ENetPacket* enetPacket = enet_packet_create(&packet, sizeof(packet), 0);

	if (enetPacket)
	{
		enet_peer_send(m_ServerPeer, 0, enetPacket);
	}
}

//=============================================================================
// 参加要求送信
//=============================================================================
bool CNetworkManager::SendJoinRequest(D3DXVECTOR3 pos,D3DXVECTOR3 rot)
{
	if (!m_Host || !m_ServerPeer)
	{
		return false;
	}

	if (!m_IsConnected || m_IsJoined)
	{
		return false;
	}

	if (m_LocalPlayerId >= Network::MAX_PLAYERS)
	{
		return false;
	}

	Network::JoinRequestPacket packet{};

	packet.header.type = Network::PacketType::JoinRequest;
	packet.header.size = sizeof(packet);

	packet.spawnX = pos.x;
	packet.spawnY = pos.y;
	packet.spawnZ = pos.z;

	packet.spawnRotX = D3DXToRadian(rot.x);
	packet.spawnRotY = D3DXToRadian(rot.y);
	packet.spawnRotZ = D3DXToRadian(rot.z);

	ENetPacket* enetPacket =
		enet_packet_create(
			&packet,
			sizeof(packet),
			ENET_PACKET_FLAG_RELIABLE
		);

	if (!enetPacket)
	{
		return false;
	}

	if (enet_peer_send(
		m_ServerPeer,
		0,
		enetPacket) != 0)
	{
		enet_packet_destroy(enetPacket);
		return false;
	}

	enet_host_flush(m_Host);

	OutputDebugStringA("[Network] 参加要求を送信しました\n");
	return true;
}

//=============================================================================
// ゴール判定送信
//=============================================================================
void CNetworkManager::SendPlayerGoal(void)
{
	if (!m_Host || !m_ServerPeer || !m_IsJoined)
	{
		return;
	}

	Network::PlayerGoalPacket  packet{};

	packet.header.type = Network::PacketType::PlayerGoal;
	packet.header.size = sizeof(packet);
	packet.playerId = m_LocalPlayerId;

	ENetPacket* sendPacket = enet_packet_create(
		&packet,
		sizeof(packet),
		ENET_PACKET_FLAG_RELIABLE
	);

	if (sendPacket)
	{
		enet_peer_send(m_ServerPeer, 0, sendPacket);
		enet_host_flush(m_Host);
	}
}

//=============================================================================
// プレイヤー状態の入力
//=============================================================================
bool CNetworkManager::GetPlayerState(uint8_t playerId, Network::PlayerState& outState) const
{ 
	if (playerId >= Network::MAX_PLAYERS) 
	{ 
		return false; 
	} 
	
	if (!m_HasPlayerState[playerId])
	{ 
		return false; 
	} 
	
	outState = m_PlayerStates[playerId]; 
	
	return true; 
}

//=============================================================================
// プレイヤーがゲームを離れたか
//=============================================================================
bool CNetworkManager::ConsumePlayerLeft(uint8_t& playerId)
{
	if (m_PlayerLeftQueue.empty())
	{
		return false;
	}

	playerId = m_PlayerLeftQueue.front();
	m_PlayerLeftQueue.pop();
	return true;
}

//=============================================================================
// ゲーム参加状態のリセット
//=============================================================================
void CNetworkManager::ResetGameSession(void)
{
	m_IsGameInProgress = false;
	// ゲーム状態
	m_IsGameReady = false;
	m_IsGameFinish = false;
	 m_IsRoundFinish = false;

	// ローカルプレイヤーID
	m_LocalPlayerId = 255;

	// プレイヤー状態
	for (uint8_t i = 0; i < Network::MAX_PLAYERS; ++i)
	{
		m_HasPlayerState[i] = false;
		m_PlayerStates[i] = {};
		//m_PlayerReady[i] = false;
		//m_PlayerGoalReached[i] = false;
	}
}

//=============================================================================
// 準備完了か
//=============================================================================
bool CNetworkManager::IsPlayerReady(uint8_t playerId) const
{
	if (playerId >= Network::MAX_PLAYERS)
	{
		return false;
	}

	return m_PlayerReady[playerId];
}

//=============================================================================
// スキップ待ちか
//=============================================================================
bool CNetworkManager::IsPlayerSkipWaiting(uint8_t playerId) const
{
	if (playerId >= Network::MAX_PLAYERS)
	{
		return false;
	}

	return m_PlayerSkipWaiting[playerId];
}

//=============================================================================
// 全参加プレイヤーの準備完了確認
//=============================================================================
bool CNetworkManager::IsAllPlayersReady(void) const
{
	// サーバーから受け取った参加プレイヤー一覧
	const auto& playerIds = GetActivePlayerIds();

	// 参加者がいなければ開始しない
	if (playerIds.empty())
	{
		return false;
	}

	for (uint8_t playerId : playerIds)
	{
		if (playerId >= Network::MAX_PLAYERS)
		{
			continue;
		}

		// 参加プレイヤーが未準備ならfalse
		if (!m_PlayerReady[playerId])
		{
			return false;
		}
	}

	return true;
}

//=============================================================================
// 全参加プレイヤーのチュートリアルスキップ待ち確認
//=============================================================================
bool CNetworkManager::IsAllPlayersSkipWaiting(void) const
{
	// サーバーから受け取った参加プレイヤー一覧
	const auto& playerIds = GetActivePlayerIds();

	// 参加者がいなければ開始しない
	if (playerIds.empty())
	{
		return false;
	}

	for (uint8_t playerId : playerIds)
	{
		if (playerId >= Network::MAX_PLAYERS)
		{
			continue;
		}

		// 参加プレイヤーが未準備ならfalse
		if (!m_PlayerSkipWaiting[playerId])
		{
			return false;
		}
	}

	return true;
}

//=============================================================================
// プレイヤーの準備状態を送信
//=============================================================================
void CNetworkManager::SendPlayerReady(bool isReady)
{
	if (!m_IsConnected || !m_IsJoined)
	{
		return;
	}

	Network::PlayerReadyPacket packet{};

	packet.header.type = Network::PacketType::PlayerReady;
	packet.header.size = sizeof(packet);

	packet.isReady = isReady;

	ENetPacket* sendPacket = enet_packet_create(
		&packet,
		sizeof(packet),
		ENET_PACKET_FLAG_RELIABLE);

	if (sendPacket)
	{
		enet_peer_send(m_ServerPeer, 0, sendPacket);
	}
}

//=============================================================================
// プレイヤーのスキップ状態を送信
//=============================================================================
void CNetworkManager::NotifyTutorialStarted(void)
{
	if (!m_Host || !m_ServerPeer || !m_IsConnected || !m_IsJoined)
	{
		return;
	}

	Network::SessionStartedPacket packet{};
	packet.header.type = Network::PacketType::SessionStarted;
	packet.header.size = sizeof(packet);
	ENetPacket* sendPacket = enet_packet_create(&packet, sizeof(packet), ENET_PACKET_FLAG_RELIABLE);
	if (sendPacket)
	{
		enet_peer_send(m_ServerPeer, 0, sendPacket);
		enet_host_flush(m_Host);
	}
}

void CNetworkManager::SendPlayerSkipWaiting(bool isWaiting)
{
	if (!m_IsConnected || !m_IsJoined)
	{
		return;
	}

	Network::PlayerSkipPacket packet{};

	packet.header.type = Network::PacketType::PlayerSkipWaiting;
	packet.header.size = sizeof(packet);

	packet.isSkipWaiting = isWaiting;

	ENetPacket* sendPacket = enet_packet_create(
		&packet,
		sizeof(packet),
		ENET_PACKET_FLAG_RELIABLE);

	if (sendPacket)
	{
		enet_peer_send(m_ServerPeer, 0, sendPacket);
	}
}

//=============================================================================
// 準備状態をキューから取り出す
//=============================================================================
bool CNetworkManager::PopPlayerReady(PlayerReadyInfo& info)
{
	if (m_PlayerReadyQueue.empty())
	{
		return false;
	}

	info = m_PlayerReadyQueue.front();
	m_PlayerReadyQueue.pop();

	return true;
}

//=============================================================================
// スキップ状態をキューから取り出す
//=============================================================================
bool CNetworkManager::PopPlayerSkipWaiting(PlayerSkipInfo& info)
{
	if (m_PlayerSkipQueue.empty())
	{
		return false;
	}

	info = m_PlayerSkipQueue.front();
	m_PlayerSkipQueue.pop();

	return true;
}

//=============================================================================
// 得点状態をキューから取り出す
//=============================================================================
bool CNetworkManager::PopPointCircleScored(PointCircleScoredInfo& info)
{
	if (m_PointCircleScoredQueue.empty())
	{
		return false;
	}

	info = m_PointCircleScoredQueue.front();
	m_PointCircleScoredQueue.pop();

	return true;
}

//=============================================================================
// 得点サークル獲得通知
//=============================================================================
void CNetworkManager::SendPointCircleScored(uint32_t basketId, uint32_t circleId)
{
	if (!m_IsConnected || !m_IsJoined || !m_ServerPeer)
	{
		return;
	}

	Network::PointCircleScoredPacket packet{};

	packet.header.type = Network::PacketType::PointCircleScored;
	packet.header.size = sizeof(packet);
	packet.basketId = basketId;
	packet.circleId = circleId;

	ENetPacket* sendPacket = enet_packet_create(
		&packet,
		sizeof(packet),
		ENET_PACKET_FLAG_RELIABLE);

	if (sendPacket)
	{
		enet_peer_send(m_ServerPeer, 0, sendPacket);
		enet_host_flush(m_Host);
	}
}

//=============================================================================
// 得点通知
//=============================================================================
void CNetworkManager::SendAddScore(int point)
{
	Network::AddScorePacket packet{};

	packet.header.type = Network::PacketType::AddScore;
	packet.header.size = sizeof(packet);
	packet.point = point;

	ENetPacket* sendPacket = enet_packet_create(
		&packet,
		sizeof(packet),
		ENET_PACKET_FLAG_RELIABLE);

	if (sendPacket)
	{
		enet_peer_send(m_ServerPeer, 0, sendPacket);
		enet_host_flush(m_Host);
	}
}