//=============================================================================
//
// フェード処理 [Fade.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Fade.h"
#include "Manager.h"
#include "Renderer.h"
#include "SceneManager.h"
#include <UIComponent.h>
#include <SpriteRenderComponent.h>
#include "GameObject.h"
#include "TimeSystem.h"


//=============================================================================
// コンストラクタ
//=============================================================================
CFade::CFade() :
	m_Logo				(nullptr),			// 画面真ん中に表示するロゴ
	m_State				(FADE_NONE),		// 状態
	m_NextMode			(CScene::Mode::Max),// 次のモード
	m_RevealElapsed		(0.0f),				// 時間
	m_LogoFadeTimer		(0.0f),				// ロゴのフェード時間
	m_ChangeWaitTimer	(CHANGE_DELEY_TIME)	// 遷移までの遅延時間
{

}
//=============================================================================
// デストラクタ
//=============================================================================
CFade::~CFade()
{
	// なし
}
//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CFade::Init(void)
{
	m_State = FADE_NONE;
	m_RevealElapsed = 0.0f;

	// UI生成
	SpawnUI(0, "data/TEXTURE/scenefade_01.png");
	SpawnUI(1, "data/TEXTURE/scenefade_02.png");
	SpawnUI(2, "data/TEXTURE/scenefade_03.png");

	// フェード用のシーン取得(exe閉じるまで破棄されないように)
	auto scene = CManager::Instance()->GetSceneManager()->GetFadeScene();

	if (!scene)
	{
		return E_FAIL;
	}

	// 画面真ん中に表示するロゴUI
	m_Logo = scene->CreateObject<CGameObject>();
	m_Logo->SetTag("FadeLogo");

	auto warningUI = m_Logo->AddComponent<CUIComponent>();
	warningUI->SetPosition({ 0.5f, 0.5f });
	warningUI->SetScale({ 0.006f, 0.005f });
	warningUI->SetAlpha(0.0f);

	auto warningSprite = m_Logo->AddComponent<CSpriteRenderComponent>();
	warningSprite->SetLayer(RenderLayer::UI);
	warningSprite->SetTexture("data/TEXTURE/Title_1.png");
	warningSprite->SetIsVisible(false);

	return S_OK;
}
//=============================================================================
// 更新処理
//=============================================================================
void CFade::Update(void)
{
	if (m_State == FADE_NONE)
	{
		return;
	}

	switch (m_State)
	{
	case FADE_SLIDE_IN:
	{
		UpdateUISlideIn();

		const float finishTime = (m_UIEntries.size() - 1) * SLIDE_STAGGER + SLIDE_DURATION;

		if (m_RevealElapsed >= finishTime)
		{
			m_RevealElapsed = 0.0f;

			// 全ポリゴンが中央に到達
			m_State = /*FADE_WAIT_CHANGE*/ FADE_IN_LOGO;
		}

		break;
	}

	case FADE_IN_LOGO:
	{
		// ロゴUIフェードイン
		auto warningUI = m_Logo ? m_Logo->GetComponent<CUIComponent>() : nullptr;
		auto warningSprite = m_Logo ? m_Logo->GetComponent<CSpriteRenderComponent>() : nullptr;
		const float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

		m_LogoFadeTimer += deltaTime;

		if (warningUI)
		{
			const float t = std::min(m_LogoFadeTimer / LOGO_FADE_DURATION, 1.0f);
			warningUI->SetAlpha(CEasing::EaseOutCubic(t));
			if (warningSprite) warningSprite->SetIsVisible(true);
			if (t >= 1.0f)
			{
				m_LogoFadeTimer = 0.0f;
				warningUI->SetAlpha(1.0f);

				// ロゴが表示された
				m_State = FADE_WAIT_CHANGE;
			}
		}

		break;
	}

	case FADE_WAIT_CHANGE:
	{
		const float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

		m_ChangeWaitTimer -= deltaTime;

		if (m_ChangeWaitTimer > 0.0f)
		{
			return;
		}

		// シーン切り替え
		CManager::Instance()->GetSceneManager()->SetMode(m_NextMode);

		m_ChangeWaitTimer = CHANGE_DELEY_TIME;
		m_RevealElapsed = 0.0f;
		m_State = FADE_SLIDE_OUT;

		break;
	}

	case FADE_SLIDE_OUT:
	{
		UpdateUISlideOut();

		// ロゴUIフェードアウト
		auto warningUI = m_Logo ? m_Logo->GetComponent<CUIComponent>() : nullptr;
		auto warningSprite = m_Logo ? m_Logo->GetComponent<CSpriteRenderComponent>() : nullptr;
		const float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

		m_LogoFadeTimer += deltaTime;

		const float t = std::min(m_LogoFadeTimer / LOGO_FADE_DURATION, 1.0f);
		warningUI->SetAlpha(1.0f - CEasing::EaseInCubic(t));
		if (t >= 1.0f)
		{
			warningUI->SetAlpha(0.0f);
			if (warningSprite) warningSprite->SetIsVisible(false);
			m_LogoFadeTimer = 0.0f;
		}

		const float finishTime = (m_UIEntries.size() - 1) * SLIDE_STAGGER + SLIDE_DURATION;

		if (m_RevealElapsed >= finishTime && t >= 1.0f)
		{
			m_RevealElapsed = 0.0f;
			m_State = FADE_NONE;
		}

		break;
	}

	default:
		break;
	}
}

//=============================================================================
// UI生成
//=============================================================================
void CFade::SpawnUI(int n, const std::string& path)
{
	// Y座標
	const float rowY = 0.1665f + 0.333f * static_cast<float>(n);

	// 開始位置
	D3DXVECTOR2 startPos(SLIDE_START_X, rowY);

	// 中央位置
	D3DXVECTOR2 centerPos(SLIDE_CENTER_X, rowY);

	// 終了位置
	D3DXVECTOR2 endPos(SLIDE_END_X, rowY);

	// 常駐シーンから生成する
	auto scene = CManager::Instance()->GetSceneManager()->GetFadeScene();

	if (!scene)
	{
		return;
	}

	auto backObject = scene->CreateObject<CGameObject>();

	auto backUI = backObject->AddComponent<CUIComponent>();
	auto backSprite = backObject->AddComponent<CSpriteRenderComponent>();

	// 最初は画面左側
	backUI->SetPosition(startPos);
	backUI->SetScale({ 0.013f, 0.00333f });

	backSprite->SetLayer(RenderLayer::UI);
	backSprite->SetTexture(path);

	UIEntry entry;

	entry.backObject = backObject;
	entry.startPos = startPos;
	entry.centerPos = centerPos;
	entry.endPos = endPos;
	entry.delay = static_cast<float>(n) * SLIDE_STAGGER;

	m_UIEntries.push_back(entry);
}

//=============================================================================
// UIアニメーションスライドイン更新
//=============================================================================
void CFade::UpdateUISlideIn(void)
{
	const float dt = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	m_RevealElapsed += dt;

	for (const auto& entry : m_UIEntries)
	{
		const float localTime = std::max(0.0f, m_RevealElapsed - entry.delay);

		const float t = std::min(localTime / SLIDE_DURATION, 1.0f);

		const float eased = CEasing::EaseOutCubic(t);

		// 右側から中央へ
		D3DXVECTOR2 pos;

		pos.x = entry.startPos.x + (entry.centerPos.x - entry.startPos.x) * eased;

		pos.y = entry.startPos.y;

		auto ui = entry.backObject ? entry.backObject->GetComponent<CUIComponent>() : nullptr;

		if (ui)
		{
			ui->SetPosition(pos);
		}
	}
}

//=============================================================================
// UIアニメーションスライドアウト更新
//=============================================================================
void CFade::UpdateUISlideOut(void)
{
	const float dt = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	m_RevealElapsed += dt;

	for (const auto& entry : m_UIEntries)
	{
		const float localTime = std::max(0.0f, m_RevealElapsed - entry.delay);

		const float t = std::min(localTime / SLIDE_DURATION, 1.0f);

		const float eased = CEasing::EaseOutCubic(t);

		// 中央から右側へ
		D3DXVECTOR2 pos;

		pos.x = entry.centerPos.x + (entry.endPos.x - entry.centerPos.x) * eased;

		pos.y = entry.centerPos.y;

		auto ui = entry.backObject ? entry.backObject->GetComponent<CUIComponent>() : nullptr;

		if (ui)
		{
			ui->SetPosition(pos);
		}
	}
}

//=============================================================================
// フェードアウト開始
//=============================================================================
void CFade::StartFadeOut(CScene::Mode next)
{
	// 全ポリゴンを画面左側に配置
	for (auto& entry : m_UIEntries)
	{
		auto ui = entry.backObject ? entry.backObject->GetComponent<CUIComponent>() : nullptr;

		if (ui)
		{
			ui->SetPosition(entry.startPos);
		}
	}

	m_State = FADE_SLIDE_IN;
	m_NextMode = next;
	m_RevealElapsed = 0.0f;
}