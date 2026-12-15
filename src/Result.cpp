//=============================================================================
//
// リザルト処理 [Result.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Result.h"
#include "Input.h"
#include "Manager.h"
#include "Camera.h"
#include "Input.h"
#include "InputManager.h"
#include "Fade.h"
#include "SceneManager.h"
#include "LightManager.h"
#include "Parameter.h"
#include "TransformComponent.h"
#include "SpriteRenderComponent.h"
#include "GameObject.h"
#include "StageManager.h"
#include "StageEditor.h"
#include "TriggerObjectManager.h"
#include "TriggerObjectEditor.h"
#include "Sky.h"
#include "Sound.h"
#include "GameTime.h"
#include <Player.h>
#include <NetWorkManager.h>
#include <CharacterComponent.h>
#include <RigidBodyComponent.h>
#include <CollisionGroup.h>
#include <UIComponent.h>
#include <ScoreRenderComponent.h>
#include "UIAnimationManager.h"
#include <UIFactory.h>
#include <DepthOfField.h>
#include "ResultState.h"
#include "TimeSystem.h"
#include "PlayerState.h"



//=============================================================================
// コンストラクタ
//=============================================================================
CResult::CResult()
{
	// 値のクリア
}
//=============================================================================
// デストラクタ
//=============================================================================
CResult::~CResult()
{
	// なし
}
//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CResult::Init(void)
{
	// マウスカーソルを表示する
	CManager::Instance()->GetInput()->GetMouse()->SetCursorVisibility(true);

	//-----------------------------------------------------
	// マネージャー初期化
	//-----------------------------------------------------
	{
		// ステージマネージャの初期化
		auto stage = CManager::Instance()->GetStageManager();
		stage->Init();

		// トリガーオブジェクトマネージャの初期化
		auto trigger = CManager::Instance()->GetTriggerObjectManager();
		trigger->Init();

		// ステージオブジェクトの読み込み
		CManager::Instance()->GetStageManager()->LoadFromJson("data/StageInfo/Result_Stage.json");

		//// トリガーオブジェクトの読み込み
		//CManager::Instance()->GetTriggerObjectManager()->LoadFromJson("data/TriggerInfo/test_trigger.json");
	}

	// ゲーム時間の取得
	auto time = CManager::Instance()->GetGameTime();

	// ゲーム時間をリセット
	time->Reset();

	// 時間を任意の時間で停止する
	time->Stop();
	time->SetTime(24.0f);

	// 空の生成
	m_pSky = std::make_unique<CSky>();
	m_pSky->Init();

	//auto DoF = std::make_unique<CDepthOfField>();
	//DoF->Init();

	//============================================================
	// Player生成(クライアント)
	//============================================================
	{
		auto network = CManager::Instance()->GetNetworkManager();

		if (network && network->IsPlayerScoresReceived())
		{
			// 順位計算
			CalculateRanking();

			// 順位順にプレイヤー・スコア生成
			for (const auto& ranking : m_Rankings)
			{
				SpawnPlayer(ranking.playerId, ranking.rank);

				SpawnScore(ranking);
			}
		}
	}

	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_FIXED);

	// カメラの設定
	pCamera->SetPosV({ 0.0f, -1175.0f, 4308.0f });
	pCamera->SetPosR({ 0.0f, -1175.0f, 4100.0f });
	pCamera->SetRot({ 0.0f, 0.0f, 0.0f });
	pCamera->PlayMovie("data/CameraAnimation/Result.json");


	// インスタンスのポインタを渡す
	m_stateMachine.Start(this);

	// 初期状態のステートをセット
	m_stateMachine.ChangeState<CResultWaitState>();

	// BGM再生
	if (CManager::Instance()->GetSound()->GetPlayingCount(CSound::SOUND_LABEL::RESULT) == 0)
	{
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::RESULT);
	}

	return S_OK;
}
//=============================================================================
// 終了処理
//=============================================================================
void CResult::Uninit(void)
{
	// シーンの終了処理
	CScene::Uninit();

	// 一回サーバーから切断する
	CManager::Instance()->GetNetworkManager()->Disconnect();

	// サウンドを停止
	CManager::Instance()->GetSound()->Stop();

	// ステージマネージャの初期化
	auto stage = CManager::Instance()->GetStageManager();
	stage->Reset();

	// トリガーオブジェクトマネージャの初期化
	auto trigger = CManager::Instance()->GetTriggerObjectManager();
	trigger->Reset();
}
//=============================================================================
// 更新処理
//=============================================================================
void CResult::Update(void)
{
	// シーンの更新処理
	CScene::Update();

	// ステートマシン更新
	m_stateMachine.Update();
	UpdateRankReveal();

	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();		// ゲームパッドの入力取得
	CFade* pFade = CManager::Instance()->GetFade();

	if (pFade->GetFade() == CFade::FADE_NONE && m_IsRankRevealStarted &&
		(pKeyboard->GetTrigger(DIK_RETURN) || pJoypad->GetTrigger(CInputJoypad::JOYKEY_A)))
	{
		// タイトル画面に移行
		pFade->StartFadeOut(Mode::Title);
	}

#ifdef _DEBUG
	if (pFade->GetFade() == CFade::FADE_NONE && pKeyboard->GetTrigger(DIK_RETURN))
	{
		// タイトル画面に移行
		pFade->StartFadeOut(Mode::Title);
	}
#endif
}
//=============================================================================
// 描画処理
//=============================================================================
void CResult::Draw(void)
{
	// シーンの描画処理
	CScene::Draw();
}

//=============================================================================
// プレイヤー生成
//=============================================================================
void CResult::SpawnPlayer(uint8_t playerId, uint8_t rank)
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

	transform->Position = m_RankPositions[rank - 1];
	transform->Rotation = m_RankRotations[rank - 1];

	// キャラクター
	auto character = player->AddComponent<CCharacterComponent>();

	// IDによって、色を変える
	switch (playerId)
	{
	case 0:
		character->Load("data/MOTION/motion_player_result.txt");
		break;
	case 1:
		character->Load("data/MOTION/motion_player_result_blue.txt");
		break;
	case 2:
		character->Load("data/MOTION/motion_player_result_green.txt");
		break;
	case 3:
		character->Load("data/MOTION/motion_player_result_yellow.txt");
		break;
	}

	player->ResultInit();

	// 順位によって状態を変える
	switch (rank - 1)
	{
	case 0:
		player->GetStateMachine().ChangeState<CWinState>();
		break;
	case 1:
		player->GetStateMachine().ChangeState<CClapsState>();
		break;
	case 2:
		player->GetStateMachine().ChangeState<CClapsState>();
		break;
	case 3:
		player->GetStateMachine().ChangeState<CLoserState>();
		break;
	}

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
// スコア生成
//=============================================================================
void CResult::SpawnScore(const PlayerRanking& ranking)
{
    const float rowY = 0.34f + 0.095f * static_cast<float>(ranking.rank - 1);
    const D3DXVECTOR2 rankPosition(0.2f, rowY);
	const D3DXVECTOR2 playerIdPosition(0.15f, rowY);
	const D3DXVECTOR2 scorePosition(0.32f, rowY);

    // Rank background
    auto rankObject = CreateObject<CGameObject>();
    auto rankUI = rankObject->AddComponent<CUIComponent>();
    auto rankSprite = rankObject->AddComponent<CSpriteRenderComponent>();
    rankUI->SetPosition({ rankPosition.x - RANK_REVEAL_OFFSET, rankPosition.y });
    rankUI->SetScale({ 0.0037f, 0.0009f });
    rankUI->SetUVFrame(static_cast<int>(ranking.rank - 1), 4);
    rankSprite->SetLayer(RenderLayer::UI);
    rankSprite->SetTexture("data/TEXTURE/Rank.png");

    // Player ID sprite
    auto playerIdObject = CreateObject<CGameObject>();
    auto playerIdUI = playerIdObject->AddComponent<CUIComponent>();
    auto playerIdSprite = playerIdObject->AddComponent<CSpriteRenderComponent>();
    playerIdUI->SetPosition({ playerIdPosition.x - RANK_REVEAL_OFFSET, playerIdPosition.y });
    playerIdUI->SetScale({ 0.0005f, 0.00065f });
    playerIdUI->SetUVFrame(static_cast<int>(ranking.playerId), 4);
    playerIdSprite->SetLayer(RenderLayer::UI);
    playerIdSprite->SetTexture("data/TEXTURE/Players.png");

    // Score
    auto scoreObject = CreateObject<CGameObject>();
    scoreObject->SetTag("Score");
    auto scoreUI = scoreObject->AddComponent<CUIComponent>();
    auto scoreRender = scoreObject->AddComponent<CScoreRenderComponent>();
    scoreUI->SetPosition({ scorePosition.x - RANK_REVEAL_OFFSET, scorePosition.y });
    scoreUI->SetScale({ 2.0f, 2.0f });
    scoreRender->SetLayer(RenderLayer::UI);
    scoreRender->SetTexture("data/TEXTURE/Num_01.png");
    scoreRender->SetDigitSize(0.015f, 0.03f);
    scoreRender->SetCountSpeed(150.0f);
    scoreRender->SetScore(ranking.score);

    ResultUIEntry entry;
    entry.rankObject = rankObject;
    entry.playerIdObject = playerIdObject;
    entry.scoreObject = scoreObject;
    entry.rankPosition = rankPosition;
    entry.playerIdPosition = playerIdPosition;
    entry.scorePosition = scorePosition;
	entry.delay = static_cast<float>(ranking.rank - 1) * RANK_REVEAL_STAGGER;
    m_ResultUIEntries.push_back(entry);
}

void CResult::UpdateRankReveal(void)
{
    auto camera = CManager::Instance()->GetCamera();
    if (!m_IsRankRevealStarted)
    {
        if (!camera || !camera->PlayMovieEnd())
        {
            return;
        }
        m_IsRankRevealStarted = true;
    }

    m_RankRevealElapsed += CManager::Instance()->GetTimeSystem()->GetDeltaTime();

    for (const auto& entry : m_ResultUIEntries)
    {
        const float localTime = std::max(0.0f, m_RankRevealElapsed - entry.delay);
        const float t = std::min(localTime / RANK_REVEAL_DURATION, 1.0f);
        const float eased = CEasing::EaseOutCubic(t);
        const float offset = RANK_REVEAL_OFFSET * (1.0f - eased);

        auto rankUI = entry.rankObject ? entry.rankObject->GetComponent<CUIComponent>() : nullptr;
        auto playerIdUI = entry.playerIdObject ? entry.playerIdObject->GetComponent<CUIComponent>() : nullptr;
        auto scoreUI = entry.scoreObject ? entry.scoreObject->GetComponent<CUIComponent>() : nullptr;
        if (rankUI) rankUI->SetPosition({ entry.rankPosition.x - offset, entry.rankPosition.y });
        if (playerIdUI) playerIdUI->SetPosition({ entry.playerIdPosition.x - offset, entry.playerIdPosition.y });
        if (scoreUI) scoreUI->SetPosition({ entry.scorePosition.x - offset, entry.scorePosition.y });
    }
}
//=============================================================================
// PlayerIDからプレイヤーを検索
//=============================================================================
CPlayer* CResult::FindPlayerById(uint8_t playerId)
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
// 順位計算
//=============================================================================
void CResult::CalculateRanking(void)
{
	auto network = CManager::Instance()->GetNetworkManager();

	if (!network || !network->IsPlayerScoresReceived())
	{
		return;
	}

	auto scores = network->GetPlayerScores();

	m_Rankings.clear();

	for (const auto& score : scores)
	{
		PlayerRanking ranking{};

		ranking.playerId = score.playerId;
		ranking.score = score.score;

		m_Rankings.push_back(ranking);
	}

	// スコアの高い順
	std::sort(
		m_Rankings.begin(),
		m_Rankings.end(),
		[](const PlayerRanking& a, const PlayerRanking& b)
		{
			if (a.score != b.score)
				return a.score > b.score;

			return a.playerId < b.playerId;
		}
	);

	// 順位設定
	for (size_t i = 0; i < m_Rankings.size(); ++i)
	{
		m_Rankings[i].rank = static_cast<uint8_t>(i + 1);
	}
}

//=============================================================================
// デバイスリセット通知
//=============================================================================
void CResult::OnDeviceReset(void)
{
	// ライトの再設定処理
	CLightManager::Instance()->RestoreLights();
}