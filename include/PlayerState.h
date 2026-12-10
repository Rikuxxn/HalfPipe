//=============================================================================
//
// プレイヤーの状態処理 [PlayerState.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _PLAYERSTATE_H_// このマクロ定義がされていなかったら
#define _PLAYERSTATE_H_//2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "State.h"

//*****************************************************************************
// 前方宣言
//*****************************************************************************
class CPlayer;

//*****************************************************************************
// プレイヤーの待機状態
//*****************************************************************************
class CPlayerStandState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの移動状態
//*****************************************************************************
class CPlayerMoveState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの溜め状態
//*****************************************************************************
class CPlayerChargeState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの技(クレイルグラブ)状態
//*****************************************************************************
class CCrailGrabState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの技(テールグラブ)状態
//*****************************************************************************
class CTailGrabState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの技(トゥイーク)状態
//*****************************************************************************
class CTweakState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの技(メランコリー)状態
//*****************************************************************************
class CMelancholyState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの技(インディー)状態
//*****************************************************************************
class CIndyState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの技(インディー・ポーク)状態
//*****************************************************************************
class CIndyPorkState : public StateBase<CPlayer>
{
public:

	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}

private:

};

//*****************************************************************************
// プレイヤーの技(ミュート)状態
//*****************************************************************************
class CMuteState : public StateBase<CPlayer>
{
public:
	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* pPlayer) override;
	void OnExit(CPlayer* /*pPlayer*/) override {}
};

//*****************************************************************************
// 拍手状態
//*****************************************************************************
class CClapsState : public StateBase<CPlayer>
{
public:
	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* /*pPlayer*/) override {}
	void OnExit(CPlayer* /*pPlayer*/) override {}
};

//*****************************************************************************
// 落ち込み状態
//*****************************************************************************
class CLoserState : public StateBase<CPlayer>
{
public:
	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* /*pPlayer*/) override {}
	void OnExit(CPlayer* /*pPlayer*/) override {}
};

//*****************************************************************************
// 喜び状態
//*****************************************************************************
class CWinState : public StateBase<CPlayer>
{
public:
	void OnStart(CPlayer* pPlayer) override;
	void OnUpdate(CPlayer* /*pPlayer*/) override {}
	void OnExit(CPlayer* /*pPlayer*/) override {}
};

#endif