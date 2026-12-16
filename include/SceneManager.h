//=============================================================================
//
// シーンマネージャー処理 [SceneManager.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _SCENE_MANAGER_H_// このマクロ定義がされていなかったら
#define _SCENE_MANAGER_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Scene.h"


//*****************************************************************************
// シーンマネージャークラス
//*****************************************************************************
class CSceneManager
{
private:

    std::unique_ptr<CScene> m_CurrentScene;

    // フェード専用シーン
    std::unique_ptr<CScene> m_FadeScene;

    CScene::Mode            m_Mode;

public:
    CSceneManager();
    ~CSceneManager();

    HRESULT Init(CScene::Mode mode);
    void    Uninit(void);
    void    Update (void);
    void    Draw   (void);
    void    Draw3D (void);
    void    Draw2D (void);
    void    DrawShadow(void);

    void            SetMode (CScene::Mode mode);
    CScene*         GetScene(void) const { return m_CurrentScene.get(); }
    CScene*         GetFadeScene(void) { return m_FadeScene.get(); }
    CScene::Mode    GetMode (void) const { return m_Mode; }
};

#endif