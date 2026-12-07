//=============================================================================
//
// メッシュレンダーコンポーネント処理 [MeshRenderComponent.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "MeshRenderComponent.h"
#include "Manager.h"
#include "Renderer.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "MeshResource.h"
#include "TextureResource.h"
#include "TextureManager.h"
#include "MeshBase.h"
#include "ShaderResource.h"


//=============================================================================
// メッシュ描画処理
//=============================================================================
void CMeshRenderComponent::Draw(void)
{
    auto transform = m_pOwner->GetComponent<CTransformComponent>();
    if (!transform || !m_Mesh)
    {
        return;
    }

    auto device = CManager::Instance()->GetRenderer()->GetDevice();
    D3DXMATRIX matWorld = transform->GetWorldMatrix();
    device->SetTransform(D3DTS_WORLD, &matWorld);
    device->SetTexture(0, m_TextureResource ? m_TextureResource->Texture.Get() : nullptr);

    DWORD oldAlphaBlend = TRUE;
    DWORD oldBlendOp = D3DBLENDOP_ADD;
    DWORD oldSrcBlend = D3DBLEND_SRCALPHA;
    DWORD oldDestBlend = D3DBLEND_INVSRCALPHA;
    DWORD oldZWrite = TRUE;
    DWORD oldLighting = TRUE;
    DWORD oldCullMode = D3DCULL_CCW;
    DWORD oldColorOp = D3DTOP_MODULATE;
    DWORD oldColorArg1 = D3DTA_TEXTURE;
    DWORD oldAlphaOp = D3DTOP_MODULATE;
    DWORD oldAlphaArg1 = D3DTA_TEXTURE;

    if (m_UseVertexColorBlend)
    {
        device->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlphaBlend);
        device->GetRenderState(D3DRS_BLENDOP, &oldBlendOp);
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
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    }

    if (m_Shader)
    {
        auto effect = m_Shader->GetEffect();
        m_Shader->Apply(m_pOwner);
        UINT pass = 0;
        effect->Begin(&pass, 0);
        for (UINT i = 0; i < pass; ++i)
        {
            effect->BeginPass(i);
            m_Mesh->Draw();
            effect->EndPass();
        }
        effect->End();
    }
    else
    {
        m_Mesh->Draw();
    }

    if (m_UseVertexColorBlend)
    {
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlphaBlend);
        device->SetRenderState(D3DRS_BLENDOP, oldBlendOp);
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
}
void CMeshRenderComponent::SetTexture(const std::string& path)
{
    m_TextureResource = CManager::Instance()->GetTextureManager()->Load(path);
}
