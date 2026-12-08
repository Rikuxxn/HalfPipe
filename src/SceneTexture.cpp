//=============================================================================
//
// シーンテクスチャ処理 [SceneTexture.cpp]
// Author : SOICHIRO SASAKI
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "SceneTexture.h"
#include "RenderTarget.h"
#include "Manager.h"
#include "Renderer.h"
#include "SceneManager.h"
#include "Scene.h"
#include "Player.h"
#include "TransformComponent.h"
#include "GameTime.h"
#include "EnvironmentUtility.h"

// 名前空間の使用
using namespace EnvironmentUtil;


//=============================================================================
// コンストラクタ
//=============================================================================
CSceneTexture::CSceneTexture()
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CSceneTexture::~CSceneTexture()
{

}

//=============================================================================
// 初期化
//=============================================================================
HRESULT CSceneTexture::Init(void)
{
    auto renderer = CManager::Instance()->GetRenderer();
    if (!renderer)
    {
        return E_FAIL;
    }

    m_RenderTarget = std::make_unique<CRenderTarget>();
    return m_RenderTarget->Create(
        renderer->GetBackBufferWidth(),
        renderer->GetBackBufferHeight(),
        D3DFMT_A8B8G8R8,
        D3DFMT_D24S8);
}

//=============================================================================
// 開始
//=============================================================================
void CSceneTexture::Begin(void)
{
    auto device = CManager::Instance()->GetRenderer()->GetDevice();
    m_HasBackupViewport = SUCCEEDED(device->GetViewport(&m_BackupViewport));
    m_RenderTarget->Begin(D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0, 0, 0));

    D3DVIEWPORT9 viewport{};
    viewport.Width = CManager::Instance()->GetRenderer()->GetBackBufferWidth();
    viewport.Height = CManager::Instance()->GetRenderer()->GetBackBufferHeight();
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    device->SetViewport(&viewport);
}

//=============================================================================
// 終了
//=============================================================================
void CSceneTexture::End(void)
{
    auto device = CManager::Instance()->GetRenderer()->GetDevice();
    m_RenderTarget->End();
    if (m_HasBackupViewport)
    {
        device->SetViewport(&m_BackupViewport);
        m_HasBackupViewport = false;
    }
}

//=============================================================================
// テクスチャの取得
//=============================================================================
IDirect3DTexture9* CSceneTexture::GetSceneTexture(void) const
{
    return m_RenderTarget->GetTexture();
}

//=============================================================================
// デバイスロスト時
//=============================================================================
void CSceneTexture::OnLostDevice(void)
{
    m_RenderTarget->Release();
}

//=============================================================================
// デバイスリセット時
//=============================================================================
void CSceneTexture::OnResetDevice(void)
{
    Init();
}