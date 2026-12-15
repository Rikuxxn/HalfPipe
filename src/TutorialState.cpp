//=============================================================================
//
// チュートリアルの状態処理 [TutorialState.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "TutorialState.h"
#include "Manager.h"
#include "Scene.h"
#include "SceneManager.h"
#include <UITextComponent.h>
#include <UIComponent.h>
#include <SpriteRenderComponent.h>
#include "GameObject.h"
#include <UIAnimationData.h>
#include "UIAnimationManager.h"
#include <UIFactory.h>
#include <UIAnimationComponent.h>
#include "TimeSystem.h"
#include <Input.h>
#include "InputManager.h"
#include <Player.h>
#include "AutoMoveComponent.h"
#include "Tutorial.h"
#include "TransformComponent.h"
#include <StageObjectList.h>
#include <ScoreRenderComponent.h>
#include "Sound.h"

//=============================================================================
// 待機状態の開始処理
//=============================================================================
void CTutorialWaitState::OnStart(CTutorial* pTutorial)
{
	m_fTime = 4.0f;

	auto tutorial = pTutorial->GetTutorialNameUI();

	auto sprite = tutorial->GetComponent<CSpriteRenderComponent>();

	if (!sprite)
	{
		return;
	}

	sprite->SetIsVisible(true);
	
	if (auto animation = tutorial->GetComponent<CUIAnimationComponent>())
	{
		animation->PlayAnimation("SlideIn");
		animation->PlayAnimation("FadeIn");
		animation->PlayAnimation("FadeOut");
	}
}
//=============================================================================
// 待機状態の更新処理
//=============================================================================
void CTutorialWaitState::OnUpdate(CTutorial* /*pTutorial*/)
{
	m_fTime -= CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

	if (m_fTime > 0.0f)
	{
		return;
	}

	m_fTime = 0.0f;

	// スタート状態へ移行
	m_pMachine->ChangeState<CTutorialStartState>();
}
//=============================================================================
// 待機状態の終了処理
//=============================================================================
void CTutorialWaitState::OnExit(CTutorial* /*pTutorial*/)
{
	//if (m_Text)
	//{
	//	m_Text->Destroy();
	//}
}

//=============================================================================
// スタート状態の開始処理
//=============================================================================
void CTutorialStartState::OnStart(CTutorial* /*pTutorial*/)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	if (!autoMove->IsAutoMove())
	{
		autoMove->StartAutoMove();
	}
}
//=============================================================================
// スタート状態の更新処理
//=============================================================================
void CTutorialStartState::OnUpdate(CTutorial* /*pTutorial*/)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	int point = autoMove->GetCurrentMovePoint();

	if (point == 3)
	{
		// 着地タイミング説明状態へ移行
		m_pMachine->ChangeState<CLandingTimingState>();
	}
}

//=============================================================================
// 着地タイミング説明状態の開始処理
//=============================================================================
void CLandingTimingState::OnStart(CTutorial* pTutorial)
{
	m_fTime = 2.0f;

	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Back UI)
	//-----------------------------------------------------
	if (!pTutorial->IsTutorialCmp())
	{
		auto back = pTutorial->GetBackUI();

		// 最初は非表示
		auto sprite = back->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = back->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			anim->PlayAnimation("FadeIn");
		}
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Tutorial UI)
	//-----------------------------------------------------
	{
		auto text = pTutorial->GetTutorialUI();

		// 最初は非表示
		auto sprite = text->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}

		// UIコンポーネント
		auto ui = text->GetComponent<CUIComponent>();

		if (ui)
		{
			ui->SetUVFrame(0, 3);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = text->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			anim->PlayAnimation("FadeIn");
		}
	}

	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	autoMove->StopAutoMove();

	// 一時停止する
	CManager::Instance()->GetSound()->Pause(CSound::SOUND_LABEL::SNOWBOARD);
}
//=============================================================================
// 着地タイミング説明状態の更新処理
//=============================================================================
void CLandingTimingState::OnUpdate(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		// 溜め練習状態へ移行
		m_pMachine->ChangeState<CAccumulationPracticeState>();

		return;
	}

	m_fTime -= CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

	if (m_fTime > 0.0f)
	{
		return;
	}

	m_fTime = 0.0f;

	if (pKeyboard->GetTrigger(DIK_RETURN) || pJoypad->GetTrigger(CInputJoypad::JOYKEY_A))
	{
		// 溜め練習状態へ移行
		m_pMachine->ChangeState<CAccumulationPracticeState>();
	}
}
//=============================================================================
// 着地タイミング説明状態の終了処理
//=============================================================================
void CLandingTimingState::OnExit(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	auto back = pTutorial->GetBackUI();

	// 最初は非表示
	auto sprite = back->GetComponent<CSpriteRenderComponent>();

	if (sprite)
	{
		sprite->SetIsVisible(true);
	}

	// UIアニメーションコンポーネントの取得
	auto anim = back->GetComponent<CUIAnimationComponent>();

	// アニメーション再生
	if (anim)
	{
		anim->PlayAnimation("FadeOut");
	}
}

//=============================================================================
// 溜め練習状態の開始処理
//=============================================================================
void CAccumulationPracticeState::OnStart(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// 操作許可
	pPlayer->SetControlFlag(true);

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	autoMove->StartAutoMove(3);

	// 再開する
	CManager::Instance()->GetSound()->Resume(CSound::SOUND_LABEL::SNOWBOARD);
}

//=============================================================================
// 溜め練習状態の更新処理
//=============================================================================
void CAccumulationPracticeState::OnUpdate(CTutorial* /*pTutorial*/)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	int point = autoMove->GetCurrentMovePoint();

	if (point == 23)
	{
		// ジャンプタイミング説明状態へ移行
		m_pMachine->ChangeState<CJumpTimingState>();
	}
}

//=============================================================================
// ジャンプタイミング説明状態の開始処理
//=============================================================================
void CJumpTimingState::OnStart(CTutorial* pTutorial)
{
	m_fTime = 2.0f;

	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Back UI)
	//-----------------------------------------------------
	if (!pTutorial->IsTutorialCmp())
	{
		auto back = pTutorial->GetBackUI();

		// 最初は非表示
		auto sprite = back->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = back->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			anim->PlayAnimation("FadeIn");
		}
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Tutorial UI)
	//-----------------------------------------------------
	{
		auto text = pTutorial->GetTutorialUI();

		// 最初は非表示
		auto sprite = text->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}

		// UIコンポーネント
		auto ui = text->GetComponent<CUIComponent>();

		if (ui)
		{
			ui->SetUVFrame(1, 3);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = text->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			anim->PlayAnimation("FadeIn");
		}
	}

	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	autoMove->StopAutoMove();

	// 一時停止する
	CManager::Instance()->GetSound()->Pause(CSound::SOUND_LABEL::SNOWBOARD);
}

//=============================================================================
// ジャンプタイミング説明状態の更新処理
//=============================================================================
void CJumpTimingState::OnUpdate(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		// ジャンプ練習状態へ移行
		m_pMachine->ChangeState<CJumpPracticeState>();

		return;
	}

	m_fTime -= CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

	if (m_fTime > 0.0f)
	{
		return;
	}

	m_fTime = 0.0f;

	if (pKeyboard->GetTrigger(DIK_RETURN) || pJoypad->GetTrigger(CInputJoypad::JOYKEY_A))
	{
		// ジャンプ練習状態へ移行
		m_pMachine->ChangeState<CJumpPracticeState>();
	}
}
//=============================================================================
// ジャンプタイミング説明状態の終了処理
//=============================================================================
void CJumpTimingState::OnExit(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	auto back = pTutorial->GetBackUI();

	// 最初は非表示
	auto sprite = back->GetComponent<CSpriteRenderComponent>();

	if (sprite)
	{
		sprite->SetIsVisible(true);
	}

	// UIアニメーションコンポーネントの取得
	auto anim = back->GetComponent<CUIAnimationComponent>();

	// アニメーション再生
	if (anim)
	{
		anim->Stop();
		anim->PlayAnimation("FadeOut");
	}
}

//=============================================================================
// ジャンプ練習状態の開始処理
//=============================================================================
void CJumpPracticeState::OnStart(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	autoMove->StartAutoMove(23);

	// 再開する
	CManager::Instance()->GetSound()->Resume(CSound::SOUND_LABEL::SNOWBOARD);
}

//=============================================================================
// ジャンプ練習状態の更新処理
//=============================================================================
void CJumpPracticeState::OnUpdate(CTutorial* /*pTutorial*/)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	int point = autoMove->GetCurrentMovePoint();

	if (point == 40)
	{
		// 投擲説明状態へ移行
		m_pMachine->ChangeState<CThrowState>();
	}
}

//=============================================================================
// 投擲説明状態の開始処理
//=============================================================================
void CThrowState::OnStart(CTutorial* pTutorial)
{
	m_fTime = 2.0f;

	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Back UI)
	//-----------------------------------------------------
	if (!pTutorial->IsTutorialCmp())
	{
		auto back = pTutorial->GetBackUI();

		// 最初は非表示
		auto sprite = back->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = back->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			anim->PlayAnimation("FadeIn");
		}
	}

	//-----------------------------------------------------
	// JSONに保存したUI (Tutorial UI)
	//-----------------------------------------------------
	{
		auto text = pTutorial->GetTutorialUI();

		// 最初は非表示
		auto sprite = text->GetComponent<CSpriteRenderComponent>();

		if (sprite)
		{
			sprite->SetIsVisible(true);
		}

		// UIコンポーネント
		auto ui = text->GetComponent<CUIComponent>();

		if (ui)
		{
			ui->SetUVFrame(2, 3);
		}

		// UIアニメーションコンポーネントの取得
		auto anim = text->GetComponent<CUIAnimationComponent>();

		// アニメーション再生
		if (anim)
		{
			anim->Stop();
			anim->PlayAnimation("FadeIn");
		}
	}

	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	autoMove->StopAutoMove();

	// 一時停止する
	CManager::Instance()->GetSound()->Pause(CSound::SOUND_LABEL::SNOWBOARD);
}

//=============================================================================
// 投擲説明状態の更新処理
//=============================================================================
void CThrowState::OnUpdate(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		// 投擲練習状態へ移行
		m_pMachine->ChangeState<CThrowPracticeState>();

		return;
	}

	m_fTime -= CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

	if (m_fTime > 0.0f)
	{
		return;
	}

	m_fTime = 0.0f;

	if (pKeyboard->GetTrigger(DIK_RETURN) || pJoypad->GetTrigger(CInputJoypad::JOYKEY_A))
	{
		// 投擲練習状態へ移行
		m_pMachine->ChangeState<CThrowPracticeState>();
	}
}
//=============================================================================
// 投擲説明状態の終了処理
//=============================================================================
void CThrowState::OnExit(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	auto back = pTutorial->GetBackUI();

	// 最初は非表示
	auto sprite = back->GetComponent<CSpriteRenderComponent>();

	if (sprite)
	{
		sprite->SetIsVisible(true);
	}

	// UIアニメーションコンポーネントの取得
	auto anim = back->GetComponent<CUIAnimationComponent>();

	// アニメーション再生
	if (anim)
	{
		anim->Stop();
		anim->PlayAnimation("FadeOut");
	}
}

//=============================================================================
// 投擲練習状態の開始処理
//=============================================================================
void CThrowPracticeState::OnStart(CTutorial* pTutorial)
{
	if (pTutorial->IsTutorialCmp())
	{
		return;
	}

	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	autoMove->StartAutoMove(40);

	// 再開する
	CManager::Instance()->GetSound()->Resume(CSound::SOUND_LABEL::SNOWBOARD);
}

//=============================================================================
// 投擲練習状態の更新処理
//=============================================================================
void CThrowPracticeState::OnUpdate(CTutorial* pTutorial)
{
	// シーン取得
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();

	if (!scene)
	{
		return;
	}

	// プレイヤーの取得
	CPlayer* pPlayer = nullptr;

	// ローカルプレイヤーを検索
	for (auto& object : scene->GetObjects())
	{
		auto player = dynamic_cast<CPlayer*>(object.get());

		if (player && player->IsLocalPlayer())
		{
			pPlayer = player;
			break;
		}
	}

	if (!pPlayer)
	{
		return;
	}

	// AutoMoveコンポーネントを取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	auto transform = pPlayer->GetComponent<CTransformComponent>();

	if (!transform)
	{
		return;
	}

	if (autoMove->IsFinish())
	{
		if (!pTutorial->IsTutorialCmp())
		{
			// チュートリアル完了
			pTutorial->SetTutorialCmp(true);
		}

		// シーン内のすべてのBasketを取得
		auto baskets = scene->FindGameObjects<CBasketBlock>();

		// かごからサークルを全削除して生成
		for (auto basket : baskets)
		{
			if (basket)
			{
				basket->RecreateCircle();
			}
		}

		transform->Position = { -133.0f, 598.0f, -1998.0f };
		autoMove->ResetAutoMove();

		// スコアオブジェクト取得
		auto score = pTutorial->GetScoreUI();

		if (score)
		{
			auto scoreRender = score->GetComponent<CScoreRenderComponent>();

			// スコアを0にリセット
			scoreRender->SetScore(0);
		}

		// スタート状態へ移行
		m_pMachine->ChangeState<CTutorialStartState>();
	}
}

//=============================================================================
// 投擲練習状態の終了処理
//=============================================================================
void CThrowPracticeState::OnExit(CTutorial* pTutorial)
{
	auto text = pTutorial->GetTutorialUI();

	// 最初は非表示
	auto sprite = text->GetComponent<CSpriteRenderComponent>();

	if (sprite)
	{
		sprite->SetIsVisible(true);
	}

	// UIアニメーションコンポーネントの取得
	auto anim = text->GetComponent<CUIAnimationComponent>();

	// アニメーション再生
	if (anim)
	{
		anim->Stop();
		anim->PlayAnimation("FadeOut");
	}
}
