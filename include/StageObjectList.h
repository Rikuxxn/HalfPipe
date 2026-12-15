//=============================================================================
//
// ステージオブジェクトリスト処理 [StageObjectList.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _OBJECT_LIST_H_// このマクロ定義がされていなかったら
#define _OBJECT_LIST_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "StageObject.h"
#include "SoundManager.h"

// 前方宣言
class CPointCircleBlock;
class CCollectBoxBlock;


//*****************************************************************************
// 床ブロッククラス
//*****************************************************************************
class CFloorBlock : public CStageObject
{
public:
    CFloorBlock();
    ~CFloorBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Floor;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

    void OnCollisionEnter(CGameObject* other)override;

private:
    //CRenderTarget* m_pRenderTarget = nullptr;

};

//*****************************************************************************
// 壁ブロッククラス
//*****************************************************************************
class CWallBlock : public CStageObject
{
public:
    CWallBlock();
    ~CWallBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Wall;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

    //void OnCollisionEnter(CGameObject* other)override;

private:

};

//*****************************************************************************
// 松明ブロッククラス
//*****************************************************************************
class CTorchBlock : public CStageObject
{
public:
    CTorchBlock();
    ~CTorchBlock();

    HRESULT Init    (void) override;
    void    Update  (void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Torch;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

    //void OnCollisionEnter(CGameObject* other)override;

private:
    CSoundManager::SoundHandle m_SoundHandle;// サウンドハンドル

    CGameObject* m_ParticleObject;// パーティクル
};

//*****************************************************************************
// ハーフパイプブロッククラス
//*****************************************************************************
class CHalfPipeBlock : public CStageObject
{
public:
    CHalfPipeBlock();
    ~CHalfPipeBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::HalfPipe;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::TriangleMesh;
    }

private:
};

//*****************************************************************************
// かごブロッククラス
//*****************************************************************************
class CBasketBlock : public CStageObject
{
public:
    CBasketBlock();
    ~CBasketBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    CCollectBoxBlock* CreateCollectBox(
        const D3DXVECTOR3& position,
        float scale);

    CPointCircleBlock* CreatePointCircle(
        uint32_t id,
        const D3DXVECTOR3& position,
        float scale,
        int point);

    CGameObject* CreateTexPoly(
        const D3DXVECTOR3 pos,
        float scale,
        const std::string texPath,
        const D3DXCOLOR col);

    // サークル再生成処理(チュートリアル二週目以降)
    void RecreateCircle(void);

    // 得点サークルと対応するテクスチャを削除
    void RemovePointCircle(CPointCircleBlock* pointCircle);

    // IDで得点サークルと対応するテクスチャを削除
    void RemovePointCircleById(uint32_t circleId);

    // 得点サークルと対応するテクスチャを全削除
    void RemoveAllPointCircle(void);

    // 中心位置取得
    const D3DXVECTOR3& GetCenterPosition(void) const { return m_CenterPosition; }

    // かごの回転取得
    const D3DXVECTOR3& GetCenterRotation(void) const { return m_CenterRotation; }

    // エイム範囲取得
    float GetAimRadius(void) const { return m_AimRadius; }

    // かごのID
    void SetBasketId(uint32_t id) { m_BasketId = id; }
    uint32_t GetBasketId(void) const { return m_BasketId; }

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Basket;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:

    // 得点サークル情報
    struct PointCircleData
    {
        uint32_t Id = 0;
        CPointCircleBlock* Object = nullptr;
        D3DXVECTOR3 LocalOffset = INIT_VEC3;
        float Scale = 1.0f;
        int Point = 0;
    };

    // テクスチャ板ポリ情報
    struct TexPolyData
    {
        CGameObject* Object = nullptr;
        D3DXVECTOR3 LocalOffset = INIT_VEC3;
        float Scale = 1.0f;
        std::string TexturePath;
        D3DXCOLOR Color = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    // 溜めるかご位置・回転を更新
    void UpdateCollectBox(void);

    // 得点サークルの位置・回転を更新
    void UpdatePointCircles(void);

    void SaveToJson(json& j) override;
    void LoadFromJson(const json& j) override;

    void DrawCustomUI(void) override;

private:
    static constexpr float CIRCLE_OFFSET_Y = 60.0f;

    // バスケットの中心位置
    D3DXVECTOR3 m_CenterPosition;
    D3DXVECTOR3 m_CenterRotation;

    // 見えない溜める用かご
    std::vector<CCollectBoxBlock*> m_CollectBox;

    // 得点サークル情報
    std::vector<PointCircleData> m_PointCircles;

    // 板ポリテクスチャ情報
    std::vector<TexPolyData> m_TexPolys;

    // エイム可能な半径
    float m_AimRadius;

    // 得点サークルの高さの間隔
    float m_HeightOffset;

    uint32_t m_BasketId;
};

//*****************************************************************************
// 照明ブロッククラス
//*****************************************************************************
class CRightBlock : public CStageObject
{
public:
    CRightBlock();
    ~CRightBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Right;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }


private:
};

//*****************************************************************************
// 広告看板ブロッククラス
//*****************************************************************************
class CSignBoardBlock : public CStageObject
{
public:
    CSignBoardBlock();
    ~CSignBoardBlock();

    struct SignTextureInfo
    {
        int FaceIndex = 0;
        std::string TexturePath;
    };

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::SignBoard;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

    void SaveToJson(json& j) override;
    void LoadFromJson(const json& j) override;

    void DrawCustomUI(void) override;

private:

    std::vector<SignTextureInfo> m_SignTextures;

    void ApplySignTextures(void);
};

//*****************************************************************************
// リフトポールブロッククラス
//*****************************************************************************
class CRiftPoleBlock : public CStageObject
{
public:
    CRiftPoleBlock();
    ~CRiftPoleBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::RiftPole;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }
};

//*****************************************************************************
// 得点サークルブロッククラス
//*****************************************************************************
class CPointCircleBlock : public CStageObject
{
public:
    CPointCircleBlock();
    ~CPointCircleBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    void AddScore(int point);

    StageObjectType GetType(void) const override
    {
        return StageObjectType::PointCircle;
    }

    GhostShape GetGhostShape(void) const override
    {
        return GhostShape::Cylinder;
    }

    void OnTriggerEnter(CGameObject* other)override;

    // 得点設定
    void SetPoint(int point) { m_Point = point; }

    void SetBasket(CBasketBlock* basket)
    {
        m_Basket = basket;
    }

    // 得点済みか取得
    bool HasScored(void) const { return m_IsScored; }

    void SetCircleId(uint32_t id) { m_CircleId = id; }
    uint32_t GetCircleId(void) const { return m_CircleId; }

private:

    CBasketBlock* m_Basket; // かごのポインタ
    CGameObject* m_pModelParticleObject = nullptr;
    uint32_t m_CircleId;    // ID
    int m_Point;            // 得点
    bool m_IsScored;        // 得点済みフラグ
};

//*****************************************************************************
// ゲートバナーブロッククラス
//*****************************************************************************
class CGateBannerBlock : public CStageObject
{
public:
    CGateBannerBlock();
    ~CGateBannerBlock();

    struct SignTextureInfo
    {
        int FaceIndex = 0;
        std::string TexturePath;
    };

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::GateBanner;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::TriangleMesh;
    }

    void SaveToJson(json& j) override;
    void LoadFromJson(const json& j) override;

    void DrawCustomUI(void) override;

private:

    std::vector<SignTextureInfo> m_SignTextures;

    void ApplySignTextures(void);

};

//*****************************************************************************
// リフトブロッククラス
//*****************************************************************************
class CRiftBlock : public CStageObject
{
public:
    CRiftBlock();
    ~CRiftBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Rift;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:

    void SaveToJson(json& j) override;
    void LoadFromJson(const json& j) override;

    void DrawCustomUI(void) override;

    void AddMovePoint(const D3DXVECTOR3& position);

    // ポイントデバッグモデル生成
    void CreateMovePointObject(const D3DXVECTOR3& pos);

    void SetStartPoint(int nPoint) { m_StartMovePoint = nPoint; }

private:
    static constexpr float REACH_DIST       = 15.0f;   // 到達判定距離
    static constexpr float ROTATION_SPEED   = 2.0f;    // 角度の補間速度


    // 移動ポイント
    std::vector<D3DXVECTOR3> m_MovePoints;

    // 自動移動ポイントデバッグ表示用
    std::vector<CGameObject*> m_pPointObj;

    // 進行方向
    D3DXVECTOR3 m_MoveDirection;

    // 現在のポイント(エディタ用)
    int m_currentPoint;

    // 移動開始ポイント
    int m_StartMovePoint;

    // 移動速度
    float m_AutoMoveSpeed;
};

//*****************************************************************************
// グレーラインブロッククラス
//*****************************************************************************
class CRainGrayBlock : public CStageObject
{
public:
    CRainGrayBlock();
    ~CRainGrayBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::RainGray;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// オレンジラインブロッククラス
//*****************************************************************************
class CRainOrangeBlock : public CStageObject
{
public:
    CRainOrangeBlock();
    ~CRainOrangeBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::RainOrange;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// 赤ラインブロッククラス
//*****************************************************************************
class CRainRedBlock : public CStageObject
{
public:
    CRainRedBlock();
    ~CRainRedBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::RainRed;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// 黄色ラインブロッククラス
//*****************************************************************************
class CRainYellowBlock : public CStageObject
{
public:
    CRainYellowBlock();
    ~CRainYellowBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::RainYellow;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// 表彰台ブロッククラス
//*****************************************************************************
class CPodiumBlock : public CStageObject
{
public:
    CPodiumBlock();
    ~CPodiumBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Podium;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// 溜めるかごブロッククラス
//*****************************************************************************
class CCollectBoxBlock : public CStageObject
{
public:
    CCollectBoxBlock();
    ~CCollectBoxBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::CollectBox;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::TriangleMesh;
    }

private:
};

//*****************************************************************************
// ロッジブロッククラス
//*****************************************************************************
class CLodgeBlock : public CStageObject
{
public:
    CLodgeBlock();
    ~CLodgeBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Lodge;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// 木々ブロッククラス
//*****************************************************************************
class CTreesBlock : public CStageObject
{
public:
    CTreesBlock();
    ~CTreesBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Trees;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// 斜面ブロッククラス
//*****************************************************************************
class CSlopeBlock : public CStageObject
{
public:
    CSlopeBlock();
    ~CSlopeBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Slope;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};

//*****************************************************************************
// 斜面ブロッククラス
//*****************************************************************************
class CMountainsBlock : public CStageObject
{
public:
    CMountainsBlock();
    ~CMountainsBlock();

    HRESULT Init(void) override;
    void Update(void) override;

    StageObjectType GetType(void) const override
    {
        return StageObjectType::Mountains;
    }

    ColliderShape GetColliderShape(void) const override
    {
        return ColliderShape::Box;
    }

private:
};


#endif