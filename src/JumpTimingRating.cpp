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
#include <AutoMoveComponent.h>

//=============================================================================
// コンストラクタ
//=============================================================================
CJumpTimingRating::CJumpTimingRating() :
	m_Rating			(nullptr),				// タイミング評価UIオブジェクト
	m_VisibleState		(VisibleState::None),	// 表示状態
	m_InvisibleTimer	(2.0f),
	m_TrickName		(nullptr),
	m_TrickNameTimer	(0.0f)					// 非表示までの時間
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

	if (!uiManager->Load("data/UIAnimation/TrickName.json")) return E_FAIL;
	UIAnimationData* trickData = uiManager->GetData("TrickName");
	if (!trickData) return E_FAIL;
	m_TrickName = CUIFactory::Create(scene, *trickData);
	if (!m_TrickName) return E_FAIL;
	auto trickUI = m_TrickName->GetComponent<CUIComponent>();
	auto trickSprite = m_TrickName->GetComponent<CSpriteRenderComponent>();
	if (!trickUI || !trickSprite) return E_FAIL;
	trickUI->SetUVFrame(0, 6);
	trickSprite->SetIsVisible(false);

    return S_OK;
}

//=============================================================================
// 更新処理
//=============================================================================
void CJumpTimingRating::Update(void)
{
    const float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();
    if (m_VisibleState == VisibleState::Count)
    {
        m_InvisibleTimer -= deltaTime;
        if (m_InvisibleTimer <= 0.0f) EndRatingVisible();
    }

    if (m_TrickNameTimer > 0.0f)
    {
        m_TrickNameTimer -= deltaTime;
        if (m_TrickNameTimer <= 0.0f && m_TrickName)
        {
            if (auto sprite = m_TrickName->GetComponent<CSpriteRenderComponent>()) sprite->SetIsVisible(false);
            m_TrickNameTimer = 0.0f;
        }
    }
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
// 技名UIの表示開始
//=============================================================================
void CJumpTimingRating::StartTrickVisible(int frameIndex)
{
    if (!m_TrickName || frameIndex < 0 || frameIndex >= (int)CAutoMoveComponent::JumpTrickType::Max) return;
    auto ui = m_TrickName->GetComponent<CUIComponent>();
    auto sprite = m_TrickName->GetComponent<CSpriteRenderComponent>();
    if (!ui || !sprite) return;
    ui->SetUVFrame(frameIndex, (int)CAutoMoveComponent::JumpTrickType::Max);
    sprite->SetIsVisible(true);
    if (auto animation = m_TrickName->GetComponent<CUIAnimationComponent>())
    {
        animation->PlayAnimation("SlideIn");
        animation->PlayAnimation("FadeIn");
        animation->PlayAnimation("FadeOut");
    }
    m_TrickNameTimer = 2.4f;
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