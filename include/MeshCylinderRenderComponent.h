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

private:
    std::shared_ptr<CMeshResource> m_RippleMesh;
    D3DXCOLOR m_RippleColor;
    float m_Elapsed;
    float m_Lifetime;
    float m_MaxRadius;
};

#endif
