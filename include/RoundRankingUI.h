#pragma once

#include "Scene.h"
#include "GameObject.h"
#include "UIComponent.h"
#include "SpriteRenderComponent.h"
#include "ScoreRenderComponent.h"
#include "NetWorkProtocol.h"
#include <algorithm>
#include <vector>

class CRoundRankingUI
{
public:
	void Initialize(
		CScene* scene,
		const std::vector<Network::PlayerScoreInfo>& previousScores,
		const std::vector<Network::PlayerScoreInfo>& currentScores,
		bool animateFromPrevious)
	{
		m_Entries.clear();
		m_Elapsed = 0.0f;
		m_AnimateFromPrevious = animateFromPrevious && !previousScores.empty();
		m_TransitionStarted = false;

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
				: ranking.score;

			const float startY = RowY(startRank);
			const float targetY = RowY(ranking.rank);

			auto rankObject = scene->CreateObject<CGameObject>();
			auto rankUI = rankObject->AddComponent<CUIComponent>();
			auto rankSprite = rankObject->AddComponent<CSpriteRenderComponent>();
			rankUI->SetPosition({ RANK_X, startY });
			rankUI->SetScale({ 0.0037f, 0.0009f });
			rankUI->SetUVFrame(static_cast<int>(startRank - 1), 4);
			rankSprite->SetLayer(RenderLayer::UI);
			rankSprite->SetTexture("data/TEXTURE/Rank.png");

			auto playerObject = scene->CreateObject<CGameObject>();
			auto playerUI = playerObject->AddComponent<CUIComponent>();
			auto playerSprite = playerObject->AddComponent<CSpriteRenderComponent>();
			playerUI->SetPosition({ PLAYER_ID_X, startY });
			playerUI->SetScale({ 0.0005f, 0.00065f });
			playerUI->SetUVFrame(static_cast<int>(ranking.playerId), 4);
			playerSprite->SetLayer(RenderLayer::UI);
			playerSprite->SetTexture("data/TEXTURE/Players.png");

			auto scoreObject = scene->CreateObject<CGameObject>();
			scoreObject->SetTag("RoundScore");
			auto scoreUI = scoreObject->AddComponent<CUIComponent>();
			auto scoreRender = scoreObject->AddComponent<CScoreRenderComponent>();
			scoreUI->SetPosition({ SCORE_X, startY });
			scoreUI->SetScale({ 2.0f, 2.0f });
			scoreRender->SetLayer(RenderLayer::UI);
			scoreRender->SetTexture("data/TEXTURE/Num_01.png");
			scoreRender->SetDigitSize(0.015f, 0.03f);
			scoreRender->SetCountSpeed(250.0f);
			scoreRender->SetScore(startScore);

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

	void Update(float deltaTime)
	{
		if (m_Entries.empty())
		{
			return;
		}

		m_Elapsed += deltaTime;
		if (!m_AnimateFromPrevious)
		{
			return;
		}

		if (!m_TransitionStarted && m_Elapsed >= HOLD_PREVIOUS_DURATION)
		{
			m_TransitionStarted = true;
			for (auto& entry : m_Entries)
			{
				if (entry.scoreRender)
				{
					entry.scoreRender->SetScore(entry.currentScore);
				}
			}
		}

		if (!m_TransitionStarted)
		{
			return;
		}

		const float t = std::min(
			(m_Elapsed - HOLD_PREVIOUS_DURATION) / SWAP_DURATION,
			1.0f);
		const float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);

		for (auto& entry : m_Entries)
		{
			const float y = entry.startY + (entry.targetY - entry.startY) * eased;
			if (entry.rankUI) entry.rankUI->SetPosition({ RANK_X, y });
			if (entry.playerUI) entry.playerUI->SetPosition({ PLAYER_ID_X, y });
			if (entry.scoreUI) entry.scoreUI->SetPosition({ SCORE_X, y });
			if (entry.rankUI && t >= 0.5f)
			{
				entry.rankUI->SetUVFrame(static_cast<int>(entry.currentRank - 1), 4);
			}
		}
	}

private:
	struct RankedPlayer
	{
		uint8_t playerId = 255;
		int score = 0;
		uint8_t rank = 0;
	};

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
				if (a.score != b.score) return a.score > b.score;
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

	std::vector<Entry> m_Entries;
	float m_Elapsed = 0.0f;
	bool m_AnimateFromPrevious = false;
	bool m_TransitionStarted = false;
};
