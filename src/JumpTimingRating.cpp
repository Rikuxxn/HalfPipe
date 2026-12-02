//=============================================================================
//
// ジャンプタイミングの評価UI処理 [JumpTimimgRating.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "JumpTimingRating.h"
#include "Manager.h"
#include "SceneManager.h"
#include "Scene.h"
#include "UIComponent.h"
#include "SpriteRenderComponent.h"
#include "UIFactory.h"
#include "UIAnimationManager.h"
#include "UIAnimationComponent.h"
#include "JumpTiming.h"
#include "TimeSystem.h"


//=============================================================================
// コンストラクタ
//=============================================================================
CJumpTimingRating::CJumpTimingRating() :
	m_Rating			(nullptr),				// タイミング評価UIオブジェクト
	m_VisibleState		(VisibleState::None),	// 表示状態
	m_InvisibleTimer	(2.0f)					// 非表示までの時間
{

}

//=============================================================================
// デストラクタ
//=============================================================================
CJumpTimingRating::~CJumpTimingRating()
{

}

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CJumpTimingRating::Init(void)
{
	SetTag("JumpTimingRating");
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();
	auto uiManager = CManager::Instance()->GetUIAnimationManager();
	if (!scene || !uiManager || !uiManager->Load("data/UIAnimation/Timing.json")) return E_FAIL;
	UIAnimationData* data = uiManager->GetData("Timing");
	if (!data) return E_FAIL;
	m_Rating = CUIFactory::Create(scene, *data);
	if (!m_Rating) return E_FAIL;
	auto ui = m_Rating->GetComponent<CUIComponent>();
	auto sprite = m_Rating->GetComponent<CSpriteRenderComponent>();
	if (!ui || !sprite) return E_FAIL;
	ui->SetUVFrame(0, 4);
	sprite->SetIsVisible(false);
	m_VisibleState = VisibleState::None;
	m_InvisibleTimer = 2.0f;
	return S_OK;
}

//=============================================================================
// 更新処理
//=============================================================================
void CJumpTimingRating::Update(void)
{
	if (m_VisibleState != VisibleState::Count) return;
	m_InvisibleTimer -= CManager::Instance()->GetTimeSystem()->GetDeltaTime();
	if (m_InvisibleTimer <= 0.0f) EndRatingVisible();
}
//=============================================================================
// 表示開始処理
//=============================================================================
void CJumpTimingRating::StartRatingVisible(CJumpTiming::TIMING timing)
{
	if (!m_Rating) return;
	int frame = 0;
	switch (timing)
	{
	case CJumpTiming::TIMING_PERFECT: frame = 3; break;
	case CJumpTiming::TIMING_GREAT: frame = 2; break;
	case CJumpTiming::TIMING_GOOD: frame = 1; break;
	case CJumpTiming::TIMING_BAD:
	default: frame = 0; break;
	}
	auto ui = m_Rating->GetComponent<CUIComponent>();
	auto sprite = m_Rating->GetComponent<CSpriteRenderComponent>();
	if (!ui || !sprite) return;
	ui->SetUVFrame(frame, 4);
	sprite->SetIsVisible(true);
	if (auto animation = m_Rating->GetComponent<CUIAnimationComponent>())
	{
		animation->PlayAnimation("ScaleX");
		animation->PlayAnimation("ScaleY");
	}
	m_InvisibleTimer = 2.0f;
	m_VisibleState = VisibleState::Count;
}
//=============================================================================
// 表示終了処理
//=============================================================================
void CJumpTimingRating::EndRatingVisible(void)
{
	if (m_Rating)
	{
		if (auto sprite = m_Rating->GetComponent<CSpriteRenderComponent>())
		{
			sprite->SetIsVisible(false);
		}
	}
	m_VisibleState = VisibleState::None;
	m_InvisibleTimer = 2.0f;
}