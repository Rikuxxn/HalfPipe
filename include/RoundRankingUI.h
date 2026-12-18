//=============================================================================
//
// ラウンドランキングUI処理 [RoundRankingUI.h]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#pragma once
#include "Scene.h"
#include "GameObject.h"
#include "UIComponent.h"
#include "SpriteRenderComponent.h"
#include "ScoreRenderComponent.h"
#include "NetWorkProtocol.h"
#include <algorithm>
#include <vector>

//*****************************************************************************
// ラウンドランキングUIクラス
//*****************************************************************************
class CRoundRankingUI
{
public:

	// 初期化処理
	void Initialize(
		CScene* scene,
		const std::vector<Network::PlayerScoreInfo>& previousScores,
		const std::vector<Network::PlayerScoreInfo>& currentScores,
		bool animateFromPrevious)
	{
		m_Entries.clear();
		m_Elapsed = 0.0f;
		m_SwapElapsed = 0.0f;
		m_SwapStarted = false;
		m_AnimateFromPrevious = animateFromPrevious && !previousScores.empty();
		m_ScoresAdded = false;
		m_RevealDuration = 0.5f;

		if (!scene)
		{
			return;
		}

		const auto current = BuildRanking(currentScores);
		const auto previous = BuildRanking(previousScores);

		for (const auto& ranking : current)
		{
			const auto previousIt = std::find_if(
				previous.begin(), previous.end(),
				[&](const RankedPlayer& item) { return item.playerId == ranking.playerId; });

			const bool hasPrevious = previousIt != previous.end();
			const uint8_t startRank = m_AnimateFromPrevious && hasPrevious
				? previousIt->rank
				: ranking.rank;
			const int startScore = m_AnimateFromPrevious && hasPrevious
				? previousIt->score
				: 0;

			const float startY = RowY(startRank);
			const float targetY = RowY(ranking.rank);
			const float startX = RANK_X - REVEAL_OFFSET;
			const float startPlayerX = PLAYER_ID_X - REVEAL_OFFSET;
			const float startScoreX = SCORE_X - REVEAL_OFFSET;

			auto rankObject = scene->CreateObject<CGameObject>();
			auto rankUI = rankObject->AddComponent<CUIComponent>();
			auto rankSprite = rankObject->AddComponent<CSpriteRenderComponent>();
			rankUI->SetPosition({ startX, startY });
			rankUI->SetScale({ 0.0037f, 0.0009f });
			rankUI->SetUVFrame(static_cast<int>(startRank - 1), 4);
			rankSprite->SetLayer(RenderLayer::UI);
			rankSprite->SetTexture("data/TEXTURE/Rank.png");

			auto playerObject = scene->CreateObject<CGameObject>();
			auto playerUI = playerObject->AddComponent<CUIComponent>();
			auto playerSprite = playerObject->AddComponent<CSpriteRenderComponent>();
			playerUI->SetPosition({ startPlayerX, startY });
			playerUI->SetScale({ 0.0005f, 0.00065f });
			playerUI->SetUVFrame(static_cast<int>(ranking.playerId), 4);
			playerSprite->SetLayer(RenderLayer::UI);
			playerSprite->SetTexture("data/TEXTURE/Players.png");

			auto scoreObject = scene->CreateObject<CGameObject>();
			scoreObject->SetTag("RoundScore");
			auto scoreUI = scoreObject->AddComponent<CUIComponent>();
			auto scoreRender = scoreObject->AddComponent<CScoreRenderComponent>();
			scoreUI->SetPosition({ startScoreX, startY });
			scoreUI->SetScale({ 2.0f, 2.0f });
			scoreRender->SetLayer(RenderLayer::UI);
			scoreRender->SetTexture("data/TEXTURE/Num_01.png");
			scoreRender->SetDigitSize(0.015f, 0.03f);
			scoreRender->SetCountSpeed(550.0f);
			scoreRender->SetScore(startScore);
			m_RevealDuration = std::max(m_RevealDuration, RANK_REVEAL_STAGGER * static_cast<float>(current.size() - 1) + REVEAL_DURATION);

			m_Entries.push_back({
				ranking.playerId,
				startRank,
				ranking.rank,
				startScore,
				ranking.score,
				startY,
				targetY,
				rankUI,
				playerUI,
				scoreUI,
				scoreRender
			});
		}
	}

	//// 更新処理
	//void Update(float deltaTime)
	//{
	//	if (m_Entries.empty())
	//	{
	//		return;
	//	}

	//	m_Elapsed += deltaTime;
	//	const float revealStart = m_AnimateFromPrevious ? m_RevealDuration + HOLD_PREVIOUS_DURATION : m_RevealDuration;

	//	if (!m_ScoresAdded && m_Elapsed >= revealStart)
	//	{
	//		m_ScoresAdded = true;

	//		for (auto& entry : m_Entries)
	//		{
	//			if (entry.scoreRender)
	//			{
	//				entry.scoreRender->AddScore(entry.currentScore - entry.previousScore);
	//			}
	//		}
	//	}

	//	const float t = m_AnimateFromPrevious
	//		? std::min(std::max((m_Elapsed - revealStart) / SWAP_DURATION, 0.0f), 1.0f)
	//		: 1.0f;
	//	const float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
	//	const float revealT = std::min(m_Elapsed / m_RevealDuration, 1.0f);
	//	for (auto& entry : m_Entries)
	//	{
	//		const float y = entry.startY + (entry.targetY - entry.startY) * eased;
	//		const float stagger = static_cast<float>(entry.currentRank - 1) * RANK_REVEAL_STAGGER;
	//		const float rowReveal = std::min(std::max((m_Elapsed - stagger) / REVEAL_DURATION, 0.0f), 1.0f);
	//		const float rowEase = 1.0f - (1.0f - rowReveal) * (1.0f - rowReveal) * (1.0f - rowReveal);

	//		if (entry.rankUI) entry.rankUI->SetPosition({ RANK_X - REVEAL_OFFSET * (1.0f - rowEase), y });
	//		if (entry.playerUI) entry.playerUI->SetPosition({ PLAYER_ID_X - REVEAL_OFFSET * (1.0f - rowEase), y });
	//		if (entry.scoreUI) entry.scoreUI->SetPosition({ SCORE_X - REVEAL_OFFSET * (1.0f - rowEase), y });
	//		
	//		if (entry.rankUI && t >= 0.5f)
	//		{
	//			entry.rankUI->SetUVFrame(static_cast<int>(entry.currentRank - 1), 4);
	//		}
	//	}
	//}

	//=============================================================================
	// 更新処理
	//=============================================================================
	void Update(float deltaTime)
	{
		if (m_Entries.empty())
		{
			return;
		}

		m_Elapsed += deltaTime;

		//=============================================================
		// ランキング表示アニメーション
		//=============================================================
		const float revealT = std::min(
			m_Elapsed / m_RevealDuration,
			1.0f
		);

		for (auto& entry : m_Entries)
		{
			const float stagger =
				static_cast<float>(entry.currentRank - 1) * RANK_REVEAL_STAGGER;

			const float rowReveal = std::min(
				std::max(
					(m_Elapsed - stagger) / REVEAL_DURATION,
					0.0f
				),
				1.0f
			);

			const float rowEase =
				1.0f - (1.0f - rowReveal) *
				(1.0f - rowReveal) *
				(1.0f - rowReveal);

			if (entry.rankUI)
			{
				entry.rankUI->SetPosition({
					RANK_X - REVEAL_OFFSET * (1.0f - rowEase),
					entry.startY
					});
			}

			if (entry.playerUI)
			{
				entry.playerUI->SetPosition({
					PLAYER_ID_X - REVEAL_OFFSET * (1.0f - rowEase),
					entry.startY
					});
			}

			if (entry.scoreUI)
			{
				entry.scoreUI->SetPosition({
					SCORE_X - REVEAL_OFFSET * (1.0f - rowEase),
					entry.startY
					});
			}
		}

		//=============================================================
		// 前回の結果を表示した後、今回のスコアを加算
		//=============================================================
		const float scoreAddStart =
			m_RevealDuration +
			(m_AnimateFromPrevious ? HOLD_PREVIOUS_DURATION : 0.0f);

		if (!m_ScoresAdded && m_Elapsed >= scoreAddStart)
		{
			m_ScoresAdded = true;

			for (auto& entry : m_Entries)
			{
				if (entry.scoreRender)
				{
					const int addScore =
						entry.currentScore - entry.previousScore;

					entry.scoreRender->AddScore(addScore);
				}
			}
		}

		//=============================================================
		// 全員のスコア加算が完了したか確認
		//=============================================================
		if (m_ScoresAdded && m_AnimateFromPrevious && !m_SwapStarted)
		{
			bool allScoresComplete = true;

			for (const auto& entry : m_Entries)
			{
				if (entry.scoreRender &&
					entry.scoreRender->GetScore() < entry.currentScore)
				{
					allScoresComplete = false;
					break;
				}
			}

			// 全員のスコア加算が完了
			if (allScoresComplete)
			{
				m_SwapStarted = true;
				m_SwapElapsed = 0.0f;
			}
		}

		//=============================================================
		// スコア加算完了後に順位を入れ替える
		//=============================================================
		if (m_AnimateFromPrevious && m_SwapStarted)
		{
			m_SwapElapsed += deltaTime;

			const float t = std::min(
				m_SwapElapsed / SWAP_DURATION,
				1.0f
			);

			// EaseOutCubic
			const float eased =
				1.0f - (1.0f - t) *
				(1.0f - t) *
				(1.0f - t);

			for (auto& entry : m_Entries)
			{
				// 前回順位から今回順位へ移動
				const float y =
					entry.startY +
					(entry.targetY - entry.startY) * eased;

				if (entry.rankUI)
				{
					entry.rankUI->SetPosition({
						RANK_X,
						y
						});

					// 順位番号の画像を切り替える
					if (t >= 0.5f)
					{
						entry.rankUI->SetUVFrame(
							static_cast<int>(entry.currentRank - 1),
							4
						);
					}
				}

				if (entry.playerUI)
				{
					entry.playerUI->SetPosition({
						PLAYER_ID_X,
						y
						});
				}

				if (entry.scoreUI)
				{
					entry.scoreUI->SetPosition({
						SCORE_X,
						y
						});
				}
			}
		}
	}

	//=============================================================================
	// 演出完了判定
	//=============================================================================
	bool IsPresentationComplete(void) const
	{
		// ランキング表示が完了していない
		if (m_Elapsed < m_RevealDuration || !m_ScoresAdded)
		{
			return false;
		}

		if (m_AnimateFromPrevious && 
			m_Elapsed < m_RevealDuration + HOLD_PREVIOUS_DURATION + SWAP_DURATION)
		{
			return false;
		}

		for (const auto& entry : m_Entries)
		{
			if (entry.scoreRender && 
				entry.scoreRender->GetScore() < entry.currentScore)
			{
				return false;
			}

		}

		return true;

		//// ランキング表示が完了していない
		//if (m_Elapsed < m_RevealDuration)
		//{
		//	return false;
		//}

		//// スコア加算が開始されていない
		//if (!m_ScoresAdded)
		//{
		//	return false;
		//}

		//// 全員のスコア加算が完了しているか
		//for (const auto& entry : m_Entries)
		//{
		//	if (entry.scoreRender &&
		//		entry.scoreRender->GetScore() < entry.currentScore)
		//	{
		//		return false;
		//	}
		//}

		//// 2試合目以降は順位入れ替え完了まで待つ
		//if (m_AnimateFromPrevious)
		//{
		//	if (!m_SwapStarted ||
		//		m_SwapElapsed < SWAP_DURATION)
		//	{
		//		return false;
		//	}
		//}

		//return true;
	}

private:

	// プレイヤーのランク情報
	struct RankedPlayer
	{
		uint8_t playerId = 255;
		int score = 0;
		uint8_t rank = 0;
	};

	// エンティティ
	struct Entry
	{
		uint8_t playerId;
		uint8_t previousRank;
		uint8_t currentRank;
		int previousScore;
		int currentScore;
		float startY;
		float targetY;
		CUIComponent* rankUI;
		CUIComponent* playerUI;
		CUIComponent* scoreUI;
		CScoreRenderComponent* scoreRender;
	};

	// ランキングの構築
	static std::vector<RankedPlayer> BuildRanking(
		const std::vector<Network::PlayerScoreInfo>& scores)
	{
		std::vector<RankedPlayer> ranking;
		ranking.reserve(scores.size());
		for (const auto& score : scores)
		{
			ranking.push_back({ score.playerId, score.score, 0 });
		}

		std::stable_sort(ranking.begin(), ranking.end(),
			[](const RankedPlayer& a, const RankedPlayer& b)
			{
				if (a.score != b.score)
				{
					return a.score > b.score;
				}

				return a.playerId < b.playerId;
			});

		for (size_t i = 0; i < ranking.size(); ++i)
		{
			ranking[i].rank = static_cast<uint8_t>(i + 1);
		}

		return ranking;
	}

	static float RowY(uint8_t rank)
	{
		return 0.34f + 0.095f * static_cast<float>(rank - 1);
	}

	static constexpr float RANK_X = 0.2f;
	static constexpr float PLAYER_ID_X = 0.15f;
	static constexpr float SCORE_X = 0.32f;
	static constexpr float HOLD_PREVIOUS_DURATION = 0.75f;
	static constexpr float SWAP_DURATION = 0.75f;
	static constexpr float REVEAL_OFFSET = 0.25f;
	static constexpr float REVEAL_DURATION = 0.55f;
	static constexpr float RANK_REVEAL_STAGGER = 0.12f;

	std::vector<Entry> m_Entries;
	float m_Elapsed = 0.0f;
	bool m_AnimateFromPrevious = false;
	bool m_ScoresAdded = false;
	float m_RevealDuration = 0.55f;
	float m_SwapElapsed = 0.0f;
	bool m_SwapStarted = false;
};
