//=============================================================================
//
// タイトル処理 [Title.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _TITLE_H_// このマクロ定義がされていなかったら
#define _TITLE_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Scene.h"


// 前方宣言
class CSky;


//*****************************************************************************
// タイトルクラス
//*****************************************************************************
class CTitle : public CScene
{
public:
	CTitle();
	~CTitle();

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;
	virtual void ResetLight(void);
	void OnDeviceReset(void) override;

private:

	std::unique_ptr<CSky>	m_pSky;

	// Press UI
	CGameObject* m_pPressUI;

	// TitleLogo UI
	CGameObject* m_pTitleLogoUI;

	CGameObject* m_pGameStartedWarningUI = nullptr;
	int m_GameStartedWarningState = 0;
	float m_GameStartedWarningTimer = 0.0f;
	float m_ServerStatusPollTimer = 0.0f;
	bool m_ConnectAfterWarning = false;
	static constexpr float WARNING_FADE_DURATION = 0.3f;
	static constexpr float WARNING_INPUT_DELAY = 1.0f;
};

#endif
