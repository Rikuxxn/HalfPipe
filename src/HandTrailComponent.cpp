//=============================================================================
//
// 両手の滑走軌跡コンポーネント [HandTrailComponent.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "HandTrailComponent.h"
#include "GameObject.h"
#include "Scene.h"
#include "CharacterComponent.h"
#include "AutoMoveComponent.h"
#include "MeshResource.h"
#include "MeshRenderComponent.h"
#include "TransformComponent.h"
#include <algorithm>

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CHandTrailComponent::Init(void)
{
    m_LeftTrail.PartName = "08_hand_left.x";
    m_RightTrail.PartName = "05_hand_right.x";
    return S_OK;
}

//=============================================================================
// 終了処理
//=============================================================================
void CHandTrailComponent::Uninit(void)
{
    if (m_LeftTrail.Object)
    {
        m_LeftTrail.Object->Destroy();
        m_LeftTrail.Object = nullptr;
    }
    if (m_RightTrail.Object)
    {
        m_RightTrail.Object->Destroy();
        m_RightTrail.Object = nullptr;
    }

    m_LeftTrail.Mesh.reset();
    m_RightTrail.Mesh.reset();
    m_LeftTrail.Renderer = nullptr;
    m_RightTrail.Renderer = nullptr;
    m_LeftTrail.Positions.clear();
    m_RightTrail.Positions.clear();
}

//=============================================================================
// 軌跡生成処理
//=============================================================================
bool CHandTrailComponent::CreateTrailObject(TRAIL_DATA& trail)
{
    auto scene = m_pOwner ? m_pOwner->GetScene() : nullptr;
    if (!scene)
    {
        return false;
    }

    trail.Mesh = std::make_shared<CMeshResource>();
    if (FAILED(trail.Mesh->CreateTrailRibbon(TRAIL_SEGMENTS)))
    {
        trail.Mesh.reset();
        return false;
    }

    trail.Object = scene->CreateObject();
    if (!trail.Object)
    {
        trail.Mesh.reset();
        return false;
    }
    trail.Object->SetTag("HandTrail");

    auto transform = trail.Object->AddComponent<CTransformComponent>();
    if (!transform)
    {
        trail.Object->Destroy();
        trail.Object = nullptr;
        trail.Mesh.reset();
        return false;
    }
    transform->Position = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    transform->Rotation = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    transform->Scale = D3DXVECTOR3(1.0f, 1.0f, 1.0f);

    trail.Renderer = trail.Object->AddComponent<CMeshRenderComponent>();
    if (!trail.Renderer)
    {
        trail.Object->Destroy();
        trail.Object = nullptr;
        trail.Mesh.reset();
        return false;
    }
    trail.Renderer->SetMesh(trail.Mesh);
    trail.Renderer->SetLayer(RenderLayer::Effect);
    trail.Renderer->SetVertexColorBlend(true);
    return true;
}

//=============================================================================
// 更新処理
//=============================================================================
void CHandTrailComponent::Update(void)
{
    if (!m_LeftTrail.Object && !CreateTrailObject(m_LeftTrail))
    {
        return;
    }
    if (!m_RightTrail.Object && !CreateTrailObject(m_RightTrail))
    {
        return;
    }

    auto autoMove = m_pOwner->GetComponent<CAutoMoveComponent>();
    auto character = m_pOwner->GetComponent<CCharacterComponent>();
    D3DXVECTOR3 moveDirection = autoMove ? autoMove->GetMoveDirection() : D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    moveDirection.y = 0.0f;

    const bool isSliding = autoMove && autoMove->IsAutoMove() && !autoMove->IsJump() &&
        D3DXVec3LengthSq(&moveDirection) > 0.0001f;

    UpdateTrail(m_LeftTrail, character, isSliding);
    UpdateTrail(m_RightTrail, character, isSliding);
}

//=============================================================================
// 軌跡更新処理
//=============================================================================
void CHandTrailComponent::UpdateTrail(TRAIL_DATA& trail, CCharacterComponent* character, bool isSliding)
{
    D3DXVECTOR3 handPosition;
    if (!isSliding || !character || !character->GetPartWorldPosition(trail.PartName, handPosition))
    {
        ClearTrail(trail);
        return;
    }

    trail.Positions.insert(trail.Positions.begin(), handPosition);
    if (trail.Positions.size() > TRAIL_SEGMENTS + 1)
    {
        trail.Positions.pop_back();
    }
    UploadTrail(trail);
}

//=============================================================================
// 軌跡アップロード処理
//=============================================================================
void CHandTrailComponent::UploadTrail(TRAIL_DATA& trail)
{
    if (!trail.Mesh)
    {
        return;
    }

    VERTEX_3D* vertices = trail.Mesh->LockVertexBuffer();
    if (!vertices)
    {
        return;
    }

    const size_t sampleCount = trail.Positions.size();
    for (int segment = 0; segment <= TRAIL_SEGMENTS; ++segment)
    {
        const int vertexIndex = segment * 2;
        if (sampleCount < 2 || static_cast<size_t>(segment) >= sampleCount)
        {
            vertices[vertexIndex].pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
            vertices[vertexIndex + 1].pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
            vertices[vertexIndex].col = D3DXCOLOR(0.35f, 0.82f, 1.0f, 0.0f);
            vertices[vertexIndex + 1].col = D3DXCOLOR(0.3f, 0.7f, 1.0f, 0.9f);
            continue;
        }

        const float fade = 1.0f - static_cast<float>(segment) / static_cast<float>(sampleCount - 1);
        const float width = TRAIL_WIDTH * (0.25f + 0.75f * fade);
        const D3DXVECTOR3 side(0.0f, width * 0.5f, 0.0f);
        const D3DXVECTOR3& center = trail.Positions[segment];
        const D3DXCOLOR color(0.3f, 0.7f, 1.0f, TRAIL_ALPHA * fade);

        vertices[vertexIndex].pos = center - side;
        vertices[vertexIndex + 1].pos = center + side;
        vertices[vertexIndex].col = color;
        vertices[vertexIndex + 1].col = color;
    }
    trail.Mesh->UnlockVertexBuffer();
}

//=============================================================================
// 軌跡のクリア処理
//=============================================================================
void CHandTrailComponent::ClearTrail(TRAIL_DATA& trail)
{
    trail.Positions.clear();
    UploadTrail(trail);
}
