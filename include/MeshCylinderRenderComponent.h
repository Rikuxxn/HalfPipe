//=============================================================================
//
// メッシュシリンダーレンダーコンポーネント処理 [MeshCylinderRenderComponent.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _MESH_CYLINDER_RENDER_COMPONENT_H_// このマクロ定義がされていなかったら
#define _MESH_CYLINDER_RENDER_COMPONENT_H_// 2重インクルード防止のマクロ定義


//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "MeshRenderComponent.h"
#include <memory>

// 前方宣言
class CMeshResource;


//*****************************************************************************
// メッシュシリンダーコンポーネントクラス
//*****************************************************************************
class CMeshCylinderRenderComponent : public CMeshRenderComponent
{
public:
    CMeshCylinderRenderComponent();
    ~CMeshCylinderRenderComponent();

    HRESULT Init(void) override;
    void Update(void) override;
    void Draw(void) override;

    HRESULT StartRipple(const D3DXCOLOR& color, float maxRadius, float lifetime);
    HRESULT StartInwardRipple(const D3DXCOLOR& color, float maxRadius, float lifetime,
        const std::weak_ptr<D3DXVECTOR3>& position);

private:
    std::shared_ptr<CMeshResource> m_RippleMesh;
    D3DXCOLOR m_RippleColor;
    float m_Elapsed;
    float m_Lifetime;
    float m_MaxRadius;
    bool m_Inward = false;
    std::weak_ptr<D3DXVECTOR3> m_FollowPosition;
};

#endif
