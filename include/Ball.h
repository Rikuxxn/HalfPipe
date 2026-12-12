//=============================================================================
//
// ボール処理 [Ball.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _BALL_H_// このマクロ定義がされていなかったら
#define _BALL_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "GameObject.h"

//*****************************************************************************
// ボールクラス
//*****************************************************************************
class CBall : public CGameObject
{
public:
    CBall();
    ~CBall() = default;

    HRESULT Init(void) override;
    void Update(void) override;

    // ボールを投げる
    void Throw(const D3DXVECTOR3& AimPos,const D3DXVECTOR3& PlayerPos);

    bool HasScored(void) const { return m_HasScored; }

    void SetScored(bool scored) { m_HasScored = scored; }
    int RegisterScore(int point) { if (point <= m_ScoredPoints) return 0; int added = point - m_ScoredPoints; m_ScoredPoints = point; m_HasScored = true; return added; }

private:
    // 最初のスプライン位置
    D3DXVECTOR3 m_SprainStart;
    // プレイヤー位置
    D3DXVECTOR3 m_PlayerPosition;
    // 照準位置
    D3DXVECTOR3 m_AimPosition;
    // 最後のスプライン位置
    D3DXVECTOR3 m_SprainEnd;

    CGameObject* m_ParticleObject;// パーティクル

    // ボールの寿命（秒）
    float m_LifeTime;

    // 経過時間
    float m_ElapsedTime;

    bool m_IsThrown;

    bool m_HasScored;
    int m_ScoredPoints = 0;

    bool m_Sprain;

    // 直前にスプラインだったか
    bool m_isPrevSprain;
};

#endif