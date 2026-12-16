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
		FADE_NONE = 0,    // 何もしていない状態
		FADE_IN,          // フェードイン状態
		FADE_OUT,         // フェードアウト状態
		FADE_MAX
	}FadeState;

	CFade();
	~CFade();

	HRESULT Init(void);
	void	Update(void);
	void	Draw(void);
	void	SpawnUI(int n);
	void	UpdateUISlideIn(void);
	void	UpdateUISlideOut(void);

	void StartFadeOut(CScene::Mode next);

	FadeState GetFade(void) { return m_State; }

private:

	struct UIEntry
	{
		CGameObject* backObject = nullptr;
		CGameObject* backObject2 = nullptr;
		CGameObject* backObject3 = nullptr;
		D3DXVECTOR2 backObjectPos = { 0.0f, 0.0f };
		D3DXVECTOR2 backObjectPos2 = { 0.0f, 0.0f };
		D3DXVECTOR2 backObjectPos3 = { 0.0f, 0.0f };
		float delay = 0.0f;
	};

private:
	static constexpr float	FHD_WIDTH	= 1920.0f;	// 画面の幅
	static constexpr float	FHD_HEIGHT	= 1080.0f;	// 画面の高さ
	static constexpr float	FADE_SPEED	= 0.03f;	// フェードスピード

	static constexpr float SLIDEIN_GOAL = 0.2f;
	static constexpr float SLIDEOUT_GOAL = 1.4f;
	static constexpr float REVEAL_OFFSET = 0.4f;
	static constexpr float REVEAL_STAGGER = 0.18f;
	static constexpr float REVEAL_DURATION = 0.8f;

	std::vector<UIEntry> m_UIEntries;
	ComPtr<IDirect3DVertexBuffer9>	m_pVtxBuff;				// 頂点バッファ
	FadeState						m_State;				// 状態
	CScene::Mode					m_NextMode;				// 次のモード
	float							m_Alpha;
	float m_RevealElapsed = 0.0f;
};

#endif