//=============================================================================
//
// 通信プロトコル [NetWorkProtocol.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _NETWORK_PROTOCOL_H_// このマクロ定義がされていなかったら
#define _NETWORK_PROTOCOL_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************


//*****************************************************************************
// 名前空間 Network
//*****************************************************************************
namespace Network 
{
	constexpr uint8_t MAX_PLAYERS	= 4;
	constexpr uint16_t DEFAULT_PORT = 22333;
	
	//============================================================ 
	// パケットタイプ
	//============================================================ 
	enum class PacketType : uint8_t
	{ 
		Welcome = 1,
		PlayerInput,
		PlayerTransform,
		Snapshot, 
		Disconnect,
		JoinRequest,
		JoinAccepted,
		JoinRejected,
		PlayerReady,
		PlayerSkipWaiting,
		TutorialSkip,
		GameStart,
		AddScore,
		PlayerScore,
		PlayerGoal,
		GameFinish,
		PointCircleScored,
		PlayerLeft,
		SessionStarted,
	RoundFinish
	}; 
	
	enum class JoinRejectReason : uint8_t
	{
		ServerFull = 0,
		GameInProgress,
		AlreadyJoined
	};

	//============================================================
	// パケットヘッダー
	//============================================================ 
#pragma pack(push, 1) 
	struct PacketHeader
	{ 
		PacketType type; 
		uint16_t size; 
	};
	
	//============================================================
	// Welcome 
	// サーバー → クライアント
	//============================================================ 
	struct WelcomePacket
	{ 
		PacketHeader header; 
		uint8_t playerId; 
	}; 
	
   //============================================================
   // プレイヤー参加要求
   // クライアント → サーバー
   //============================================================
	struct JoinRequestPacket
	{
		PacketHeader header;

		float spawnX;
		float spawnY;
		float spawnZ;

		float spawnRotX;
		float spawnRotY;
		float spawnRotZ;
	};

	//============================================================
	// 参加確定
	// サーバー → クライアント
	//============================================================
	struct JoinAcceptedPacket
	{
		PacketHeader header;
		uint8_t playerId;
	};

	//============================================================
	// 参加拒否
	// サーバー → クライアント
	//============================================================
	struct JoinRejectedPacket
	{
		PacketHeader header;
		uint8_t reason;
	};

	//============================================================
	// 準備
	// 
	//============================================================
	struct PlayerReadyPacket
	{
		PacketHeader header;
		uint8_t playerId = 255;
		bool isReady = false;
	};

	//============================================================
	// スキップ
	// 
	//============================================================
	struct PlayerSkipPacket
	{
		PacketHeader header;
		uint8_t playerId = 255;
		bool isSkipWaiting = false;
	};

	//============================================================
	// ゲーム開始
	// サーバー → 全クライアント
	//============================================================
	struct GameStartPacket
	{
		PacketHeader header;
	};

	struct SessionStartedPacket
	{
		PacketHeader header;
	};

	//============================================================
	// ゴール
	// クライアント → サーバー
	//============================================================
	struct PlayerGoalPacket
	{
		PacketHeader header;
		uint8_t playerId;
	};

	//============================================================
	// ゲーム終了
	// サーバー → 全クライアント
	//============================================================
	struct GameFinishPacket
	{
		PacketHeader header;
	};

	struct RoundFinishPacket
	{
		PacketHeader header{};
		uint8_t completedRound = 0;
	};

	//============================================================
	// プレイヤー削除
	// サーバー → 全クライアント
	//============================================================
	struct PlayerLeftPacket
	{
		PacketHeader header;
		uint8_t playerId;
	};

	//============================================================
	// 得点サークル
	// 
	//============================================================
	struct PointCircleScoredPacket
	{
		PacketHeader header{};
		uint8_t playerId = 255;
		uint32_t basketId = 0;
		uint32_t circleId = 0;
	};

	//============================================================
	// 得点通知
	//============================================================
	struct AddScorePacket
	{
		PacketHeader header{};
		int point = 0;
	};

	//============================================================
	// 得点情報
	//============================================================
	struct PlayerScoreInfo
	{
		uint8_t playerId = 255;
		int score = 0;
	};

	struct PlayerScorePacket
	{
		PacketHeader header{};

		uint8_t playerCount = 0;
		PlayerScoreInfo players[Network::MAX_PLAYERS]{};
	};

	//============================================================
	// プレイヤー入力
	// クライアント → サーバー
	//============================================================ 
	struct PlayerInputPacket 
	{ 
		PacketHeader header; 
		float moveX; 
		float moveY; 
		float moveZ; 
		uint32_t sequence; 
	}; 
	
	//============================================================
	// プレイヤートランスフォーム
	// クライアント → サーバー
	//============================================================ 
	struct PlayerTransformPacket
	{
		PacketHeader header;

		float posX;
		float posY;
		float posZ;

		float rotX;
		float rotY;
		float rotZ;

		float quatX;
		float quatY;
		float quatZ;
		float quatW;
	};

	//============================================================ 
	// プレイヤー状態
	//============================================================ 
	struct PlayerState 
	{
		uint8_t playerId; 
		float posX; 
		float posY;
		float posZ;
		float rotX;
		float rotY;
		float rotZ;
		float quatX;
		float quatY;
		float quatZ;
		float quatW;
		float velocityX;
		float velocityY; 
		float velocityZ; 
		uint8_t isMoving;
	}; 
	
	//============================================================
	// スナップショット
	// Server -> Clients 
	//============================================================ 
	struct SnapshotPacket 
	{ 
		PacketHeader header; 
		uint8_t playerCount;
		PlayerState players[MAX_PLAYERS]; 
	}; 
#pragma pack(pop) 
	static_assert(sizeof(PacketHeader) == 3, "PacketHeader size error");
}

#endif