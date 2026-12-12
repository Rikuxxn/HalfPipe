//=============================================================================
//
// 通信マネージャー [NetWorkManager.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _NETWORK_MANAGER_H_// このマクロ定義がされていなかったら
#define _NETWORK_MANAGER_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "NetworkProtocol.h"
#include <enet.h>
#include <queue>

//*****************************************************************************
// 通信マネージャークラス (クライアント)
//*****************************************************************************
class CNetworkManager
{
public: 
	CNetworkManager();
	~CNetworkManager(); 
	
	bool Init	(void);
	void Uninit	(void);
	
	struct PlayerReadyInfo
	{
		uint8_t playerId = 255;
		bool isReady = false;
	};

	struct PlayerSkipInfo
	{
		uint8_t playerId = 255;
		bool isSkipWaiting = false;
	};

	struct PointCircleScoredInfo
	{
		uint32_t BasketId;
		uint32_t CircleId;
	};

	//============================================================ 
	// クライアントからサーバーに接続
	//============================================================ 
	bool Connect(const char* address, uint16_t port = Network::DEFAULT_PORT);
	
	//============================================================ 
	// サーバーから切断
	//============================================================ 
	void Disconnect(void);

	//============================================================ 
	// LAN内のServerを探して接続
	//============================================================ 
	bool FindLANServer(uint16_t port);
	bool IsServerGameInProgress(void) const;

	//============================================================ 
	// 更新 
	//============================================================ 
	void Update(void); 
	
	//============================================================ 
	// 送信 (入力と直接)
	//============================================================ 
	void SendPlayerInput(float moveX, float moveY, float moveZ); 
	void SendPlayerTransform(const D3DXVECTOR3& position, const D3DXVECTOR3& rotation, const D3DXQUATERNION& quaternion);

	//============================================================ 
	// 情報 
	//============================================================ 
	bool	IsConnected				(void) const { return m_IsConnected; }
	bool	IsGameReady				(void) const { return m_IsGameReady; }
	bool	IsGameFinish			(void) const { return m_IsGameFinish; }
	bool IsRoundFinish(void) const { return m_IsRoundFinish; }
	void ResetRoundFinish(void) { m_IsRoundFinish = false; }
	int GetPlayerScore(uint8_t playerId) const
	{
		for (const auto& score : m_PlayerScores)
		{
			if (score.playerId == playerId) return score.score;
		}
		return 0;
	}
	bool	IsGameInProgress		(void) const { return m_IsGameInProgress; }
	void SetGameInProgress(bool active) { m_IsGameInProgress = active; }
	bool	ConsumePlayerLeft		(uint8_t& playerId);
	uint8_t GetLocalPlayerId		(void) const { return m_LocalPlayerId; } 

	const std::vector<uint8_t>& GetActivePlayerIds(void) const { return m_ActivePlayerIds;}

	//============================================================ 
	// クライアントスナップショット
	//============================================================ 
	bool GetPlayerState(uint8_t playerId, Network::PlayerState& outState) const; 

	bool SendJoinRequest(D3DXVECTOR3 pos, D3DXVECTOR3 rot);
	void SendPlayerGoal(void);

	bool IsJoined(void) const {	return m_IsJoined; }

	void ResetJoinState(void) {	m_IsJoined = false;	}
	void ResetGameFinish(void) { m_IsGameFinish = false; }
	void ResetGameSession(void);
	bool IsPlayerReady(uint8_t playerId) const;
	bool IsPlayerSkipWaiting(uint8_t playerId) const;
	bool IsAllPlayersReady(void) const;
	bool IsAllPlayersSkipWaiting(void) const;	// 全員のスキップ待ち確認
	void SendPlayerReady(bool isReady);
	void NotifyTutorialStarted(void);
	void SendPlayerSkipWaiting(bool isWaiting);	// スキップ待ち状態の送信
	bool PopPlayerReady(PlayerReadyInfo& info);
	bool PopPlayerSkipWaiting(PlayerSkipInfo& info);
	bool PopPointCircleScored(PointCircleScoredInfo& info);
	void SendPointCircleScored(uint32_t basketId, uint32_t circleId);
	void SendAddScore(int point);

	// スコア情報を取得
	const std::vector<Network::PlayerScoreInfo>& GetPreviousPlayerScores(void) const { return m_PreviousPlayerScores; }
	
	const std::vector<Network::PlayerScoreInfo>& GetPlayerScores(void) const
	{
		return m_PlayerScores;
	}

	// スコア受信済みか
	bool IsPlayerScoresReceived(void) const
	{
		return m_IsPlayerScoresReceived;
	}

private:

	void		OnConnect			(ENetPeer* peer); 
	void		OnReceive			(ENetPeer* peer, ENetPacket* packet); 
	void		OnDisconnect		(ENetPeer* peer); 

private:
	// 参加中のプレイヤーID
	std::vector<uint8_t> m_ActivePlayerIds;

	ENetPeer*					m_ServerPeer;
	ENetHost*					m_Host;
	uint8_t						m_LocalPlayerId;
	uint8_t						m_LeftPlayerId;
	std::queue<uint8_t> m_PlayerLeftQueue;
	Network::PlayerState		m_PlayerStates[Network::MAX_PLAYERS];
	bool						m_HasPlayerState[Network::MAX_PLAYERS];
	bool						m_IsConnected;
	bool						m_IsJoined;
	bool						m_IsGameReady;
	bool						m_IsGameFinish;
	bool						m_IsGameInProgress = false;
    bool m_IsRoundFinish = false;
	bool						m_IsTutorialSkipped;
	bool						m_HasPlayerLeft;
	bool						m_PlayerReady[Network::MAX_PLAYERS] = {};
	bool						m_PlayerSkipWaiting[Network::MAX_PLAYERS] = {};


	std::queue<PlayerReadyInfo> m_PlayerReadyQueue;
	std::queue<PlayerSkipInfo> m_PlayerSkipQueue;

	std::queue<PointCircleScoredInfo> m_PointCircleScoredQueue;

	// スコア保存用
	std::vector<Network::PlayerScoreInfo> m_PlayerScores;
	std::vector<Network::PlayerScoreInfo> m_PreviousPlayerScores;
	
	bool m_IsPlayerScoresReceived = false;
};

#endif