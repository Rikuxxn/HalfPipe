//=============================================================================
//
// プレイヤーの状態処理 [PlayerState.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "PlayerState.h"
#include "Player.h"
#include "Input.h"
#include "InputManager.h"
#include "Manager.h"
#include "CharacterComponent.h"
#include "RigidBodyComponent.h"
#include "TimeSystem.h"
#include "AutoMoveComponent.h"
#include <AimComponent.h>
#include "TransformComponent.h"
#include "AimTargetComponent.h"
#include "Sound.h"
#include "NetWorkManager.h"


//=============================================================================
// 待機状態の開始処理
//=============================================================================
void CPlayerStandState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// 待機モーション
	character->PlayMotion(0, 10);
}
//=============================================================================
// 待機状態の更新処理
//=============================================================================
void CPlayerStandState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	//// 入力状態を更新
	//pPlayer->UpdateMovementFlags(input.moveDir);

	//// 移動入力されていたら
	//if (pPlayer->IsMoving())
	//{
	//	// 移動状態へ移行
	//	m_pMachine->ChangeState<CPlayerMoveState>();
	//}

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	// 自動移動中だったら
	if (autoMove && autoMove->IsAutoMove())
	{
		// 移動状態へ移行
		m_pMachine->ChangeState<CPlayerMoveState>();
	}
}


//=============================================================================
// 移動状態の開始処理
//=============================================================================
void CPlayerMoveState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// 移動モーション
	character->PlayMotion(1, 20);

	// 滑走SEの停止
	CManager::Instance()->GetSound()->StopByLabel(CSound::SOUND_LABEL::SNOWBOARD);

	// ネットワークの取得
	auto network = CManager::Instance()->GetNetworkManager();

	if (!network->IsGameFinish())
	{
		// 滑走SEの再生
		CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SNOWBOARD);
	}
}
//=============================================================================
// 移動状態の更新処理
//=============================================================================
void CPlayerMoveState::OnUpdate(CPlayer* pPlayer)
{
	// 入力取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// フラグ更新
	pPlayer->UpdateMovementFlags(input.moveDir);

	// リジッドボディコンポーネントの取得
	auto rigid = pPlayer->GetComponent<CRigidBodyComponent>();

	if (!rigid)
	{
		return;
	}

	//// デルタタイム
	//float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	// 自動移動じゃなかったら
	if (!autoMove->IsAutoMove())
	{
		// 待機状態
		m_pMachine->ChangeState<CPlayerStandState>();
	}

	// ジャンプ中は長押し時間とタイミングで選ばれた技へ移行する。
	if (autoMove->IsJump())
	{
		// 滑走SEの停止
		CManager::Instance()->GetSound()->StopByLabel(CSound::SOUND_LABEL::SNOWBOARD);

		switch (autoMove->GetSelectedJumpTrick())
		{
		case CAutoMoveComponent::JumpTrickType::CrailGrab: m_pMachine->ChangeState<CCrailGrabState>(); break;
		case CAutoMoveComponent::JumpTrickType::TailGrab: m_pMachine->ChangeState<CTailGrabState>(); break;
		case CAutoMoveComponent::JumpTrickType::Tweak: m_pMachine->ChangeState<CTweakState>(); break;
		case CAutoMoveComponent::JumpTrickType::Melancholy: m_pMachine->ChangeState<CMelancholyState>(); break;
		case CAutoMoveComponent::JumpTrickType::Indy: m_pMachine->ChangeState<CIndyState>(); break;
		case CAutoMoveComponent::JumpTrickType::IndyPork: m_pMachine->ChangeState<CIndyPorkState>(); break;
		case CAutoMoveComponent::JumpTrickType::Mute: m_pMachine->ChangeState<CMuteState>(); break;
		default: m_pMachine->ChangeState<CCrailGrabState>(); break;
		}
		return;
	}

	// ネットワークの取得
	auto network = CManager::Instance()->GetNetworkManager();

	// Press中なら溜め状態
	if (autoMove->IsPress() && (!network->IsGameFinish() || !network->IsRoundFinish() || !pPlayer->IsGoal()))
	{
		m_pMachine->ChangeState<CPlayerChargeState>();
		return;
	}

	//
	//// 物理移動の設定
	//rigid->MovePhysics(
	//	input.moveDir, 
	//	CPlayer::SPEED, 
	//	10.0f,     // 加速
	//	15.0f,     // 減速
	//	deltaTime);

	//// 移動していなかったら
	//if (!pPlayer->IsMoving())
	//{
	//	// 待機状態へ移行
	//	m_pMachine->ChangeState<CPlayerStandState>();
	//}
}
//=============================================================================
// 移動状態の終了処理
//=============================================================================
void CPlayerMoveState::OnExit(CPlayer* /*pPlayer*/)
{

}

//=============================================================================
// 溜め状態の開始処理
//=============================================================================
void CPlayerChargeState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// 溜めモーション
	character->PlayMotion(2, 10);

	//// チャージ音の再生
	//CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::CHARGE);
}
//=============================================================================
// 溜め状態の更新処理
//=============================================================================
void CPlayerChargeState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove)
	{
		return;
	}

	// ネットワークの取得
	auto network = CManager::Instance()->GetNetworkManager();

	if (!autoMove->CanJump() && (network->IsGameFinish() || network->IsRoundFinish() || pPlayer->IsGoal()))
	{
		// 移動状態に戻す
		m_pMachine->ChangeState<CPlayerMoveState>();
		return;
	}

	//if (network->IsRoundFinish())
	//{
	//	// 待機状態に戻す
	//	m_pMachine->ChangeState<CPlayerStandState>();
	//	return;
	//}

	// ジャンプ中ならクレイルグラブ状態へ移行
	if (autoMove->IsJump())
	{
		// 滑走SEの停止
		CManager::Instance()->GetSound()->StopByLabel(CSound::SOUND_LABEL::SNOWBOARD);

		m_pMachine->ChangeState<CCrailGrabState>();

		return;
	}

	// Pressが解除されたら移動状態へ移行
	if (!autoMove->IsPress())
	{
		m_pMachine->ChangeState<CPlayerMoveState>();

		return;
	}
}
//=============================================================================
// 溜め状態の終了処理
//=============================================================================
void CPlayerChargeState::OnExit(CPlayer* /*pPlayer*/)
{
	//// チャージ音の停止
	//CManager::Instance()->GetSound()->StopByLabel(CSound::SOUND_LABEL::CHARGE);
}

//=============================================================================
// クレイルグラブ状態の開始処理
//=============================================================================
void CCrailGrabState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// クレイルグラブモーション
	character->PlayMotion(3, 25);

	// 最寄りターゲットへ向く
	pPlayer->FaceNearestAimTarget(pPlayer);
}
//=============================================================================
// クレイルグラブ状態の更新処理
//=============================================================================
void CCrailGrabState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove->IsJump())
	{
		// 移動状態へ移行
		m_pMachine->ChangeState<CPlayerMoveState>();
	}
}

//=============================================================================
// テールグラブ状態の開始処理
//=============================================================================
void CTailGrabState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// テールグラブモーション
	character->PlayMotion(4, 25);
	pPlayer->FaceNearestAimTarget(pPlayer);
}
//=============================================================================
// テールグラブ状態の更新処理
//=============================================================================
void CTailGrabState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove->IsJump())
	{
		// 移動状態へ移行
		m_pMachine->ChangeState<CPlayerMoveState>();
	}
}

//=============================================================================
// トゥイーク状態の開始処理
//=============================================================================
void CTweakState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// トゥイークモーション
	character->PlayMotion(5, 25);
	pPlayer->FaceNearestAimTarget(pPlayer);
}
//=============================================================================
// トゥイーク状態の更新処理
//=============================================================================
void CTweakState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove->IsJump())
	{
		// 移動状態へ移行
		m_pMachine->ChangeState<CPlayerMoveState>();
	}
}

//=============================================================================
// メランコリー状態の開始処理
//=============================================================================
void CMelancholyState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// メランコリーモーション
	character->PlayMotion(6, 25);
	pPlayer->FaceNearestAimTarget(pPlayer);
}
//=============================================================================
// メランコリー状態の更新処理
//=============================================================================
void CMelancholyState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove->IsJump())
	{
		// 移動状態へ移行
		m_pMachine->ChangeState<CPlayerMoveState>();
	}
}

//=============================================================================
// インディー状態の開始処理
//=============================================================================
void CIndyState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// インディーモーション
	character->PlayMotion(7, 25);
	pPlayer->FaceNearestAimTarget(pPlayer);
}
//=============================================================================
// インディー状態の更新処理
//=============================================================================
void CIndyState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove->IsJump())
	{
		// 移動状態へ移行
		m_pMachine->ChangeState<CPlayerMoveState>();
	}
}

//=============================================================================
// インディー・ポーク状態の開始処理
//=============================================================================
void CIndyPorkState::OnStart(CPlayer* pPlayer)
{
	// キャラクターコンポーネントの取得
	auto character = pPlayer->GetComponent<CCharacterComponent>();

	if (!character)
	{
		return;
	}

	// インディー・ポークモーション
	character->PlayMotion(8, 25);
	pPlayer->FaceNearestAimTarget(pPlayer);
}
//=============================================================================
// インディー・ポーク状態の更新処理
//=============================================================================
void CIndyPorkState::OnUpdate(CPlayer* pPlayer)
{
	// 入力を取得
	CPlayer::InputData input = pPlayer->GatherInput();

	// 自動移動コンポーネントの取得
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();

	if (!autoMove->IsJump())
	{
		// 移動状態へ移行
		m_pMachine->ChangeState<CPlayerMoveState>();
	}
}

//=============================================================================
// ミュート状態の開始処理
//=============================================================================
void CMuteState::OnStart(CPlayer* pPlayer)
{
	if (auto character = pPlayer->GetComponent<CCharacterComponent>()) character->PlayMotion(9, 15);
	pPlayer->FaceNearestAimTarget(pPlayer);
}

//=============================================================================
// ミュート状態の更新処理
//=============================================================================
void CMuteState::OnUpdate(CPlayer* pPlayer)
{
	auto autoMove = pPlayer->GetComponent<CAutoMoveComponent>();
	if (autoMove && !autoMove->IsJump()) m_pMachine->ChangeState<CPlayerMoveState>();
}

//=============================================================================
// 拍手状態の開始処理
//=============================================================================
void CClapsState::OnStart(CPlayer* pPlayer)
{
	if (auto character = pPlayer->GetComponent<CCharacterComponent>()) character->PlayMotion(2, 1);
}

//=============================================================================
// 落ち込み状態の開始処理
//=============================================================================
void CLoserState::OnStart(CPlayer* pPlayer)
{
	if (auto character = pPlayer->GetComponent<CCharacterComponent>()) character->PlayMotion(3, 1);
}

//=============================================================================
// 喜び状態の開始処理
//=============================================================================
void CWinState::OnStart(CPlayer* pPlayer)
{
	if (auto character = pPlayer->GetComponent<CCharacterComponent>()) character->PlayMotion(4, 1);
}
