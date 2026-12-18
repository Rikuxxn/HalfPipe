//=============================================================================
//
// プレイヤー処理 [Player.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Player.h"
#include "Manager.h"
#include "Input.h"
#include "InputManager.h"
#include "XModelRenderComponent.h"
#include "CharacterComponent.h"
#include "PlayerState.h"
#include "imguimaneger.h"
#include "TransformComponent.h"
#include "Camera.h"
#include "ThirdPersonCamera.h"
#include "TimeSystem.h"
#include "RigidBodyComponent.h"
#include "ColorConstants.h"
#include "MathUtility.h"
#include "MathConstants.h"
#include "RaycastComponent.h"
#include "MatrixUtility.h"
#include "NetWorkManager.h"
#include "AutoMoveComponent.h"
#include "SceneManager.h"
#include "Scene.h"
#include "ThrowComponent.h"
#include "AimComponent.h"
#include "UIAnimationManager.h"
#include "UIFactory.h"
#include "UIAnimationComponent.h"
#include <SpriteRenderComponent.h>
#include "CountRenderComponent.h"
#include <ParticleRenderer3D.h>
#include "BillboardRenderComponent.h"
#include "Renderer.h"
#include <ParticleVelocityModule.h>
#include <ParticleGravityModule.h>
#include <ParticleSizeModule.h>
#include <ParticleColorModule.h>
#include "AimTargetComponent.h"
#include "MeshCylinderRenderComponent.h"
#include "HandTrailComponent.h"
#include "ModelParticleEmitterComponent.h"
#include "Sound.h"
//#include "FBXManager.h"
//#include "FBXModelComponent.h"


// 名前空間の使用
using namespace ColorConst;
using namespace MathUtil;
using namespace MathConst;
using namespace MatrixUtil;


//=============================================================================
// コンストラクタ
//=============================================================================
CPlayer::CPlayer() :
	m_pSnowBallIconUI	(nullptr),				// 雪玉アイコンUI
	m_pIDIconUI			(nullptr),				// IDアイコンUI
	m_pReadyUI			(nullptr),				// 準備UI
	m_rotDest			(INIT_VEC3),			// 目標の向き
	m_bIsMoving			(false),				// 移動しているか
	m_bControlFlag		(true),					// 移動許可フラグ
	m_SurfaceNormal		({ 0, 1, 0 }),			// 面の法線
    m_SurfaceForward	({ 0, 0, 1 }),			// 面に沿う進行方向
    m_IsGrounded		(false),				// 接地中か
    m_WasGrounded		(false),				// 前フレームの接地状態
    m_AlignToSurface	(true),					// 面に姿勢を合わせるか
	m_ParticleObject	(nullptr),				// パーティクル
	m_bAutoMove			(false),
	m_IsReady			(false),
	m_IsSkipWaiting		(false),					// スキップ待ち状態
	m_IsGoal			(false)
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CPlayer::~CPlayer()
{
	if (m_pIDIconUI)
	{
		m_pIDIconUI->Destroy();
	}

	if (m_pReadyUI)
	{
		m_pReadyUI->Destroy();
	}
}

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CPlayer::Init(void)
{
	if (m_IsLocalPlayer)
	{
		// 自動移動コンポーネントの追加
		auto autoMove = AddComponent<CAutoMoveComponent>();

		// 投擲コンポーネントの追加
		auto throwCmp = AddComponent<CThrowComponent>();

		// 自動移動ポイントの読み込み
		autoMove->LoadMovePoint("data/MovePointInfo02.json");

		// 最初は自動移動停止
		autoMove->StopAutoMove();

		// エイムコンポーネントの追加
		auto aim = AddComponent<CAimComponent>();

		if (!aim)
		{
			return E_FAIL;
		}

		// エイムは最初は非表示
		aim->InvisibleAim();

		// シーンの取得
		auto scene = CManager::Instance()->GetSceneManager()->GetScene();

		// UIアニメーションデータの読み込み
		auto uiManager = CManager::Instance()->GetUIAnimationManager();

		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/SnowBall_Icon.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("SnowBallIcon");

		if (!scene)
		{
			return E_FAIL;
		}

		// UI生成
		m_pSnowBallIconUI = CUIFactory::Create(scene, *data);

		// 最初は表示
		auto sprite = m_pSnowBallIconUI->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(false);
		}

		// 雪玉カウントの生成
		auto countObject = scene->CreateObject<CGameObject>();

		countObject->SetTag("SnowBallCount");

		// UIコンポーネント
		auto ui = countObject->AddComponent<CUIComponent>();

		// カウント描画コンポーネント
		auto count = countObject->AddComponent<CCountRenderComponent>();

		ui->SetPosition({ 0.97f, 0.9f });
		ui->SetScale({ 2.0f, 2.0f });

		count->SetLayer(RenderLayer::UI);
		count->SetTexture("data/TEXTURE/Num_01.png");
		count->SetDigitSize(0.03f, 0.05f);
		count->SetCount(throwCmp->GetCurrentThrowCount());
		count->SetCountType(CountType::Dec);
		count->SetIsVisible(false);

		// 3D炎パーティクルオブジェクトの生成
		m_ParticleObject = scene->CreateObject();

		m_ParticleObject->SetTag("Particle3D_Player");

		// 松明の位置
		auto transform = GetComponent<CTransformComponent>();

		// パーティクルの位置
		auto particle3DTransform = m_ParticleObject->AddComponent<CTransformComponent>();

		// 松明の先端位置
		D3DXVECTOR3 localTipPosition(0.0f, 10.0f, 0.0f);

		// ローカルからワールドへ
		particle3DTransform->Position = LocalToWorld(
			localTipPosition,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		//=====================================
		// パーティクル設定
		//=====================================

		auto emitter = m_ParticleObject->AddComponent<CParticleEmitterComponent>();

		emitter->SetLayer(RenderLayer::Particle3D);

		emitter->Space = ParticleSpace::Space3D;

		emitter->SetTexture("data/TEXTURE/smoke.jpg");

		emitter->SetShader("data/Shader/Instancing/ParticleInstancing.fx");

		emitter->SetPlay(false);

		// 発生設定
		emitter->EmitMode = ParticleEmitMode::Loop;
		emitter->SpawnShape = ParticleSpawnShape::Point;
		emitter->EmitRate = 2;

		// 寿命
		emitter->LifeTimeMin = 20;
		emitter->LifeTimeMax = 40;

		// サイズ
		emitter->SizeMin = 20;
		emitter->SizeMax = 40;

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

		gravity->Gravity = { 0.0f, 0.01f, 0.0f };


		// サイズ変化
		auto size = emitter->AddModule<CParticleSizeModule>();

		size->StartSize = 20.0f;
		size->EndSize = 40.0f;


		// 色変化
		auto color = emitter->AddModule<CParticleColorModule>();

		color->StartColor = { 0.2f, 0.2f, 0.7f, 0.9f };
		color->EndColor = { 0.2f, 0.2f, 0.7f, 0.0f };

		// 移動中にプレイヤー位置からモデル粒子を出す
		m_pModelParticleObject = scene->CreateObject();
		m_pModelParticleObject->SetTag("ModelParticle_Player");
		m_pModelParticleObject->AddComponent<CTransformComponent>();

		auto modelEmitter = m_pModelParticleObject->AddComponent<CModelParticleEmitterComponent>();
		if (FAILED(modelEmitter->LoadModel("data/MODELS/effectModel00.x")))
		{
			m_pModelParticleObject->Destroy();
			m_pModelParticleObject = nullptr;
		}
		else
		{
			modelEmitter->LifeTimeMin = 25.0f;
			modelEmitter->LifeTimeMax = 35.0f;
			modelEmitter->SizeMin = 0.25f;
			modelEmitter->SizeMax = 0.4f;
			modelEmitter->Color = { 0.7f, 0.9f, 1.0f, 1.0f };

			// 速度モジュール
			auto modelVelocity = modelEmitter->AddModule<CParticleVelocityModule>();
			modelVelocity->VelocityMin = { -1.5f, 0.5f, -1.5f };
			modelVelocity->VelocityMax = { 1.5f, 5.0f, 1.5f };

			// 重力モジュール
			auto modelGravity = modelEmitter->AddModule<CParticleGravityModule>();
			modelGravity->Gravity = { 0.0f, -0.35f, 0.0f };

			// サイズモジュール
			auto modelSize = modelEmitter->AddModule<CParticleSizeModule>();
			modelSize->StartSize = 0.8f;
			modelSize->EndSize = 0.4f;

			// カラーモジュール
			auto modelColor = modelEmitter->AddModule<CParticleColorModule>();
			modelColor->StartColor = { 0.7f, 0.9f, 1.0f, 1.0f };
			modelColor->EndColor = { 0.7f, 0.9f, 1.0f, 0.0f };
		}
	}

	// レイキャストコンポーネントの追加
	AddComponent<CRaycastComponent>();

    // インスタンスのポインタを渡す
    m_stateMachine.Start(this);

    // 初期状態のステートをセット
    m_stateMachine.ChangeState<CPlayerStandState>();

    return S_OK;
}

//=============================================================================
// 接続時の初期化処理
//=============================================================================
HRESULT CPlayer::ConnectInit(void)
{
	// 自動移動コンポーネントの追加
	AddComponent<CAutoMoveComponent>();

	// 投擲コンポーネントの追加
	AddComponent<CThrowComponent>();

	// エイムコンポーネントの追加
	auto aim = AddComponent<CAimComponent>();

	if (!aim)
	{
		return E_FAIL;
	}

	// エイムは最初は非表示
	aim->InvisibleAim();

	// レイキャストコンポーネントの追加
	AddComponent<CRaycastComponent>();

	// インスタンスのポインタを渡す
	m_stateMachine.Start(this);

	// 初期状態のステートをセット
	m_stateMachine.ChangeState<CPlayerStandState>();

	//=============================================
	// プレイヤーIDアイコンUI
	//=============================================

	// シーンの取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return E_FAIL;
	}

	// IDロゴオブジェクトの生成
	m_pIDIconUI = scene->CreateObject();

	m_pIDIconUI->SetTag("IDIcon");

	// ビルボードレンダーコンポーネント
	auto uiID = m_pIDIconUI->AddComponent<CBillboardRenderComponent>();
	auto uiIDTransform = m_pIDIconUI->AddComponent<CTransformComponent>();

	auto playerTransform = GetComponent<CTransformComponent>();

	// 生成位置(オフセット)
	uiIDTransform->Position = playerTransform->Position + D3DXVECTOR3(0.0f, 70.0f, 0.0f );

	// デバイスの取得
	auto device = CManager::Instance()->GetRenderer()->GetDevice();

	// 色の設定
	uiID->SetColor(ColorConst::DX::WHITE);

	// サイズの設定
	uiID->SetSize(20.0f, 13.0f);

	//-------------------------------------------------------------------------
	// ビルボード行列
	//-------------------------------------------------------------------------
	uiID->SetBillboardTransform(device, uiIDTransform->Position);

	// 描画順の設定
	uiID->SetLayer(RenderLayer::UI);

	// テクスチャの設定
	uiID->SetTexture("data/TEXTURE/Players.png");

	if (uiID)
	{
		switch (m_PlayerId)
		{
		case 0:
			uiID->SetUVFrame(0, 4);
			break;
		case 1:
			uiID->SetUVFrame(1, 4);
			break;
		case 2:
			uiID->SetUVFrame(2, 4);
			break;
		case 3:
			uiID->SetUVFrame(3, 4);
			break;
		}
	}

	// 準備UIオブジェクトの生成
	m_pReadyUI = scene->CreateObject();

	m_pReadyUI->SetTag("ReadyUI");

	// UIコンポーネント
	auto uiReady = m_pReadyUI->AddComponent<CUIComponent>();

	auto& readyTransform = uiReady->GetTransform();
	readyTransform.Position = { m_PlayerId * 0.25f + 0.14f, 0.73f };
	readyTransform.Alpha = 1.0f;
	readyTransform.Scale = { 0.0016f, 0.0008f };

	// スプライトコンポーネントに追加
	auto spriteReady = m_pReadyUI->AddComponent<CSpriteRenderComponent>();

	// 描画順の設定
	spriteReady->SetLayer(RenderLayer::UI);

	// テクスチャの設定
	spriteReady->SetTexture("data/TEXTURE/Connect_2.png");

	if (uiReady)
	{
		uiReady->SetUVFrame(1, 3);
	}

	return S_OK;
}

//=============================================================================
// チュートリアルでの初期化処理
//=============================================================================
HRESULT CPlayer::TutorialInit(void)
{
	if (m_IsLocalPlayer)
	{
		// 自動移動コンポーネントの追加
		auto autoMove = AddComponent<CAutoMoveComponent>();

		// 投擲コンポーネントの追加
		auto throwCmp = AddComponent<CThrowComponent>();

		// 自動移動ポイントの読み込み
		autoMove->LoadMovePoint("data/MovePointInfo03.json");

		// 最初は自動移動停止
		autoMove->StopAutoMove();

		// エイムコンポーネントの追加
		auto aim = AddComponent<CAimComponent>();

		if (!aim)
		{
			return E_FAIL;
		}

		// エイムは最初は非表示
		aim->InvisibleAim();

		// シーンの取得
		auto scene = CManager::Instance()->GetSceneManager()->GetScene();

		// UIアニメーションデータの読み込み
		auto uiManager = CManager::Instance()->GetUIAnimationManager();

		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/SnowBall_Icon.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("SnowBallIcon");

		if (!scene)
		{
			return E_FAIL;
		}

		// UI生成
		m_pSnowBallIconUI = CUIFactory::Create(scene, *data);

		// 最初は表示
		auto sprite = m_pSnowBallIconUI->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}

		// 雪玉カウントの生成
		auto countObject = scene->CreateObject<CGameObject>();

		countObject->SetTag("SnowBallCount");

		// UIコンポーネント
		auto ui = countObject->AddComponent<CUIComponent>();

		// カウント描画コンポーネント
		auto count = countObject->AddComponent<CCountRenderComponent>();

		ui->SetPosition({ 0.97f, 0.9f });
		ui->SetScale({ 2.0f, 2.0f });

		count->SetLayer(RenderLayer::UI);
		count->SetTexture("data/TEXTURE/Num_01.png");
		count->SetDigitSize(0.03f, 0.05f);
		count->SetCount(throwCmp->GetCurrentThrowCount());
		count->SetCountType(CountType::Dec);


		// 3D炎パーティクルオブジェクトの生成
		m_ParticleObject = scene->CreateObject();

		m_ParticleObject->SetTag("Particle3D_Player");

		// 松明の位置
		auto transform = GetComponent<CTransformComponent>();

		// パーティクルの位置
		auto particle3DTransform = m_ParticleObject->AddComponent<CTransformComponent>();

		// 松明の先端位置
		D3DXVECTOR3 localTipPosition(0.0f, 10.0f, 0.0f);

		// ローカルからワールドへ
		particle3DTransform->Position = LocalToWorld(
			localTipPosition,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		//=====================================
		// パーティクル設定
		//=====================================

		auto emitter = m_ParticleObject->AddComponent<CParticleEmitterComponent>();

		emitter->SetLayer(RenderLayer::Particle3D);

		emitter->Space = ParticleSpace::Space3D;

		emitter->SetTexture("data/TEXTURE/smoke.jpg");

		emitter->SetShader("data/Shader/Instancing/ParticleInstancing.fx");

		emitter->SetPlay(false);

		// 発生設定
		emitter->EmitMode = ParticleEmitMode::Loop;
		emitter->SpawnShape = ParticleSpawnShape::Point;
		emitter->EmitRate = 3;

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
		auto size = emitter->AddModule<CParticleSizeModule>();

		size->StartSize = 10.0f;
		size->EndSize = 30.0f;


		// 色変化
		auto color = emitter->AddModule<CParticleColorModule>();

		color->StartColor = { 0.2f, 0.2f, 0.7f, 0.9f };
		color->EndColor = { 0.2f, 0.2f, 0.7f, 0.0f };

		// 移動中にプレイヤー位置からモデル粒子を出す
		m_pModelParticleObject = scene->CreateObject();
		m_pModelParticleObject->SetTag("ModelParticle_Player");
		m_pModelParticleObject->AddComponent<CTransformComponent>();

		auto modelEmitter = m_pModelParticleObject->AddComponent<CModelParticleEmitterComponent>();
		if (FAILED(modelEmitter->LoadModel("data/MODELS/effectModel00.x")))
		{
			m_pModelParticleObject->Destroy();
			m_pModelParticleObject = nullptr;
		}
		else
		{
			modelEmitter->LifeTimeMin = 25.0f;
			modelEmitter->LifeTimeMax = 35.0f;
			modelEmitter->SizeMin = 0.25f;
			modelEmitter->SizeMax = 0.4f;
			modelEmitter->Color = { 0.7f, 0.9f, 1.0f, 1.0f };

			// 速度モジュール
			auto modelVelocity = modelEmitter->AddModule<CParticleVelocityModule>();
			modelVelocity->VelocityMin = { -1.5f, 0.5f, -1.5f };
			modelVelocity->VelocityMax = { 1.5f, 5.0f, 1.5f };

			// 重力モジュール
			auto modelGravity = modelEmitter->AddModule<CParticleGravityModule>();
			modelGravity->Gravity = { 0.0f, -0.35f, 0.0f };

			// サイズモジュール
			auto modelSize = modelEmitter->AddModule<CParticleSizeModule>();
			modelSize->StartSize = 0.8f;
			modelSize->EndSize = 0.1f;

			// カラーモジュール
			auto modelColor = modelEmitter->AddModule<CParticleColorModule>();
			modelColor->StartColor = { 0.7f, 0.9f, 1.0f, 1.0f };
			modelColor->EndColor = { 0.7f, 0.9f, 1.0f, 0.0f };
		}
	}

	// レイキャストコンポーネントの追加
	AddComponent<CRaycastComponent>();

	// インスタンスのポインタを渡す
	m_stateMachine.Start(this);

	// 初期状態のステートをセット
	m_stateMachine.ChangeState<CPlayerStandState>();

	// シーンの取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return E_FAIL;
	}

	// スキップUIオブジェクトの生成
	m_pReadyUI = scene->CreateObject();

	m_pReadyUI->SetTag("SkipUI");

	// UIコンポーネント
	auto uiReady = m_pReadyUI->AddComponent<CUIComponent>();

	auto& readyTransform = uiReady->GetTransform();
	readyTransform.Position = { m_PlayerId * 0.25f + 0.12f, 0.76f };
	readyTransform.Alpha = 1.0f;
	readyTransform.Scale = { 0.002f, 0.0009f };

	// スプライトコンポーネントに追加
	auto spriteReady = m_pReadyUI->AddComponent<CSpriteRenderComponent>();

	// 描画順の設定
	spriteReady->SetLayer(RenderLayer::UI);

	// テクスチャの設定
	spriteReady->SetTexture("data/TEXTURE/Skip.png");

	if (uiReady)
	{
		uiReady->SetUVFrame(1, 3);
	}

	return S_OK;
}

//=============================================================================
// リザルトでのの初期化処理
//=============================================================================
HRESULT CPlayer::ResultInit(void)
{
	// 自動移動コンポーネントの追加
	AddComponent<CAutoMoveComponent>();

	// 投擲コンポーネントの追加
	AddComponent<CThrowComponent>();

	// エイムコンポーネントの追加
	auto aim = AddComponent<CAimComponent>();

	if (!aim)
	{
		return E_FAIL;
	}

	// エイムは最初は非表示
	aim->InvisibleAim();

	// レイキャストコンポーネントの追加
	AddComponent<CRaycastComponent>();

	// インスタンスのポインタを渡す
	m_stateMachine.Start(this);

	// 初期状態のステートをセット
	m_stateMachine.ChangeState<CPlayerStandState>();

	//=============================================
	// プレイヤーIDアイコンUI
	//=============================================

	// シーンの取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return E_FAIL;
	}

	// IDロゴオブジェクトの生成
	m_pIDIconUI = scene->CreateObject();

	m_pIDIconUI->SetTag("IDIcon");

	// ビルボードレンダーコンポーネント
	auto uiID = m_pIDIconUI->AddComponent<CBillboardRenderComponent>();
	auto uiIDTransform = m_pIDIconUI->AddComponent<CTransformComponent>();

	auto playerTransform = GetComponent<CTransformComponent>();

	// 生成位置(オフセット)
	uiIDTransform->Position = playerTransform->Position + D3DXVECTOR3(0.0f, 70.0f, 0.0f);

	// デバイスの取得
	auto device = CManager::Instance()->GetRenderer()->GetDevice();

	// 色の設定
	uiID->SetColor(ColorConst::DX::WHITE);

	// サイズの設定
	uiID->SetSize(20.0f, 13.0f);

	//-------------------------------------------------------------------------
	// ビルボード行列
	//-------------------------------------------------------------------------
	uiID->SetBillboardTransform(device, uiIDTransform->Position);

	// 描画順の設定
	uiID->SetLayer(RenderLayer::UI);

	// テクスチャの設定
	uiID->SetTexture("data/TEXTURE/Players.png");

	if (uiID)
	{
		switch (m_PlayerId)
		{
		case 0:
			uiID->SetUVFrame(0, 4);
			break;
		case 1:
			uiID->SetUVFrame(1, 4);
			break;
		case 2:
			uiID->SetUVFrame(2, 4);
			break;
		case 3:
			uiID->SetUVFrame(3, 4);
			break;
		}
	}

	return S_OK;
}

//=============================================================================
// ジャンプ時のエフェクト処理処理
//=============================================================================
void CPlayer::PlayJumpEffect(void)
{
    // 既存の雪煙パーティクル
    auto emitter = m_ParticleObject ? m_ParticleObject->GetComponent<CParticleEmitterComponent>() : nullptr;
    if (emitter)
    {
        emitter->SpawnShape = ParticleSpawnShape::Circle;
        emitter->Radius = 18.0f;
        emitter->EmitBurst(18);
        emitter->SpawnShape = ParticleSpawnShape::Point;
    }

    // ジャンプした瞬間の足元に、追従しない波紋を生成する
    auto scene = CManager::Instance()->GetSceneManager()->GetScene();
    auto playerTransform = GetComponent<CTransformComponent>();
    if (!scene || !playerTransform)
    {
        return;
    }

    auto rippleObject = scene->CreateObject();
    if (!rippleObject)
    {
        return;
    }

    auto rippleTransform = rippleObject->AddComponent<CTransformComponent>();
    if (!rippleTransform)
    {
        rippleObject->Destroy();
        return;
    }

    // 波紋は接地面の向きに合わせず、水平に広がる平面として描画する。
    constexpr float FOOT_OFFSET = 37.25f;
    rippleTransform->Position = playerTransform->Position;
    rippleTransform->Position.y += FOOT_OFFSET;
    rippleTransform->Rotation = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    rippleTransform->UseQuaternion = false;
    auto ripple = rippleObject->AddComponent<CMeshCylinderRenderComponent>();
    if (!ripple || FAILED(ripple->StartRipple(D3DXCOLOR(1.0f, 0.0f, 0.0f, 0.9f), 100.0f, 0.95f)))
    {
        rippleObject->Destroy();
    }
}
//=============================================================================
// 更新処理
//=============================================================================
void CPlayer::Update(void)
{
	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

    // ゲームオブジェクトの更新
    CGameObject::Update();

    // ステートマシン更新
    m_stateMachine.Update();

	// 入力判定の取得
	InputData input = GatherInput();

	auto transform = GetComponent<CTransformComponent>();

	// デルタタイムの取得
	float dt = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	auto network = CManager::Instance()->GetNetworkManager();

	//============================================================
	// LocalPlayerなら入力をサーバーへ送信
	//============================================================
	if (m_IsLocalPlayer)
	{
		if (network && network->IsConnected() && network->IsJoined())
		{
			// 一定間隔で位置を送信
			m_NetworkSendTimer += dt;

			if (m_NetworkSendTimer >= m_NetworkSendInterval)
			{
				m_NetworkSendTimer = 0.0f;

				D3DXQUATERNION networkQuaternion = transform->Quaternion;
				if (!transform->UseQuaternion)
				{
					D3DXQuaternionRotationYawPitchRoll(
						&networkQuaternion,
						transform->Rotation.y,
						transform->Rotation.x,
						transform->Rotation.z
					);
				}
				network->SendPlayerTransform(
					transform->Position,
					transform->Rotation,
					networkQuaternion
				);
			}
		}

		// ハーフパイプの面に合わせた姿勢制御
		UpdateSurfaceAlignment(dt);
	}
	//============================================================
	// リモートプレイヤー
	//============================================================
	else
	{
		UpdateNetworkTransform(dt);
	}

	if (!m_IsLocalPlayer)
	{
		return;
	}

	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

#ifdef _DEBUG
	if (pCamera->GetMode() == CCamera::MODE_EDIT &&
		pKeyboard->GetTrigger(DIK_C) == true)
	{
		// 三人称カメラ
		pCamera->SetCamMode(CCamera::MODE_THIRD_PERSON);
	}
	else if (pCamera->GetMode() == CCamera::MODE_THIRD_PERSON &&
		pKeyboard->GetTrigger(DIK_C) == true)
	{
		// エディターカメラ
		pCamera->SetCamMode(CCamera::MODE_EDIT);
	}
#endif

	// プレイヤーの準備・スキップ処理
	UpdateReady();

	// エイムコンポーネント取得
	auto aim = GetComponent<CAimComponent>();

	// 投擲コンポーネントの取得
	auto ballThrow = GetComponent<CThrowComponent>();

	// 自動移動コンポーネントの取得
	auto autoMove = GetComponent<CAutoMoveComponent>();

	// 自動移動中の手の軌跡を管理
	if (autoMove && !GetComponent<CHandTrailComponent>())
	{
		AddComponent<CHandTrailComponent>();
	}

	if (CManager::Instance()->GetSceneManager()->GetMode() == CScene::Mode::Tutorial)
	{
		if (autoMove && autoMove->IsFinish())
		{
			if (ballThrow)
			{
				auto scene = CManager::Instance()->GetSceneManager()->GetScene();

				auto snowBallCount = scene->FindGameObject("SnowBallCount");

				// カウント描画コンポーネント
				auto count = snowBallCount->GetComponent<CCountRenderComponent>();

				ballThrow->SetThrowNum(50);
				count->SetCount(ballThrow->GetCurrentThrowCount());
			}
		}
	}

	auto thirdPersonCamera = pCamera && pCamera->GetMode() == CCamera::MODE_THIRD_PERSON
		? dynamic_cast<CThirdPersonCamera*>(pCamera->GetController())
		: nullptr;
	const bool isLandingView = thirdPersonCamera && thirdPersonCamera->IsLandingView();

	if (isLandingView && !m_IsLandingMotion)
	{
		if (auto character = GetComponent<CCharacterComponent>())
		{
			character->PlayMotion(1, 10);
		}
	}
	m_IsLandingMotion = isLandingView;

	if (aim && autoMove && autoMove->IsJump() && !isLandingView)
	{
		aim->MoveAim(input.moveDir, dt);
		aim->VisibleAim();
	}
	else if (aim)
	{
		aim->InvisibleAim();
	}

	// 玉の投擲
	if (autoMove->IsJump() && !isLandingView &&
		(pKeyboard->GetTrigger(DIK_F) || pJoypad->GetTriggerR2()))
	{
		if (ballThrow)
		{
			ballThrow->Throw();
		}

		// シーンの取得
		auto scene = CManager::Instance()->GetSceneManager()->GetScene();

		// 雪玉カウントの取得
		auto countObject = scene->FindGameObject("SnowBallCount");

		if (countObject)
		{
			// カウント描画コンポーネント
			auto Count = countObject->GetComponent<CCountRenderComponent>();

			auto throwCmp = GetComponent<CThrowComponent>();

			Count->SetCount(throwCmp->GetCurrentThrowCount());
		}
	}

	if (!transform || !m_ParticleObject)
	{
		return;
	}

	auto particleTransform = m_ParticleObject->GetComponent<CTransformComponent>();

	if (!particleTransform)
	{
		return;
	}


	// 松明の先端位置
	D3DXVECTOR3 localTipPosition(0.0f, 10.0f, 0.0f);

	// ローカルからワールドへ
	particleTransform->Position = LocalToWorld(
		localTipPosition,
		transform->Position,
		transform->Rotation,
		transform->Scale
	);

	// パーティクル取得
	auto fire = m_ParticleObject->GetComponent<CParticleEmitterComponent>();

	if (fire && m_stateMachine.IsCurrentState<CPlayerChargeState>())
	{
		// 再生
		if (fire)
		{
			fire->SetPlay(true);
		}

		// カラーモジュール取得
		auto color = fire->GetModule<CParticleColorModule>();

		//// スコア加算の音
		//constexpr int INTERVAL = 20;
		//static int count = 0;
		//++count;

		// パーティクルの色変更
		if (autoMove->GetPressCount() > 0.18f)
		{
			//if (count > INTERVAL)
			//{
			//	CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::CHARGE/*, random::Get(0.8f, 1.0f), random::Get(0.9f, 1.1f)*/);
			//	count = 0;
			//}

			color->SetColor({ 0.7f, 0.8f, 0.2f, 1.0f });
		}
		else if (autoMove->GetPressCount() > 0.09f)
		{
			//if (count > INTERVAL)
			//{
			//	CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::CHARGE2/*, random::Get(0.8f, 1.0f), random::Get(0.9f, 1.1f)*/);
			//	count = 0;
			//}

			color->SetColor({ 1.0f, 0.2f, 0.2f, 1.0f });
		}
		else
		{
			//if (count > INTERVAL)
			//{
			//	CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::CHARGE3/*, random::Get(0.8f, 1.0f), random::Get(0.9f, 1.1f)*/);
			//	count = 0;
			//}

			color->SetColor({ 0.4f, 0.4f, 0.8f, 1.0f });
		}
	}
	else
	{
		if (fire)
		{
			fire->SetPlay(false);
		}
	}

	// 移動中にモデルパーティクルを生成
	if ((m_stateMachine.IsCurrentState<CPlayerChargeState>() || m_stateMachine.IsCurrentState<CPlayerMoveState>()) && 
		autoMove->IsAutoMove())
	{
		// 生成後は粒子が自分で移動するため、プレイヤーへの追従は行わない
		if (m_pModelParticleObject)
		{
			auto modelTransform = m_pModelParticleObject->GetComponent<CTransformComponent>();
			auto modelEmitter = m_pModelParticleObject->GetComponent<CModelParticleEmitterComponent>();
			if (modelTransform && modelEmitter)
			{
				modelTransform->Position = transform->Position;
				modelEmitter->EmitBurst(4);
			}
		}
	}
}

//=============================================================================
//  接続シーンの準備状態処理
//=============================================================================
void CPlayer::UpdateConnectReady(void)
{
	auto keyboard = CManager::Instance()->GetInput()->GetKeyboard();
	auto joypad = CManager::Instance()->GetInput()->GetJoypad();

	// サーバーへ準備完了を送信
	auto network = CManager::Instance()->GetNetworkManager();

	if (!m_IsReady && m_pReadyUI && !network->IsGameReady() &&
		(keyboard->GetTrigger(DIK_RETURN) || joypad->GetTrigger(CInputJoypad::JOYKEY_A)))
	{
		// 準備UIの取得
		auto readyUI = m_pReadyUI->GetComponent<CUIComponent>();

		// 準備完了
		if (readyUI)
		{
			readyUI->SetUVFrame(2, 3);
		}

		// 準備完了状態
		m_IsReady = true;

		if (network)
		{
			network->SendPlayerReady(true);
		}

		// SEの再生
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SELECT);
	}
	else if (m_IsReady && m_pReadyUI && !network->IsGameReady() &&
		(keyboard->GetTrigger(DIK_BACKSPACE) || joypad->GetTrigger(CInputJoypad::JOYKEY_B)))
	{
		// 準備UIの取得
		auto readyUI = m_pReadyUI->GetComponent<CUIComponent>();

		// 準備OK (完了前)
		if (readyUI)
		{
			readyUI->SetUVFrame(1, 3);
		}

		// 準備完了状態解除
		m_IsReady = false;

		if (network)
		{
			network->SendPlayerReady(false);
		}

		// SEの再生
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SELECT);
	}
}

//=============================================================================
// チュートリアルのスキップ待ち処理
//=============================================================================
void CPlayer::UpdateTutorialSkip(void)
{
	auto keyboard = CManager::Instance()->GetInput()->GetKeyboard();
	auto joypad = CManager::Instance()->GetInput()->GetJoypad();

	// サーバーへ準備完了を送信
	auto network = CManager::Instance()->GetNetworkManager();

	// STARTボタン/TAB
	if (keyboard->GetTrigger(DIK_TAB) ||
		joypad->GetTrigger(CInputJoypad::JOYKEY_START))
	{
		// スキップ待ち状態を切り替える
		m_IsSkipWaiting = !m_IsSkipWaiting;

		// UI取得
		auto skipUI = m_pReadyUI->GetComponent<CUIComponent>();

		if (skipUI)
		{
			if (m_IsSkipWaiting)
			{
				// スキップ待ち
				skipUI->SetUVFrame(2, 3);

				// 準備完了状態
				m_IsReady = true;

				if (network)
				{
					network->SendPlayerSkipWaiting(true);
				}

				// SEの再生
				CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SELECT);
			}
			else
			{
				// 通常状態
				skipUI->SetUVFrame(1, 3);

				// 準備完了状態解除
				m_IsReady = false;

				if (network)
				{
					network->SendPlayerSkipWaiting(false);
				}

				// SEの再生
				CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SELECT);
			}
		}
	}
}

//=============================================================================
// プレイヤーの準備・スキップ処理
//=============================================================================
void CPlayer::UpdateReady(void)
{
	auto network = CManager::Instance()->GetNetworkManager();

	// Tutorialシーン
	if (CManager::Instance()->GetSceneManager()->GetMode() == CScene::Mode::Tutorial /*&& 
		!network->IsAllPlayersSkipWaiting()*/)
	{
		UpdateTutorialSkip();
	}
	// Connectシーン
	else if(CManager::Instance()->GetSceneManager()->GetMode() == CScene::Mode::Connect /*&&
		!network->IsAllPlayersReady()*/)
	{
		// 現在の準備完了処理
		UpdateConnectReady();
	}
}

//=============================================================================
// ハーフパイプの面に姿勢を合わせる
//=============================================================================
void CPlayer::UpdateSurfaceAlignment(float deltaTime)
{
	// コンポーネント取得
	auto ray = GetComponent<CRaycastComponent>();
	auto transform = GetComponent<CTransformComponent>();

	if (!ray || !transform)
	{
		return;
	}

	// 前フレームの接地状態を保存
	m_WasGrounded = m_IsGrounded;

	// プレイヤーの位置
	D3DXVECTOR3 position = transform->Position;

	// プレイヤーの少し上から下向きにレイを飛ばす
	D3DXVECTOR3 origin = position;
	origin.y += 50.0f;

	D3DXVECTOR3 direction(0.0f, -1.0f, 0.0f);

	// レイキャスト
	bool hit = ray->Raycast(origin, direction, 100.0f);

	m_IsGrounded = false;

	if (hit)
	{
		CGameObject* hitObject = ray->GetHitObject();

		// 必要に応じて、ハーフパイプ以外のオブジェクトを除外する
		if (hitObject)
		{
			m_SurfaceNormal = ray->GetHitNormal();

			// 正規化
			D3DXVec3Normalize(&m_SurfaceNormal, &m_SurfaceNormal);

			m_IsGrounded = true;
		}
	}

	// 自動移動コンポーネントを取得
	auto autoMove = GetComponent<CAutoMoveComponent>();

	bool isLandingView = false;
	auto camera = CManager::Instance()->GetCamera();
	if (camera && camera->GetMode() == CCamera::MODE_THIRD_PERSON)
	{
		auto thirdPersonCamera = dynamic_cast<CThirdPersonCamera*>(camera->GetController());
		isLandingView = thirdPersonCamera && thirdPersonCamera->IsLandingView();
	}

	//=============================================================================
	// 空中処理
	//=============================================================================
	if (!m_IsGrounded)
	{
		// 通常の空中ではX・Z軸の回転を戻し、着地視点では進行方向へ向きを合わせる
		D3DXVECTOR3 moveDirection = autoMove ? autoMove->GetMoveDirection() : D3DXVECTOR3(0.0f, 0.0f, 0.0f);
		ResetAirRotation(deltaTime, isLandingView ? &moveDirection : nullptr);

		return;
	}

	// 面への姿勢合わせが無効なら終了
	if (!m_AlignToSurface)
	{
		return;
	}

	//=============================================================================
	// 面の法線に沿う姿勢を計算する
	//=============================================================================

	// 面の法線をUp方向として使用する
	D3DXVECTOR3 up = m_SurfaceNormal;

	if (!autoMove)
	{
		return;
	}

	// 実際の進行方向を取得
	D3DXVECTOR3 forward = -autoMove->GetMoveDirection();

	// 方向ベクトルが有効か確認
	if (D3DXVec3LengthSq(&forward) < 0.0001f)
	{
		return;
	}

	// 進行方向から、面の法線方向の成分を取り除く
	// これによって進行方向を面に沿わせる
	float dot = D3DXVec3Dot(&forward, &up);

	forward -= up * dot;

	// 投影後のベクトルが十分な長さを持つか確認する
	if (D3DXVec3LengthSq(&forward) > 0.0001f)
	{
		// 正規化
		D3DXVec3Normalize(&forward, &forward);

		// 右方向を計算する
		D3DXVECTOR3 right;
		D3DXVec3Cross(&right, &up, &forward);

		if (D3DXVec3LengthSq(&right) > 0.0001f)
		{
			D3DXVec3Normalize(&right, &right);

			// 直交性を保つため、Forwardを再計算する
			D3DXVec3Cross(&forward, &right, &up);
			D3DXVec3Normalize(&forward, &forward);

			// 面に沿う方向を保存
			m_SurfaceForward = forward;

			//=============================================================
			// 面の法線と進行方向から回転行列を作成
			//=============================================================
			D3DXMATRIX rotationMatrix = Identity();

			// Right方向
			rotationMatrix._11 = right.x;
			rotationMatrix._12 = right.y;
			rotationMatrix._13 = right.z;

			// Up方向
			rotationMatrix._21 = up.x;
			rotationMatrix._22 = up.y;
			rotationMatrix._23 = up.z;

			// Forward方向
			rotationMatrix._31 = forward.x;
			rotationMatrix._32 = forward.y;
			rotationMatrix._33 = forward.z;

			//=============================================================
			// 回転行列をクォータニオンに変換
			//=============================================================
			D3DXQUATERNION surfaceRotation = MatrixToQuaternion(rotationMatrix);

			D3DXQUATERNION currentQuaternion = transform->Quaternion;
			D3DXQUATERNION targetQuaternion = surfaceRotation;

			// 補間率
			float t = 1.0f - expf(-5.0f * deltaTime);

			// クォータニオン補間
			D3DXQUATERNION resultQuaternion;

			D3DXQuaternionSlerp(
				&resultQuaternion,
				&currentQuaternion,
				&targetQuaternion,
				t
			);

			D3DXQuaternionNormalize(
				&resultQuaternion,
				&resultQuaternion
			);

			//=============================================================
			// トランスフォームに反映
			//=============================================================
			transform->Quaternion = resultQuaternion;
			transform->UseQuaternion = true;
		}
	}
}

//=============================================================================
// 空中姿勢をリセットする
//=============================================================================
void CPlayer::ResetAirRotation(float deltaTime, const D3DXVECTOR3* moveDirection)
{
	auto transform = GetComponent<CTransformComponent>();

	if (!transform)
	{
		return;
	}

	// 現在のクォータニオンから回転行列を作成
	D3DXMATRIX rotationMatrix;
	D3DXMatrixRotationQuaternion(
		&rotationMatrix,
		&transform->Quaternion
	);

	// 現在のForward方向を取得
	D3DXVECTOR3 forward(
		rotationMatrix._31,
		rotationMatrix._32,
		rotationMatrix._33
	);

	// Y軸方向の成分を取り除く
	forward.y = 0.0f;

	// 着地視点では、進行方向を水平面に投影して目標の向きにする
	if (moveDirection)
	{
		D3DXVECTOR3 targetForward = -*moveDirection;
		targetForward.y = 0.0f;
		if (D3DXVec3LengthSq(&targetForward) > 0.0001f)
		{
			D3DXVec3Normalize(&targetForward, &targetForward);
			forward = targetForward;
		}
	}

	// 方向が有効なら正規化
	if (D3DXVec3LengthSq(&forward) < 0.0001f)
	{
		return;
	}
	D3DXVec3Normalize(&forward, &forward);

	// 現在のY軸回転を取得
	float yaw = atan2f(forward.x, forward.z);

	// Y軸回転だけを残したクォータニオンを作成
	D3DXQUATERNION targetQuaternion;

	D3DXQuaternionRotationYawPitchRoll(
		&targetQuaternion,
		yaw,
		0.0f,
		0.0f
	);

	// 現在の回転から補間
	float t = 1.0f - expf(-5.0f * deltaTime);

	D3DXQUATERNION resultQuaternion;

	D3DXQuaternionSlerp(
		&resultQuaternion,
		&transform->Quaternion,
		&targetQuaternion,
		t
	);

	D3DXQuaternionNormalize(
		&resultQuaternion,
		&resultQuaternion
	);

	// 反映
	transform->Quaternion = resultQuaternion;
	transform->UseQuaternion = true;
}

//=============================================================================
// リモート用モーション更新
//=============================================================================
void CPlayer::UpdateNetworkMotion(bool isMoving)
{
	auto character = GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// 現在のモーションと同じなら何もしない
	if (m_NetworkMoving == isMoving)
	{
		return;
	}

	m_NetworkMoving = isMoving;

	if (m_NetworkMoving)
	{
		// 移動モーション
		character->PlayMotion(1, 10);
	}
	else
	{
		// 待機モーション
		character->PlayMotion(0, 10);
	}
}

//=============================================================================
// リモートプレイヤーの位置補間
//=============================================================================
void CPlayer::UpdateNetworkTransform(float dt)
{
	if (!m_HasNetworkTarget)
	{
		return;
	}

	auto transform = GetComponent<CTransformComponent>();

	if (!transform)
	{
		return;
	}

	// 補間速度
	float t = std::min(dt/* * 30.0f*/, 1.0f);

	// 位置補間
	D3DXVec3Lerp(
		&transform->Position,
		&transform->Position,
		&m_NetworkTargetPosition,
		t
	);

	// 回転補間
	D3DXQUATERNION result;

	D3DXQuaternionSlerp(
		&result,
		&transform->Quaternion,
		&m_NetworkTargetQuaternion,
		t
	);

	transform->Quaternion = result;
}

//=============================================================================
// トランスフォームを送る
//=============================================================================
void CPlayer::SendPlayerTransform(void)
{
	auto network = CManager::Instance()->GetNetworkManager();

	if (!network || !network->IsConnected())
	{
		return;
	}

	auto transform = GetComponent<CTransformComponent>();

	if (!transform)
	{
		return;
	}

	D3DXQUATERNION networkQuaternion = transform->Quaternion;
	if (!transform->UseQuaternion)
	{
		D3DXQuaternionRotationYawPitchRoll(
			&networkQuaternion,
			transform->Rotation.y,
			transform->Rotation.x,
			transform->Rotation.z
		);
	}
	network->SendPlayerTransform(transform->Position, transform->Rotation, networkQuaternion);
}

//=============================================================================
// 自動移動するかどうか
//=============================================================================
void CPlayer::SetIsAutoMove(bool flag)
{
	if (m_bAutoMove == flag)
	{
		return;
	}

	m_bAutoMove = flag;

	// 自動移動コンポーネントの追加
	auto autoMove = GetComponent<CAutoMoveComponent>();

	// 自動移動開始
	autoMove->StartAutoMove();
}

//=============================================================================
// 準備状態の設定
//=============================================================================
void CPlayer::SetReady(bool isReady)
{
	m_IsReady = isReady;

	if (!m_pReadyUI)
	{
		return;
	}

	auto readyUI = m_pReadyUI->GetComponent<CUIComponent>();

	if (!readyUI)
	{
		return;
	}

	if (isReady)
	{
		readyUI->SetUVFrame(2, 3);
	}
	else
	{
		readyUI->SetUVFrame(1, 3);
	}
}

//=============================================================================
// スキップ状態の設定
//=============================================================================
void CPlayer::SetSkipWaiting(bool isWaiting)
{
	m_IsReady = isWaiting;

	if (!m_pReadyUI)
	{
		return;
	}

	auto readyUI = m_pReadyUI->GetComponent<CUIComponent>();

	if (!readyUI)
	{
		return;
	}

	if (isWaiting)
	{
		readyUI->SetUVFrame(2, 3);
	}
	else
	{
		readyUI->SetUVFrame(1, 3);
	}
}

#ifdef _DEBUG
//=============================================================================
// Imguiのデバッグ描画処理
//=============================================================================
void CPlayer::DrawDebugGUI(void)
{
    // トランスフォームコンポーネントの取得
    auto transform = GetComponent<CTransformComponent>();

    if (!transform)
    {
        return;
    }

    // プレイヤー情報
    if (ImGui::TreeNode("Player Info"))
    {
		ImGui::Dummy(ImVec2(0.0f, 10.0f)); // 空白を空ける

		// リジッドボディコンポーネントの取得
		auto rigid = GetComponent<CRigidBodyComponent>();

		// ラジアン→角度に一時変換（静的変数で保持し操作中のみ更新）
		D3DXVECTOR3 degRot = D3DXToDegree(transform->Rotation);

		// 回転角度を - 180 ～ 180 度に正規化
		degRot.x = Normalize(degRot.x);
		degRot.y = Normalize(degRot.y);
		degRot.z = Normalize(degRot.z);

		bool isDynamic = rigid->IsDynamic();

		if (ImGui::Checkbox("is Dynamic", &isDynamic))
		{
			// true = Dynamic
			// false = Kinematic
			rigid->SetDynamic(isDynamic);
		}

		ImGui::Dummy(ImVec2(0.0f, 10.0f)); // 空白を空ける

		//*********************************************************************
		// POS の情報
		//*********************************************************************

		// 位置
		ImGui::Text("POS"); ImGui::SameLine(70); // ラベル位置微調整

		ImGui::Text("X:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80); // 幅を狭く
		ImGui::DragFloat("##Player_pos_x", (float*)&transform->Position.x, 1.0f, -7000.0f, 7000.0f, "%.1f");

		ImGui::SameLine();
		ImGui::Text("Y:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		ImGui::DragFloat("##Player_pos_y", (float*)&transform->Position.y, 1.0f, -7000.0f, 7000.0f, "%.1f");

		ImGui::SameLine();
		ImGui::Text("Z:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		ImGui::DragFloat("##Player_pos_z", (float*)&transform->Position.z, 1.0f, -7000.0f, 7000.0f, "%.1f");

		//*********************************************************************
		// ROT の情報
		//*********************************************************************

		ImGui::Dummy(ImVec2(0.0f, 10.0f)); // 空白を空ける

		// 向き
		ImGui::Text("ROT"); ImGui::SameLine(70); // ラベル位置微調整

		ImGui::Text("X:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		bool changedX = ImGui::DragFloat("##Player_rot_x", &degRot.x, 0.1f, -180.0f, 180.0f, "%.2f");

		ImGui::SameLine();
		ImGui::Text("Y:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		bool changedY = ImGui::DragFloat("##Player_rot_y", &degRot.y, 0.1f, -180.0f, 180.0f, "%.2f");

		ImGui::SameLine();
		ImGui::Text("Z:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		bool changedZ = ImGui::DragFloat("##Player_rot_z", &degRot.z, 0.1f, -180.0f, 180.0f, "%.2f");

		bool isRotChanged = changedX || changedY || changedZ;

		//*********************************************************************
		// SIZE の情報
		//*********************************************************************

		ImGui::Dummy(ImVec2(0.0f, 10.0f)); // 空白を空ける

		// ラベル
		ImGui::Text("SIZE"); ImGui::SameLine(70); // ラベルの位置ちょっと調整

		// X
		ImGui::Text("X:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		ImGui::DragFloat("##Player_size_x", (float*)&transform->Scale.x, 0.1f, -100.0f, 100.0f, "%.1f");

		// Y
		ImGui::SameLine();
		ImGui::Text("Y:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		ImGui::DragFloat("##Player_size_y", (float*)&transform->Scale.y, 0.1f, -100.0f, 100.0f, "%.1f");

		// Z
		ImGui::SameLine();
		ImGui::Text("Z:"); ImGui::SameLine();
		ImGui::SetNextItemWidth(80);
		ImGui::DragFloat("##Player_size_z", (float*)&transform->Scale.z, 0.1f, -100.0f, 100.0f, "%.1f");

		ImGui::Dummy(ImVec2(0.0f, 10.0f)); // 空白を空ける

		// 角度→ラジアンに戻す
		D3DXVECTOR3 rotRad = D3DXToRadian(degRot);

		if (isRotChanged)
		{
			// 静的ブロックなら即物理Transformも更新して同期
			if (!isDynamic)
			{
				// 回転が変わった時だけセット
				transform->Rotation = rotRad;

				D3DXMATRIX matRot;
				D3DXMatrixRotationYawPitchRoll(&matRot, rotRad.y, rotRad.x, rotRad.z);

				D3DXQUATERNION dq;
				D3DXQuaternionRotationMatrix(&dq, &matRot);

				transform->Quaternion = { dq.x, dq.y, dq.z, dq.w };
			}
		}
		else
		{
			degRot = D3DXToDegree(transform->Rotation);
		}

		ImGui::TreePop(); // 閉じる

		// 自動移動コンポーネントの取得
		auto autoMove = GetComponent<CAutoMoveComponent>();

		if (autoMove)
		{
			// 自動移動ポイントエディターの描画
			autoMove->DrawMovePointEditor();
		}
    }
}
#endif

// 最寄りの照準ターゲットへプレイヤーの水平向きを合わせる
void CPlayer::FaceNearestAimTarget(CPlayer* pPlayer)
{
	if (!pPlayer)
	{
		return;
	}

	auto aim = pPlayer->GetComponent<CAimComponent>();
	auto transform = pPlayer->GetComponent<CTransformComponent>();
	if (!aim || !transform)
	{
		return;
	}

	auto target = aim->FindNearestTarget();
	if (!target)
	{
		return;
	}

	D3DXVECTOR3 direction = target->GetAimCenter() - transform->Position;
	direction.y = 0.0f;
	if (D3DXVec3LengthSq(&direction) < 0.0001f)
	{
		return;
	}

	D3DXVec3Normalize(&direction, &direction);
	const float rotY = atan2f(-direction.x, -direction.z);
	D3DXQUATERNION quaternion;
	D3DXQuaternionRotationYawPitchRoll(&quaternion, rotY, 0.0f, 0.0f);
	transform->Quaternion = quaternion;
	transform->UseQuaternion = true;
}

//=============================================================================
// 操作許可フラグの設定
//=============================================================================
void CPlayer::SetControlFlag(bool flag)
{
	// 自動移動コンポーネントの取得
	auto autoMove = GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	autoMove->SetCanJump(flag);

	m_bControlFlag = flag; 
}

//=============================================================================
// 入力判定取得関数
//=============================================================================
CPlayer::InputData CPlayer::GatherInput(void)
{
	InputData input{};
	input.moveDir = INIT_VEC3;

	// ローカルプレイヤーではない場合
	// ネットワークから受信した入力を使用
	if (!m_IsLocalPlayer)
	{
		// サーバーから受信した入力を使用する
		return m_NetworkInput;
	}

	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();// キーボードの取得
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();		// ジョイパッドの取得
	XINPUT_STATE* pStick = pJoypad->GetStickAngle();							// スティックの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();						// カメラの取得
	D3DXVECTOR3 CamRot = pCamera->GetRot();										// カメラ角度の取得

	if (this == nullptr || !m_bControlFlag)
	{
		return input;
	}

	//---------------------------
	// ゲームパッド入力(左スティック)
	//---------------------------
	if (pJoypad->GetStickL() && pStick)
	{
		// 左スティックの取得
		float stickX = pStick->Gamepad.sThumbLX;
		float stickY = pStick->Gamepad.sThumbLY;
		float magnitude = sqrtf(stickX * stickX + stickY * stickY);

		if (magnitude >= CInputJoypad::DEADZONE)
		{
			stickX /= magnitude;
			stickY /= magnitude;

			float normMag =
				std::min((magnitude - CInputJoypad::DEADZONE) / (CInputJoypad::LSTICK_VALUE - CInputJoypad::DEADZONE), 1.0f);

			stickX *= normMag;
			stickY *= normMag;

			D3DXVECTOR3 dir;
			float yaw = CamRot.y;

			dir.x = -(stickX * cosf(yaw) + stickY * sinf(yaw));
			dir.z = stickX * sinf(-yaw) + stickY * cosf(yaw);
			dir.z = -dir.z;

			input.moveDir += D3DXVECTOR3(dir.x, 0, dir.z);
		}
	}

	//---------------------------
	// キーボード入力
	//---------------------------
	if (pKeyboard->GetPress(DIK_W))
	{
		input.moveDir += D3DXVECTOR3(-sinf(CamRot.y), 0, -cosf(CamRot.y));
	}
	if (pKeyboard->GetPress(DIK_S))
	{
		input.moveDir += D3DXVECTOR3(sinf(CamRot.y), 0, cosf(CamRot.y));
	}
	if (pKeyboard->GetPress(DIK_A))
	{
		input.moveDir += D3DXVECTOR3(cosf(CamRot.y), 0, -sinf(CamRot.y));
	}
	if (pKeyboard->GetPress(DIK_D))
	{
		input.moveDir += D3DXVECTOR3(-cosf(CamRot.y), 0, sinf(CamRot.y));
	}

	// 正規化
	if (input.moveDir.x != 0.0f || input.moveDir.z != 0.0f)
	{
		D3DXVec3Normalize(&input.moveDir, &input.moveDir);
	}

	return input;
}

//=============================================================================
// ステート用のフラグ更新処理
//=============================================================================
void CPlayer::UpdateMovementFlags(const D3DXVECTOR3& moveDir)
{
	m_bIsMoving = (moveDir.x != 0.0f || moveDir.z != 0.0f);
}