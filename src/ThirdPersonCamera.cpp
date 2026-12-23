//=============================================================================
//
// 三人称カメラ処理 [ThirdPersonCamera.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "ThirdPersonCamera.h"
#include "MathConstants.h"
#include "MathUtility.h"
#include "Easing.h"
#include "Manager.h"
#include "Input.h"
#include "InputManager.h"
#include "SceneManager.h"
#include "Scene.h"
#include "Player.h"
#include "TransformComponent.h"
#include "CollisionGroup.h"
#include "StageObject.h"
#include "AutoMoveComponent.h"
#include "AimComponent.h"
#include "TimeSystem.h"
#include <algorithm>
#include <cmath>


// 名前空間の使用
using namespace MathConst;
using namespace MathUtil;

namespace
{
	// 水平方向を最短の弧に沿って回し、急な切り返しでも一度に回りすぎないようにする。
	float ApproachYaw(float yaw, float target, float blend, float maxStep)
	{
		const float delta = MathUtil::NormalizeAngleY(target - yaw);
		return MathUtil::NormalizeAngleY(yaw + MathUtil::Clamp(delta * blend, -maxStep, maxStep));
	}

	float HorizontalLength(const D3DXVECTOR3& v)
	{
		return sqrtf(v.x * v.x + v.z * v.z);
	}

	// ゲートなどの下を通過するときは、ハーフパイプの面だけを高さ補正に使う。
	struct HalfPipeSweep : btCollisionWorld::ClosestConvexResultCallback
	{
		using btCollisionWorld::ClosestConvexResultCallback::ClosestConvexResultCallback;

		bool needsCollision(btBroadphaseProxy* proxy) const override
		{
			if (!ClosestConvexResultCallback::needsCollision(proxy))
			{
				return false;
			}
			const auto body = static_cast<const btCollisionObject*>(proxy->m_clientObject);
			const auto owner = static_cast<const CGameObject*>(body->getUserPointer());
			const auto stage = dynamic_cast<const CStageObject*>(owner);
			return stage && stage->GetType() == CStageObject::StageObjectType::HalfPipe;
		}
	};

	float HalfPipeLift(btCollisionWorld& world, const btSphereShape& shape, const D3DXVECTOR3& position)
	{
		// 急降下で既に面の下まで移動した場合も、上から調べれば面の手前に戻せる。
		constexpr float probeHeight = 350.0f;
		btTransform top = btTransform::getIdentity();
		btTransform bottom = btTransform::getIdentity();
		top.setOrigin(btVector3(position.x, position.y + probeHeight, position.z));
		bottom.setOrigin(btVector3(position.x, position.y, position.z));
		HalfPipeSweep hit(top.getOrigin(), bottom.getOrigin());
		hit.m_collisionFilterGroup = COLLISION_GROUP_CAMERA;
		hit.m_collisionFilterMask = COLLISION_GROUP_STAGE;
		world.convexSweepTest(&shape, top, bottom, hit);
		return hit.hasHit() ? probeHeight * (1.0f - static_cast<float>(hit.m_closestHitFraction)) + 1.0f : 0.0f;
	}
}

//=============================================================================
// コンストラクタ
//=============================================================================
CThirdPersonCamera::CThirdPersonCamera() :
    m_fDistance (50.0f),
    m_JumpCameraTime (0.0f),
    m_LastMoveDirection (0.0f, 0.0f, 1.0f),
    m_JumpCameraDirection (0.0f, 0.0f, 1.0f)
{

}

//=============================================================================
// 更新処理
//=============================================================================
void CThirdPersonCamera::Update(CameraTransform& transform)
{
	auto scene = CManager::Instance()->GetSceneManager()->GetScene();
	if (!scene)
	{
		return;
	}

	CPlayer* player = nullptr;
	for (auto& object : scene->GetObjects())
	{
		auto candidate = dynamic_cast<CPlayer*>(object.get());
		if (candidate && candidate->IsLocalPlayer())
		{
			player = candidate;
			break;
		}
	}

	if (!player)
	{
		return;
	}

	auto playerTransform = player->GetComponent<CTransformComponent>();
	auto autoMove = player->GetComponent<CAutoMoveComponent>();
	if (!playerTransform || !autoMove)
	{
		return;
	}

	const float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();
	const D3DXVECTOR3 playerPos = playerTransform->Position;
	D3DXVECTOR3 moveDirection = autoMove->GetMoveDirection();
	moveDirection.y = 0.0f;
	if (D3DXVec3LengthSq(&moveDirection) > 0.0001f)
	{
		D3DXVec3Normalize(&moveDirection, &moveDirection);
		m_LastMoveDirection = moveDirection;
	}
	else
	{
		moveDirection = m_LastMoveDirection;
	}

	const float followBlend = 1.0f - expf(-deltaTime * 5.0f);
	D3DXVECTOR3 followPosition = playerPos - moveDirection * (m_fDistance + 30.0f);
	followPosition.y = playerPos.y + 70.0f;

	const bool jumping = autoMove->IsJump();
	const bool wasLanding = IsLandingView();
	// スプライン移動の実速度を使う。急降下の勢いは着地直後の減速で失わないようにする。
	const D3DXVECTOR3 travel = m_HasPlayerPos ? playerPos - m_PreviousPlayerPos : INIT_VEC3;
	m_PreviousPlayerPos = playerPos;
	m_HasPlayerPos = true;
	const float speed = deltaTime > 0.0f ? D3DXVec3Length(&travel) / deltaTime : 0.0f;
	const float boost = Clamp((speed - BOOST_START_SPEED) / (BOOST_FULL_SPEED - BOOST_START_SPEED), 0.0f, 1.0f);
	if (jumping && !wasLanding)
	{
		m_FollowBoost = 0.0f;
	}
	else
	{
		if (!wasLanding && m_LandingReturnRemaining <= 0.0f)
		{
			m_FollowBoost *= expf(-deltaTime * 4.0f);
		}
		m_FollowBoost = (std::max)(m_FollowBoost, boost);
	}

	const float maxTurn = Lerp(MAX_TURN_SPEED, FAST_TURN_SPEED, m_FollowBoost) * deltaTime;
	if (!jumping)
	{
		if (wasLanding)
		{
			// 空中の追従遅れを滑走カメラに持ち越さない。
			m_GroundFollowPosition = followPosition;
			m_HasGroundFollow = true;
			m_LandingReturnRemaining = LANDING_HOLD_TIME + LANDING_RETURN_TIME;
		}
		m_JumpCameraTime = 0.0f;

		float blend = 1.0f;
		float turnBlend = 1.0f;
		if (m_LandingReturnRemaining > 0.0f)
		{
			// 高速時は待機と復帰を短縮し、見下ろしを解くより先に後方へ回り始める。
			const float returnRate = Lerp(1.0f, 2.25f, m_FollowBoost);
			m_LandingReturnRemaining = (std::max)(0.0f, m_LandingReturnRemaining - deltaTime * returnRate);
			const float progress = (std::max)(0.0f, 1.0f - m_LandingReturnRemaining / LANDING_RETURN_TIME);
			blend = CEasing::EaseInOutSine(progress);
			turnBlend = Lerp(blend, CEasing::EaseOutSine((std::min)(1.0f, progress * 2.0f)), m_FollowBoost);
		}

		if (!m_HasGroundFollow)
		{
			m_GroundFollowPosition = transform.posV;
		}
		else if (!wasLanding)
		{
			// 高速時はプレイヤーの移動を先に反映して、コースの外側へ取り残されるのを防ぐ。
			m_GroundFollowPosition += travel * m_FollowBoost;
		}
		const float groundBlend = 1.0f - expf(-deltaTime * Lerp(5.0f, 12.0f, m_FollowBoost));
		m_GroundFollowPosition += (followPosition - m_GroundFollowPosition) * groundBlend;
		const D3DXVECTOR3 groundOffset = m_GroundFollowPosition - playerPos;
		const float horizontal = HorizontalLength(groundOffset);
		const float groundYaw = horizontal > 0.01f
			? atan2f(-groundOffset.x, -groundOffset.z)
			: atan2f(moveDirection.x, moveDirection.z);

		// 進行方向が反転しても、カメラがプレイヤーの真上を横切らないようにする。
		const float groundDistance = (std::max)(horizontal, m_fDistance + 30.0f);
		const float groundHeight = Clamp(groundOffset.y, 70.0f, PLAYER_EYE + groundDistance * 0.65f);
		m_CameraYaw = m_HasGroundFollow
			? ApproachYaw(m_CameraYaw, groundYaw, turnBlend, maxTurn * turnBlend)
			: groundYaw;
		m_HasGroundFollow = true;
		const float distance = Lerp(m_CameraDistance, groundDistance, blend);
		const float height = Lerp(m_CameraHeight, groundHeight, blend);
		SetFollowView(transform, playerPos, distance, height, 1.0f - blend, deltaTime);
	}
	else
	{
		m_HasGroundFollow = false;
		m_LandingReturnRemaining = 0.0f;
		if (m_JumpCameraTime <= 0.0f)
		{
			m_JumpCameraDirection = moveDirection;
		}
		else if (m_JumpCameraTime < 1.5f)
		{
			const float directionBlend = 1.0f - expf(-deltaTime * 8.0f);
			m_JumpCameraDirection += (moveDirection - m_JumpCameraDirection) * directionBlend;
			D3DXVec3Normalize(&m_JumpCameraDirection, &m_JumpCameraDirection);
		}
		moveDirection = m_JumpCameraDirection;
		m_JumpCameraTime += autoMove->GetSplineDelta() * deltaTime * 60.0f;

		D3DXVECTOR3 rightDirection(moveDirection.z, 0.0f, -moveDirection.x);
		D3DXVec3Normalize(&rightDirection, &rightDirection);

		if (!IsLandingView())
		{
			m_ClearanceRatio = 1.0f;
			m_SlopeLift = 0.0f;
			// かごの方向の反対側へカメラを置き、プレイヤーを間に入れる。
			auto aim = player->GetComponent<CAimComponent>();
			D3DXVECTOR3 flightLookTarget = playerPos;
			D3DXVECTOR3 cameraBackDirection = moveDirection;
			if (aim)
			{
				flightLookTarget = aim->GetTargetCenter();
				cameraBackDirection = flightLookTarget - playerPos;
				cameraBackDirection.y = 0.0f;
				if (D3DXVec3LengthSq(&cameraBackDirection) > 0.0001f)
				{
					D3DXVec3Normalize(&cameraBackDirection, &cameraBackDirection);
				}
				else
				{
					cameraBackDirection = moveDirection;
				}
			}

			D3DXVECTOR3 cameraRightDirection(cameraBackDirection.z, 0.0f, -cameraBackDirection.x);
			D3DXVec3Normalize(&cameraRightDirection, &cameraRightDirection);
			D3DXVECTOR3 flightPosition = playerPos - cameraBackDirection * (m_fDistance + 50.0f) + cameraRightDirection * 20.0f;
			flightPosition.y = playerPos.y + 80.0f;
			const float flightFollowBlend = 1.0f - expf(-deltaTime * 120.0f);
			transform.posV += (flightPosition - transform.posV) * flightFollowBlend;

			transform.posR = flightLookTarget;
			transform.posR.y += 130.0f;
		}
		else
		{
			if (!wasLanding)
			{
				// かごを見ていたときの構図を、プレイヤー基準の距離と向きに変換する。
				const D3DXVECTOR3 offset = transform.posV - playerPos;
				m_CameraYaw = atan2f(-offset.x, -offset.z);
				m_CameraDistance = HorizontalLength(offset);
				m_CameraHeight = offset.y;

				const D3DXVECTOR3 view = transform.posR - transform.posV;
				m_LandingYawOffset = NormalizeAngleY(atan2f(view.x, view.z) - m_CameraYaw);
				m_LandingPitchOffset = atan2f(-view.y, HorizontalLength(view))
					- atan2f(m_CameraHeight - PLAYER_EYE, m_CameraDistance);
			}

			// 移動量はそのまま反映し、落下速度に左右されないよう構図だけを補間する。
			const D3DXVECTOR3 back = moveDirection * LANDING_DISTANCE - rightDirection * 25.0f;
			m_CameraYaw = ApproachYaw(m_CameraYaw, atan2f(back.x, back.z), followBlend, maxTurn);
			m_CameraDistance = Lerp(m_CameraDistance, LANDING_DISTANCE, followBlend);
			m_CameraHeight = Lerp(m_CameraHeight, LANDING_HEIGHT, followBlend);
			m_LandingYawOffset = Lerp(m_LandingYawOffset, 0.0f, followBlend);
			m_LandingPitchOffset = Lerp(m_LandingPitchOffset, LANDING_TILT, followBlend);
			SetFollowView(transform, playerPos, m_CameraDistance, m_CameraHeight, 1.0f, deltaTime);
		}
	}

	UpdateCameraRotation(transform);
}

//=============================================================================
// プレイヤーの周りを回り込む間も、画面内でのプレイヤーの位置を安定させる。
//=============================================================================
void CThirdPersonCamera::SetFollowView(CameraTransform& transform, const D3DXVECTOR3& playerPos,
	float distance, float height, float landingWeight, float deltaTime)
{
	D3DXVECTOR3 eye = playerPos + D3DXVECTOR3(0.0f, PLAYER_EYE, 0.0f);
	D3DXVECTOR3 offset(-sinf(m_CameraYaw) * distance, height - PLAYER_EYE, -cosf(m_CameraYaw) * distance);
	const float clearance = AdjustCameraPosition(eye, offset, deltaTime);
	transform.posV = eye + offset * clearance;

	// 斜面でカメラが押し戻されても、視線は高さ補正後の角度を保つ。
	const float yaw = m_CameraYaw + m_LandingYawOffset * landingWeight;
	const float pitch = atan2f(offset.y, distance) + m_LandingPitchOffset * landingWeight;
	const D3DXVECTOR3 view(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch));
	transform.posR = transform.posV + view * D3DXVec3Length(&offset);
}

//=============================================================================
// 向き更新
//=============================================================================
void CThirdPersonCamera::UpdateCameraRotation(CameraTransform& transform)
{
	D3DXVECTOR3 direction = transform.posR - transform.posV;

	// 水平方向の向きを計算
	direction.y = 0.0f;

	if (D3DXVec3LengthSq(&direction) < 0.0001f)
	{
		return;
	}

	// 正規化
	D3DXVec3Normalize(&direction, &direction);

	transform.rotation.y = atan2f(-direction.x, -direction.z);
}

//=============================================================================
// ゲームパッドのカメラ回転処理
//=============================================================================
void CThirdPersonCamera::CameraWithGamepad(CameraTransform& transform, float stickX, float stickY)
{
	const float rotationSpeed = 0.07f; // 回転速度

	 // 水平方向の回転（Y軸）
	transform.rotation.y += stickX * rotationSpeed;

	// 垂直方向の回転（X軸）
	transform.rotation.x -= stickY * rotationSpeed;

	// 垂直方向の回転を制限 (-90度 ～ 90度)
	if (transform.rotation.x > PI_HALF)
	{
		transform.rotation.x = PI_HALF;
	}
	if (transform.rotation.x < -PI_HALF)
	{
		transform.rotation.x = -PI_HALF;
	}

	// 水平方向の回転を正規化 (-π ～ π)
	if (transform.rotation.y > D3DX_PI)
	{
		transform.rotation.y -= D3DX_PI * 2.0f;
	}
	else if (transform.rotation.y < -D3DX_PI)
	{
		transform.rotation.y += D3DX_PI * 2.0f;
	}
}

//=============================================================================
// カメラの位置補正(壁貫通をなくす)処理
//=============================================================================
float CThirdPersonCamera::AdjustCameraPosition(D3DXVECTOR3& eye, D3DXVECTOR3& offset, float deltaTime)
{
	auto world = CManager::Instance()->GetPhysicsWorld();
	if (!world)
	{
		return 1.0f;
	}

	// 判定の始点とカメラの両方が雪面の下に入るケースを防ぐ。
	btSphereShape cameraShape(CAMERA_RADIUS);
	eye.y += HalfPipeLift(*world, cameraShape, eye);
	const float lift = HalfPipeLift(*world, cameraShape, eye + offset);
	const float maxLift = (std::max)(0.0f, HorizontalLength(offset) * 0.8f - offset.y);
	m_SlopeLift = (std::min)(maxLift, (std::max)(lift, m_SlopeLift * expf(-deltaTime * 8.0f)));
	offset.y += m_SlopeLift;

	// 高さだけでは避けられない急斜面や障害物では、カメラの距離を縮める。
	const D3DXVECTOR3 cameraPos = eye + offset;
	btTransform from = btTransform::getIdentity();
	btTransform to = btTransform::getIdentity();
	from.setOrigin(btVector3(eye.x, eye.y, eye.z));
	to.setOrigin(btVector3(cameraPos.x, cameraPos.y, cameraPos.z));

	btCollisionWorld::ClosestConvexResultCallback hit(from.getOrigin(), to.getOrigin());
	hit.m_collisionFilterGroup = COLLISION_GROUP_CAMERA;
	hit.m_collisionFilterMask = COLLISION_GROUP_STAGE;
	world->convexSweepTest(&cameraShape, from, to, hit);

	// 壁にはすぐ反応し、離れたときだけゆっくり距離を戻す。
	const float limit = hit.hasHit() ? static_cast<float>(hit.m_closestHitFraction) : 1.0f;
	m_ClearanceRatio = (std::min)(limit, Lerp(m_ClearanceRatio, 1.0f, 1.0f - expf(-deltaTime * 8.0f)));
	return m_ClearanceRatio;
}
