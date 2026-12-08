//=============================================================================
//
// シーンのレンダーターゲット処理 [SceneTexture.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _SceneTexture_H_// このマクロ定義がされていなかったら
#define _SceneTexture_H_// 2重インクルード防止のマクロ定義

#include <d3d9.h>

//*****************************************************************************
// インクルードファイル
//*****************************************************************************


// 前方宣言
class CRenderTarget;


//*****************************************************************************
// シーンテクスチャクラス
//*****************************************************************************
class CSceneTexture
{
public:
    CSceneTexture();
    ~CSceneTexture();

    HRESULT Init(void);

    void Begin(void);
    void End(void);

    IDirect3DTexture9* GetSceneTexture(void) const;

    // デバイスリセット時
    void OnLostDevice(void);
    void OnResetDevice(void);

private:
    std::unique_ptr<CRenderTarget> m_RenderTarget;
    D3DVIEWPORT9 m_BackupViewport{};
    bool m_HasBackupViewport = false;
};

#endif