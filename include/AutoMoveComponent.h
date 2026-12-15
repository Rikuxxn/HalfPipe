//=============================================================================
//
// 自動移動コンポーネント処理 [AutoMoveComponent.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _AUTO_MOVE_COMPONENT_H_// このマクロ定義がされていなかったら
#define _AUTO_MOVE_COMPONENT_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Component.h"
#include "json.hpp"
#include "JumpTiming.h"
#include "Manager.h"
#include "Sound.h"


//*****************************************************************************
// 型定義
//*****************************************************************************
using json = nlohmann::json;


//=============================================================================
// 移動ポイントの種類
//=============================================================================
enum class MovePointType
{
    Normal,         // 通常ポイント
    JumpStart,      // タイミング判定を開始する地点
    JumpBranch,     // タイミング結果に応じて分岐する地点
    JumpExtraLarge, // 特大ジャンプポイント
    JumpLarge,      // 大ジャンプポイント
    JumpMedium,     // 中ジャンプポイント
    JumpSmall       // 小ジャンプポイント
};

// タイミングの列挙型
enum class Timing
{
    TIMING_PERFECT = 0, // 完璧
    TIMING_GREAT,       // 良い
    TIMING_GOOD,        // まぁまぁ
    TIMING_MAX
};


//=============================================================================
// 移動ポイント
//=============================================================================
struct MovePoint
{
    D3DXVECTOR3 Position = INIT_VEC3;
    MovePointType Type = MovePointType::Normal;
};

//*****************************************************************************
// 自動移動コンポーネントクラス
//*****************************************************************************
class CAutoMoveComponent : public CComponent
{
public:
    enum class JumpTrickType
    {
        CrailGrab = 0,
        TailGrab,
        Tweak,
        Melancholy,
        Indy,
        IndyPork,
        Mute,
        Max
    };

    CAutoMoveComponent();
    ~CAutoMoveComponent();

    // リセット処理
    void ResetAutoMove(void);

    // 自動移動ポイントエディター描画
    void DrawMovePointEditor(void);

    // 更新
    void Update(void) override;

    // 通常の自動移動
    void UpdateAutoMove(float deltaTime);

    // ジャンプ更新
    void UpdateJump(float deltaTime);

    // 自動移動開始
    void StartAutoMove(int restartpoint = 1)
    {
        // 滑走SEの再生
        CManager::Instance()->GetSound()->Play(CSound::SOUND_LABEL::SNOWBOARD);

        m_IsAutoMove = true;
        m_CurrentMovePoint = restartpoint;
    }

    // 自動移動停止
    void StopAutoMove(void)
    {
        // 滑走SEの停止
        CManager::Instance()->GetSound()->StopByLabel(CSound::SOUND_LABEL::SNOWBOARD);

        m_IsAutoMove = false;
    }

    // ポイント追加
    void AddMovePoint(
        const D3DXVECTOR3& position,
        MovePointType type = MovePointType::Normal);

    // ポイントデバッグモデル生成
    void CreateMovePointObject(const D3DXVECTOR3& pos, MovePointType type);

    // ポイント削除
    void ClearMovePoints(void);

    // 現在のポイントの取得
    int GetCurrentMovePoint(void) { return m_CurrentMovePoint; }

    // 自動移動中か
    bool IsAutoMove(void) const
    {
        return m_IsAutoMove;
    }

    // ジャンプ中か
    bool IsJump(void) const
    {
        return m_Jump;
    }

    // 最後まで到達したか
    bool IsFinish(void) const { return m_IsFinish; }

    // 溜め中か
    bool IsPress(void) const { return m_Press; }

    void SetCanJump(bool flag) { m_canJump = flag; }
    bool CanJump(void) const { return m_canJump; }

    // 進行方向の取得
    D3DXVECTOR3 GetMoveDirection(void) const { return m_MoveDirection; }

    // 次の画面表示で使う、最後に確定した評価。
    CJumpTiming::TIMING GetLastTimingResult(void) const { return m_TimingResult; }

    // 現在のジャンプで選ばれた着地点を取得する。
    bool GetJumpLandingPosition(D3DXVECTOR3& position) const
    {
        if (m_JumpTargetPoint <= m_JumpStartPoint || m_JumpTargetPoint >= m_MovePoints.size())
        {
            return false;
        }

        position = m_MovePoints[m_JumpTargetPoint].Position;
        return true;
    }

    // タイミング結果から移動先の種類を取得
    MovePointType GetJumpTargetType(CJumpTiming::TIMING timing);

    // 長押ししている時間を取得
    float GetPressCount(void) { return m_fPressCount; }
    JumpTrickType GetSelectedJumpTrick(void) const { return m_SelectedTrick; }

    float GetSplineDelta(void) { return DELTA_JUMP; }

    void SaveMovePoint(const char* filename);
    void LoadMovePoint(const char* filename);

private:

    // ポイントの種類に応じてモデルを変更
    void UpdateMovePointModel(size_t index);

    D3DXVECTOR3 Jumppoint(int nCount);

    void JumpTiming(void);

private:

    // 移動ポイント
    std::vector<MovePoint> m_MovePoints;

    std::vector<MovePoint> m_OriginalMovePoints;

    // 自動移動ポイントデバッグ表示用
    std::vector<CGameObject*> m_pPointObj;

    // 進行方向
    D3DXVECTOR3 m_MoveDirection;

    // 現在の移動ポイント
    size_t m_CurrentMovePoint;

    // 現在の移動ポイント
    size_t m_CurrentMovePointMinas;


    // 現在の移動ポイント
    size_t m_CurrentMovePointPlus;


    // 現在の移動ポイント
    size_t m_CurrentMovePointPlusPlus;


    // ジャンプ開始ポイント
    size_t m_JumpStartPoint;

    // ジャンプ先ポイント
    size_t m_JumpTargetPoint;

    // 現在のポイント(エディタ用)
    int m_currentPoint;

    // スプライン補間時間
    float m_CurrentTime;

    // 長押し時間
    float m_fPressCount;
    float m_fPressDuration;

    // ジャンプの最終的な高さ
    float m_fJumpHeight;

    // スプラインの補間スピード
    float m_fDeltaSpeed;

    float m_fBasicSpeed;

    // 自動移動中か
    bool m_IsAutoMove;

    // 移動速度
    float m_AutoMoveSpeed;

    // JumpStartで判定を開始済みか
    bool m_JumpStartHandled;

    // タイミング判定中か
    bool m_IsTimingActive;

    // ジャンプポイントへの分岐待ちか
    bool m_IsWaitingForJumpPoint;

    // タイミング結果が確定しているか
    bool m_HasTimingResult;

    // ジャンプ区間ですでに評価UIを表示したか
    bool m_HasDisplayedTimingRating;

    // 長押し中か
    bool m_Press;

    // 長押しを放すゾーンにいるか
    bool m_ReleaseZone;

    bool m_Jump;

    bool m_canJump;// ジャンプ可能か

    static constexpr float DELTA_JUMP = 0.006f;

    CJumpTiming::TIMING m_Timing;

    // 確定したタイミング結果
    CJumpTiming::TIMING m_TimingResult;
    JumpTrickType m_SelectedTrick;

    // 最後まで到達したか
    bool m_IsFinish;
};

#endif