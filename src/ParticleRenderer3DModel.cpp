//=============================================================================
//
// パーティクルレンダラー3Dモデル処理 [ParticleRenderer3DModel.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "ParticleRenderer3DModel.h"
#include "Manager.h"
#include "Renderer.h"
#include "SceneManager.h"
#include "Scene.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "XModelRenderComponent.h"


//=============================================================================
// コンストラクタ
//=============================================================================
CParticleRenderer3DModel::CParticleRenderer3DModel()
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CParticleRenderer3DModel::~CParticleRenderer3DModel()
{

}

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CParticleRenderer3DModel::Init(void)
{

    return S_OK;
}

//=============================================================================
// 描画処理
//=============================================================================
void CParticleRenderer3DModel::Draw(const std::vector<PARTICLE>& particles, LPDIRECT3DTEXTURE9 texture, ID3DXEffect* effect)
{
    int particleCount = 0;

    //---------------------------------
    // パーティクル生成
    //---------------------------------

    for (const auto& p : particles)
    {
        if (!p.Active) continue;

        if (particleCount >= CParticleEmitterComponent::MAX_PARTICLES)
        {
            break;
        }

        // シーン取得
        auto scene = CManager::Instance()->GetSceneManager()->GetScene();

        if (!scene)
        {
            break;
        }

        // パーティクルオブジェクトの生成
        auto particle = scene->CreateObject();

        // トランスフォームコンポーネントの追加
        auto transform = particle->AddComponent<CTransformComponent>();

        transform->Position = p.Position;
        transform->Scale = { p.Size, p.Size, p.Size };
        //inst[particleCount].Color = p.Color;

        // Xモデルレンダーコンポーネントの追加
        auto modelRenderer = particle->AddComponent<CXModelRenderComponent>();

        modelRenderer->SetLayer(RenderLayer::Model);

        modelRenderer->Load("data/MODELS/ball.x");
        modelRenderer->m_Color = p.Color;

        particleCount++;
    }
}

//=============================================================================
// デバイスロスト時
//=============================================================================
void CParticleRenderer3DModel::OnLostDevice(void)
{
    //auto device = CManager::Instance()->GetRenderer()->GetDevice();

    //device->SetStreamSourceFreq(0, 1);
    //device->SetStreamSourceFreq(1, 1);

    //device->SetVertexDeclaration(nullptr);

    //device->SetStreamSource(0, nullptr, 0, 0);
    //device->SetStreamSource(1, nullptr, 0, 0);

    //device->SetIndices(nullptr);

    //m_pInstanceVB.Reset();

    //if (m_pVertexDecl)
    //{
    //    m_pVertexDecl->Release();
    //    m_pVertexDecl = nullptr;
    //}
}

//=============================================================================
// デバイスリセット時
//=============================================================================
void CParticleRenderer3DModel::OnResetDevice(void)
{
    // 初期化処理
    Init();
}