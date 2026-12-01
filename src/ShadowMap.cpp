//=============================================================================
//
// シャドウマップ処理 [ShadowMap.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "ShadowMap.h"
#include "RenderTarget.h"
#include "Manager.h"
#include "Renderer.h"
#include "SceneManager.h"
#include "Scene.h"
#include "Player.h"
#include "TransformComponent.h"
#include "GameTime.h"
#include "EnvironmentUtility.h"
#include <cmath>

// 名前空間の使用
using namespace EnvironmentUtil;

namespace
{
    constexpr UINT SHADOW_MAP_RESOLUTION = 3072;
    constexpr float SHADOW_ORTHO_SIZE = 3600.0f;
}


//=============================================================================
// コンストラクタ
//=============================================================================
CShadowMap::CShadowMap() :
    m_View{},         // ライトビュー
    m_Projection{},         // ライトプロジェクション
    m_LightDir(INIT_VEC3) // ライト方向

{

}

//=============================================================================
// デストラクタ
//=============================================================================
CShadowMap::~CShadowMap()
{

}

//=============================================================================
// 初期化
//=============================================================================
HRESULT CShadowMap::Init(void)
{
    // レンダーターゲットの生成
    m_RenderTarget = std::make_unique<CRenderTarget>();

    // レンダーターゲット生成
    HRESULT hr = m_RenderTarget->Create(
        SHADOW_MAP_RESOLUTION,
        SHADOW_MAP_RESOLUTION,
        D3DFMT_A8R8G8B8,
        D3DFMT_D24S8);

    if (FAILED(hr))
    {
        hr = m_RenderTarget->Create(
            2048,
            2048,
            D3DFMT_A8R8G8B8,
            D3DFMT_D24S8);
    }

    return hr;
}

//=============================================================================
// 開始
//=============================================================================
void CShadowMap::Begin(void)
{
    // 描画開始
    m_RenderTarget->Begin();

    D3DVIEWPORT9 vp{};

    vp.X = 0;
    vp.Y = 0;
    vp.Width = m_RenderTarget->GetWidth();
    vp.Height = m_RenderTarget->GetHeight();
    vp.MinZ = 0.0f;
    vp.MaxZ = 1.0f;

    // デバイスの取得
    auto device = CManager::Instance()->GetRenderer()->GetDevice();

    device->GetViewport(&m_BackupViewport);

    device->SetViewport(&vp);

    //---------------------------------
    // ゲーム時間
    //---------------------------------

    float time = CManager::Instance()->GetGameTime()->GetTimeOfDay();

    //-------------------------
    // ライトView
    //-------------------------

    // 太陽方向
    D3DXVECTOR3 sunDir = GetSunDirection(time);

    // 月方向
    D3DXVECTOR3 moonDir = GetMoonDirection(time);

    float sunHeight = sunDir.y;
    float moonHeight = moonDir.y;

    if (sunHeight > 0.05f)
    {
        // 太陽(光が来る方向)
        m_LightDir = -sunDir;
    }
    else if (moonHeight > 0.05f)
    {
        // 月(光が来る方向)
        m_LightDir = -moonDir;
    }
    else
    {
        m_LightDir = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
    }

    //---------------------------------
    // ライト位置
    //---------------------------------

    float distance = 800.0f;

    // プレイヤーの取得
    CPlayer* pPlayer = nullptr;

    // シーンの取得
    auto scene = CManager::Instance()->GetSceneManager()->GetScene();

    if (!scene)
    {
        return;
    }

    // ローカルプレイヤーを検索
    for (auto& object : scene->GetObjects())
    {
        auto player = dynamic_cast<CPlayer*>(object.get());

        if (player && player->IsLocalPlayer())
        {
            pPlayer = player;
            break;
        }
    }

    if (!pPlayer)
    {
        return;
    }

    D3DXVECTOR3 center(0, 0, 0);

    //  ローカルプレイヤーだったら
    if (pPlayer != nullptr && pPlayer->IsLocalPlayer())
    {
        auto transform = pPlayer->GetComponent<CTransformComponent>();

        if (transform)
        {
            center.x = transform->Position.x;
            center.y = transform->Position.y;
            center.z = transform->Position.z;
        }
    }

    D3DXVECTOR3 forward = m_LightDir;
    D3DXVec3Normalize(&forward, &forward);

    D3DXVECTOR3 up(0, 1, 0);
    if (fabs(forward.y) > 0.95f)
    {
        up = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
    }

    D3DXVECTOR3 lightRight;
    D3DXVec3Cross(&lightRight, &up, &forward);
    D3DXVec3Normalize(&lightRight, &lightRight);

    D3DXVECTOR3 lightUp;
    D3DXVec3Cross(&lightUp, &forward, &lightRight);
    D3DXVec3Normalize(&lightUp, &lightUp);

    const float worldUnitsPerTexel = SHADOW_ORTHO_SIZE / static_cast<float>(m_RenderTarget->GetWidth());
    const float centerRight = D3DXVec3Dot(&center, &lightRight);
    const float centerUp = D3DXVec3Dot(&center, &lightUp);
    center += lightRight * (std::round(centerRight / worldUnitsPerTexel) * worldUnitsPerTexel - centerRight);
    center += lightUp * (std::round(centerUp / worldUnitsPerTexel) * worldUnitsPerTexel - centerUp);

    D3DXVECTOR3 lightPos = center - forward * distance;

    //---------------------------------
    // 注視点
    //---------------------------------

    D3DXVECTOR3 target = center;

    D3DXMatrixLookAtLH(
        &m_View,
        &lightPos,
        &target,
        &up);

    //-------------------------
    // Projection
    //-------------------------

    D3DXMatrixOrthoLH(
        &m_Projection,
        SHADOW_ORTHO_SIZE,
        SHADOW_ORTHO_SIZE,
        10.0f,
        4500.0f);
}

//=============================================================================
// 終了
//=============================================================================
void CShadowMap::End(void)
{
    m_RenderTarget->End();
    CManager::Instance()->GetRenderer()->GetDevice()->SetViewport(&m_BackupViewport);
}

//=============================================================================
// テクスチャの取得
//=============================================================================
IDirect3DTexture9* CShadowMap::GetShadowTexture(void) const
{
    return m_RenderTarget->GetTexture();
}

UINT CShadowMap::GetWidth(void) const
{
    return m_RenderTarget ? m_RenderTarget->GetWidth() : 0;
}

UINT CShadowMap::GetHeight(void) const
{
    return m_RenderTarget ? m_RenderTarget->GetHeight() : 0;
}

//=============================================================================
// Device reset
//=============================================================================
void CShadowMap::OnLostDevice(void)
{
    m_RenderTarget->Release();
}

//=============================================================================
// デバイスリセット時
//=============================================================================
void CShadowMap::OnResetDevice(void)
{
    Init();
}