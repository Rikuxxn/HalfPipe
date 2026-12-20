//=============================================================================
//
// エイムコンポーネント処理 [AimComponent.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "AimComponent.h"
#include "MeshCylinderRenderComponent.h"
#include "AimTargetComponent.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "Scene.h"
#include "3DSpriteRenderComponent.h"
#include "MathConstants.h"
#include "Manager.h"
#include "SceneManager.h"
#include "XModelRenderComponent.h"
#include "MathUtility.h"
#include "CharacterComponent.h"
#include "AutoMoveComponent.h"
#include "TimeSystem.h"


// 名前空間の使用
using namespace MathConst;


//=============================================================================
// コンストラクタ
//=============================================================================
CAimComponent::CAimComponent() :
    m_pTarget       (nullptr),
    m_pAimMarker    (nullptr),
    m_AimPosition   (INIT_VEC3),
    m_TargetCenter  (INIT_VEC3),
    m_TargetRotation({ 0, 0, 0, 1 }),
    m_AimRadius     (100.0f),
    m_AimSpeed      (500.0f),
    m_IsTargetSet   (false)
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CAimComponent::~CAimComponent()
{

}

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CAimComponent::Init(void)
{
    // エイム表示の生成
    CreateAimMarker();

    // 予測線の生成
    CreatePredictionLine();

    return S_OK;
}

//=============================================================================
// 更新処理
//=============================================================================
void CAimComponent::Update(void)
{
    CAimTargetComponent* nearest = FindNearestTarget();

    // 対象が変わったときだけ設定
    if (nearest != m_pTarget)
    {
        SetTarget(nearest);
    }

    if (m_pTarget)
    {
        // ターゲットの最新情報を取得
        m_TargetCenter = m_pTarget->GetAimCenter();
        m_TargetRotation = m_pTarget->GetAimRotation();
        m_AimRadius = m_pTarget->GetAimRadius();
    }

    UpdateAimMarker();
    UpdatePredictionLine();
    UpdateAimRipple();
}

//=============================================================================
// エイム表示の更新
//=============================================================================
void CAimComponent::UpdateAimMarker(void)
{
    if (!m_pAimMarker)
    {
        return;
    }

    auto transform = m_pAimMarker->GetComponent<CTransformComponent>();

    if (!transform)
    {
        return;
    }

    // エイム位置に追従
    transform->Position = m_AimPosition;
}

//=============================================================================
// ターゲットの設定
//=============================================================================
void CAimComponent::SetTarget(CAimTargetComponent* target)
{
    if (m_pTarget == target)
    {
        return;
    }

    m_pTarget = target;

    if (!m_pTarget)
    {
        return;
    }

    m_TargetCenter = m_pTarget->GetAimCenter();
    m_TargetRotation = m_pTarget->GetAimRotation();
    m_AimRadius = m_pTarget->GetAimRadius();

    // ランダムな位置に照準を配置
    SetRandomAimPosition();

    m_IsTargetSet = true;
}

//=============================================================================
// エイム位置の設定
//=============================================================================
void CAimComponent::SetAimPosition(const D3DXVECTOR3& position)
{
    m_AimPosition = position;

    ClampAimPosition();
}

//=============================================================================
// エイム位置をランダムに設定
//=============================================================================
void CAimComponent::SetRandomAimPosition(void)
{
    // ターゲットの円の内部からランダムな位置を選択
    float randomAngle = (static_cast<float>(rand()) / RAND_MAX) * D3DX_PI * F_DOUBLE;

    // 円の内部に均等に分布させるため、半径に平方根を使用
    float randomRadius = m_AimRadius * sqrtf(static_cast<float>(rand()) / RAND_MAX);

    // ターゲットのローカル座標でランダム位置を計算
    D3DXVECTOR3 localOffset(
        cosf(randomAngle) * randomRadius,
        0.0f,
        sinf(randomAngle) * randomRadius
    );

    // ターゲットの回転行列を作成
    D3DXMATRIX rotationMatrix;

    D3DXMatrixRotationQuaternion(&rotationMatrix, &m_TargetRotation);

    // ローカル座標からワールド座標へ変換
    D3DXVECTOR3 worldOffset;

    D3DXVec3TransformNormal(&worldOffset, &localOffset, &rotationMatrix);

    // ターゲット中心からランダム位置へ配置
    m_AimPosition = m_TargetCenter + worldOffset;
}

//=============================================================================
// 照準移動
//=============================================================================
void CAimComponent::MoveAim(const D3DXVECTOR3& moveDirection, float deltaTime)
{
    if (!m_IsTargetSet)
    {
        return;
    }

     // かごの回転行列
    D3DXMATRIX basketRotation;
    D3DXMatrixRotationQuaternion(&basketRotation, &m_TargetRotation);

    // かごのローカルY軸をワールド方向に変換
    D3DXVECTOR3 basketNormal(0.0f, 1.0f, 0.0f);
    D3DXVec3TransformNormal(&basketNormal, &basketNormal, &basketRotation);

    // 正規化
    D3DXVec3Normalize(&basketNormal, &basketNormal);

    // カメラ基準の移動方向をかごの平面に投影
    D3DXVECTOR3 projectedDirection = moveDirection - basketNormal * D3DXVec3Dot(&moveDirection, &basketNormal);

    // 長さがほぼ0なら移動しない
    if (D3DXVec3LengthSq(&projectedDirection) < 0.0001f)
    {
        return;
    }

    // 正規化
    D3DXVec3Normalize(&projectedDirection, &projectedDirection);

    // 移動
    m_AimPosition += projectedDirection * m_AimSpeed * deltaTime;

    // 移動可能範囲を制限
    ClampAimPosition();
}

//=============================================================================
// エイムの表示
//=============================================================================
void CAimComponent::VisibleAim(void)
{
    if (!m_pAimMarker) return;

    if (!m_IsAimVisible)
    {
        m_IsAimVisible = true;
        m_RippleTimer = 0.0f;
        m_RipplePosition = std::make_shared<D3DXVECTOR3>(m_AimPosition);
    }

    //// 3D板ポリゴン取得
    //auto sprite = m_pAimMarker->GetComponent<C3DSpriteRenderComponent>();

    //if (sprite)
    //{
    //    sprite->SetIsVisible(true);
    //}

    // 予測線
    for (int nCount = 0; nCount < m_pPointObj.size(); nCount++)
    {
        auto pointObj = m_pPointObj[nCount];

        if (!pointObj)
        {
            return;
        }

        // モデルコンポーネントの取得
        auto model = pointObj->GetComponent<CXModelRenderComponent>();

        if (!model)
        {
            return;
        }
        model->SetVisible(true);
    }

}

//=============================================================================
// エイムの非表示
//=============================================================================
void CAimComponent::InvisibleAim(void)
{
    m_IsAimVisible = false;
    m_RipplePosition.reset();
    m_RippleTimer = 0.0f;
    if (!m_pAimMarker) return;
    // 3D板ポリゴン取得
    auto sprite = m_pAimMarker->GetComponent<C3DSpriteRenderComponent>();

    if (sprite)
    {
        sprite->SetIsVisible(false);
    }

    // 予測線
    for (int nCount = 0; nCount < m_pPointObj.size(); nCount++)
    {
        auto pointObj = m_pPointObj[nCount];

        if (!pointObj)
        {
            return;
        }

        // モデルコンポーネントの取得
        auto model = pointObj->GetComponent<CXModelRenderComponent>();

        if (!model)
        {
            return;
        }
        model->SetVisible(false);
    }

}

//=============================================================================
// エイム表示の生成 (リップル)
//=============================================================================
void CAimComponent::UpdateAimRipple(void)
{
    if (!m_IsAimVisible || !m_RipplePosition || !m_pOwner)
    {
        return;
    }

    *m_RipplePosition = m_AimPosition;

    // タイムシステムの取得
    auto time = CManager::Instance()->GetTimeSystem();

    // シーンの取得
    auto scene = m_pOwner->GetScene();

    if (!time || !scene)
    {
        return;
    }

    m_RippleTimer -= time->GetDeltaTime();

    if (m_RippleTimer > 0.0f)
    {
        return;
    }

    m_RippleTimer = AIM_RIPPLE_INTERVAL;

    auto object = scene->CreateObject();

    if (!object)
    {
        return;
    }

    auto transform = object->AddComponent<CTransformComponent>();
    auto ripple = object->AddComponent<CMeshCylinderRenderComponent>();

    if (!transform || !ripple)
    {
        object->Destroy();
        return;
    }

    transform->Position = m_AimPosition;
    transform->Position.y += 2.0f;
    
    // 外から内に小さくなる波紋
    if (FAILED(ripple->StartInwardRipple(D3DXCOLOR(0.2f, 0.85f, 1.0f, 0.95f),
        AIM_RIPPLE_RADIUS, AIM_RIPPLE_LIFETIME, m_RipplePosition)))
    {
        object->Destroy();
    }
}

//=============================================================================
// エイム表示の生成
//=============================================================================
void CAimComponent::CreateAimMarker(void)
{
    if (!m_pOwner)
    {
        return;
    }

    CScene* scene = m_pOwner->GetScene();

    if (!scene)
    {
        return;
    }

    // エイム表示用オブジェクトを生成
    m_pAimMarker = scene->CreateObject<CGameObject>();
    
    if (!m_pAimMarker)
    {
        return;
    }

    m_pAimMarker->SetTag("AimMarker");

    // Transform
    auto transform = m_pAimMarker->AddComponent<CTransformComponent>();

    // 3D板ポリゴン描画
    auto sprite = m_pAimMarker->AddComponent<C3DSpriteRenderComponent>();

    if (sprite)
    {
        sprite->SetTexture("data/TEXTURE/WhiteCircle.png");
        sprite->SetSize(85.0f, 85.0f);
        sprite->SetColor(D3DXCOLOR(0.0f, 0.8f, 1.0f, 1.0f));
        sprite->SetIsVisible(false);
    }

    // 初期位置
    if (transform)
    {
        transform->Position = m_AimPosition;
    }
}

//=============================================================================
// エイム範囲制限
//=============================================================================
void CAimComponent::ClampAimPosition(void)
{
    // ワールド座標からターゲットのローカル座標へ変換
    D3DXQUATERNION inverseRotation;
    D3DXQuaternionInverse(&inverseRotation, &m_TargetRotation);

    D3DXVECTOR3 offset = m_AimPosition - m_TargetCenter;

    // 逆回転から回転行列を作成
    D3DXMATRIX inverseRotationMatrix;
    D3DXMatrixRotationQuaternion(&inverseRotationMatrix, &inverseRotation);

    // オフセットをローカル座標へ変換
    D3DXVECTOR3 localOffset;
    D3DXVec3TransformNormal(&localOffset, &offset, &inverseRotationMatrix);

    float distance = D3DXVec3Length(&localOffset);

    if (distance > m_AimRadius && distance > 0.0001f)
    {
        D3DXVec3Normalize(&localOffset, &localOffset);
        localOffset *= m_AimRadius;
    }

    // ターゲットの回転行列を作成
    D3DXMATRIX rotationMatrix;
    D3DXMatrixRotationQuaternion(&rotationMatrix, &m_TargetRotation);

    // ローカル座標からワールド座標へ戻す
    D3DXVECTOR3 worldOffset;
    D3DXVec3TransformNormal(&worldOffset, &localOffset, &rotationMatrix);

    m_AimPosition = m_TargetCenter + worldOffset;
}

//=============================================================================
// 最も近い照準ターゲットを取得
//=============================================================================
CAimTargetComponent* CAimComponent::FindNearestTarget(void)
{
    // オーナーの取得
    if (!m_pOwner)
    {
        return nullptr;
    }

    // 自分のTransformを取得
    auto transform = m_pOwner->GetComponent<CTransformComponent>();
    if (!transform)
    {
        return nullptr;
    }

    // シーンを取得
    CScene* scene = m_pOwner->GetScene();
    if (!scene)
    {
        return nullptr;
    }

    CAimTargetComponent* nearestTarget = nullptr;
    float nearestDistanceSq = FLT_MAX;

    // シーン内の全オブジェクトを取得
    for (CGameObject* object : scene->GetAllObjects())
    {
        if (!object)
        {
            continue;
        }

        // 照準ターゲットを持っているか確認
        auto target = object->GetComponent<CAimTargetComponent>();

        if (!target)
        {
            continue;
        }

        // ターゲットの中心位置を取得
        D3DXVECTOR3 targetPosition = target->GetAimCenter();

        // 距離の二乗を計算
        D3DXVECTOR3 difference = targetPosition - transform->Position;
        float distanceSq = D3DXVec3LengthSq(&difference);

        // 最も近いターゲットを更新
        if (distanceSq < nearestDistanceSq)
        {
            nearestDistanceSq = distanceSq;
            nearestTarget = target;
        }
    }

    return nearestTarget;
}

//=============================================================================
// 予測線の生成
//=============================================================================
void CAimComponent::CreatePredictionLine(void)
{
    // シーンの取得
    auto scene = CManager::Instance()->GetSceneManager()->GetScene();

    if (scene)
    {
        for (int nCount = 0; nCount < 25; nCount++)
        {
            // ゲームオブジェクトの生成
            auto point = scene->CreateObject();

            // タグの設定
            point->SetTag("PredictionLine");

            // トランスフォームコンポーネントの追加
            auto transform = point->AddComponent<CTransformComponent>();

            transform->Position = m_AimPosition;
            transform->Scale = { 0.4f, 0.4f, 0.4f };
            //transform->Scale.x = 0.75f + 0.1f * nCount;
            //transform->Scale.y = 0.75f + 0.1f * nCount;
            //transform->Scale.z = 0.75f + 0.1f * nCount;

            // モデルレンダーコンポーネントの追加
            auto model = point->AddComponent<CXModelRenderComponent>();

            // 描画順の設定
            model->SetLayer(RenderLayer::Model);

            // モデルのロード
            model->Load("data/MODELS/MovePoint.x");

            // ゲームオブジェクトの追加
            m_pPointObj.push_back(point);
        }
    }
}

//=============================================================================
// 予測線の更新
//=============================================================================
void CAimComponent::UpdatePredictionLine(void)
{
    // プレイヤーのトランスフォームコンポーネント
    auto transform = m_pOwner->GetComponent<CTransformComponent>();

    if (!transform)
    {
        return;
    }

    D3DXVECTOR3 SplineControlPosition = transform->Position;
    D3DXVECTOR3 ThrowPosition = transform->Position;
    ThrowPosition.y += 50.0f;

    // 左手パーツが取得できたら、手元を予測線の開始位置にする
    auto character = m_pOwner->GetComponent<CCharacterComponent>();
    auto autoMove = m_pOwner->GetComponent<CAutoMoveComponent>();
    const char* handPartName = autoMove &&
        (autoMove->GetSelectedJumpTrick() == CAutoMoveComponent::JumpTrickType::TailGrab ||
            autoMove->GetSelectedJumpTrick() == CAutoMoveComponent::JumpTrickType::Indy ||
            autoMove->GetSelectedJumpTrick() == CAutoMoveComponent::JumpTrickType::IndyPork)
        ? "05_hand_right.x"
        : "08_hand_left.x";

    D3DXVECTOR3 handPosition;
    if (character && character->GetPartWorldPosition(handPartName, handPosition))
    {
        ThrowPosition = handPosition;
        SplineControlPosition = handPosition;
    }

    D3DXVECTOR3 dirA = ThrowPosition - m_AimPosition;
    D3DXVECTOR3 dirB = m_AimPosition - ThrowPosition;
    D3DXVECTOR3 SplineStart = D3DXVECTOR3(ThrowPosition.x + dirA.x * 5.0f, ThrowPosition.y, ThrowPosition.z + dirA.z * 5.0f);
    D3DXVECTOR3 SplineEnd = D3DXVECTOR3(m_AimPosition.x, m_AimPosition.y + dirB.y*5.0f, m_AimPosition.z);

    for (int nCount = 0; nCount < m_pPointObj.size(); nCount++)
    {
        auto pointObj = m_pPointObj[nCount];

        if (!pointObj)
        {
            return;
        }

        // モデルコンポーネントの取得
        auto ModelTransform = pointObj->GetComponent<CTransformComponent>();

        if (!ModelTransform)
        {
            return;
        }
        ModelTransform->Position = MathUtil::Spline(SplineStart, SplineControlPosition, m_AimPosition, SplineEnd, 1.0f / m_pPointObj.size() * nCount);

        // 予測線の先頭を0.4、終端を0.8にして徐々に大きくする
        const float scaleT = m_pPointObj.size() > 1
            ? static_cast<float>(nCount) / static_cast<float>(m_pPointObj.size() - 1)
            : 1.0f;
        const float scale = NIN_SIZE + (MAX_SIZE - NIN_SIZE) * scaleT;
        ModelTransform->Scale = D3DXVECTOR3(scale, scale, scale);
    }
}