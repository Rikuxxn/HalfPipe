//=============================================================================
//
// 両手の滑走軌跡コンポーネント [HandTrailComponent.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _HAND_TRAIL_COMPONENT_H_
#define _HAND_TRAIL_COMPONENT_H_

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Component.h"

// 前方宣言
class CGameObject;
class CMeshRenderComponent;
class CMeshResource;
class CCharacterComponent;

//*****************************************************************************
// 手の軌跡クラス
//*****************************************************************************
class CHandTrailComponent : public CComponent
{
public:

    HRESULT Init(void) override;
    void Uninit(void) override;
    void Update(void) override;

private:

    // 軌跡データ構造体
    struct TRAIL_DATA
    {
        const char* PartName = nullptr;
        CGameObject* Object = nullptr;
        CMeshRenderComponent* Renderer = nullptr;
        std::shared_ptr<CMeshResource> Mesh;
        std::vector<D3DXVECTOR3> Positions;
    };

    bool CreateTrailObject(TRAIL_DATA& trail);
    void UpdateTrail(TRAIL_DATA& trail, CCharacterComponent* character, bool isSliding);
    void UploadTrail(TRAIL_DATA& trail);
    void ClearTrail(TRAIL_DATA& trail);

    TRAIL_DATA m_LeftTrail;
    TRAIL_DATA m_RightTrail;

    static constexpr int TRAIL_SEGMENTS = 12;
    static constexpr float TRAIL_WIDTH = 3.5f;
    static constexpr float TRAIL_ALPHA = 0.9f;
};

#endif