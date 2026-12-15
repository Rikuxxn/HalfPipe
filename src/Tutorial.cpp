//=============================================================================
//
// チュートリアル処理 [Tutorial.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Tutorial.h"
#include "Manager.h"
#include "Result.h"
#include "Input.h"
#include "InputManager.h"
#include "Fade.h"
#include "SceneManager.h"
#include "TransformComponent.h"
#include "SpriteRenderComponent.h"
#include "GameObject.h"
#include "StageManager.h"
#include "StageEditor.h"
#include "TriggerObjectManager.h"
#include "TriggerObjectEditor.h"
#include "Sky.h"
#include "GameTime.h"
#include "SoundManager.h"
#include "CharacterComponent.h"
#include "RigidBodyComponent.h"
#include "RaycastComponent.h"
#include "CollisionGroup.h"
#include "Player.h"
#include "NetWorkManager.h"
#include "UIComponent.h"
#include "UIAnimationComponent.h"
#include "JumpTiming.h"
#include "Camera.h"
#include "ScoreRenderComponent.h"
#include "UIAnimationManager.h"
#include "UIFactory.h"
#include "UIAnimationComponent.h"
#include "TimeSystem.h"
#include <StageObjectList.h>
#include "TutorialState.h"
#include <DepthOfField.h>
#include "Sound.h"


//=============================================================================
// コンストラクタ
//=============================================================================
CTutorial::CTutorial() :
	m_pPointUI		(nullptr),
	m_pTutorialUI	(nullptr),
	m_pScoreUI		(nullptr),
	m_pTutorial		(nullptr),
	m_nReadyCount	(0),
	m_fCount		(3.0f),
	m_IsGameStart	(false),
	m_IsTutorialCmp (false)
{
	// 値のクリア
}
//=============================================================================
// デストラクタ
//=============================================================================
CTutorial::~CTutorial()
{
	// なし
}
//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CTutorial::Init(void)
{
	CManager::Instance()->GetNetworkManager()->SetGameInProgress(true);
	CManager::Instance()->GetNetworkManager()->NotifyTutorialStarted();
	// ステージマネージャの初期化
	auto stage = CManager::Instance()->GetStageManager();
	stage->Init();

	// トリガーオブジェクトマネージャの初期化
	auto trigger = CManager::Instance()->GetTriggerObjectManager();
	trigger->Init();

	// ステージオブジェクトの読み込み
	CManager::Instance()->GetStageManager()->LoadFromJson("data/StageInfo/Tutorial_Stage.json");

	//// トリガーオブジェクトの読み込み
	//CManager::Instance()->GetTriggerObjectManager()->LoadFromJson("data/TriggerInfo/Game_Trigger.json");

	// ゲーム時間の取得
	auto time = CManager::Instance()->GetGameTime();

	// ゲーム時間をリセット
	time->Reset();

	// 時間を任意の時間で停止する
	time->Stop();
	//time->Start();
	time->SetTime(30.0f);

	// 空の生成
	m_pSky = std::make_unique<CSky>();
	m_pSky->Init();

	//auto DoF = std::make_unique<CDepthOfField>();
	//DoF->Init();

	// ジャンプタイミングUIの生成
	auto jump = CreateObject<CJumpTiming>();
	jump->Init();

	//============================================================
	// Player生成(クライアント)
	//============================================================
	{
		auto network = CManager::Instance()->GetNetworkManager();

		if (network)
		{
			// サーバーから受け取った参加プレイヤー一覧を取得
			const auto& playerIds = network->GetActivePlayerIds();

			for (uint8_t id : playerIds)
			{
				SpawnPlayer(id);

				m_nReadyCount++;
			}
		}
	}

	// スコアの生成
	{
		m_pScoreUI = CreateObject<CGameObject>();

		m_pScoreUI->SetTag("Score");

		// UIコンポーネント
		auto ui = m_pScoreUI->AddComponent<CUIComponent>();

		// スコア描画コンポーネント
		auto score = m_pScoreUI->AddComponent<CScoreRenderComponent>();

		ui->SetPosition({ 0.22f, 0.11f });
		ui->SetScale({ 2.0f, 2.0f });

		score->SetLayer(RenderLayer::UI);
		score->SetTexture("data/TEXTURE/Num_01.png");
		score->SetDigitSize(0.02f, 0.04f);
		score->SetCountSpeed(150.0f);
		score->SetScore(0);
	}

	// UIアニメーションデータの読み込み
	auto uiManager = CManager::Instance()->GetUIAnimationManager();

	//-----------------------------------------------------
	// JSONに保存したUI (「点」 UI)
	//-----------------------------------------------------
	{
		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/Point.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("Point");

		// UI生成
		m_pPointUI = CUIFactory::Create(this, *data);

		// 最初は非表示
		auto sprite = m_pPointUI->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Back UI)
	//-----------------------------------------------------
	{
		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/TutorialBack.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("Back");

		// UI生成
		m_pBackUI = CUIFactory::Create(this, *data);

		// 最初は非表示
		auto sprite = m_pBackUI->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(false);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = m_pBackUI->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			//anim->PlayAnimation("FadeIn");
		}
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Tutorial UI)
	//-----------------------------------------------------
	{
		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/TutorialUI.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("TutorialUI");

		// UI生成
		m_pTutorialUI = CUIFactory::Create(this, *data);

		// 最初は非表示
		auto sprite = m_pTutorialUI->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(false);
		}

		// UIコンポーネント
		auto ui = m_pTutorialUI->GetComponent<CUIComponent>();

		if (ui)
		{
			ui->SetUVFrame(0, 3);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = m_pTutorialUI->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			//anim->PlayAnimation("FadeIn");
		}
	}

	// 「チュートリアル」 UI
	{
		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/Tutorial.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* trickData = uiManager->GetData("Tutorial");

		// UI生成
		m_pTutorial = CUIFactory::Create(this, *trickData);

		auto tutorialSprite = m_pTutorial->GetComponent<CSpriteRenderComponent>();

		if (tutorialSprite)
		{
			tutorialSprite->SetIsVisible(false);
		}

		// UIアニメーションコンポーネントの取得
		auto animTutorial = m_pTutorialUI->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (animTutorial)
		{
			animTutorial->Stop();
		}
	}

	// インスタンスのポインタを渡す
	m_stateMachine.Start(this);

	// 初期状態のステートをセット
	m_stateMachine.ChangeState<CTutorialWaitState>();

	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

#ifdef _DEBUG
	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_EDIT);
#else
	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_THIRD_PERSON);
#endif

	// BGM再生
	if (CManager::Instance()->GetSound()->GetPlayingCount(CSound::SOUND_LABEL::TUTORIAL) == 0)
	{
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::TUTORIAL);
	}

	return S_OK;
}
//=============================================================================
// 終了処理
//=============================================================================
void CTutorial::Uninit(void)
{
	// シーンの終了処理
	CScene::Uninit();

	// 停止
	CManager::Instance()->GetSound()->Stop();

	// ステージマネージャの初期化
	auto stage = CManager::Instance()->GetStageManager();
	stage->Reset();

	// トリガーオブジェクトマネージャの初期化
	auto trigger = CManager::Instance()->GetTriggerObjectManager();
	trigger->Reset();

	//// ジョイパッドの取得
	//CInputJoypad* pJoypad = CManager::GetInputJoypad();

	//// 振動停止
	//pJoypad->StopVibration();
}
//=============================================================================
// 更新処理
//=============================================================================
void CTutorial::Update(void)
{
	CFade* pFade = CManager::Instance()->GetFade();
	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

#ifdef _DEBUG
	if (pFade->GetFade() == CFade::FADE_NONE &&
		pKeyboard->GetTrigger(DIK_T))
	{
		// ゲーム画面に移行
		pFade->StartFadeOut(Mode::Game);
	}
#endif

	// ネットワークの取得
	auto network = CManager::Instance()->GetNetworkManager();

	//============================================================
	// LocalPlayer判定
	//============================================================
	{
		if (network && network->IsConnected())
		{
			const uint8_t localPlayerId = network->GetLocalPlayerId();

			// WelcomePacketをまだ受信していない
			if (localPlayerId != 255)
			{
				auto players = FindGameObjects<CPlayer>();

				for (auto player : players)
				{
					if (!player)
					{
						continue;
					}

					player->SetLocalPlayer(player->GetPlayerId() == localPlayerId);
				}
			}
		}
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

	// シーンの更新処理
	CScene::Update();

	// ステートマシン更新
	m_stateMachine.Update();

	//if (network)
	//{
	//	CNetworkManager::PointCircleScoredInfo info{};

	//	while (network->PopPointCircleScored(info))
	//	{
	//		// バスケットを取得
	//		auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	//		if (!scene)
	//		{
	//			continue;
	//		}

	//		// シーン内のすべてのBasketを取得
	//		auto baskets = scene->FindGameObjects<CBasketBlock>();

	//		// 投げ込んだかごからサークルを削除
	//		for (auto basket : baskets)
	//		{
	//			if (basket && basket->GetBasketId() == info.BasketId)
	//			{
	//				basket->RemovePointCircleById(info.CircleId);
	//				break;
	//			}
	//		}
	//	}
	//}
	
	//============================================================
	// 参加プレイヤー全員がスキップ待ちになったらゲーム開始
	//============================================================
	if (network->IsAllPlayersSkipWaiting())
	{
		// デルタタイムの取得
		float dt = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

		m_fCount -= dt;

		if (pFade->GetFade() == CFade::FADE_NONE && m_fCount <= 0.0f)
		{
			m_fCount = 0.0f;

			// ゲーム画面に移行
			pFade->StartFadeOut(Mode::Game);
		}
	}
	else
	{
		// 誰かが準備解除、または未準備ならカウントをリセット
		m_fCount = 3.0f;
	}

	// スキップ状態の設定
	if (network)
	{
		CNetworkManager::PlayerSkipInfo info;

		while (network->PopPlayerSkipWaiting(info))
		{
			// 該当するプレイヤーを取得
			auto player = FindPlayerById(info.playerId);

			if (player)
			{
				player->SetSkipWaiting(info.isSkipWaiting);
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

				// 生成されたプレイヤーを取得
				CPlayer* player = FindPlayerById(playerId);

				if (!player)
				{
					continue;
				}

				// サーバーから受信済みの準備状態を反映
				player->SetSkipWaiting(network->IsPlayerSkipWaiting(playerId));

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

				D3DXVECTOR3 position = { state.posX, state.posY,	state.posZ };
				D3DXVECTOR3 rotation = { state.rotX, state.rotY,	state.rotZ };
				D3DXQUATERNION  quaternion = { state.quatX, state.quatY, state.quatZ, state.quatW };
				transform->UseQuaternion = true;

				// 目標位置として保存
				player->SetNetworkTransform(
					position,
					rotation,
					quaternion
				);

				auto rigid = player->GetComponent<CRigidBodyComponent>();

				if (rigid)
				{
					rigid->Transform();
				}

				player->UpdateNetworkMotion(state.isMoving != 0);
			}
		}
	}
}
//=============================================================================
// 描画処理
//=============================================================================
void CTutorial::Draw(void)
{
	// シーンの描画処理
	CScene::Draw();
}

//=============================================================================
// プレイヤー生成
//=============================================================================
void CTutorial::SpawnPlayer(uint8_t playerId)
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
	player->SetControlFlag(false);

	const bool isLocal = (playerId == network->GetLocalPlayerId());

	player->SetLocalPlayer(isLocal);

	// 自分のプレイヤーはローカル入力で操作する
	// 相手のプレイヤーはネットワークの状態で動かす
	player->SetNetworkControlled(!isLocal);

	// トランスフォームコンポーネントの追加
	auto transform = player->AddComponent<CTransformComponent>();

	transform->Position =
	{
		-133.0f,
		598.0f,
		-1998.0f
	};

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

	if (!isLocal)
	{
		character->SetAlpha(0.45f);
	}

	player->TutorialInit();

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

//=============================================================================
// PlayerIDからプレイヤーを検索
//=============================================================================
CPlayer* CTutorial::FindPlayerById(uint8_t playerId)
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
