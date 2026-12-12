//=============================================================================
//
// ボール処理 [Ball.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Ball.h"
#include "TransformComponent.h"
#include "XModelRenderComponent.h"
#include "RigidBodyComponent.h"
#include "CollisionGroup.h"
#include "Manager.h"
#include "TimeSystem.h"
#include "MathUtility.h"
#include "SceneManager.h"
#include "Scene.h"
#include <ParticleEmitterComponent.h>
#include <ParticleVelocityModule.h>
#include <ParticleGravityModule.h>
#include <ParticleSizeModule.h>
#include <ParticleColorModule.h>


//=============================================================================
// コンストラクタ
//=============================================================================
CBall::CBall() : 
    m_ParticleObject (nullptr),
    m_LifeTime      (6.0f),     // ボールの寿命（秒）
    m_ElapsedTime   (0.0f),     // 経過時間
	m_IsThrown      (false),    // ボールを投げたか
    m_HasScored     (false),
    m_Sprain        (false),
    m_isPrevSprain  (false)     // 直前にスプラインだったか
{

}

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CBall::Init(void)
{
    // トランスフォーム
    auto transform = AddComponent<CTransformComponent>();

    if (!transform)
    {
        return E_FAIL;
    }

    transform->Scale = { 0.7f,0.7f,0.7f };

    // モデル描画
    auto model = AddComponent<CXModelRenderComponent>();

    if (!model)
    {
        return E_FAIL;
    }

    // 描画順の設定
    model->SetLayer(RenderLayer::Model);

    // ボールモデルの読み込み
    if (FAILED(model->Load("data/MODELS/ball.x")))
    {
        return E_FAIL;
    }

    // タグ
    SetTag("Ball");

    // グループ
    SetGroupName("Balls");

    // リジッドボディコンポーネントの追加
    auto rigid = AddComponent<CRigidBodyComponent>();

    if (!rigid)
    {
        return E_FAIL;
    }

    // 動的剛体として生成
    rigid->SetDynamic(true);

    // 衝突フィルター
    rigid->SetCollisionFilter(
        COLLISION_GROUP_BALL,
        COLLISION_GROUP_STAGE |
        COLLISION_GROUP_BALL |
        //COLLISION_GROUP_PLAYER |
        //COLLISION_GROUP_ENEMY |
        COLLISION_GROUP_GHOST
    );

    auto size = VEC3_DEFAULT;

    if (model)
    {
        size = model->GetModelSize();
    }

    // モデルサイズから一番大きい辺を使う
    float radius = std::max({ size.x, size.y, size.z }) * 0.5f;

    // スフィアコライダーの生成
    rigid->CreateSphere(radius, 1.0f);

    m_IsThrown = false;

    // シーンの取得
    auto scene = CManager::Instance()->GetSceneManager()->GetScene();

    // パーティクルオブジェクトの生成
    m_ParticleObject = scene->CreateObject();

    m_ParticleObject->SetTag("Particle3D_Ball");

    // パーティクルの位置
    auto particle3DTransform = m_ParticleObject->AddComponent<CTransformComponent>();

    particle3DTransform->Position = transform->Position;

    //=====================================
    // パーティクル設定
    //=====================================

    auto emitter = m_ParticleObject->AddComponent<CParticleEmitterComponent>();

    emitter->SetLayer(RenderLayer::Particle3D);

    emitter->Space = ParticleSpace::Space3D;

    emitter->SetTexture("data/TEXTURE/smoke.jpg");

    emitter->SetShader("data/Shader/Instancing/ParticleInstancing.fx");

    emitter->SetPlay(true);

    // 発生設定
    emitter->EmitMode = ParticleEmitMode::Loop;
    emitter->SpawnShape = ParticleSpawnShape::Point;
    emitter->EmitRate = 1;

    // 寿命
    emitter->LifeTimeMin = 20;
    emitter->LifeTimeMax = 40;

    // サイズ
    emitter->SizeMin = 10;
    emitter->SizeMax = 30;

    // 色
    emitter->col = { 0.2f, 0.2f, 0.7f, 1.0f };


    //=====================================
    // モジュール設定
    //=====================================

    // 初速度
    auto velocity = emitter->AddModule<CParticleVelocityModule>();

    velocity->VelocityMin = { -0.3f, 0.5f, -0.3f };
    velocity->VelocityMax = { 0.3f, 2.0f,  0.3f };


    // 重力・移動
    auto gravity = emitter->AddModule<CParticleGravityModule>();

    gravity->Gravity = { 0.0f, 0.03f, 0.0f };


    // サイズ変化
    auto particleSize = emitter->AddModule<CParticleSizeModule>();

    particleSize->StartSize = 10.0f;
    particleSize->EndSize = 30.0f;


    // 色変化
    auto color = emitter->AddModule<CParticleColorModule>();

    color->StartColor = { 0.3f, 0.6f, 0.9f, 0.9f };
    color->EndColor = { 0.3f, 0.6f, 0.9f, 0.0f };

	return S_OK;
}

//=============================================================================
// 更新処理
//=============================================================================
void CBall::Update(void)
{
    // ゲームオブジェクトの更新
    CGameObject::Update();

    // 投擲されていない場合は何もしない
    if (!m_IsThrown)
    {
        return;
    }
    // コンポーネントの取得
    auto transform = GetComponent<CTransformComponent>();
    auto rigid = GetComponent<CRigidBodyComponent>();

    if (m_Sprain)
    {
        transform->Position = MathUtil::Spline(m_SprainStart, m_PlayerPosition, m_AimPosition, m_SprainEnd, m_ElapsedTime);
        rigid->Transform();
    }

    // デルタタイムの取得
    float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

    // 経過時間を加算
    m_ElapsedTime += deltaTime;

    if (m_ElapsedTime >= 1.0f)
    {
        m_Sprain = false;
    }

    //=============================================
    // スプライン終了後、一度だけ物理速度を設定
    //=============================================
    {
        bool isSprain = !m_Sprain;

        if (isSprain && !m_isPrevSprain)
        {
            // 物理速度を設定
            rigid->SetPhysicsVelocity(D3DXVECTOR3(0.0f, -700.0f, 0.0f));
        }

        // スプラインだったかを記録
        m_isPrevSprain = isSprain;
    }

    if (m_ParticleObject)
    {
        if (!transform || !m_ParticleObject)
        {
            return;
        }

        auto particleTransform = m_ParticleObject->GetComponent<CTransformComponent>();

        if (!particleTransform)
        {
            return;
        }

        particleTransform->Position = transform->Position;
    }

    float dt = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

    m_LifeTime -= dt;

    if (m_LifeTime <= 0.0f)
    {
        this->Destroy();
        m_ParticleObject->Destroy();
    }
}

//=============================================================================
// 投擲処理
//=============================================================================
void CBall::Throw(const D3DXVECTOR3& AimPos, const D3DXVECTOR3& PlayerPos)
{
    // リジッドボディコンポーネントの取得
    auto rigid = GetComponent<CRigidBodyComponent>();

    if (!rigid)
    {
        return;
    }
    m_HasScored = false;
    m_ScoredPoints = 0;
    m_PlayerPosition = PlayerPos;
    m_AimPosition = AimPos;
    D3DXVECTOR3 dirA = m_PlayerPosition - m_AimPosition;
    D3DXVECTOR3 dirB = m_AimPosition - m_PlayerPosition;
    m_SprainStart = D3DXVECTOR3(m_PlayerPosition.x + dirA.x * 5.0f, m_PlayerPosition.y, m_PlayerPosition.z + dirA.z * 5.0f);
    m_SprainEnd = D3DXVECTOR3(AimPos.x, AimPos.y + dirB.y*5.0f, AimPos.z);

    // 物理速度の設定
    rigid->SetPhysicsVelocity(dirA);

    // 物理回転速度の設定
    rigid->SetPhysicsAngularVelocity({ 30.0f, 0.0f, 30.0f });

    // タイマー初期化
    m_ElapsedTime = 0.0f;

    m_IsThrown = true;
    m_Sprain = true;
}
