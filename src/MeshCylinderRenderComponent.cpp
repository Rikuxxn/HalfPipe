//=============================================================================
//
// メッシュシリンダーレンダーコンポーネント処理 [MeshCylinderRenderComponent.cpp]
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "MeshCylinderRenderComponent.h"
#include "MeshResource.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "Manager.h"
#include "Renderer.h"
#include "TimeSystem.h"
#include <algorithm>

//=============================================================================
// コンストラクタ
//=============================================================================
CMeshCylinderRenderComponent::CMeshCylinderRenderComponent()
    : m_RippleColor(0.65f, 0.85f, 1.0f, 0.7f)
    , m_Elapsed(0.0f)
    , m_Lifetime(0.65f)
    , m_MaxRadius(80.0f)
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CMeshCylinderRenderComponent::~CMeshCylinderRenderComponent() = default;

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CMeshCylinderRenderComponent::Init(void)
{
    SetLayer(RenderLayer::Effect);
    return S_OK;
}

//=============================================================================
// 開始処理
//=============================================================================
HRESULT CMeshCylinderRenderComponent::StartRipple(const D3DXCOLOR& color, float maxRadius, float lifetime)
{
    auto transform = m_pOwner ? m_pOwner->GetComponent<CTransformComponent>() : nullptr;
    if (!transform || maxRadius <= 0.0f || lifetime <= 0.0f)
    {
        return E_INVALIDARG;
    }

    m_Inward = false;
    m_FollowPosition.reset();
    m_RippleMesh = std::make_shared<CMeshResource>();
    if (FAILED(m_RippleMesh->CreateRippleRing(8.0f, 24.0f, 48)))
    {
        m_RippleMesh.reset();
        return E_FAIL;
    }

    SetMesh(m_RippleMesh);
    m_RippleColor = color;
    m_MaxRadius = maxRadius;
    m_Lifetime = lifetime;
    m_Elapsed = 0.0f;
    transform->Scale = D3DXVECTOR3(1.0f, 1.0f, 1.0f);
    VERTEX_3D* vertices = m_RippleMesh->LockVertexBuffer();
    if (!vertices)
    {
        return E_FAIL;
    }
    for (UINT i = 0; i < m_RippleMesh->GetVertexCount(); ++i)
    {
        const float edgeAlpha = (i % 2 == 0) ? 1.0f : 0.0f;
        vertices[i].col = D3DXCOLOR(m_RippleColor.r, m_RippleColor.g, m_RippleColor.b, m_RippleColor.a * edgeAlpha);
    }
    m_RippleMesh->UnlockVertexBuffer();
    return S_OK;
}

//=============================================================================
// 更新処理
//=============================================================================
HRESULT CMeshCylinderRenderComponent::StartInwardRipple(const D3DXCOLOR& color,
    float maxRadius, float lifetime, const std::weak_ptr<D3DXVECTOR3>& position)
{
    const HRESULT hr = StartRipple(color, maxRadius, lifetime);
    if (FAILED(hr)) return hr;
    m_Inward = true;
    m_FollowPosition = position;
    return S_OK;
}

void CMeshCylinderRenderComponent::Update(void)
{
    if (!m_RippleMesh || !m_pOwner)
    {
        return;
    }

    auto timeSystem = CManager::Instance()->GetTimeSystem();
    auto transform = m_pOwner->GetComponent<CTransformComponent>();
    if (!timeSystem || !transform)
    {
        m_pOwner->Destroy();
        return;
    }

    if (m_Inward)
    {
        const auto position = m_FollowPosition.lock();
        if (!position)
        {
            m_pOwner->Destroy();
            return;
        }
        transform->Position = *position;
        transform->Position.y += 2.0f;
    }

    m_Elapsed += timeSystem->GetDeltaTime();
    if (m_Elapsed >= m_Lifetime)
    {
        m_pOwner->Destroy();
        return;
    }

    const float progress = std::min(m_Elapsed / m_Lifetime, 1.0f);
    const float expansion = 1.0f - (1.0f - progress) * (1.0f - progress);
    const float radius = m_Inward
        ? 8.0f + (m_MaxRadius - 8.0f) * (1.0f - progress)
        : 24.0f + (m_MaxRadius - 24.0f) * expansion;
    const float innerRadius = (std::max)(radius - 15.0f, 0.0f);
    transform->Scale = D3DXVECTOR3(1.0f, 1.0f, 1.0f);

    VERTEX_3D* vertices = m_RippleMesh->LockVertexBuffer();
    if (!vertices)
    {
        return;
    }

    const UINT vertexCount = m_RippleMesh->GetVertexCount();
    const UINT segmentCount = vertexCount / 2 - 1;
    const float fade = m_Inward ? (std::min)(1.0f, (1.0f - progress) * 3.0f) : 1.0f - progress;
    for (UINT i = 0; i < vertexCount; ++i)
    {
        const UINT segment = i / 2;
        const float angle = D3DX_PI * 2.0f * static_cast<float>(segment) / static_cast<float>(segmentCount);
        const float currentRadius = (i % 2 == 0) ? innerRadius : radius;
        vertices[i].pos = D3DXVECTOR3(cosf(angle) * currentRadius, 0.0f, sinf(angle) * currentRadius);

        const float edgeAlpha = (i % 2 == 0) ? 1.0f : 0.0f;
        vertices[i].col = D3DXCOLOR(
            m_RippleColor.r,
            m_RippleColor.g,
            m_RippleColor.b,
            m_RippleColor.a * edgeAlpha * fade);
    }
    m_RippleMesh->UnlockVertexBuffer();
}

//=============================================================================
// 描画処理
//=============================================================================
void CMeshCylinderRenderComponent::Draw(void)
{
    if (!m_RippleMesh)
    {
        return;
    }

    auto device = CManager::Instance()->GetRenderer()->GetDevice();
    if (!device)
    {
        return;
    }

    DWORD oldAlphaBlend = TRUE;
    DWORD oldSrcBlend = D3DBLEND_SRCALPHA;
    DWORD oldDestBlend = D3DBLEND_INVSRCALPHA;
    DWORD oldZWrite = TRUE;
    DWORD oldLighting = TRUE;
    DWORD oldCullMode = D3DCULL_CCW;
    DWORD oldColorOp = D3DTOP_MODULATE;
    DWORD oldColorArg1 = D3DTA_TEXTURE;
    DWORD oldAlphaOp = D3DTOP_MODULATE;
    DWORD oldAlphaArg1 = D3DTA_TEXTURE;

    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlphaBlend);
    device->GetRenderState(D3DRS_SRCBLEND, &oldSrcBlend);
    device->GetRenderState(D3DRS_DESTBLEND, &oldDestBlend);
    device->GetRenderState(D3DRS_ZWRITEENABLE, &oldZWrite);
    device->GetRenderState(D3DRS_LIGHTING, &oldLighting);
    device->GetRenderState(D3DRS_CULLMODE, &oldCullMode);
    device->GetTextureStageState(0, D3DTSS_COLOROP, &oldColorOp);
    device->GetTextureStageState(0, D3DTSS_COLORARG1, &oldColorArg1);
    device->GetTextureStageState(0, D3DTSS_ALPHAOP, &oldAlphaOp);
    device->GetTextureStageState(0, D3DTSS_ALPHAARG1, &oldAlphaArg1);

    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    device->SetRenderState(D3DRS_LIGHTING, FALSE);
    device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);

    CMeshRenderComponent::Draw();

    device->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlphaBlend);
    device->SetRenderState(D3DRS_SRCBLEND, oldSrcBlend);
    device->SetRenderState(D3DRS_DESTBLEND, oldDestBlend);
    device->SetRenderState(D3DRS_ZWRITEENABLE, oldZWrite);
    device->SetRenderState(D3DRS_LIGHTING, oldLighting);
    device->SetRenderState(D3DRS_CULLMODE, oldCullMode);
    device->SetTextureStageState(0, D3DTSS_COLOROP, oldColorOp);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, oldColorArg1);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, oldAlphaOp);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, oldAlphaArg1);
}