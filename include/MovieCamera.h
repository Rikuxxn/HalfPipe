//=============================================================================
//
// ムービーカメラ処理 [MovieCamera.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _MOVIE_CAMERA_H_// このマクロ定義がされていなかったら
#define _MOVIE_CAMERA_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "CameraController.h"
#include "Camera.h"

// 前方宣言
class CScene;

//*****************************************************************************
// ムービーカメラクラス
//*****************************************************************************
class CMovieCamera : public ICameraController
{
public:
    CMovieCamera();
    ~CMovieCamera() = default;
    void Uninit(void) override;

    struct KeyFrame
    {
        D3DXVECTOR3 posV;       // 視点
        D3DXVECTOR3 posR;       // 注視点
        D3DXVECTOR3 rotation;   // 向き
        float       distance;   // 距離
        float       duration;   // 次のキーフレームまでの時間
        float       delay;      // このキーフレーム開始前の待ち時間
   
        // 次のーキーフレームへ移動するときのイージング
        bool        continuous = false; // このキーから次のキーへ停止せず移動する
        std::function<float(float)> easing;
    };

    void SetKeyFrames(const std::vector<KeyFrame>& keys);

    void Start(void);
    void Stop(void);
    bool IsPlaying  (void) const { return m_IsPlaying; }
    bool IsEnd      (void) const { return m_IsEnd; }

#ifdef _DEBUG
    void DrawEditor(CameraTransform& transform);
#endif

    void Update(CameraTransform& transform) override;

    // 保存・読み込み
    bool Save(const char* filename);
    bool Load(const char* filename);

private:

    std::string GetEasingName(const std::function<float(float)>& easing);

    std::function<float(float)> GetEasingFunction(const std::string& name);
    void UpdatePointObjects(void);
    void ClearPointObjects(void);

private:
    std::vector<KeyFrame> m_Keys;

    int     m_CurrentKey;
    float   m_CurrentTime;
    bool    m_IsPlaying;
    bool    m_IsEnd;
    size_t  m_SelectedKey = 0;
    CScene* m_pMarkerScene = nullptr;
    bool    m_MarkersInitialized = false;
    std::string m_EditorMessage;
    std::unique_ptr<ICameraController> m_pEditorController;
};

#endif