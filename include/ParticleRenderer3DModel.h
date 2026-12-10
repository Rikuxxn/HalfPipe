//=============================================================================
//
// パーティクルレンダラー3Dモデル処理 [ParticleRenderer3DModel.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _PARTICLE_RENDERER_3D_MODEL_H_// このマクロ定義がされていなかったら
#define _PARTICLE_RENDERER_3D_MODEL_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "ParticleEmitterComponent.h"
#include "ParticleRenderer.h"


//*****************************************************************************
// パーティクルレンダー3Dモデルクラス
//*****************************************************************************
class CParticleRenderer3DModel : public CParticleRenderer
{
public:
    CParticleRenderer3DModel();
    ~CParticleRenderer3DModel() override;

    HRESULT Init(void) override;

    void Draw(const std::vector<PARTICLE>& particles,
        LPDIRECT3DTEXTURE9 texture,
        ID3DXEffect* effect) override;

    // デバイスリセット時
    void OnLostDevice(void) override;
    void OnResetDevice(void) override;

private:

};

#endif