//=============================================================================
//
// リザルトの状態処理 [ResultState.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "ResultState.h"
#include <Manager.h>
#include "TimeSystem.h"
#include <Input.h>
#include "InputManager.h"


//=============================================================================
// 待機状態の開始処理
//=============================================================================
void CResultWaitState::OnStart(CResult* /*pResult*/)
{
	m_fTime = 3.0f;

}
//=============================================================================
// 待機状態の更新処理
//=============================================================================
void CResultWaitState::OnUpdate(CResult* /*pResult*/)
{
	m_fTime -= CManager::Instance()->GetTimeSystem()->GetDeltaTime();

	CInputKeyboard* pKeyboard = CManager::Instance()->GetInput()->GetKeyboard();
	CInputJoypad* pJoypad = CManager::Instance()->GetInput()->GetJoypad();

	if (m_fTime > 0.0f)
	{
		return;
	}

	m_fTime = 0.0f;

	//// スタート状態へ移行
	//m_pMachine->ChangeState<CTutorialStartState>();
}
