//=============================================================================
//
// チュートリアル処理 [Tutorial.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _TUTORIAL_H_// このマクロ定義がされていなかったら
#define _TUTORIAL_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Scene.h"
#include "State.h"

//*****************************************************************************
// 前方宣言
//*****************************************************************************
class CPauseManager;
class CSky;
class CPlayer;

//*****************************************************************************
// チュートリアルクラス
//*****************************************************************************
class CTutorial : public CScene
{
public:
	CTutorial();
	~CTutorial();

	// プレイヤー生成
	void SpawnPlayer(uint8_t playerId);

	// 指定IDのプレイヤーを検索
	CPlayer* FindPlayerById(uint8_t playerId);

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void SetTutorialCmp(bool flag) { m_IsTutorialCmp = flag; }
	bool IsTutorialCmp(void)const { return m_IsTutorialCmp; }

	CGameObject* GetTutorialUI(void) { return m_pTutorialUI; }
	CGameObject* GetBackUI(void) { return m_pBackUI; }
	CGameObject* GetScoreUI(void) { return m_pScoreUI; }
	CGameObject* GetTutorialNameUI(void) { return m_pTutorial; }

private:
	std::unique_ptr<CSky> m_pSky;

	// 「点」 UI
	CGameObject* m_pPointUI;

	// 背景UI
	CGameObject* m_pBackUI;

	// チュートリアルUI
	CGameObject* m_pTutorialUI;

	// スコアUI
	CGameObject* m_pScoreUI;

	// 「チュートリアル」UI
	CGameObject* m_pTutorial;

	int m_nReadyCount;		// 準備カウント
	float m_fCount;			// 画面遷移カウント
	bool m_IsGameStart;		// ゲーム開始フラグ
	bool m_IsTutorialCmp;	// チュートリアル完了フラグ

	// ステートを管理するクラスのインスタンス
	StateMachine<CTutorial> m_stateMachine;
};

#endif
