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

private:
};

#endif
