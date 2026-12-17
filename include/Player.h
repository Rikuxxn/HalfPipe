//=============================================================================
//
// プレイヤー処理 [Player.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _PLAYER_H_// このマクロ定義がされていなかったら
#define _PLAYER_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "GameObject.h"
#include "State.h"

//*****************************************************************************
// プレイヤークラス
//*****************************************************************************
class CPlayer : public CGameObject
{
public:
    CPlayer();
    virtual ~CPlayer();

    static constexpr float SPEED        = 180.0f;	// 通常移動時スピード

    HRESULT Init            (void) override;
    HRESULT ConnectInit     (void);
    HRESULT TutorialInit    (void);
    HRESULT ResultInit      (void);
    void    Update          (void) override;
    void    SetIsAutoMove   (bool flag);
    void    PlayJumpEffect(void);

    CGameObject* GetBallCountUI(void) { return m_pSnowBallIconUI; }

    StateMachine<CPlayer>& GetStateMachine(void) { return m_stateMachine; }

#ifdef _DEBUG
    // Imguiのデバッグ描画
    void DrawDebugGUI(void) override;

#endif

    // 入力データ構造体
    struct InputData
    {
        D3DXVECTOR3 moveDir;	// 前後移動ベクトル
    };

    void SetControlFlag(bool flag);

    InputData GatherInput(void);

    bool IsMoving(void) const { return m_bIsMoving; }

    // ステート用のフラグ更新処理
    void UpdateMovementFlags(const D3DXVECTOR3& moveDir);

    void FaceNearestAimTarget(CPlayer* pPlayer);

public:

    // ネットワーク関係
    void SetNetworkControlled(bool enable) { m_NetworkControlled = enable; }
    bool IsNetworkControlled(void) const { return m_NetworkControlled; }
    void SetNetworkInput(const InputData& input) { m_NetworkInput = input; }

    void SendPlayerTransform(void);
    void SetReady(bool isReady);
    void SetSkipWaiting(bool isWaiting);

    // ネットワーク位置設定
    void SetNetworkTransform(
        const D3DXVECTOR3& position, 
        const D3DXVECTOR3& rotation, 
        const D3DXQUATERNION& quaternion)
    {
        m_NetworkTargetPosition = position;
        m_NetworkTargetRotation = rotation;
        m_NetworkTargetQuaternion = quaternion;

        m_HasNetworkTarget = true;
    }

    // プレイヤーID
    void SetPlayerId(uint8_t id) { m_PlayerId = id; }
    uint8_t GetPlayerId(void) const { return m_PlayerId; }

    // ローカルプレイヤー
    void SetLocalPlayer(bool enable) { m_IsLocalPlayer = enable; }
    bool IsLocalPlayer(void) const { return m_IsLocalPlayer; }

    // モーション更新
    void UpdateNetworkMotion(bool isMoving);

    // リモートプレイヤーの位置補間
    void UpdateNetworkTransform(float dt);

    // ゴール判定
    void SetGoal(bool flag) { m_IsGoal = flag; }
    bool IsGoal(void) { return m_IsGoal; }

private:

    void UpdateSurfaceAlignment(float deltaTime);

    void ResetAirRotation(float deltaTime, const D3DXVECTOR3* moveDirection = nullptr);

    // チュートリアルのスキップ待ち処理
    void UpdateTutorialSkip(void);

    // 接続シーンの準備状態処理
    void UpdateConnectReady(void);

    // プレイヤーの準備・スキップ処理
    void UpdateReady(void);

private:

    // 雪玉アイコン UI
    CGameObject* m_pSnowBallIconUI;

    // IDアイコンUI
    CGameObject* m_pIDIconUI;

    // 準備UI
    CGameObject* m_pReadyUI;
    CGameObject* m_ParticleObject;
    CGameObject* m_pModelParticleObject = nullptr;

    D3DXVECTOR3 m_rotDest;          // 目標の向き
    bool        m_bIsMoving;	    // 移動入力フラグ
    bool        m_bControlFlag;     // 移動許可フラグ
    bool        m_IsSkipWaiting;    // スキップ待ち状態

    // ステートを管理するクラスのインスタンス
    StateMachine<CPlayer> m_stateMachine;

    bool m_NetworkControlled = false;
    bool m_IsLocalPlayer = false;
    bool m_NetworkMoving = false;
    bool m_IsGoal = false;
    InputData m_NetworkInput{};
    uint8_t m_PlayerId = 0;

    // Network interpolation
    D3DXVECTOR3 m_NetworkTargetPosition = INIT_VEC3;
    D3DXVECTOR3 m_NetworkTargetRotation{};
    D3DXQUATERNION m_NetworkTargetQuaternion{};
    
    bool m_HasNetworkTarget = false;

    // 送信間隔
    float m_NetworkSendTimer = 0.0f;
    float m_NetworkSendInterval = 0.01f;

    // ハーフパイプの面に沿って向きを変える用
    D3DXVECTOR3     m_SurfaceNormal;        // 面の法線
    D3DXVECTOR3     m_SurfaceForward;       // 面に沿う進行方向
    bool            m_IsGrounded;           // 接地中か
    bool            m_WasGrounded;          // 前フレームの接地状態
    bool            m_AlignToSurface;       // 面に姿勢を合わせるか
    bool            m_bAutoMove;            // 自動移動フラグ

    bool m_IsReady;
    bool m_IsLandingMotion = false; // 準備フラグ
};

#endif
