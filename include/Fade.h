//=============================================================================
//
// フェード処理 [Fade.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _FADE_H_// このマクロ定義がされていなかったら
#define _FADE_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Scene.h"

// 前方宣言
class CGameObject;


//*****************************************************************************
// フェードクラス
//*****************************************************************************
class CFade
{
public:
	// 状態
	typedef enum
	{
		FADE_NONE = 0,
		FADE_SLIDE_IN,
		FADE_IN_LOGO,
		FADE_WAIT_CHANGE,
		FADE_SLIDE_OUT,
		FADE_MAX
	} FadeState;

	CFade();
	~CFade();

	HRESULT Init(void);
	void	Update(void);
	void	SpawnUI(int n, const std::string& path);
	void	UpdateUISlideIn(void);
	void	UpdateUISlideOut(void);

	void StartFadeOut(CScene::Mode next);

	FadeState GetFade(void) { return m_State; }

private:

	struct UIEntry
	{
		CGameObject* backObject = nullptr;

		D3DXVECTOR2 startPos = { 0.0f, 0.0f };
		D3DXVECTOR2 centerPos = { 0.0f, 0.0f };
		D3DXVECTOR2 endPos = { 0.0f, 0.0f };

		float delay = 0.0f;
	};

private:
	static constexpr float SLIDE_START_X = -0.7f;
	static constexpr float SLIDE_CENTER_X = 0.5f;
	static constexpr float SLIDE_END_X = 1.7f;

	static constexpr float SLIDE_STAGGER = 0.2f;
	static constexpr float SLIDE_DURATION = 0.8f;
	static constexpr float LOGO_FADE_DURATION = 0.3f;
	static constexpr float CHANGE_DELEY_TIME = 1.5f;

	std::vector<UIEntry>			m_UIEntries;
	CGameObject*					m_Logo;					// 画面真ん中に表示するロゴ
	FadeState						m_State;				// 状態
	CScene::Mode					m_NextMode;				// 次のモード
	float							m_RevealElapsed;		// 時間
	float							m_LogoFadeTimer;		// ロゴのフェード時間
	float							m_ChangeWaitTimer;		// 遷移までの遅延時間
};

#endif