//=============================================================================
//
// リザルト処理 [Result.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _RESULT_H_// このマクロ定義がされていなかったら
#define _RESULT_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Scene.h"
#include "State.h"

//*****************************************************************************
// 前方宣言
//*****************************************************************************
class CBlockManager;
class CSky;
class CPlayer;
class CGameObject;


//*****************************************************************************
// リザルトクラス
//*****************************************************************************
class CResult : public CScene
{
public:
	CResult();
	~CResult();

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void OnDeviceReset(void) override;

private:

	struct PlayerRanking
	{
		uint8_t playerId;
		int score;
		uint8_t rank;
	};

	// 指定IDのプレイヤーを検索
	CPlayer* FindPlayerById(uint8_t playerId);

	// プレイヤー生成
	void SpawnPlayer(uint8_t playerId, uint8_t rank);

	// スコア生成
	void SpawnScore(const PlayerRanking& ranking);

	void CalculateRanking(void);
	void UpdateRankReveal(void);

	struct ResultUIEntry
	{
		CGameObject* rankObject = nullptr;
		CGameObject* playerIdObject = nullptr;
		CGameObject* scoreObject = nullptr;
		D3DXVECTOR2 rankPosition = { 0.0f, 0.0f };
		D3DXVECTOR2 playerIdPosition = { 0.0f, 0.0f };
		D3DXVECTOR2 scorePosition = { 0.0f, 0.0f };
		float delay = 0.0f;
	};

private:
	std::unique_ptr<CSky>	m_pSky;

	std::vector<PlayerRanking> m_Rankings;

	std::vector<ResultUIEntry> m_ResultUIEntries;
	bool m_IsRankRevealStarted = false;
	float m_RankRevealElapsed = 0.0f;
	static constexpr float RANK_REVEAL_STAGGER = 0.18f;
	static constexpr float RANK_REVEAL_DURATION = 0.8f;
	static constexpr float RANK_REVEAL_OFFSET = 0.4f;

	// 順位ごとのプレイヤー配置位置
	D3DXVECTOR3 m_RankPositions[4] =
	{
		{	0.0f, -1211.0f, 4181.0f }, // 1位
		{ 55.0f, -1228.0f, 4181.0f }, // 2位
		{  -55.0f, -1240.0f, 4181.0f }, // 3位
		{  -130.0f, -1260.0f, 4181.0f }  // 4位
	};

	// 順位ごとの向き
	D3DXVECTOR3 m_RankRotations[4] =
	{
		{ 0.0f, D3DXToRadian(180.0f), 0.0f }, // 1位
		{ 0.0f, D3DXToRadian(180.0f), 0.0f }, // 2位
		{ 0.0f, D3DXToRadian(180.0f), 0.0f }, // 3位
		{ 0.0f, D3DXToRadian(-45.0f), 0.0f }  // 4位
	};

	// ステートを管理するクラスのインスタンス
	StateMachine<CResult> m_stateMachine;
};

#endif
