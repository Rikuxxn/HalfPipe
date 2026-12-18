//=============================================================================
//
// タイトル処理 [Title.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Connect.h"
#include "Input.h"
#include "Manager.h"
#include "Parameter.h"
#include "InputManager.h"
#include "Camera.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "SpriteRenderComponent.h"
#include "TextureManager.h"
#include "SceneManager.h"
#include "Fade.h"
#include "LightComponent.h"
#include "CharacterComponent.h"
#include "Player.h"
#include "XModelRenderComponent.h"
#include "RigidBodyComponent.h"
#include "StageManager.h"
#include "TriggerObjectManager.h"
#include "Sky.h"
#include "ModelManager.h"
#include "GameTime.h"
#include "EditCamera.h"
#include "ThirdPersonCamera.h"
#include "CollisionGroup.h"
#include "Sound.h"
#include "StageEditor.h"
#include "TriggerObjectEditor.h"
#include "NetWorkManager.h"
#include "TimeSystem.h"
#include <UIComponent.h>
#include <ParticleEmitterComponent.h>
#include <ParticleVelocityModule.h>
#include <ParticleGravityModule.h>
#include <ParticleSizeModule.h>
#include <ParticleColorModule.h>
#include <DepthOfField.h>
#include "UIAnimationManager.h"
#include <UIFactory.h>



//=============================================================================
// コンストラクタ
//=============================================================================
CConnect::CConnect() : 
	m_pJoinUI			(nullptr),
	m_JoinRequestSent	(false),
	m_PlayerSpawned		(false),
	m_fCount			(3.0f)
{
	// 値のクリア
}
//=============================================================================
// デストラクタ
//=============================================================================
CConnect::~CConnect()
{
	// なし
}
//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CConnect::Init(void)
{
	// マウスカーソルを表示する
	CManager::Instance()->GetInput()->GetMouse()->SetCursorVisibility(true);

	//-----------------------------------------------------
	// マネージャーの初期化
	//-----------------------------------------------------
	{
		// ステージマネージャの初期化
		auto stage = CManager::Instance()->GetStageManager();
		stage->Init();

		// トリガーオブジェクトマネージャの初期化
		auto trigger = CManager::Instance()->GetTriggerObjectManager();
		trigger->Init();

		// ステージオブジェクトの読み込み
		CManager::Instance()->GetStageManager()->LoadFromJson("data/StageInfo/Connect_Stage.json");

		//// トリガーオブジェクトの読み込み
		//CManager::Instance()->GetTriggerObjectManager()->LoadFromJson("data/TriggerInfo/test_trigger.json");
	}

	// ゲーム時間の取得
	auto time = CManager::Instance()->GetGameTime();

	// ゲーム時間をリセット
	time->Reset();

	// 時間を任意の時間で停止する
	time->Stop();
	time->SetTime(25.0f);

	// 空の生成
	m_pSky = std::make_unique<CSky>();
	m_pSky->Init();

	//auto DoF = std::make_unique<CDepthOfField>();
	//DoF->Init();

	//-----------------------------------------------------
	// JSONに保存したUI (タイトルに戻る UI)
	//-----------------------------------------------------
	{
		// UIアニメーションデータの読み込み
		auto uiManager = CManager::Instance()->GetUIAnimationManager();

		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/BackToTitle.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("BackToTitle");

		// UI生成
		auto uiTitleBack = CUIFactory::Create(this, *data);

		// 最初は非表示
		auto sprite = uiTitleBack->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}
	}

	//==================================
	// 参加 UIオブジェクトの生成
	//==================================
	{
		// タイトルロゴオブジェクトの生成
		m_pJoinUI = CreateObject();

		m_pJoinUI->SetTag("JoinUI");

		// UIコンポーネント
		auto uiID = m_pJoinUI->AddComponent<CUIComponent>();

		auto& uiTransform = uiID->GetTransform();
		uiTransform.Position = { 0.52f, 0.87f };
		uiTransform.Alpha = 1.0f;
		uiTransform.Scale = { 0.0018f, 0.001f };

		// スプライトコンポーネントに追加
		auto spriteID = m_pJoinUI->AddComponent<CSpriteRenderComponent>();

		// 描画順の設定
		spriteID->SetLayer(RenderLayer::UI);

		// テクスチャの設定
		spriteID->SetTexture("data/TEXTURE/Connect_2.png");

		if (uiID)
		{
			uiID->SetUVFrame(0, 3);
		}
	}

	//=============================================================================
	// 3D雪パーティクルオブジェクトの生成
	//=============================================================================

	auto snow = CreateObject();

	snow->SetTag("SnowParticle3D");

	auto transform = snow->AddComponent<CTransformComponent>();

	transform->Position = { 0.0f, 1000.0f, -2200.0f };

	auto emitter = snow->AddComponent<CParticleEmitterComponent>();

	emitter->SetLayer(RenderLayer::Particle3D);

	//=====================================
	// 基本設定
	//=====================================

	// 3D空間
	emitter->Space = ParticleSpace::Space3D;

	// テクスチャ
	emitter->SetTexture("data/TEXTURE/snowDust.png");

	// シェーダー
	emitter->SetShader("data/Shader/Instancing/ParticleInstancing.fx");

	// 発生設定
	emitter->EmitMode = ParticleEmitMode::Loop;
	emitter->SpawnShape = ParticleSpawnShape::Box;
	emitter->EmitRate = 1;
	emitter->SetPlay(true);

	// 発生範囲
	emitter->BoxSize = { 800.0f, 100.0f, 600.0f };

	// 寿命
	emitter->LifeTimeMin = 100;
	emitter->LifeTimeMax = 300;

	// サイズ
	emitter->SizeMin = 5;
	emitter->SizeMax = 10;

	// 色
	emitter->col = { 1, 1, 1, 1 };

	//=====================================
	// モジュール設定
	//=====================================

	// 初速度
	auto velocity = emitter->AddModule<CParticleVelocityModule>();

	velocity->VelocityMin = { -0.2f, -1.0f, -0.2f };
	velocity->VelocityMax = { 0.2f, -0.3f,  0.2f };

	// 重力・移動
	auto gravity = emitter->AddModule<CParticleGravityModule>();

	gravity->Gravity = { 0.0f, -0.008f, 0.0f };

	// サイズ変化
	auto size = emitter->AddModule<CParticleSizeModule>();

	size->StartSize = 5.0f;
	size->EndSize = 10.0f;

	// 色・透明度変化
	auto color = emitter->AddModule<CParticleColorModule>();

	color->StartColor = { 1, 1, 1, 1 };
	color->EndColor = { 1, 1, 1, 0 };

	// 一回サーバーから切断する
	CManager::Instance()->GetNetworkManager()->Disconnect();

	//=====================================
	// サーバーへ接続
	//=====================================
	{
		CNetworkManager* network = CManager::Instance()->GetNetworkManager();

		if (network)
		{
			network->FindLANServer(22334);
		}
	}

	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_FIXED);

	//// サウンドマネージャーの取得
	//auto sound = CManager::Instance()->GetSoundManager();

	//sound->PlayBGM(CSoundManager::SOUND_LABEL_TITLEBGM);

	// カメラの取得
	// カメラの設定
	pCamera->SetPosV({ 0.0f, 660.0f, -2050.0f });
	pCamera->SetPosR({ 0.0f, 660.0f, -2350.0f });
	pCamera->SetRot({ 0.0f, 0.0f, 0.0f });

	return S_OK;
}
//=============================================================================
// 終了処理
//=============================================================================
void CConnect::Uninit(void)
{
	// シーンの終了処理
	CScene::Uninit();

	// サウンドを停止
	CManager::Instance()->GetSound()->Stop();

	// ステージマネージャの初期化
	auto stage = CManager::Instance()->GetStageManager();
	stage->Reset();

	// トリガーオブジェクトマネージャの初期化
	auto trigger = CManager::Instance()->GetTriggerObjectManager();
	trigger->Reset();

	// モデルマネージャーの破棄
	CModelManager::GetInstance().Release();
}
//=============================================================================
// 更新処理
//=============================================================================
void CConnect::Update(void)
{
	auto network = CManager::Instance()->GetNetworkManager();

	CFade* pFade = CManager::Instance()->GetFade();
	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

	//if (pFade->GetFade() == CFade::FADE_NONE &&
	//	(pKeyboard->GetTrigger(DIK_RETURN) || pJoypad->GetTrigger(CInputJoypad::JOYKEY_A)))
	//{
	//	// ゲーム画面に移行
	//	pFade->StartFadeOut(Mode::Game);
	//}

#ifdef _DEBUG
	if (pFade->GetFade() == CFade::FADE_NONE &&
		pKeyboard->GetTrigger(DIK_T))
	{
		// チュートリアル画面に移行
		pFade->StartFadeOut(Mode::Tutorial);
	}
#endif

	// シーンの更新処理
	CScene::Update();

	if (!network->IsGameReady() && pFade->GetFade() == CFade::FADE_NONE &&
		(pKeyboard->GetTrigger(DIK_R) ||
			pJoypad->GetTrigger(CInputJoypad::JOYKEY_BACK)))
	{
		// タイトルに戻る
		pFade->StartFadeOut(Mode::Title);
	}

	if (!m_JoinRequestSent && network && !network->IsJoined() &&
		(pKeyboard->GetTrigger(DIK_RETURN) ||
			pJoypad->GetTrigger(CInputJoypad::JOYKEY_A)))
	{
		// SE再生
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::ENTER);

		m_JoinInputRequested = true;
	}

	if (m_PlayerSpawned && m_pJoinUI)
	{
		auto spriteUI = m_pJoinUI->GetComponent<CSpriteRenderComponent>();

		spriteUI->SetIsVisible(false);
	}

	// 準備状態の設定
	if (network)
	{
		CNetworkManager::PlayerReadyInfo info;

		while (network->PopPlayerReady(info))
		{
			// 該当するプレイヤーを取得
			auto player = FindPlayerById(info.playerId);

			if (player)
			{
				player->SetReady(info.isReady);
			}
		}
	}

	//============================================================
	// Client：Serverから受信したPlayer状態を反映
	//============================================================
	{
		if (network && network->IsConnected())
		{
			for (uint8_t playerId = 0;
				playerId < Network::MAX_PLAYERS;
				++playerId)
			{
				Network::PlayerState state{};

				// サーバーから状態を受信していないIDは処理しない
				if (!network->GetPlayerState(playerId, state))
				{
					continue;
				}

				// Snapshotに含まれるPlayerIDと配列添字を確認
				if (state.playerId != playerId)
				{
					continue;
				}

				// 自分のプレイヤーは参加確定後の処理で生成する
				if (network->IsJoined() &&
					playerId == network->GetLocalPlayerId())
				{
					continue;
				}

				// まだ存在しないプレイヤーを生成
				SpawnPlayer(playerId);

				// 生成されたプレイヤーを取得
				CPlayer* player = FindPlayerById(playerId);

				if (!player)
				{
					continue;
				}

				// サーバーから受信済みの準備状態を反映
				player->SetReady(network->IsPlayerReady(playerId));

				// 自分のプレイヤーはローカル側で制御
				if (player->IsLocalPlayer())
				{
					continue;
				}

				auto transform = player->GetComponent<CTransformComponent>();

				if (!transform)
				{
					continue;
				}

				D3DXVECTOR3 position(
					state.posX,
					state.posY,
					state.posZ
				);

				D3DXVECTOR3 rotation(
					state.rotX,
					state.rotY,
					state.rotZ
				);

				D3DXQUATERNION quaternion(
					state.quatX,
					state.quatY,
					state.quatZ,
					state.quatW
				);

				player->UpdateNetworkMotion(state.isMoving != 0);
				player->SetNetworkTransform(position, rotation, quaternion);
			}
		}
	}

	if (network)
	{
		for (uint8_t playerId : network->GetActivePlayerIds())
		{
			if (playerId == network->GetLocalPlayerId())
			{
				continue;
			}

			CPlayer* player = FindPlayerById(playerId);
			if (player)
			{
				player->SetReady(network->IsPlayerReady(playerId));
			}
		}
	}

	if (!network)
	{
		return;
	}

	// サーバー接続前は参加要求を送らない
	if (!network->IsConnected())
	{
		// ここで「サーバー接続中...」を表示
		return;
	}

	//============================================================
	// 切断したプレイヤーを削除
	//============================================================
	if (network)
	{
		uint8_t playerId = 255;

		while (network->ConsumePlayerLeft(playerId))
		{
			CPlayer* player = FindPlayerById(playerId);

			if (player)
			{
				player->Destroy();
			}
		}
	}

	// 参加確定後はゲームシーンへの遷移を待つ
	if (network->IsJoined())
	{
		// 参加確定直後にプレイヤーを生成
		if (!m_PlayerSpawned && m_JoinRequestSent)
		{
			// 自分のプレイヤーを生成
			const uint8_t localPlayerId = network->GetLocalPlayerId();

			SpawnPlayer(localPlayerId);

			// 生成済みにする 
			m_PlayerSpawned = true;

			// プレイヤーを取得
			CPlayer* player = FindPlayerById(localPlayerId);

			if (player)
			{
				// 準備状態を反映
				player->SetReady(network->IsPlayerReady(localPlayerId));
			}
		}

		//============================================================
		// 参加プレイヤー全員が準備完了になったらゲーム開始
		//============================================================
		if (network->IsAllPlayersReady())
		{
			// デルタタイムの取得
			float dt = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

			m_fCount -= dt;

			if (pFade->GetFade() == CFade::FADE_NONE && m_fCount <= 0.0f)
			{
				m_fCount = 0.0f;

				// チュートリアル画面に移行
				pFade->StartFadeOut(Mode::Tutorial);
			}
		}
		else
		{
			// 誰かが準備解除、または未準備ならカウントをリセット
			m_fCount = 3.0f;
		}
	}

	// 参加要求は1回だけ送信
	if (!m_JoinRequestSent && network && !network->IsJoined())
	{
		if (m_JoinInputRequested && network->IsConnected() &&
			network->GetLocalPlayerId() < Network::MAX_PLAYERS)
		{
			D3DXVECTOR3 spawnPos = GetSpawnPosition(network->GetLocalPlayerId());
			D3DXVECTOR3 spawnRot = GetSpawnRotation();

			if (network->SendJoinRequest(spawnPos, spawnRot))
			{
				m_JoinRequestSent = true;
				m_JoinInputRequested = false;
			}
		}
	}
}
//=============================================================================
// 描画処理
//=============================================================================
void CConnect::Draw(void)
{
	// シーンの描画処理
	CScene::Draw();
}

//=============================================================================
// PlayerIDからプレイヤーを検索
//=============================================================================
CPlayer* CConnect::FindPlayerById(uint8_t playerId)
{
	auto players = FindGameObjects<CPlayer>();

	for (auto player : players)
	{
		if (!player)
		{
			continue;
		}

		if (player->GetPlayerId() == playerId)
		{
			return player;
		}
	}

	return nullptr;
}

//=============================================================================
// プレイヤー生成
//=============================================================================
void CConnect::SpawnPlayer(uint8_t playerId)
{
	auto network = CManager::Instance()->GetNetworkManager();

	if (!network)
	{
		return;
	}

	if (playerId >= Network::MAX_PLAYERS)
	{
		return;
	}

	// 同じIDのプレイヤーが存在するなら生成しない
	if (FindPlayerById(playerId))
	{
		return;
	}

	// プレイヤー生成
	auto player = CreateObject<CPlayer>();

	if (!player)
	{
		return;
	}

	player->SetTag("Player");

	player->SetPlayerId(playerId);

	const bool isLocal = (playerId == network->GetLocalPlayerId());

	player->SetLocalPlayer(isLocal);

	// 自分のプレイヤーはローカル入力で操作する
	// 相手のプレイヤーはネットワークの状態で動かす
	player->SetNetworkControlled(!isLocal);

	// トランスフォームコンポーネントの追加
	auto transform = player->AddComponent<CTransformComponent>();

	transform->Position = GetSpawnPosition(playerId);

	transform->SetRotation({ 0.0f, D3DXToRadian(180.0f), 0.0f });

	// キャラクター
	auto character = player->AddComponent<CCharacterComponent>();

	// IDによって、色を変える
	switch (playerId)
	{
	case 0:
		character->Load("data/MOTION/motion_player.txt");
		break;
	case 1:
		character->Load("data/MOTION/motion_player_blue.txt");
		break;
	case 2:
		character->Load("data/MOTION/motion_player_green.txt");
		break;
	case 3:
		character->Load("data/MOTION/motion_player_yellow.txt");
		break;
	}

	player->ConnectInit();

	auto rigid = player->AddComponent<CRigidBodyComponent>();

	if (rigid)
	{
		rigid->SetCollisionFilter(
			COLLISION_GROUP_PLAYER,
			COLLISION_GROUP_STAGE |
			COLLISION_GROUP_GHOST |
			COLLISION_GROUP_ENEMY |
			COLLISION_GROUP_CAMERA
		);

		rigid->SetColliderOffset({ 0.0f, 50.0f, 0.0f });

		rigid->CreateCapsule(15.5f, 45.5f, 0.8f);

		rigid->SetDynamic(false);

		// 回転同期しない
		rigid->SetSyncRotation(false);

		// 回転因子の設定
		rigid->SetAngularFactor(btVector3(0.0f, 0.0f, 0.0f));

		rigid->Transform();
	}
}