//=============================================================================
//
// モデルパーティクルエミッターコンポーネント処理 [ModelParticleEmitterComponent.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _MODEL_PARTICLE_EMITTER_COMPONENT_H_
#define _MODEL_PARTICLE_EMITTER_COMPONENT_H_

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "ParticleEmitterComponent.h"

// 前方宣言
class CXModelResource;

//*****************************************************************************
// モデルパーティクルエミッターコンポーネントクラス
//*****************************************************************************
class CModelParticleEmitterComponent : public CRenderComponent
{
public:
	CModelParticleEmitterComponent();
	~CModelParticleEmitterComponent() override = default;

	static constexpr int MAX_PARTICLES = 1000;

	template<class T>
	T* AddModule(void)
	{
		auto module = std::make_unique<T>();
		T* ptr = module.get();
		m_Modules.push_back(std::move(module));
		return ptr;
	}

	template<class T>
	T* GetModule(void)
	{
		for (auto& module : m_Modules)
		{
			if (auto ptr = dynamic_cast<T*>(module.get()))
			{
				return ptr;
			}
		}
		return nullptr;
	}

	HRESULT Init(void) override;
	void Update(void) override;
	void Draw(void) override;

	HRESULT LoadModel(const char* path);
	void SetPlay(bool play) { m_IsPlay = play; }
	void EmitBurst(int count);
	const std::vector<PARTICLE>& GetParticles(void) const { return m_Particles; }

	ParticleEmitMode EmitMode = ParticleEmitMode::Burst;
	ParticleSpawnShape SpawnShape = ParticleSpawnShape::Point;
	float EmitRate = 5.0f;
	float LifeTimeMin = 30.0f;
	float LifeTimeMax = 60.0f;
	float SizeMin = 0.2f;
	float SizeMax = 0.5f;
	D3DXVECTOR3 BoxSize = { 100.0f, 100.0f, 100.0f };
	float Radius = 100.0f;
	D3DXCOLOR Color = { 1.0f, 1.0f, 1.0f, 1.0f };

private:

	// 影を描画するか
	bool IsShadowCaster(void) override
	{
		return false;
	}

	void Emit(int count);
	void UpdateParticles(void);
	D3DXVECTOR3 SpawnPosition(void) const;

	std::shared_ptr<CXModelResource> m_Model;
	std::vector<PARTICLE> m_Particles;
	std::vector<std::unique_ptr<IParticleModule>> m_Modules;
	float m_EmitTimer = 0.0f;
	int m_NextParticle = 0;
	bool m_IsPlay = false;
	bool m_BurstPlaying = false;
};

#endif
