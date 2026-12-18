//=============================================================================
//
// ゲーム処理 [Game.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Game.h"
#include "RoundRankingUI.h"
#include "Manager.h"
#include "Input.h"
#include "InputManager.h"
#include "Fade.h"
#include "SceneManager.h"
#include "TransformComponent.h"
#include "SpriteRenderComponent.h"
#include "GameObject.h"
#include "PauseManager.h"
#include "LightManager.h"
#include "StageManager.h"
#include "StageEditor.h"
#include "TriggerObjectManager.h"
#include "TriggerObjectEditor.h"
#include "Sky.h"
#include "GameTime.h"
#include "Sound.h"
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
#include <DepthOfField.h>
#include <PlayerState.h>
#include <CountRenderComponent.h>


//=============================================================================
// コンストラクタ
//=============================================================================
CGame::CGame() :
	m_pPointUI		(nullptr),
	m_nReadyCount	(0),
	m_fCount		(3.0f),
	m_IsGameStart	(false),
	m_fMovieEndWait(2.0f),
	m_IsCameraReadyAfterMovie(false),
	m_fCanMoveCount (2.0f)
{
	// 値のクリア
}
//=============================================================================
// デストラクタ
//=============================================================================
CGame::~CGame()
{
	// なし
}
//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CGame::Init(void)
{
	// ポーズマネージャーの生成
	m_PauseManager = std::make_unique<CPauseManager>();

	// ポーズマネージャーの初期化処理
	m_PauseManager->Init(this);

	// ステージマネージャの初期化
	auto stage = CManager::Instance()->GetStageManager();
	stage->Init();

	// トリガーオブジェクトマネージャの初期化
	auto trigger = CManager::Instance()->GetTriggerObjectManager();
	trigger->Init();

	// ステージオブジェクトの読み込み
	CManager::Instance()->GetStageManager()->LoadFromJson("data/StageInfo/Game_Stage.json");

	// トリガーオブジェクトの読み込み
	CManager::Instance()->GetTriggerObjectManager()->LoadFromJson("data/TriggerInfo/Game_Trigger.json");

	// ゲーム時間の取得
	auto time = CManager::Instance()->GetGameTime();

	// ゲーム時間をリセット
	time->Reset();

	// 時間を任意の時間で停止する
	time->Stop();
	//time->Start();
	time->SetTime(24.0f);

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

		m_nReadyCount = 0;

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
		auto scoreObject = CreateObject<CGameObject>();
        auto network = CManager::Instance()->GetNetworkManager();

		scoreObject->SetTag("Score");

		// UIコンポーネント
		auto ui = scoreObject->AddComponent<CUIComponent>();

		// スコア描画コンポーネント
		auto score = scoreObject->AddComponent<CScoreRenderComponent>();

		ui->SetPosition({ 0.22f, 0.11f });
		ui->SetScale({ 2.0f, 2.0f });

		score->SetLayer(RenderLayer::UI);
		score->SetTexture("data/TEXTURE/Num_01.png");
		score->SetDigitSize(0.02f, 0.04f);
		score->SetCountSpeed(150.0f);
		score->SetScore(network ? network->GetPlayerScore(network->GetLocalPlayerId()) : 0);
		score->SetVisible(false);
	}

	//-----------------------------------------------------
	// JSONに保存したUI (「点」 UI)
	//-----------------------------------------------------
	{
		// UIアニメーションデータの読み込み
		auto uiManager = CManager::Instance()->GetUIAnimationManager();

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
			sprite->SetIsVisible(false);
		}
	}

	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

#ifdef _DEBUG
	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_EDIT);
#else
	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_THIRD_PERSON);
#endif

	// ムービー再生
	if (pCamera)
	{
		if (!pCamera->PlayMovie("data/CameraAnimation/GameStart.json"))
		{
			pCamera->SetCamMode(CCamera::MODE_THIRD_PERSON);
			m_IsCameraReadyAfterMovie = true;
		}
	}

	// BGM再生
	if (CManager::Instance()->GetSound()->GetPlayingCount(CSound::SOUND_LABEL::MOVIE) == 0)
	{
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::MOVIE);
	}

	return S_OK;
}
//=============================================================================
// 終了処理
//=============================================================================
void CGame::Uninit(void)
{
	// シーンの終了処理
	CScene::Uninit();

	//// サウンドを停止
	//CManager::Instance()->GetSound()->Stop();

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
void CGame::Update(void)
{
	CFade* pFade = CManager::Instance()->GetFade();
	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

#ifdef _DEBUG
	if (pFade->GetFade() == CFade::FADE_NONE &&
		pKeyboard->GetTrigger(DIK_T))
	{
		// リザルト画面に移行
		pFade->StartFadeOut(Mode::Result);
	}
#endif

	// PでポーズON/OFF
	if (pKeyboard->GetTrigger(DIK_P)/* || pJoypad->GetTrigger(CInputJoypad::JOYKEY_START)*/)
	{
		bool pause = !m_PauseManager->IsEnable();

		m_PauseManager->SetEnable(!m_PauseManager->IsEnable());
			
		if (pause)
		{ 
			// 一時停止する
			CManager::Instance()->GetSound()->PauseAll();
		}
		else 
		{ 
			// 再開する
			CManager::Instance()->GetSound()->ResumeAll();
		}
	}

	//---------------------------------
	// ポーズ中
	//---------------------------------

	if (m_PauseManager && m_PauseManager->IsEnable())
	{
		// ポーズマネージャーの更新
		m_PauseManager->Update();

		return;
	}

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

	////=============================================================================
	//// 参加プレイヤーの生成確認
	////=============================================================================
	//auto network = CManager::Instance()->GetNetworkManager();

	//if (network && network->IsConnected())
	//{
	//	const auto& playerIds = network->GetActivePlayerIds();

	//	for (uint8_t id : playerIds)
	//	{
	//		if (!FindPlayerById(id))
	//		{
	//			SpawnPlayer(id);
	//		}
	//	}
	//}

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
				if (m_nReadyCount > 0)
				{
					--m_nReadyCount;
				}
			}
		}
	}

	// シーンの更新処理
	CScene::Update();

	if (m_IsCameraReadyAfterMovie && !m_IsOtherPlayersVisible)
	{
		auto players = FindGameObjects<CPlayer>();
		for (auto player : players)
		{
			if (!player || player->IsLocalPlayer())
			{
				continue;
			}

			auto character = player->GetComponent<CCharacterComponent>();
			if (character)
			{
				character->SetAlpha(0.45f);
			}
		}

		m_IsOtherPlayersVisible = true;
	}

	if (network)
	{
		CNetworkManager::PointCircleScoredInfo info{};

		while (network->PopPointCircleScored(info))
		{
			// バスケットを取得
			auto scene = CManager::Instance()->GetSceneManager()->GetScene();

			if (!scene)
			{
				continue;
			}

			// シーン内のすべてのBasketを取得
			auto baskets = scene->FindGameObjects<CBasketBlock>();

			// 投げ込んだかごからサークルを削除
			for (auto basket : baskets)
			{
				if (basket && basket->GetBasketId() == info.BasketId)
				{
					basket->RemovePointCircleById(info.CircleId);
					break;
				}
			}
		}
	}

	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

	// デルタタイムの取得
	float dt = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	if (network && network->IsRoundFinish() && !m_IsRoundTransition) 
	{
		// ムービー再生
		if (pCamera)
		{
			if (!pCamera->PlayMovie("data/CameraAnimation/Goal_Game1.json"))
			{
				pCamera->SetCamMode(CCamera::MODE_THIRD_PERSON);
			}
		}

		auto players = FindGameObjects<CPlayer>();
		for (auto player : players)
		{
			if (player && player->IsLocalPlayer())
			{
				player->SetControlFlag(false);
				player->GetStateMachine().ChangeState<CPlayerMoveState>();
			}
		}

        network->ResetRoundFinish();
		m_IsRoundTransition = true; 
		m_IsRoundUIStarted = false; 
		m_IsRoundUIComplete = false; 
		m_RoundTransitionTimer = 2.0f; 
	}
	
    if (m_IsRoundTransition)
	{
        if (!m_IsRoundUIStarted)
		{ 
			m_RoundTransitionTimer -= dt;
			
			if (m_RoundTransitionTimer <= 0.0f) 
			{ 
				m_RoundRankingUI.Initialize(this, network->GetPreviousPlayerScores(), network->GetPlayerScores(), false); 
				m_IsRoundUIStarted = true; 
			}
			
			return; 
		}

        m_RoundRankingUI.Update(dt);

		if (!m_IsRoundUIComplete && m_RoundRankingUI.IsPresentationComplete())
		{ 
			m_IsRoundUIComplete = true; 
			m_RoundTransitionTimer = 3.0f;
		}
        else if (m_IsRoundUIComplete)
		{
			m_RoundTransitionTimer -= dt;
			
			if (pFade->GetFade() == CFade::FADE_NONE && m_RoundTransitionTimer <= 0.0f)
			{ 
				pFade->StartFadeOut(Mode::Game2); 
				m_IsRoundTransition = false; 
			} 
		}

        //return;
    }

	//============================================================
	// 参加プレイヤーがそろったらゲーム開始
	//============================================================
	if (!m_IsGameStart && network)
	{
		if (!m_IsCameraReadyAfterMovie && pCamera && pCamera->GetMode() == CCamera::MODE_MOVIE && pCamera->PlayMovieEnd())
		{
			m_fMovieEndWait -= dt;
			if (m_fMovieEndWait <= 0.0f)
			{
				pCamera->SetCamMode(CCamera::MODE_THIRD_PERSON);
				m_IsCameraReadyAfterMovie = true;
				m_fCount = 3.0f;
			}
		}

		if (m_IsCameraReadyAfterMovie)
		{
			// スコアを表示
			auto score = FindGameObject("Score");

			if (score)
			{
				auto scoreRender = score->GetComponent<CScoreRenderComponent>();

				scoreRender->SetVisible(true);
			}

			if (m_pPointUI)
			{
				auto pointRender = m_pPointUI->GetComponent<CSpriteRenderComponent>();

				pointRender->SetIsVisible(true);
			}

			CPlayer* player = nullptr;
			for (auto& object : GetObjects())
			{
				auto candidate = dynamic_cast<CPlayer*>(object.get());
				if (candidate && candidate->IsLocalPlayer())
				{
					player = candidate;
					break;
				}
			}

			if (player)
			{
				// ムービーが終わったら雪玉カウントを表示
				auto snowball = FindGameObject("SnowBallCount");
				auto ballCount = player->GetBallCountUI();

				if (snowball && ballCount)
				{
					auto icon = ballCount->GetComponent<CSpriteRenderComponent>();
					auto count = snowball->GetComponent<CCountRenderComponent>();

					icon->SetIsVisible(true);
					count->SetIsVisible(true);
				}
			}

			const int playerCount = static_cast<int>(network->GetActivePlayerIds().size());
			const bool participantsArePresent = playerCount > 0 && m_nReadyCount == playerCount;
			if (participantsArePresent)
			{
				m_fCount -= dt;
				if (m_fCount <= 0.0f)
				{
					m_fCount = 3.0f;
					m_IsGameStart = true;
					auto players = FindGameObjects<CPlayer>();
					for (auto player : players)
					{
						if (player && player->IsLocalPlayer())
						{
							player->SetIsAutoMove(true);
						}
					}

					// BGM再生
					if (CManager::Instance()->GetSound()->GetPlayingCount(CSound::SOUND_LABEL::GAME) == 0)
					{
						CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::GAME);
					}
				}
			}
			else
			{
				m_fCount = 3.0f;
			}
		}
	}

	if (m_IsGameStart && !network->IsRoundFinish())
	{
		m_fCanMoveCount -= dt;

		if (m_fCanMoveCount <= 0.0f)
		{
			m_fCanMoveCount = 0.0f;
			auto players = FindGameObjects<CPlayer>();
			for (auto player : players)
			{
				if (player && player->IsLocalPlayer())
				{
					player->SetControlFlag(true);
				}
			}
		}
	}

	//============================================================
	// Client：Serverから受信したPlayer状態を反映
	//============================================================
	{
		if (network && network->IsConnected())
		{
			auto players = FindGameObjects<CPlayer>();

			for (auto player : players)
			{
				if (!player)
				{
					continue;
				}

				// 自分のPlayerは自分で操作する
				if (player->IsLocalPlayer())
				{
					continue;
				}

				uint8_t playerId = player->GetPlayerId();

				if (playerId >= Network::MAX_PLAYERS)
				{
					continue;
				}

				Network::PlayerState state{};

				if (!network->GetPlayerState(playerId, state))
				{
					continue;
				}

				auto transform = player->GetComponent<CTransformComponent>();

				if (!transform)
				{
					continue;
				}

				D3DXVECTOR3 position = { state.posX, state.posY,	state.posZ };
				D3DXVECTOR3 rotation		= { state.rotX, state.rotY,	state.rotZ };
				D3DXQUATERNION  quaternion	= { state.quatX, state.quatY, state.quatZ, state.quatW };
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
void CGame::Draw(void)
{
	// シーンの描画処理
	CScene::Draw();

//#ifdef _DEBUG
//	// グリッドの描画
//	m_pGrid->Draw();
//#endif
//	// ポーズ中だったら
//	if (m_isPaused)
//	{
//		// ポーズマネージャーの描画処理
//		m_pPauseManager->Draw();
//	}
}
//=============================================================================
// デバイスリセット通知
//=============================================================================
void CGame::OnDeviceReset(void)
{
	// ライトの再設定処理
	CLightManager::Instance()->RestoreLights();
}
//=============================================================================
// ポーズの設定
//=============================================================================
void CGame::SetEnablePause(bool bPause)
{
	if (m_PauseManager)
	{
		m_PauseManager->SetEnable(bPause);
	}

	if (bPause)
	{
		//// 音を一時停止
		//CManager::GetSound()->PauseAll();
	}
	else
	{
		//// 音を再開
		//CManager::GetSound()->ResumeAll();
	}
}

//=============================================================================
// プレイヤー生成
//=============================================================================
void CGame::SpawnPlayer(uint8_t playerId)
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
		character->SetAlpha(0.0f);
	}

	player->Init();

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
CPlayer* CGame::FindPlayerById(uint8_t playerId)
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

CPauseManager* CGame::GetPauseManager(void)
{
	return m_PauseManager.get();
}