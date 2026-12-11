//=============================================================================
//
// タイトル処理 [Title.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Title.h"
#include <algorithm>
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
#include "MeshRenderComponent.h"
#include "MeshResource.h"
#include "LightManager.h"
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
#include "RaycastComponent.h"
#include "UIAnimationManager.h"
#include "UIFactory.h"
#include "UIAnimationComponent.h"
#include "TimeSystem.h"
#include "NetWorkManager.h"
#include "UIComponent.h"
#include "DepthOfField.h"


//*****************************************************************************
// 名前空間
//*****************************************************************************
namespace TitleWorld
{
	const D3DXVECTOR3 PLAYER_POS{ 300.0f, 110.0f, 450.0f };
	const D3DXVECTOR3 PLAYER_ROT{ 0.0f, 90.0f, 0.0f };
}

namespace Particle
{
	const D3DXCOLOR COLOR{ 0.8f, 0.8f, 0.8f, 0.8f };
	constexpr int NUM = 1;
}

//=============================================================================
// コンストラクタ
//=============================================================================
CTitle::CTitle() :
	m_pPressUI		(nullptr),	// Press UIオブジェクト
	m_pTitleLogoUI	(nullptr)	// TitleLogo UIオブジェクト
{


}
//=============================================================================
// デストラクタ
//=============================================================================
CTitle::~CTitle()
{
	// なし
}
//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CTitle::Init(void)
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
		CManager::Instance()->GetStageManager()->LoadFromJson("data/StageInfo/Title_Stage.json");

		//// トリガーオブジェクトの読み込み
		//CManager::Instance()->GetTriggerObjectManager()->LoadFromJson("data/TriggerInfo/test_trigger.json");
	}

	// ゲーム時間の取得
	auto time = CManager::Instance()->GetGameTime();

	// ゲーム時間をリセット
	time->Reset();

	// 任意の時間で停止する
	time->Stop();
	time->SetTime(23.0f);

	// 空の生成
	m_pSky = std::make_unique<CSky>();
	m_pSky->Init();

	//auto DoF = std::make_unique<CDepthOfField>();
	//DoF->Init();

	//-----------------------------------------------------
	// JSONに保存したUI (Press UI)
	//-----------------------------------------------------
	{
		// UIアニメーションデータの読み込み
		auto uiManager = CManager::Instance()->GetUIAnimationManager();

		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/Title_Press.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("Press");

		// UI生成
		m_pPressUI = CUIFactory::Create(this, *data);

		// 最初は非表示
		auto sprite = m_pPressUI->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}
	}

	//-----------------------------------------------------
	// JSONに保存したUI (TitleLogo UI)
	//-----------------------------------------------------
	{
		// UIアニメーションデータの読み込み
		auto uiManager = CManager::Instance()->GetUIAnimationManager();

		if (uiManager)
		{
			uiManager->Load("data/UIAnimation/TitleLogo.json");
		}

		// 登録済みのUIデータを取得
		UIAnimationData* data = uiManager->GetData("TitleLogo");

		// UI生成
		m_pTitleLogoUI = CUIFactory::Create(this, *data);

		// 最初は非表示
		auto sprite = m_pTitleLogoUI->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}
	}

	// ゲーム進行中の時の警告UI
	m_pGameStartedWarningUI = CreateObject<CGameObject>();
	m_pGameStartedWarningUI->SetTag("GameStartedWarningUI");
	auto warningUI = m_pGameStartedWarningUI->AddComponent<CUIComponent>();
	warningUI->SetPosition({ 0.5f, 0.5f });
	warningUI->SetScale({ 0.004f, 0.0015f });
	warningUI->SetAlpha(0.0f);
	auto warningSprite = m_pGameStartedWarningUI->AddComponent<CSpriteRenderComponent>();
	warningSprite->SetLayer(RenderLayer::UI);
	warningSprite->SetTexture("data/TEXTURE/Wait.png");
	warningSprite->SetIsVisible(false);

	// 一回サーバーから切断する
	CManager::Instance()->GetNetworkManager()->Disconnect();

	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

#ifdef _DEBUG
	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_EDIT);
#else
	// カメラの初期位置を設定しておく
	pCamera->SetCamMode(CCamera::MODE_FIXED);

	// カメラの設定
	pCamera->SetPosV({ -505.0f, -1035.0f, 4408.0f });
	pCamera->SetPosR({ -7.0f, -835.0f, 4000.0f });
	pCamera->SetRot({ 0.0f, -0.88f, 0.0f });

#endif

	// BGM再生
	if (CManager::Instance()->GetSound()->GetPlayingCount(CSound::SOUND_LABEL::TITLE) == 0)
	{
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::TITLE);
	}

	return S_OK;
}
//=============================================================================
// 終了処理
//=============================================================================
void CTitle::Uninit(void)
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
void CTitle::Update(void)
{
	// シーンの更新処理
	CScene::Update();

	CFade* pFade = CManager::Instance()->GetFade();
	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

//	// カメラの取得
//	CCamera* pCamera = CManager::Instance()->GetCamera();
//
//#ifdef _DEBUG
//	if (pCamera->GetMode() == CCamera::MODE_EDIT && 
//		pKeyboard->GetTrigger(DIK_C) == true)
//	{
//		// 三人称カメラ
//		pCamera->SetCamMode(CCamera::MODE_THIRD_PERSON);
//	}
//	else if (pCamera->GetMode() == CCamera::MODE_THIRD_PERSON &&
//		pKeyboard->GetTrigger(DIK_C) == true)
//	{
//		// エディターカメラ
//		pCamera->SetCamMode(CCamera::MODE_EDIT);
//	}
//#endif

	auto network = CManager::Instance()->GetNetworkManager();
	auto warningUI = m_pGameStartedWarningUI ? m_pGameStartedWarningUI->GetComponent<CUIComponent>() : nullptr;
	auto warningSprite = m_pGameStartedWarningUI ? m_pGameStartedWarningUI->GetComponent<CSpriteRenderComponent>() : nullptr;
	const float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	if (m_GameStartedWarningState != 0)
	{
		m_GameStartedWarningTimer += deltaTime;
		m_ServerStatusPollTimer += deltaTime;
		if (m_ServerStatusPollTimer >= 2.0f)
		{
			m_ServerStatusPollTimer = 0.0f;
			if (network && !network->IsServerGameInProgress())
			{
				m_ConnectAfterWarning = true;
				m_GameStartedWarningState = 2;
				m_GameStartedWarningTimer = 0.0f;
			}
		}
		if (warningUI)
		{
			if (m_GameStartedWarningState == 1)
			{
				const float t = std::min(m_GameStartedWarningTimer / WARNING_FADE_DURATION, 1.0f);
				warningUI->SetAlpha(CEasing::EaseOutCubic(t));
				if (m_GameStartedWarningTimer >= WARNING_INPUT_DELAY &&
					(pKeyboard->GetAnyKeyTrigger() || pJoypad->GetAnyTrigger()))
				{
					m_GameStartedWarningState = 2;
					m_GameStartedWarningTimer = 0.0f;
				}
			}
			else
			{
				const float t = std::min(m_GameStartedWarningTimer / WARNING_FADE_DURATION, 1.0f);
				warningUI->SetAlpha(1.0f - CEasing::EaseInCubic(t));
				if (t >= 1.0f)
				{
					warningUI->SetAlpha(0.0f);
					if (warningSprite) warningSprite->SetIsVisible(false);
					m_GameStartedWarningState = 0;
					m_GameStartedWarningTimer = 0.0f;
					m_ServerStatusPollTimer = 0.0f;
					if (m_ConnectAfterWarning)
					{
						m_ConnectAfterWarning = false;
						pFade->StartFadeOut(Mode::Connect);
					}
				}
			}
		}
		return;
	}

#ifdef _DEBUG
	const bool startPressed = pKeyboard->GetTrigger(DIK_RETURN) || pJoypad->GetTrigger(CInputJoypad::JOYKEY_A);
#else
	const bool startPressed = pJoypad->GetAnyTrigger() || pKeyboard->GetAnyKeyTrigger();
#endif

	if (pFade->GetFade() != CFade::FADE_NONE || !startPressed)
	{
		return;
	}

	if (network && (network->IsGameInProgress() || network->IsServerGameInProgress()))
	{
		m_GameStartedWarningState = 1;
		m_GameStartedWarningTimer = 0.0f;
		m_ServerStatusPollTimer = 0.0f;
		m_ConnectAfterWarning = false;
		if (warningUI) warningUI->SetAlpha(0.0f);
		if (warningSprite) warningSprite->SetIsVisible(true);
		return;
	}

#ifdef _DEBUG
	CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::ENTER);
#endif
	pFade->StartFadeOut(Mode::Connect);
}

//=============================================================================
// 描画処理
//=============================================================================
void CTitle::Draw(void)
{
	// シーンの描画処理
	CScene::Draw();

#ifdef _DEBUG

#else
	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

	// カメラの設定
	pCamera->SetPosV({ -505.0f, -1035.0f, 4408.0f });
	pCamera->SetPosR({ -7.0f, -835.0f, 4000.0f });
	pCamera->SetRot({ 0.0f, -0.88f, 0.0f });
#endif
}
//=============================================================================
// ライト設定処理
//=============================================================================
void CTitle::ResetLight(void)
{
	// ディレクショナルライトの生成
	CreateDirectionalLight({ 0.0f, -1.0f, 0.0f }, D3DXCOLOR(1, 1, 1, 1));

	// ディレクショナルライトの生成
	CreateDirectionalLight({ 0.0f, 1.0f, 0.0f }, D3DXCOLOR(1, 1, 1, 1));

	// ディレクショナルライトの生成
	CreateDirectionalLight({ 1.0f, 0.0f, 0.0f }, D3DXCOLOR(1, 1, 1, 1));

	// ディレクショナルライトの生成
	CreateDirectionalLight({ -1.0f, 0.0f, 0.0f }, D3DXCOLOR(1, 1, 1, 1));

	// ディレクショナルライトの生成
	CreateDirectionalLight({ 0.0f, 0.0f, 1.0f }, D3DXCOLOR(1, 1, 1, 1));

	// ディレクショナルライトの生成
	CreateDirectionalLight({ 0.0f, 0.0f, -1.0f }, D3DXCOLOR(1, 1, 1, 1));
}
//=============================================================================
// デバイスリセット通知
//=============================================================================
void CTitle::OnDeviceReset(void)
{
	// ライトの再設定処理
	CLightManager::Instance()->RestoreLights();
}