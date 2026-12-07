//=============================================================================
//
// メッシュリソース処理 [MeshResource.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _MESH_RESOURCE_H_// このマクロ定義がされていなかったら
#define _MESH_RESOURCE_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "MeshBase.h"


//*****************************************************************************
// メッシュリソースクラス
//*****************************************************************************
class CMeshResource : public CMeshBase
{
private:
    static constexpr float TEX_SPRITES_NUM = 3.0f;// テクスチャの分割数

public:

    // メッシュフィールドの生成
    HRESULT CreatePlane(float width, float depth, int segX, int segZ);

    // メッシュスフィアの生成
    HRESULT CreateSphere(float radius, int slices, int stacks);

	// メッシュシリンダーの生成
	HRESULT CreateCylinder(float radius, int sliceX = MESHCYLINDER_X, int sliceZ = MESHCYLINDER_Z);

    // ジャンプ時の波紋用リングメッシュを生成
    HRESULT CreateRippleRing(float innerRadius, float outerRadius, int segments);

    // 軌跡描画用リボンメッシュを生成
    HRESULT CreateTrailRibbon(int segments);

	static constexpr int	MESHCYLINDER_X = 20;		// X方向のブロック数
	static constexpr int	MESHCYLINDER_Z = 1;		// Z方向のブロック数
	static constexpr int	MESHCYLINDER_V = 1;		// 垂直方向の分割数
	static constexpr int	MESHCYLINDER_H = 20;		// 水平方向の分割数
	//static constexpr float	MESHCYLINDER_HEIGHT = 20.0f;	// 縦幅
};

#endif