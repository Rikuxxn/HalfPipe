//=============================================================================
//
// 三人称カメラ処理 [ThirdPersonCamera.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _THIRD_PERSON_CAMERA_H_// このマクロ定義がされていなかったら
#define _THIRD_PERSON_CAMERA_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "CameraController.h"
#include "Camera.h"

//*****************************************************************************
// 三人称カメラクラス
//*****************************************************************************
class CThirdPersonCamera : public ICameraController
{
public:
    CThirdPersonCamera();
    ~CThirdPersonCamera() override = default;

    void Update(CameraTransform& transform) override;
    bool IsLandingView(void) const { return m_JumpCameraTime > 1.5f; }

private:

    // プレイヤー基準のカメラ位置と視線を同時に計算する。
    void SetFollowView(CameraTransform& transform, const D3DXVECTOR3& playerPos,
        float distance, float height, float landingWeight, float deltaTime);

    // 向き更新
    void UpdateCameraRotation(CameraTransform& transform);

    void CameraWithGamepad(CameraTransform& transform, float stickX, float stickY);

    // カメラの壁貫通防止
    float AdjustCameraPosition(D3DXVECTOR3& eye, D3DXVECTOR3& offset, float deltaTime);

private:
    static constexpr float LANDING_HOLD_TIME   = 0.20f; // 着地後に見下ろす時間（秒）
    static constexpr float LANDING_RETURN_TIME = 0.70f; // 後方視点へ戻す時間（秒）
    static constexpr float LANDING_DISTANCE    = 130.0f; // 見下ろし中の水平距離
    static constexpr float LANDING_HEIGHT      = 115.0f; // プレイヤーからの高さ
    static constexpr float MAX_TURN_SPEED      = D3DX_PI * 0.75f; // 1秒あたり135度
    static constexpr float PLAYER_EYE          = 50.0f;
    static constexpr float CAMERA_RADIUS       = 10.0f;
    static constexpr float FAST_TURN_SPEED     = D3DX_PI * 4.0f / 3.0f; // 高速時は毎秒240度まで
    static constexpr float BOOST_START_SPEED   = 320.0f;
    static constexpr float BOOST_FULL_SPEED    = 700.0f;
    static constexpr float LANDING_TILT        = D3DX_PI / 12.0f; // プレイヤーを見る角度からさらに15度下げる

    D3DXVECTOR3 m_PreviousPlayerPos = INIT_VEC3;
    bool m_HasPlayerPos = false;
    float m_FollowBoost = 0.0f;
    float m_LandingReturnRemaining = 0.0f;
    bool m_HasGroundFollow = false;
    float m_CameraYaw = 0.0f;
    float m_CameraDistance = 0.0f;
    float m_CameraHeight = 0.0f;
    float m_LandingYawOffset = 0.0f;
    float m_LandingPitchOffset = 0.0f;
    float m_ClearanceRatio = 1.0f;
    float m_SlopeLift = 0.0f;
    D3DXVECTOR3 m_GroundFollowPosition = INIT_VEC3;

    float       m_fDistance;
    float       m_JumpCameraTime;
    D3DXVECTOR3 m_LastMoveDirection;
    D3DXVECTOR3 m_JumpCameraDirection;
};

#endif