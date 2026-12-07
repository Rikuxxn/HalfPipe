//=============================================================================
//
// 数学ユーティリティ処理 [MathUtility.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _MATH_UTILITY_H_// このマクロ定義がされていなかったら
#define _MATH_UTILITY_H_// 2重インクルード防止のマクロ定義

//*****************************************************************************
// 名前空間 MathUtil
//*****************************************************************************
namespace MathUtil
{
    // 定数
    constexpr float PI = 3.14159265359f;

    //=========================================================================
    // 角度変換 
    //=========================================================================   
    float ToRadians(float degree);
    float ToDegrees(float radian);

    //=========================================================================
    // 最小値・最大値
    //=========================================================================
    float Min(float a, float b);
    float Min(int a, int b);
    float Max(float a, float b);
    float Max(int a, int b);

    //=========================================================================   
    // クランプ
    //=========================================================================   
    float Clamp(float value, float min, float max);
    float Clamp(int value, int min, int max);

    //=========================================================================   
    // 線形補間
    //=========================================================================   
    float       Lerp        (float a, float b, float t);
    float       LerpAngle   (float current, float next, float t);
    D3DXVECTOR3 Lerp        (const D3DXVECTOR3& a, const D3DXVECTOR3& b, float t);

    //=========================================================================   
    // 2点間の距離
    //=========================================================================   
    float Distance  (const D3DXVECTOR3& a, const D3DXVECTOR3& b);
    float DistanceSq(const D3DXVECTOR3& a, const D3DXVECTOR3& b);

    //=========================================================================   
    // 正規化
    //=========================================================================   
    D3DXVECTOR3 Normalize(const D3DXVECTOR3& v);
    float       Normalize(float angle);
    float       NormalizeAngleX(float angle);
    float       NormalizeAngleY(float angle);
    float       NormalizeAngleZ(float angle);

    //=========================================================================   
    // 内積・外積
    //=========================================================================   
    float       Dot     (const D3DXVECTOR3& a, const D3DXVECTOR3& b);
    D3DXVECTOR3 Cross   (const D3DXVECTOR3& a, const D3DXVECTOR3& b);

    //=========================================================================   
    // 浮動小数点比較
    //=========================================================================   
    bool NearlyEqual(float a, float b, float epsilon = 0.0001f);

    //=========================================================================   
    // スプライン
    //========================================================================= 
    D3DXVECTOR3 Spline(const D3DXVECTOR3& p0, const D3DXVECTOR3& p1, const D3DXVECTOR3& p2, const D3DXVECTOR3& p3, float t);

}

#endif