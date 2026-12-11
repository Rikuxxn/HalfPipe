//=============================================================================
//
// モデルパーティクルエミッターコンポーネント処理 [ModelParticleEmitterComponent.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "ModelParticleEmitterComponent.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "Manager.h"
#include "ModelInstancingRenderer.h"
#include "ModelManager.h"
#include "XModelResource.h"
#include "Random.h"
#include "MathConstants.h"

using namespace MathConst;


//=============================================================================
// コンストラクタ
//=============================================================================
CModelParticleEmitterComponent::CModelParticleEmitterComponent()
{
	SetLayer(RenderLayer::Model);
}

//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CModelParticleEmitterComponent::Init(void)
{
	m_Particles.resize(MAX_PARTICLES);

	for (auto& particle : m_Particles)
	{
		particle.Active = false;
	}

	return S_OK;
}

//=============================================================================
// モデル読み込み
//=============================================================================
HRESULT CModelParticleEmitterComponent::LoadModel(const char* path)
{
	if (!path)
	{
		return E_INVALIDARG;
	}

	m_Model = CModelManager::GetInstance().Load(path);

	return m_Model ? S_OK : E_FAIL;
}

//=============================================================================
// 更新
//=============================================================================
void CModelParticleEmitterComponent::Update(void)
{
	if (EmitMode == ParticleEmitMode::Loop && m_IsPlay)
	{
		m_EmitTimer += 1.0f;
		if (m_EmitTimer >= EmitRate)
		{
			Emit(1);
			m_EmitTimer = 0.0f;
		}
	}

	UpdateParticles();
}

//=============================================================================
// 描画
//=============================================================================
void CModelParticleEmitterComponent::Draw(void)
{
	if (!m_Model)
	{
		return;
	}

	auto renderer = CManager::Instance()->GetModelInstancingRenderer();

	if (!renderer)
	{
		return;
	}

	for (const auto& particle : m_Particles)
	{
		if (!particle.Active || particle.Color.a <= 0.0f)
		{
			continue;
		}

		D3DXMATRIX scale;
		D3DXMATRIX rotation;
		D3DXMATRIX translation;
		D3DXMatrixScaling(&scale, particle.Size, particle.Size, particle.Size);
		D3DXMatrixRotationY(&rotation, particle.Rotation);
		D3DXMatrixTranslation(
			&translation,
			particle.Position.x,
			particle.Position.y,
			particle.Position.z);

		renderer->AddInstance(
			m_Model.get(),
			scale * rotation * translation,
			GetLayer(),
			{},
			particle.Color.a);
	}
}

//=============================================================================
// バースト
//=============================================================================
void CModelParticleEmitterComponent::EmitBurst(int count)
{
	if (count <= 0)
	{
		return;
	}

	m_BurstPlaying = true;
	Emit(count);
}

//=============================================================================
// エミット
//=============================================================================
void CModelParticleEmitterComponent::Emit(int count)
{
	if (!m_Model || !m_pOwner)
	{
		return;
	}

	auto transform = m_pOwner->GetComponent<CTransformComponent>();
	if (!transform)
	{
		return;
	}

	for (int i = 0; i < count; ++i)
	{
		PARTICLE& particle = m_Particles[m_NextParticle];
		m_NextParticle = (m_NextParticle + 1) % MAX_PARTICLES;

		particle = PARTICLE();
		particle.Active = true;
		particle.Position = transform->Position + SpawnPosition();
		particle.Size = CRandom::RandF(SizeMin, SizeMax);
		particle.LifeTime = CRandom::RandF(LifeTimeMin, LifeTimeMax);
		particle.Color = Color;

		for (auto& module : m_Modules)
		{
			module->OnSpawn(particle);
		}
	}
}

//=============================================================================
// パーティクル更新
//=============================================================================
void CModelParticleEmitterComponent::UpdateParticles(void)
{
	for (auto& particle : m_Particles)
	{
		if (!particle.Active)
		{
			continue;
		}

		particle.Age += 1.0f;
		if (particle.Age >= particle.LifeTime)
		{
			particle.Active = false;
			continue;
		}

		if (!m_IsPlay && !m_BurstPlaying)
		{
			continue;
		}

		for (auto& module : m_Modules)
		{
			module->Update(particle);
		}
	}

	if (m_BurstPlaying)
	{
		m_BurstPlaying = false;
		for (const auto& particle : m_Particles)
		{
			if (particle.Active)
			{
				m_BurstPlaying = true;
				break;
			}
		}
	}
}

//=============================================================================
// 生成位置
//=============================================================================
D3DXVECTOR3 CModelParticleEmitterComponent::SpawnPosition(void) const
{
	switch (SpawnShape)
	{
	case ParticleSpawnShape::Point:
		return { 0.0f, 0.0f, 0.0f };
	case ParticleSpawnShape::Box:
		return {
			CRandom::RandF(-BoxSize.x * HALF, BoxSize.x * HALF),
			CRandom::RandF(-BoxSize.y * HALF, BoxSize.y * HALF),
			CRandom::RandF(-BoxSize.z * HALF, BoxSize.z * HALF)
		};
	case ParticleSpawnShape::Circle:
	{
		const float angle = CRandom::RandF(0.0f, D3DX_PI * F_DOUBLE);
		const float radius = CRandom::RandF(0.0f, Radius);
		return { cosf(angle) * radius, 0.0f, sinf(angle) * radius };
	}
	case ParticleSpawnShape::Sphere:
	{
		const float theta = CRandom::RandF(0.0f, D3DX_PI * F_DOUBLE);
		const float phi = CRandom::RandF(0.0f, D3DX_PI);
		const float radius = CRandom::RandF(0.0f, Radius);
		return {
			radius * sinf(phi) * cosf(theta),
			radius * cosf(phi),
			radius * sinf(phi) * sinf(theta)
		};
	}
	}

	return { 0.0f, 0.0f, 0.0f };
}
