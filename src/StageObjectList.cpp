//=============================================================================
//
// ステージオブジェクトリスト処理 [StageObjectList.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "StageObjectList.h"
#include "MeshCylinderRenderComponent.h"
#include "Manager.h"
#include "TransformComponent.h"
#include "ParticleEmitterComponent.h"
#include "SceneManager.h"
#include "Scene.h"
#include "MatrixUtility.h"
#include <XModelRenderComponent.h>
#include "imguimaneger.h"
#include "RigidBodyComponent.h"
#include <CollisionGroup.h>
#include "XModelResource.h"
#include "Player.h"
#include "AimComponent.h"
#include "AimTargetComponent.h"
#include <FileDialogUtils.h>
#include "TimeSystem.h"
#include <ScoreRenderComponent.h>
#include <Ball.h>
#include "3DSpriteRenderComponent.h"
#include "ColorConstants.h"
#include <GhostObjectComponent.h>
#include "NetWorkManager.h"
#include "Sound.h"
#include <ModelParticleEmitterComponent.h>
#include <ParticleVelocityModule.h>
#include <ParticleGravityModule.h>
#include <ParticleSizeModule.h>
#include <ParticleColorModule.h>


// 名前空間の使用
using namespace MatrixUtil;
using namespace ColorConst;


CFloorBlock::CFloorBlock()
{

}

CFloorBlock::~CFloorBlock()
{

}

HRESULT CFloorBlock::Init(void)
{
	//// レンダーターゲットの取得
	//m_pRenderTarget = CRenderTargetManager::GetInstance().Get("RankingScreen");

	//if (!m_pRenderTarget)
	//{
	//	return E_FAIL;
	//}

	////------------------------------------
	//// マテリアルに貼る
	////------------------------------------

	//SetTexture(1, m_pRenderTarget->GetTexture());

	//// デバイスリソース管理へ登録
	//CDeviceResourceManager::GetInstance().Register(this);

	return S_OK;
}

void CFloorBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

void CFloorBlock::OnCollisionEnter(CGameObject* other)
{
	if (other->CompareTag("Player"))
	{
		//int n = 0;
	}
}


CWallBlock::CWallBlock()
{

}

CWallBlock::~CWallBlock()
{

}

HRESULT CWallBlock::Init(void)
{

	return S_OK;
}

void CWallBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();


}

CTorchBlock::CTorchBlock() :
	m_SoundHandle(CSoundManager::INVALID_HANDLE)
{

}

CTorchBlock::~CTorchBlock()
{
	////=====================================================================
	//// サウンド破棄
	////=====================================================================
	//auto soundManager = CManager::Instance()->GetSoundManager();

	//if (soundManager &&
	//	m_SoundHandle != CSoundManager::INVALID_HANDLE)
	//{
	//	soundManager->Stop(m_SoundHandle);

	//	m_SoundHandle = CSoundManager::INVALID_HANDLE;
	//}

	//=====================================================================
	// パーティクルオブジェクト削除
	//=====================================================================
	if (m_ParticleObject)
	{
		m_ParticleObject->Destroy();
		m_ParticleObject = nullptr;
	}
}

HRESULT CTorchBlock::Init(void)
{
	////=========================================================================
	//// 3DループSE再生
	////=========================================================================

	//// サウンドマネージャー取得
	//auto soundManager = CManager::Instance()->GetSoundManager();

	//if (soundManager)
	//{
	//	auto transform = GetComponent<CTransformComponent>();

	//	if (transform)
	//	{
	//		// 3Dサウンド再生
	//		m_SoundHandle = soundManager->Play3D(CSoundManager::SOUND_LABEL_FIRE, transform->Position);
	//	}
	//}

	// シーンの取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return S_OK;
	}

	//// 3D炎パーティクルオブジェクトの生成
	//m_ParticleObject = scene->CreateObject();

	//m_ParticleObject->SetTag("Particle3D");

	//// 松明の位置
	//auto transform = GetComponent<CTransformComponent>();

	//// パーティクルの位置
	//auto particle3DTransform = m_ParticleObject->AddComponent<CTransformComponent>();

	//// 松明の先端位置
	//D3DXVECTOR3 localTipPosition(0.0f, 30.0f, 0.0f);

	//// ローカルからワールドへ
	//particle3DTransform->Position = LocalToWorld(
	//	localTipPosition,
	//	transform->Position,
	//	transform->Rotation,
	//	transform->Scale
	//);

	//auto fire3D = m_ParticleObject->AddComponent<CParticleEmitterComponent>();

	//fire3D->SetLayer(RenderLayer::Particle3D);

	//// 放出空間の設定
	//fire3D->Space = ParticleSpace::Space3D;

	//// エミッターのセッターにテクスチャを設定
	//fire3D->SetTexture("data/TEXTURE/smoke.jpg");

	//// シェーダーの設定
	//fire3D->SetShader("data/Shader/Instancing/ParticleInstancing.fx");

	//fire3D->col = { 1.0f, 0.7f, 0.2f, 1.0f };
	//fire3D->EmitMode = ParticleEmitMode::Loop;
	//fire3D->Type = ParticleType::Fire;
	//fire3D->SpawnShape = ParticleSpawnShape::Point;
	//fire3D->Radius = 3.0f;
	//fire3D->EmitRate = 1;
	//fire3D->LifeTimeMin = 20;
	//fire3D->LifeTimeMax = 40;
	//fire3D->SpeedMin = 0.5f;
	//fire3D->SpeedMax = 2.0f;
	//fire3D->SizeMin = 20;
	//fire3D->SizeMax = 40;

	return S_OK;
}

void CTorchBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();

	//auto soundManager = CManager::Instance()->GetSoundManager();

	//auto transform = GetComponent<CTransformComponent>();

	//if (soundManager && transform &&
	//	m_SoundHandle != CSoundManager::INVALID_HANDLE)
	//{
	//	soundManager->UpdateSoundPosition(m_SoundHandle, transform->Position);
	//}

	//if (!transform || !m_ParticleObject)
	//{
	//	return;
	//}

	//auto particleTransform = m_ParticleObject->GetComponent<CTransformComponent>();

	//if (!particleTransform)
	//{
	//	return;
	//}

	//// 松明の先端位置
	//D3DXVECTOR3 localTipPosition(0.0f, 30.0f, 0.0f);

	//// ローカルからワールドへ
	//particleTransform->Position = LocalToWorld(
	//	localTipPosition,
	//	transform->Position,
	//	transform->Rotation,
	//	transform->Scale
	//);
}

CHalfPipeBlock::CHalfPipeBlock()
{

}

CHalfPipeBlock::~CHalfPipeBlock()
{

}

HRESULT CHalfPipeBlock::Init(void)
{

	return S_OK;
}

void CHalfPipeBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();

}

//=============================================================================
// コンストラクタ
//=============================================================================
CBasketBlock::CBasketBlock() :
	m_BasketId			(0),			// かごのID
	m_CenterPosition	(INIT_VEC3),	// バスケットの中心位置
	m_CenterRotation	(INIT_VEC3),	// 回転
	m_AimRadius			(400.0f),		// エイム可能な半径
	m_HeightOffset		(0.5f)			// 得点サークルの高さの間隔
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CBasketBlock::~CBasketBlock()
{
	m_CollectBox.clear();
	m_PointCircles.clear();
	m_TexPolys.clear();
}

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CBasketBlock::Init(void)
{
	// トランスフォームコンポーネントの取得
	auto transform = GetComponent<CTransformComponent>();

	if (!transform)
	{
		return E_FAIL;
	}

	// かごの中心となるローカル座標
	D3DXVECTOR3 localCenter(0.0f, CIRCLE_OFFSET_Y, 0.0f);

	// ワールド座標に変換
	m_CenterPosition = MatrixUtil::LocalToWorld(
		localCenter,
		transform->Position,
		transform->Rotation,
		transform->Scale
	);

	m_CenterRotation = transform->Rotation;

	// 溜めるかごの生成
	CreateCollectBox(m_CenterPosition, 22.0f);

	// 得点サークルの配置情報
	m_PointCircles =
	{
		{ 0, nullptr, D3DXVECTOR3(11.0f,	m_HeightOffset,		11.0f),		1.8f, 50 },
		{ 1, nullptr, D3DXVECTOR3(-10.0f,  m_HeightOffset,		-10.0f),	1.8f, 50 },
		{ 2, nullptr, D3DXVECTOR3(11.0f,	m_HeightOffset,		-12.0f),	1.8f, 50 },
		{ 3, nullptr, D3DXVECTOR3(12.0f,	m_HeightOffset,		0.0f),		1.8f, 30 },
		{ 4, nullptr, D3DXVECTOR3(-12.0f,  0.0f,				0.0f),		1.8f, 30 },
		{ 5, nullptr, D3DXVECTOR3(0.0f,	0.0f,				-4.0f),		1.8f, 30 },
		{ 6, nullptr, D3DXVECTOR3(0.0f,	-m_HeightOffset,	1.0f),		9.0f, 10 },
		{ 7, nullptr, D3DXVECTOR3(0.0f,	m_HeightOffset,		-15.0f),	1.8f, 30 },
		{ 8, nullptr, D3DXVECTOR3(-1.0f,	m_HeightOffset,		6.0f),		1.8f, 50 },
		{ 9, nullptr, D3DXVECTOR3(2.0f,	m_HeightOffset,		16.0f),		1.8f, 30 },
		{ 10, nullptr, D3DXVECTOR3(-11.0f,	m_HeightOffset,		11.0f),		1.8f, 50 },
	};

	// 得点サークル生成
	for (auto& data : m_PointCircles) 
	{
		D3DXVECTOR3 worldPosition = MatrixUtil::LocalToWorld(
			localCenter + data.LocalOffset,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		data.Object = CreatePointCircle(data.Id, worldPosition, data.Scale, data.Point);

		if (!data.Object)
		{
			return E_FAIL;
		}
	}

	// 板ポリテクスチャ配置情報
	m_TexPolys =
	{
		{ nullptr, D3DXVECTOR3(11.0f,  m_HeightOffset, 11.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(-10.0f,  m_HeightOffset, -10.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(11.0f,  m_HeightOffset, -12.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(12.0f,  m_HeightOffset, 0.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(-12.0f,  0.0f,           0.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(0.0f,  0.0f,           -4.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(0.0f, -m_HeightOffset, 1.0f), 7.4f,
		  "data/TEXTURE/Target_10.png", DX::WHITE },

		{ nullptr, D3DXVECTOR3(0.0f,  m_HeightOffset, -15.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(-1.0f,  m_HeightOffset, 6.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(2.0f,  m_HeightOffset, 16.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(-11.0f,  m_HeightOffset, 11.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },
	};

	// テクスチャ用板ポリの生成
	for (auto& data : m_TexPolys)
	{
		D3DXVECTOR3 worldPosition = MatrixUtil::LocalToWorld(
			localCenter + data.LocalOffset,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		data.Object = CreateTexPoly(
			worldPosition,
			data.Scale,
			data.TexturePath,
			data.Color
		);

		if (!data.Object)
		{
			return E_FAIL;
		}
	}

	//=============================================================================
	// エイム対象の設定
	//=============================================================================
	auto aimTarget = AddComponent<CAimTargetComponent>();

	if (!aimTarget)
	{
		return E_FAIL;
	}

	// 得点サークルの中心位置をローカル座標で指定
	aimTarget->SetLocalCenter(localCenter);

	// エイム可能な半径
	aimTarget->SetAimRadius(m_AimRadius);

	return S_OK;
}

//=============================================================================
// サークル再生成処理処理
//=============================================================================
void CBasketBlock::RecreateCircle(void)
{
	// 一度全削除
	RemoveAllPointCircle();

	m_PointCircles.clear();
	m_TexPolys.clear();

	// トランスフォームコンポーネントの取得
	auto transform = GetComponent<CTransformComponent>();

	if (!transform)
	{
		return;
	}

	// かごの中心となるローカル座標
	D3DXVECTOR3 localCenter(0.0f, CIRCLE_OFFSET_Y, 0.0f);

	// ワールド座標に変換
	m_CenterPosition = MatrixUtil::LocalToWorld(
		localCenter,
		transform->Position,
		transform->Rotation,
		transform->Scale
	);

	m_CenterRotation = transform->Rotation;

	// 得点サークルの配置情報
	m_PointCircles =
	{
		{ 0, nullptr, D3DXVECTOR3(11.0f,	m_HeightOffset,		11.0f),		1.8f, 50 },
		{ 1, nullptr, D3DXVECTOR3(-10.0f,  m_HeightOffset,		-10.0f),	1.8f, 50 },
		{ 2, nullptr, D3DXVECTOR3(11.0f,	m_HeightOffset,		-12.0f),	1.8f, 50 },
		{ 3, nullptr, D3DXVECTOR3(12.0f,	m_HeightOffset,		0.0f),		1.8f, 30 },
		{ 4, nullptr, D3DXVECTOR3(-12.0f,  0.0f,				0.0f),		1.8f, 30 },
		{ 5, nullptr, D3DXVECTOR3(0.0f,	0.0f,				-4.0f),		1.8f, 30 },
		{ 6, nullptr, D3DXVECTOR3(0.0f,	-m_HeightOffset,	1.0f),		9.0f, 10 },
		{ 7, nullptr, D3DXVECTOR3(0.0f,	m_HeightOffset,		-15.0f),	1.8f, 30 },
		{ 8, nullptr, D3DXVECTOR3(-1.0f,	m_HeightOffset,		6.0f),		1.8f, 50 },
		{ 9, nullptr, D3DXVECTOR3(2.0f,	m_HeightOffset,		16.0f),		1.8f, 30 },
		{ 10, nullptr, D3DXVECTOR3(-11.0f,	m_HeightOffset,		11.0f),		1.8f, 50 },
	};

	// 得点サークル生成
	for (auto& data : m_PointCircles)
	{
		D3DXVECTOR3 worldPosition = MatrixUtil::LocalToWorld(
			localCenter + data.LocalOffset,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		data.Object = CreatePointCircle(data.Id, worldPosition, data.Scale, data.Point);

		if (!data.Object)
		{
			return;
		}
	}

	// 板ポリテクスチャ配置情報
	m_TexPolys =
	{
		{ nullptr, D3DXVECTOR3(11.0f,  m_HeightOffset, 11.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(-10.0f,  m_HeightOffset, -10.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(11.0f,  m_HeightOffset, -12.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(12.0f,  m_HeightOffset, 0.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(-12.0f,  0.0f,           0.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(0.0f,  0.0f,           -4.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(0.0f, -m_HeightOffset, 1.0f), 7.4f,
		  "data/TEXTURE/Target_10.png", DX::WHITE },

		{ nullptr, D3DXVECTOR3(0.0f,  m_HeightOffset, -15.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(-1.0f,  m_HeightOffset, 6.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },

		{ nullptr, D3DXVECTOR3(2.0f,  m_HeightOffset, 16.0f), 1.3f,
		  "data/TEXTURE/Target_30_1.png", DX::GREEN },

		{ nullptr, D3DXVECTOR3(-11.0f,  m_HeightOffset, 11.0f), 1.3f,
		  "data/TEXTURE/Target_50.png", DX::RED },
	};

	// テクスチャ用板ポリの生成
	for (auto& data : m_TexPolys)
	{
		D3DXVECTOR3 worldPosition = MatrixUtil::LocalToWorld(
			localCenter + data.LocalOffset,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		data.Object = CreateTexPoly(
			worldPosition,
			data.Scale,
			data.TexturePath,
			data.Color
		);

		if (!data.Object)
		{
			return;
		}
	}

	//=============================================================================
	// エイム対象の設定
	//=============================================================================
	auto aimTarget = AddComponent<CAimTargetComponent>();

	if (!aimTarget)
	{
		return;
	}

	// 得点サークルの中心位置をローカル座標で指定
	aimTarget->SetLocalCenter(localCenter);

	// エイム可能な半径
	aimTarget->SetAimRadius(m_AimRadius);
}

//=============================================================================
// 更新処理
//=============================================================================
void CBasketBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();

	// 溜めるかごの更新
	UpdateCollectBox();

	// 得点サークルをかごに追従させる
	UpdatePointCircles();
}

//=============================================================================
// 溜めるかご更新処理
//=============================================================================
void CBasketBlock::UpdateCollectBox(void)
{
	auto transform = GetComponent<CTransformComponent>();

	if (!transform)
	{
		return;
	}

	// かごの中心となるローカル座標
	D3DXVECTOR3 localCenter(0.0f, 45.0f, 0.0f);

	// 現在の位置・回転・拡縮からワールド座標を計算
	m_CenterPosition = MatrixUtil::LocalToWorld(
		localCenter,
		transform->Position,
		transform->Rotation,
		transform->Scale
	);

	m_CenterRotation = transform->Rotation;

	// 得点サークルの高さを設定
	const D3DXVECTOR3 offsets[] =
	{
		D3DXVECTOR3(0.0f, m_HeightOffset, 0.0f),	// 50点
		D3DXVECTOR3(0.0f, 0.0f, 0.0f),				// 30点 
		D3DXVECTOR3(0.0f, -m_HeightOffset, 0.0f)	// 10点
	};

	// 溜めるかごを更新
	for (size_t i = 0; i < m_CollectBox.size(); ++i)
	{
		auto* circle = m_CollectBox[i];

		if (!circle)
		{
			continue;
		}

		auto circleTransform = circle->GetComponent<CTransformComponent>();

		if (!circleTransform)
		{
			continue;
		}
		
		// 中心位置に高さのオフセットを加える 
		circleTransform->Position = m_CenterPosition + offsets[i];
		circleTransform->SetRotation(m_CenterRotation);
	}
}

//=============================================================================
// 得点サークル更新処理
//=============================================================================
void CBasketBlock::UpdatePointCircles(void)
{
	auto transform = GetComponent<CTransformComponent>();

	if (!transform)
	{
		return;
	}

	// かごの中心となるローカル座標
	D3DXVECTOR3 localCenter(0.0f, CIRCLE_OFFSET_Y, 0.0f);

	// 現在の位置・回転・拡縮からワールド座標を計算
	m_CenterPosition = MatrixUtil::LocalToWorld(
		localCenter,
		transform->Position,
		transform->Rotation,
		transform->Scale
	);

	m_CenterRotation = transform->Rotation;
	
	// 得点サークルを更新
	for (auto& data : m_PointCircles)
	{
		if (!data.Object)
		{
			continue;
		}

		auto circleTransform = data.Object->GetComponent<CTransformComponent>();

		if (!circleTransform)
		{
			continue;
		}

		// ローカル座標からワールド座標へ変換
		circleTransform->Position = MatrixUtil::LocalToWorld(
			localCenter + data.LocalOffset,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		circleTransform->SetRotation(m_CenterRotation);
	}

	// テクスチャ板ポリ更新
	for (auto& data : m_TexPolys)
	{
		if (!data.Object)
		{
			continue;
		}

		auto polyTransform = data.Object->GetComponent<CTransformComponent>();

		if (!polyTransform)
		{
			continue;
		}

		polyTransform->Position = MatrixUtil::LocalToWorld(
			localCenter + data.LocalOffset,
			transform->Position,
			transform->Rotation,
			transform->Scale
		);

		polyTransform->SetRotation(m_CenterRotation);
	}
}

//=============================================================================
// 溜めるかご生成処理
//=============================================================================
CCollectBoxBlock* CBasketBlock::CreateCollectBox(
	const D3DXVECTOR3& position, float scale)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return nullptr;
	}

	// 溜めるかごオブジェクトの生成
	auto obj = scene->CreateObject<CCollectBoxBlock>();

	if (!obj)
	{
		return nullptr;
	}

	// トランスフォームコンポーネントの取得
	auto transform = obj->AddComponent<CTransformComponent>();

	if (!transform)
	{
		return nullptr;
	}

	transform->Position = position;
	transform->Scale = D3DXVECTOR3(scale, scale * 0.7f, scale);

	obj->SetTag("CollectBox");
	obj->SetGroupName("CollectBoxes");

	// モデル描画
	auto model = obj->AddComponent<CXModelRenderComponent>();

	if (!model)
	{
		return nullptr;
	}

	model->SetLayer(RenderLayer::Model);
	model->Load("data/MODELS/basketCollision.x");
	model->SetVisible(false);

	// 剛体
	auto rigid = obj->AddComponent<CRigidBodyComponent>();

	if (!rigid)
	{
		return nullptr;
	}

	rigid->SetCollisionFilter(
		COLLISION_GROUP_STAGE,
		COLLISION_GROUP_STAGE |
		COLLISION_GROUP_PLAYER |
		COLLISION_GROUP_GHOST |
		COLLISION_GROUP_ENEMY |
		COLLISION_GROUP_CAMERA | 
		COLLISION_GROUP_BALL
	);

	rigid->SetDynamic(false);

	// モデルサイズ取得
	D3DXVECTOR3 modelSize = model->GetModelSize();
	
	if (!model)
	{
		return nullptr;
	}

	auto resource = model->GetModel();

	if (resource)
	{
		auto triangleMesh = resource->CreateBulletTriangleMesh();

		rigid->CreateTriangleMesh(triangleMesh);
	}

	// 当たり判定更新
	rigid->UpdateFromScale(transform->Scale);

	// 溜めるかごを保存
	m_CollectBox.push_back(obj);

	return obj;
}

//=============================================================================
// 得点サークル生成処理
//=============================================================================
CPointCircleBlock* CBasketBlock::CreatePointCircle(
	uint32_t id, const D3DXVECTOR3& position, float scale, int point)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return nullptr;
	}

	// 得点サークルオブジェクトの生成
	auto obj = scene->CreateObject<CPointCircleBlock>();

	if (!obj)
	{
		return nullptr;
	}

	// ポインタの設定
	obj->SetBasket(this);

	// IDの設定
	obj->SetCircleId(id);

	// 初期化
	obj->Init();

	// トランスフォームコンポーネントの取得
	auto transform = obj->AddComponent<CTransformComponent>();

	if (!transform)
	{
		return nullptr;
	}

	transform->Position = position;
	transform->Scale = D3DXVECTOR3(scale, scale, scale);
	transform->SetRotation(m_CenterRotation);

	obj->SetTag("PointCircle");
	obj->SetGroupName("PointCircles");

	// 得点を設定
	obj->SetPoint(point);

	// モデル描画
	auto model = obj->AddComponent<CXModelRenderComponent>();

	if (!model)
	{
		return nullptr;
	}

	model->SetLayer(RenderLayer::Model);
	model->Load("data/MODELS/PointCircle.x");
	model->SetVisible(false);

	//-----------------------------------------
	// ゴーストオブジェクトの生成
	//-----------------------------------------

	// ゴーストオブジェクトコンポーネントの追加
	auto ghost = obj->AddComponent<CGhostObjectComponent>();

	// ゴーストの衝突フィルター
	ghost->SetCollisionFilter(
		COLLISION_GROUP_GHOST,
		COLLISION_GROUP_PLAYER |
		COLLISION_GROUP_STAGE |
		COLLISION_GROUP_ENEMY |
		COLLISION_GROUP_BALL
	);

	// モデルのサイズを取得
	D3DXVECTOR3 modelSize = model->GetModelSize();

	// シリンダートリガーを生成
	ghost->CreateCylinder(modelSize);

	// 当たり判定更新
	ghost->UpdateFromScale(transform->Scale);

	return obj;
}

//=============================================================================
// テクスチャ用板ポリ生成処理
//=============================================================================
CGameObject* CBasketBlock::CreateTexPoly(const D3DXVECTOR3 pos, float scale, const std::string texPath,
	const D3DXCOLOR col)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return nullptr;
	}

	// テクスチャ用板ポリオブジェクトの生成
	auto obj = scene->CreateObject<CPointCircleBlock>();

	if (!obj)
	{
		return nullptr;
	}

	// トランスフォームコンポーネントの取得
	auto transform = obj->AddComponent<CTransformComponent>();

	if (!transform)
	{
		return nullptr;
	}

	obj->SetTag("TexPoly");

	// 3D板ポリゴン描画
	auto sprite = obj->AddComponent<C3DSpriteRenderComponent>();

	if (sprite)
	{
		sprite->SetSize(80.0f, 80.0f);
		sprite->SetTexture(texPath);
		sprite->SetColor(col);
		sprite->SetIsVisible(true);
	}

	// 初期位置
	if (transform)
	{
		transform->Position = pos;
		transform->Scale = D3DXVECTOR3(scale, scale, scale);
		transform->SetRotation(m_CenterRotation);
	}

	return obj;
}

//=============================================================================
// 得点サークルと対応するテクスチャを削除
//=============================================================================
void CBasketBlock::RemovePointCircle(CPointCircleBlock* pointCircle)
{
	if (!pointCircle)
	{
		return;
	}

	for (size_t i = 0; i < m_PointCircles.size(); ++i)
	{
		if (m_PointCircles[i].Object != pointCircle)
		{
			continue;
		}

		// 対応するテクスチャ板ポリを取得
		CGameObject* texPoly = m_TexPolys[i].Object;

		// それぞれのオブジェクトを削除
		pointCircle->Destroy();
		texPoly->Destroy();

		// ポインタを無効化
		m_PointCircles[i].Object = nullptr;
		m_TexPolys[i].Object = nullptr;

		break;
	}
}

//=============================================================================
// IDで得点サークルと対応するテクスチャを削除
//=============================================================================
void CBasketBlock::RemovePointCircleById(uint32_t circleId)
{
	if (m_PointCircles.size() != m_TexPolys.size())
	{
		return;
	}

	for (size_t i = 0; i < m_PointCircles.size(); ++i)
	{
		if (m_PointCircles[i].Id != circleId)
		{
			continue;
		}

		CPointCircleBlock* pointCircle = m_PointCircles[i].Object;
		CGameObject* texPoly = m_TexPolys[i].Object;

		if (pointCircle)
		{
			pointCircle->Destroy();
			m_PointCircles[i].Object = nullptr;
		}

		if (texPoly)
		{
			texPoly->Destroy();
			m_TexPolys[i].Object = nullptr;
		}

		return;
	}
}

//=============================================================================
// 得点サークルと対応するテクスチャを全削除
//=============================================================================
void CBasketBlock::RemoveAllPointCircle(void)
{
	//if (m_PointCircles.size() != m_TexPolys.size())
	//{
	//	return;
	//}

	for (size_t i = 0; i < m_PointCircles.size(); ++i)
	{
		CPointCircleBlock* pointCircle = m_PointCircles[i].Object;
		CGameObject* texPoly = m_TexPolys[i].Object;

		if (pointCircle)
		{
			pointCircle->Destroy();
			m_PointCircles[i].Object = nullptr;
		}

		if (texPoly)
		{
			texPoly->Destroy();
			m_TexPolys[i].Object = nullptr;
		}

		return;
	}
}

//=============================================================================
// ID設定の描画
//=============================================================================
void CBasketBlock::DrawCustomUI(void)
{
	ImGui::Dummy(ImVec2(0.0f, 5.0f));

	//=========================================================
	// IDの設定
	//=========================================================

	int id = static_cast<int>(m_BasketId);

	if (ImGui::InputInt("ID", &id))
	{
		if (id >= 0)
		{
			m_BasketId = static_cast<uint32_t>(id);
		}
	}

	ImGui::Dummy(ImVec2(0.0f, 5.0f));
}

//=============================================================================
// JSONでの保存
//=============================================================================
void CBasketBlock::SaveToJson(json& b)
{
	CStageObject::SaveToJson(b);

	b["id"] = m_BasketId;
}

//=============================================================================
// JSONでの読み込み
//=============================================================================
void CBasketBlock::LoadFromJson(const json& b)
{
	CStageObject::LoadFromJson(b);

	if (b.contains("id"))
	{
		m_BasketId = b.value("id", 0);
	}
}

CRightBlock::CRightBlock()
{

}

CRightBlock::~CRightBlock()
{

}

HRESULT CRightBlock::Init(void)
{

	return S_OK;
}

void CRightBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();

}

CSignBoardBlock::CSignBoardBlock()
{

}

CSignBoardBlock::~CSignBoardBlock()
{

}

//=============================================================================
// 初期化
//=============================================================================
HRESULT CSignBoardBlock::Init(void)
{

	return S_OK;
}

//=============================================================================
// 広告看板ブロックの更新
//=============================================================================
void CSignBoardBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();

}

//=============================================================================
// 保存
//=============================================================================
void CSignBoardBlock::SaveToJson(json& j)
{
	CStageObject::SaveToJson(j);

	j["sign_textures"] = json::array();

	for (const auto& info : m_SignTextures)
	{
		j["sign_textures"].push_back(
			{
				{"face", info.FaceIndex},
				{"texture", info.TexturePath}
			}
		);
	}
}

//=============================================================================
// 読み込み
//=============================================================================
void CSignBoardBlock::LoadFromJson(const json& j)
{
	CStageObject::LoadFromJson(j);

	m_SignTextures.clear();

	if (!j.contains("sign_textures") ||
		!j["sign_textures"].is_array())
	{
		return;
	}

	for (const auto& item : j["sign_textures"])
	{
		SignTextureInfo info;

		info.FaceIndex = item.value("face", 0);
		info.TexturePath = item.value("texture", "");

		m_SignTextures.push_back(info);
	}

	ApplySignTextures();
}

//=============================================================================
// カスタムGUI
//=============================================================================
void CSignBoardBlock::DrawCustomUI(void)
{
	if (!ImGui::CollapsingHeader("SignBoardTexture"))
	{
		return;
	}

	if (ImGui::Button("Add Settings"))
	{
		m_SignTextures.emplace_back();
	}

	ImGui::Separator();

	for (int i = 0; i < static_cast<int>(m_SignTextures.size()); )
	{
		auto& info = m_SignTextures[i];

		ImGui::PushID(i);

		ImGui::Text("Set Texture %d", i + 1);

		ImGui::InputInt("Subset Num", &info.FaceIndex);

		char path[256] = {};

		strncpy_s(
			path,
			sizeof(path),
			info.TexturePath.c_str(),
			_TRUNCATE
		);

		if (ImGui::InputText("TexturePath", path, sizeof(path)))
		{
			info.TexturePath = path;
		}

		if (ImGui::Button("Apply"))
		{
			ApplySignTextures();
		}

		ImGui::SameLine();

		if (ImGui::Button("Delete"))
		{
			m_SignTextures.erase(
				m_SignTextures.begin() + i
			);

			ApplySignTextures();

			ImGui::PopID();
			continue;
		}

		ImGui::Separator();

		ImGui::PopID();

		++i;
	}
}

//=============================================================================
// テクスチャ設定を適用
//=============================================================================
void CSignBoardBlock::ApplySignTextures(void)
{
	auto renderer = GetComponent<CXModelRenderComponent>();

	if (!renderer)
	{
		return;
	}

	renderer->ClearFaceTextures();

	for (const auto& info : m_SignTextures)
	{
		if (info.FaceIndex < 0)
		{
			continue;
		}

		if (info.TexturePath.empty())
		{
			continue;
		}

		renderer->SetFaceTexture(
			info.FaceIndex,
			info.TexturePath
		);
	}
}


//=============================================================================
// コンストラクタ
//=============================================================================
CRiftPoleBlock::CRiftPoleBlock()
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CRiftPoleBlock::~CRiftPoleBlock()
{

}

//=============================================================================
// 初期化
//=============================================================================
HRESULT CRiftPoleBlock::Init(void)
{

	return S_OK;
}

//=============================================================================
// 更新処理
//=============================================================================
void CRiftPoleBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}


//=============================================================================
// 得点サークルのコンストラクタ
//=============================================================================
CPointCircleBlock::CPointCircleBlock() :
	m_Basket	(nullptr),	// かごのポインタ
	m_CircleId	(0),		// ID
	m_Point		(0),		// 得点
	m_IsScored	(false)		// 得点済みフラグ
{

}

//=============================================================================
// 得点サークルのデストラクタ
//=============================================================================
CPointCircleBlock::~CPointCircleBlock()
{

}

//=============================================================================
// 得点サークルの初期化処理
//=============================================================================
HRESULT CPointCircleBlock::Init(void)
{
	// シーンの取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	// 移動中にプレイヤー位置からモデル粒子を出す
	m_pModelParticleObject = scene->CreateObject();
	m_pModelParticleObject->SetTag("ModelParticle_Player");
	m_pModelParticleObject->AddComponent<CTransformComponent>();

	auto modelEmitter = m_pModelParticleObject->AddComponent<CModelParticleEmitterComponent>();
	if (FAILED(modelEmitter->LoadModel("data/MODELS/effect_Colorful.x")))
	{
		m_pModelParticleObject->Destroy();
		m_pModelParticleObject = nullptr;
	}
	else
	{
		modelEmitter->LifeTimeMin = 80.0f;
		modelEmitter->LifeTimeMax = 100.0f;
		modelEmitter->SizeMin = 0.25f;
		modelEmitter->SizeMax = 0.4f;
		modelEmitter->Color = { 0.7f, 0.9f, 1.0f, 1.0f };

		// 速度モジュール
		auto modelVelocity = modelEmitter->AddModule<CParticleVelocityModule>();
		modelVelocity->VelocityMin = { -2.5f, 10.5f, -2.5f };
		modelVelocity->VelocityMax = { 2.5f, 30.0f, 2.5f };

		// 重力モジュール
		auto modelGravity = modelEmitter->AddModule<CParticleGravityModule>();
		modelGravity->Gravity = { 0.0f, -0.15f, 0.0f };

		// サイズモジュール
		auto modelSize = modelEmitter->AddModule<CParticleSizeModule>();
		modelSize->StartSize = 4.0f;
		modelSize->EndSize = 2.0f;

		// カラーモジュール
		auto modelColor = modelEmitter->AddModule<CParticleColorModule>();
		modelColor->StartColor = { 0.7f, 0.9f, 1.0f, 1.0f };
		modelColor->EndColor = { 0.7f, 0.9f, 1.0f, 0.0f };
	}
	return S_OK;
}

//=============================================================================
// 得点サークルの更新処理
//=============================================================================
void CPointCircleBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

//=============================================================================
// スコア加算
//=============================================================================
void CPointCircleBlock::AddScore(int point)
{
	// シーンの取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// Scoreタグのオブジェクトを取得
	auto scoreObject = scene->FindGameObject("Score");

	if (!scoreObject || !scoreObject->CompareTag("Score"))
	{
		return;
	}

	auto score = scoreObject->GetComponent<CScoreRenderComponent>();

	if (!score)
	{
		return;
	}

	// スコア加算
	score->AddScore(point);
}

//=============================================================================
// トリガーエンター
//=============================================================================
void CPointCircleBlock::OnTriggerEnter(CGameObject* other)
{
	if (!other || !other->CompareTag("Ball"))
	{
		return;
	}
	auto ball = dynamic_cast<CBall*>(other);
	if (!ball)
	{
		return;
	}

	const int awardedPoint = ball->RegisterScore(m_Point);
	if (awardedPoint <= 0)
	{
		return;
	}

	//// すでに得点済みなら処理しない
	//if (m_IsScored)
	//{
	//	return;
	//}

	//// 得点済みにする
	//m_IsScored = true;

	// 得点加算
	AddScore(awardedPoint);

	// ネットワーク取得
	auto network = CManager::Instance()->GetNetworkManager();

	if (CManager::Instance()->GetSceneManager()->GetMode() != CScene::Mode::Tutorial)
	{
		if (network && network->IsConnected())
		{
			// サーバーに得点を通知
			network->SendAddScore(awardedPoint);
		}
	}

	// 50点・30点なら削除
	if (m_Point == 50 || m_Point == 30)
	{
		auto scene = CManager::Instance()->GetSceneManager()->GetScene();
		auto scoreTransform = GetComponent<CTransformComponent>();
		if (scene && scoreTransform)
		{
			auto rippleObject = scene->CreateObject();
			if (rippleObject)
			{
				auto rippleTransform = rippleObject->AddComponent<CTransformComponent>();
				auto ripple = rippleObject->AddComponent<CMeshCylinderRenderComponent>();
				if (rippleTransform && ripple)
				{
					rippleTransform->Position = { scoreTransform->Position.x,scoreTransform->Position.y + 50.0f,scoreTransform->Position.z };
					rippleTransform->Rotation = scoreTransform->Rotation;
					rippleTransform->UseQuaternion = false;
					if (FAILED(ripple->StartRipple(D3DXCOLOR(1.0f, 0.9f, 0.35f, 1.0f), 300.0f, 3.0f)))
					{
						rippleObject->Destroy();
					}
				}
				else
				{
					rippleObject->Destroy();
				}
			}
		}

		if (m_pModelParticleObject)
		{
			//auto scene = CManager::Instance()->GetSceneManager()->GetScene();
			//auto scoreTransform = GetComponent<CTransformComponent>();

			auto modelTransform = m_pModelParticleObject->GetComponent<CTransformComponent>();
			auto modelEmitter = m_pModelParticleObject->GetComponent<CModelParticleEmitterComponent>();

			if (modelTransform && modelEmitter)
			{
				modelTransform->Position = scoreTransform->Position;
				modelEmitter->EmitBurst(30);
			}
		}

		if (CManager::Instance()->GetSceneManager()->GetMode() != CScene::Mode::Tutorial)
		{
			// スコア獲得SEの再生
			CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SCORE_GET);

			// 歓声SEの再生
			CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::VOICE);

			if (network && m_Basket)
			{
				network->SendPointCircleScored(m_Basket->GetBasketId(), m_CircleId);
			}
		}
		else
		{
			// スコア獲得SEの再生
			CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SCORE_GET);
		}

		if (m_Basket)
		{
			m_Basket->RemovePointCircleById(m_CircleId);
		}
	}
}

//=============================================================================
// ゲートバナーのコンストラクタ
//=============================================================================
CGateBannerBlock::CGateBannerBlock()
{

}

//=============================================================================
// ゲートバナーのデストラクタ
//=============================================================================
CGateBannerBlock::~CGateBannerBlock()
{

}

//=============================================================================
// ゲートバナーの初期化処理
//=============================================================================
HRESULT CGateBannerBlock::Init(void)
{
	return S_OK;
}

//=============================================================================
// ゲートバナーの更新処理
//=============================================================================
void CGateBannerBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();

}

//=============================================================================
// 保存
//=============================================================================
void CGateBannerBlock::SaveToJson(json& j)
{
	CStageObject::SaveToJson(j);

	j["sign_textures"] = json::array();

	for (const auto& info : m_SignTextures)
	{
		j["sign_textures"].push_back(
			{
				{"face", info.FaceIndex},
				{"texture", info.TexturePath}
			}
		);
	}
}

//=============================================================================
// 読み込み
//=============================================================================
void CGateBannerBlock::LoadFromJson(const json& j)
{
	CStageObject::LoadFromJson(j);

	m_SignTextures.clear();

	if (!j.contains("sign_textures") ||
		!j["sign_textures"].is_array())
	{
		return;
	}

	for (const auto& item : j["sign_textures"])
	{
		SignTextureInfo info;

		info.FaceIndex = item.value("face", 0);
		info.TexturePath = item.value("texture", "");

		m_SignTextures.push_back(info);
	}

	ApplySignTextures();
}

//=============================================================================
// カスタムGUI
//=============================================================================
void CGateBannerBlock::DrawCustomUI(void)
{
	if (!ImGui::CollapsingHeader("SignBoardTexture"))
	{
		return;
	}

	if (ImGui::Button("Add Settings"))
	{
		m_SignTextures.emplace_back();
	}

	ImGui::Separator();

	for (int i = 0; i < static_cast<int>(m_SignTextures.size()); )
	{
		auto& info = m_SignTextures[i];

		ImGui::PushID(i);

		ImGui::Text("Set Texture %d", i + 1);

		ImGui::InputInt("Subset Num", &info.FaceIndex);

		char path[256] = {};

		strncpy_s(
			path,
			sizeof(path),
			info.TexturePath.c_str(),
			_TRUNCATE
		);

		if (ImGui::InputText("TexturePath", path, sizeof(path)))
		{
			info.TexturePath = path;
		}

		if (ImGui::Button("Apply"))
		{
			ApplySignTextures();
		}

		ImGui::SameLine();

		if (ImGui::Button("Delete"))
		{
			m_SignTextures.erase(
				m_SignTextures.begin() + i
			);

			ApplySignTextures();

			ImGui::PopID();
			continue;
		}

		ImGui::Separator();

		ImGui::PopID();

		++i;
	}
}

//=============================================================================
// テクスチャ設定を適用
//=============================================================================
void CGateBannerBlock::ApplySignTextures(void)
{
	auto renderer = GetComponent<CXModelRenderComponent>();

	if (!renderer)
	{
		return;
	}

	renderer->ClearFaceTextures();

	for (const auto& info : m_SignTextures)
	{
		if (info.FaceIndex < 0)
		{
			continue;
		}

		if (info.TexturePath.empty())
		{
			continue;
		}

		renderer->SetFaceTexture(
			info.FaceIndex,
			info.TexturePath
		);
	}
}

//=============================================================================
// コンストラクタ
//=============================================================================
CRiftBlock::CRiftBlock() :
	m_MoveDirection		(INIT_VEC3),	// 進行方向
	m_currentPoint		(0),			// 現在のポイント(エディタ用)
	m_StartMovePoint	(0),			// 移動開始ポイント
	m_AutoMoveSpeed		(100.0f)		// 移動スピード
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CRiftBlock::~CRiftBlock()
{

}

//=============================================================================
// 初期化
//=============================================================================
HRESULT CRiftBlock::Init(void)
{

	return S_OK;
}

//=============================================================================
// 更新処理
//=============================================================================
void CRiftBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();

	if (m_MovePoints.empty())
	{
		return;
	}

#ifdef _DEBUG

#else
	auto transform = GetComponent<CTransformComponent>();
	auto rigid = GetComponent<CRigidBodyComponent>();

	if (!transform || !rigid)
	{
		return;
	}

	// ポイント番号の範囲チェック
	if (m_StartMovePoint < 0 ||
		m_StartMovePoint >= static_cast<int>(m_MovePoints.size()))
	{
		m_StartMovePoint = 0;
	}

	// 現在の目標地点
	const D3DXVECTOR3& target = m_MovePoints[m_StartMovePoint];

	// 現在位置から目標地点への方向
	D3DXVECTOR3 dir = target - transform->Position;

	float dist = D3DXVec3Length(&dir);

	// 到着判定
	if (dist <= REACH_DIST)
	{
		m_StartMovePoint = (m_StartMovePoint + 1) % static_cast<int>(m_MovePoints.size());

		// 次の目標地点を取得
		dir = m_MovePoints[m_StartMovePoint] - transform->Position;

		dist = D3DXVec3Length(&dir);
	}

	// 移動方向が有効な場合
	if (dist > 0.0001f)
	{
		D3DXVec3Normalize(&dir, &dir);

		m_MoveDirection = dir;

		// デルタタイム
		const float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

		// 1フレームの移動距離
		const float moveDistance = m_AutoMoveSpeed * deltaTime;

		// 移動距離を制限
		const float actualDistance = (std::min)(moveDistance, dist);

		transform->Position += dir * actualDistance;

		// 進行方向から目標角度を求める
		float targetAngle = atan2f(-dir.x, -dir.z);

		// 現在の角度
		float currentAngle = transform->Rotation.y;

		// 角度差を求める（-PI ～ PI）
		float angleDiff = atan2f(
			sinf(targetAngle - currentAngle),
			cosf(targetAngle - currentAngle)
		);

		// 回転を補間
		transform->Rotation.y += angleDiff * std::min(ROTATION_SPEED * deltaTime, 1.0f);
	}

	// Bullet側の座標を同期
	rigid->Transform();

#endif

}

//=============================================================================
// リフトポールの自動移動ポイントエディターの描画
//=============================================================================
void CRiftBlock::DrawCustomUI(void)
{
	ImGui::Dummy(ImVec2(0.0f, 5.0f));

	//=========================================================
	// 開始ポイントの設定
	//=========================================================

	if (ImGui::InputInt("Start Point", &m_StartMovePoint))
	{
		SetStartPoint(m_StartMovePoint);
	}

	ImGui::Dummy(ImVec2(0.0f, 5.0f));

	// 自動移動ポイント設置エディター
	if (ImGui::TreeNode("MovePoint Editor"))
	{
		ImGui::Dummy(ImVec2(0.0f, 5.0f));

		//=========================================================
		// 自動移動ポイントの追加
		//=========================================================

		static float addPos[3] = { 0.0f,0.0f,0.0f };

		ImGui::DragFloat3("Add Point", addPos, 1.0f);

		ImGui::Dummy(ImVec2(0.0f, 5.0f));

		if (ImGui::Button("Add Move Point"))
		{
			AddMovePoint(D3DXVECTOR3(addPos[0], addPos[1], addPos[2]));
		}

		ImGui::Dummy(ImVec2(0.0f, 10.0f));

		//=========================================================
		// 自動移動ポイントリスト
		//=========================================================

		for (int i = 0; i < (int)m_MovePoints.size(); i++)
		{
			ImGui::PushID(i);

			char label[64];

			sprintf_s(label, "Point %d", i);

			if (ImGui::TreeNode(label))
			{
				ImGui::Dummy(ImVec2(0.0f, 5.0f));

				//=================================================
				// 位置
				//=================================================

				if (ImGui::DragFloat3("Pos", &m_MovePoints[i].x, 1.0f))
				{
					if (i < m_pPointObj.size() && m_pPointObj[i])
					{
						auto pointTransform = m_pPointObj[i]->GetComponent<CTransformComponent>();

						if (pointTransform)
						{
							pointTransform->Position = m_MovePoints[i];
						}
					}
				}

				ImGui::Dummy(ImVec2(0.0f, 5.0f));

				//=================================================
				// 削除
				//=================================================

				if (ImGui::Button("Delete Point"))
				{
					// モデル削除
					if (i < m_pPointObj.size())
					{
						if (m_pPointObj[i])
						{
							m_pPointObj[i]->Destroy();
						}

						m_pPointObj.erase(m_pPointObj.begin() + i);
					}

					m_MovePoints.erase(m_MovePoints.begin() + i);

					// currentPoint補正
					if (m_currentPoint >= (int)m_MovePoints.size())
					{
						m_currentPoint = std::max(0, (int)m_MovePoints.size() - 1);
					}

					ImGui::TreePop();
					ImGui::PopID();

					break;
				}

				ImGui::TreePop();
			}

			ImGui::PopID();
		}

		ImGui::Dummy(ImVec2(0.0f, 10.0f)); // 空白を空ける

		ImGui::TreePop(); // 閉じる
	}
}

//=============================================================================
// 自動移動ポイントの追加
//=============================================================================
void CRiftBlock::AddMovePoint(const D3DXVECTOR3& position)
{
	m_MovePoints.push_back(position);

#ifdef _DEBUG
	// デバッグ用自動移動ポイントモデルの生成
	CreateMovePointObject(position);
#endif
}

//=============================================================================
// ポイントデバッグ表示用モデル生成
//=============================================================================
void CRiftBlock::CreateMovePointObject(const D3DXVECTOR3& pos)
{
	// シーンの取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (scene)
	{
		// ゲームオブジェクトの生成
		auto point = scene->CreateObject();

		// タグの設定
		point->SetTag("RiftMovePoint");

		// トランスフォームコンポーネントの追加
		auto transform = point->AddComponent<CTransformComponent>();

		transform->Position = pos;

		//-----------------------------------------
		// モデル描画
		//-----------------------------------------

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

//=============================================================================
// JSONでの保存
//=============================================================================
void CRiftBlock::SaveToJson(json& b)
{
	CStageObject::SaveToJson(b);

	json pointArray = json::array();

	for (const auto& point : m_MovePoints)
	{
		pointArray.push_back({ point.x,point.y,point.z });
	}

	b["points"] = pointArray;

	b["start_point"] = m_StartMovePoint;
}

//=============================================================================
// JSONでの読み込み
//=============================================================================
void CRiftBlock::LoadFromJson(const json& b)
{
	CStageObject::LoadFromJson(b);

	for (auto obj : m_pPointObj)
	{
		if (obj)
		{
			obj->Uninit();
		}
	}

	m_pPointObj.clear();
	m_MovePoints.clear();

	if (b.contains("points"))
	{
		for (const auto& p : b["points"])
		{
			D3DXVECTOR3 point(p[0], p[1], p[2]);

			m_MovePoints.push_back(point);

#ifdef _DEBUG
			// ポイントデバッグ表示用モデルの生成
			CreateMovePointObject(point);
#endif
		}
	}

	if (b.contains("start_point"))
	{
		m_StartMovePoint = b.value("start_point", 0);
	}
}

CRainGrayBlock::CRainGrayBlock()
{

}

CRainGrayBlock::~CRainGrayBlock()
{

}

HRESULT CRainGrayBlock::Init(void)
{

	return S_OK;
}

void CRainGrayBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CRainOrangeBlock::CRainOrangeBlock()
{

}

CRainOrangeBlock::~CRainOrangeBlock()
{

}

HRESULT CRainOrangeBlock::Init(void)
{

	return S_OK;
}

void CRainOrangeBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CRainRedBlock::CRainRedBlock()
{

}

CRainRedBlock::~CRainRedBlock()
{

}

HRESULT CRainRedBlock::Init(void)
{

	return S_OK;
}

void CRainRedBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CRainYellowBlock::CRainYellowBlock()
{

}

CRainYellowBlock::~CRainYellowBlock()
{

}

HRESULT CRainYellowBlock::Init(void)
{

	return S_OK;
}

void CRainYellowBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CPodiumBlock::CPodiumBlock()
{

}

CPodiumBlock::~CPodiumBlock()
{

}

HRESULT CPodiumBlock::Init(void)
{

	return S_OK;
}

void CPodiumBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CCollectBoxBlock::CCollectBoxBlock()
{

}

CCollectBoxBlock::~CCollectBoxBlock()
{

}

HRESULT CCollectBoxBlock::Init(void)
{

	return S_OK;
}

void CCollectBoxBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CLodgeBlock::CLodgeBlock()
{

}

CLodgeBlock::~CLodgeBlock()
{

}

HRESULT CLodgeBlock::Init(void)
{

	return S_OK;
}

void CLodgeBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CTreesBlock::CTreesBlock()
{

}

CTreesBlock::~CTreesBlock()
{

}

HRESULT CTreesBlock::Init(void)
{

	return S_OK;
}

void CTreesBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CSlopeBlock::CSlopeBlock()
{

}

CSlopeBlock::~CSlopeBlock()
{

}

HRESULT CSlopeBlock::Init(void)
{

	return S_OK;
}

void CSlopeBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}

CMountainsBlock::CMountainsBlock()
{

}

CMountainsBlock::~CMountainsBlock()
{

}

HRESULT CMountainsBlock::Init(void)
{

	return S_OK;
}

void CMountainsBlock::Update(void)
{
	// ステージオブジェクトの更新
	CStageObject::Update();
}