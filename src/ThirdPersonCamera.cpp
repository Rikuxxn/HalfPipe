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
#include "Manager.h"
#include "Input.h"
#include "InputManager.h"
#include "SceneManager.h"
#include "Scene.h"
#include "Player.h"
#include "TransformComponent.h"
#include "CollisionGroup.h"
#include "AutoMoveComponent.h"
#include "AimComponent.h"
#include "TimeSystem.h"
#include <algorithm>
#include <cmath>


// 名前空間の使用
using namespace MathConst;
using namespace MathUtil;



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

	if (!autoMove->IsJump())
	{
		m_JumpCameraTime = 0.0f;
		m_JumpCameraDirection = moveDirection;

		// 停止中も同じ距離を保ち、プレイヤーへ寄り続けない。
		transform.posV += (followPosition - transform.posV) * followBlend;
		transform.posR = playerPos;
		transform.posR.y += 50.0f;
	}
	else
	{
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

		if (m_JumpCameraTime <= 1.5f)
		{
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
			// 着地中はプレイヤーを追従しながら、進行方向の少し下を見下ろす。
			D3DXVECTOR3 landingFollowPosition = playerPos - moveDirection * (m_fDistance + 50.0f) + rightDirection * 25.0f;
			landingFollowPosition.y = playerPos.y + 120.0f;
			transform.posV += (landingFollowPosition - transform.posV) * followBlend;

			D3DXVECTOR3 landingLookTarget = playerPos + moveDirection * 80.0f;
			landingLookTarget.y = playerPos.y - 100.0f;
			transform.posR += (landingLookTarget - transform.posR) * followBlend;
		}
	}

	UpdateCameraRotation(transform);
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
void CThirdPersonCamera::AdjustCameraPosition(CameraTransform& transform, const D3DXVECTOR3& playerPos)
{
	// プレイヤーの頭位置を注視点とする
	D3DXVECTOR3 playerEye = playerPos;
	playerEye.y += PLAYER_EYE; // プレイヤーの頭の高さ
	transform.posR = playerEye;

	// カメラの理想位置
	D3DXVECTOR3 offsetFromPlayer;
	offsetFromPlayer.x = sinf(transform.rotation.y) * cosf(transform.rotation.x) * m_fDistance;
	offsetFromPlayer.y = sinf(transform.rotation.x) * m_fDistance + OFFSET_PLAYER_DISTANCE;
	offsetFromPlayer.z = cosf(transform.rotation.y) * cosf(transform.rotation.x) * m_fDistance;

	D3DXVECTOR3 idealCamPos = playerEye + offsetFromPlayer;

	// Bullet Physics でレイキャスト
	btVector3 from(playerEye.x, playerEye.y, playerEye.z);
	btVector3 to(idealCamPos.x, idealCamPos.y, idealCamPos.z);

	btCollisionWorld::ClosestRayResultCallback rayCallback(from, to);

	// カメラRay自身のCollisionGroup
	rayCallback.m_collisionFilterGroup = COLLISION_GROUP_CAMERA;

	// カメラRayはStageだけを見る
	rayCallback.m_collisionFilterMask = COLLISION_GROUP_STAGE;

	// 物理世界の取得
	CManager::Instance()->GetPhysicsWorld()->rayTest(from, to, rayCallback);

	// 衝突判定
	if (rayCallback.hasHit())
	{
		// 衝突点
		btVector3 hitPoint =
			rayCallback.m_hitPointWorld;

		// プレイヤーからカメラ方向
		btVector3 rayDir =
			(to - from).normalized();

		// 壁にめり込まないよう少し手前に配置
		hitPoint -= rayDir * HIT_POINT;

		transform.posV =
			D3DXVECTOR3(
				hitPoint.x(),
				hitPoint.y(),
				hitPoint.z());
	}
	else
	{// 衝突なし
		// 理想位置そのまま
		transform.posV = idealCamPos;
	}

	// 注視点はプレイヤーの頭
	transform.posR = playerEye;
}
