//=============================================================================
//
// ムービーカメラ処理[MovieCamera.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "MovieCamera.h"
#include "EditCamera.h"
#include "Manager.h"
#include "TimeSystem.h"
#include "MathUtility.h"
#include "Easing.h"
#include "json.hpp"
#include "FileDialogUtils.h"
#include "Scene.h"
#include "GameObject.h"
#include "TransformComponent.h"
#include "XModelRenderComponent.h"
#include "RenderComponent.h"
#include "imguimaneger.h"
#include "SceneManager.h"
#include <cmath>

// 名前空間の使用
using namespace MathUtil;

//*****************************************************************************
// 型定義
//*****************************************************************************
using json = nlohmann::json;

//=============================================================================
// コンストラクタ
//=============================================================================
CMovieCamera::CMovieCamera() :
	m_CurrentKey	(0),
	m_CurrentTime	(0.0f),
	m_IsPlaying		(false),
    m_IsEnd         (false)
{
    m_pEditorController = std::make_unique<CEditCamera>();

}

//=============================================================================
// 更新処理
//=============================================================================
void CMovieCamera::Update(CameraTransform& transform)
{
    // 再生していない時は飛ばす
    if (!m_IsPlaying)
    {
        if (m_IsEnd)
        {
            return;
        }
#ifdef _DEBUG
        // 再生していない間はエディターカメラとして自由に操作できるようにする
        if (m_pEditorController)
        {
            m_pEditorController->Update(transform);
        }
#endif
        return;
    }

    // 空の場合は飛ばす
    if (m_Keys.empty())
    {
        m_IsPlaying = false;
        m_IsEnd = true;
        return;
    }

    // 最後のキーフレーム
    if (m_CurrentKey >= static_cast<int>(m_Keys.size()) - 1)
    {
        const KeyFrame& key = m_Keys.back();

        transform.posV      = key.posV;
        transform.posR      = key.posR;
        transform.rotation  = key.rotation;
        transform.distance = key.distance;

        m_IsPlaying = false;
        m_IsEnd = true;
        return;
    }

    const KeyFrame& current = m_Keys[m_CurrentKey];
    const KeyFrame& next    = m_Keys[m_CurrentKey + 1];

    // 経過時間を取得
    float deltaTime = CManager::Instance()->GetTimeSystem()->GetDeltaTime();

    m_CurrentTime += deltaTime;

    // キーフレームの停止時間
    const float pauseDuration = current.continuous ? 0.0f : (0.5f + current.delay);
    if (m_CurrentTime < pauseDuration)
    {
        transform.posV      = current.posV;
        transform.posR      = current.posR;
        transform.rotation  = current.rotation;
        transform.distance = current.distance;
        return;
    }

    // 停止時間を除いた移動時間
    float time = m_CurrentTime - pauseDuration;
    float t = 1.0f;

    if (current.duration > 0.0f)
    {
        t = time / current.duration;
    }

    t = Clamp(t, 0.0f, 1.0f);

    // キーフレームに設定されたイージングを適用
    float easedT = t;

    if (current.easing)
    {
        easedT = current.easing(t);
    }

    //=========================================================
    // カメラ位置を補間
    //=========================================================

    D3DXVec3Lerp(&transform.posV, &current.posV, &next.posV, easedT);

    //=========================================================
    // 注視点を補間
    //=========================================================

    D3DXVec3Lerp(&transform.posR, &current.posR, &next.posR, easedT);

    //=========================================================
    // カメラ回転を補間
    //=========================================================

    transform.rotation.x = LerpAngle(current.rotation.x, next.rotation.x, easedT);
    transform.rotation.y = LerpAngle(current.rotation.y, next.rotation.y, easedT);
    transform.rotation.z = LerpAngle(current.rotation.z, next.rotation.z, easedT);
    transform.distance = current.distance + (next.distance - current.distance) * easedT;

    //=========================================================
    // 次のキーフレームへ進む
    //=========================================================

    if (time >= current.duration)
    {
        m_CurrentKey++;
        m_CurrentTime = current.continuous ? std::max(0.0f, time - current.duration) : 0.0f;
    }
}

//=============================================================================
// キーフレームの設定
//=============================================================================
void CMovieCamera::SetKeyFrames(const std::vector<KeyFrame>& keys)
{
    m_Keys = keys;

    m_CurrentKey    = 0;
    m_CurrentTime   = 0.0f;
    m_IsPlaying     = false;
    m_IsEnd         = false;
    m_SelectedKey = 0;
    UpdatePointObjects();
}

//=============================================================================
// 終了処理
//=============================================================================
void CMovieCamera::Uninit(void)
{
    ClearPointObjects();
}

void CMovieCamera::Start(void)
{
    if (m_Keys.empty())
    {
        m_IsPlaying = false;
        m_IsEnd = true;
        return;
    }

    m_CurrentKey    = 0;
    m_CurrentTime   = 0.0f;
    m_IsPlaying     = true;
    m_IsEnd         = false;
}

//=============================================================================
// 停止
//=============================================================================
void CMovieCamera::Stop(void)
{
    m_IsPlaying = false;
    m_IsEnd = true;
}

//=============================================================================
// 保存処理
//=============================================================================
bool CMovieCamera::Save(const char* filename)
{
    if (!filename || filename[0] == '\0' || m_Keys.empty())
    {
        return false;
    }

    json data;
    data["version"] = 1;
    data["keyFrames"] = json::array();

    for (const auto& key : m_Keys)
    {
        data["keyFrames"].push_back({
            { "posV", {{"x", key.posV.x}, {"y", key.posV.y}, {"z", key.posV.z}} },
            { "posR", {{"x", key.posR.x}, {"y", key.posR.y}, {"z", key.posR.z}} },
            { "rotation", {{"x", key.rotation.x}, {"y", key.rotation.y}, {"z", key.rotation.z}} },
            { "distance", key.distance },
            { "duration", key.duration },
            { "delay", key.delay },
            { "easing", GetEasingName(key.easing) },
            { "continuous", key.continuous }
        });
    }

    std::ofstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

    file << std::setw(4) << data;
    file.flush();
    return file.good();
}

//=============================================================================
// 読み込み処理
//=============================================================================
bool CMovieCamera::Load(const char* filename)
{
    if (!filename || filename[0] == '\0')
    {
        return false;
    }

    std::ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

    try
    {
        json data;
        file >> data;

        if (!data.contains("keyFrames") || !data["keyFrames"].is_array())
        {
            return false;
        }

        std::vector<KeyFrame> loadedKeys;
        for (const auto& frame : data["keyFrames"])
        {
            KeyFrame key{};
            key.posV = D3DXVECTOR3(
                frame.at("posV").at("x").get<float>(),
                frame.at("posV").at("y").get<float>(),
                frame.at("posV").at("z").get<float>());
            key.posR = D3DXVECTOR3(
                frame.at("posR").at("x").get<float>(),
                frame.at("posR").at("y").get<float>(),
                frame.at("posR").at("z").get<float>());
            key.rotation = D3DXVECTOR3(
                frame.at("rotation").at("x").get<float>(),
                frame.at("rotation").at("y").get<float>(),
                frame.at("rotation").at("z").get<float>());
            key.distance = frame.value("distance", 0.0f);
            key.duration = frame.value("duration", 1.0f);
            key.delay = frame.value("delay", 0.0f);
            key.easing = GetEasingFunction(frame.value("easing", std::string("Linear")));
            key.continuous = frame.value("continuous", false);
            key.duration = std::max(0.0f, key.duration);
            key.delay = std::max(0.0f, key.delay);
            loadedKeys.push_back(key);
        }

        if (loadedKeys.empty())
        {
            return false;
        }

        m_Keys = std::move(loadedKeys);
        m_CurrentKey = 0;
        m_CurrentTime = 0.0f;
        m_SelectedKey = 0;
        m_IsPlaying = false;
        m_IsEnd = false;
        UpdatePointObjects();
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

//=============================================================================
// ポイントオブジェクトのクリア
//=============================================================================
void CMovieCamera::ClearPointObjects(void)
{
#ifdef _DEBUG
    auto scene = CManager::Instance()->GetSceneManager()->GetScene();
    if (scene)
    {
        for (auto object : scene->FindGameObjects("MovieCameraPoint"))
        {
            if (object) object->Destroy();
        }
        for (auto object : scene->FindGameObjects("MovieCameraTarget"))
        {
            if (object) object->Destroy();
        }
    }
#endif
    m_pMarkerScene = nullptr;
    m_MarkersInitialized = false;
}

//=============================================================================
// ポイントオブジェクトの更新
//=============================================================================
void CMovieCamera::UpdatePointObjects(void)
{
#ifdef _DEBUG
    auto scene = CManager::Instance()->GetSceneManager()->GetScene();
    if (!scene)
    {
        return;
    }

    auto cameraPoints = scene->FindGameObjects("MovieCameraPoint");
    auto targetPoints = scene->FindGameObjects("MovieCameraTarget");
    const bool sceneChanged = scene != m_pMarkerScene;
    const bool needsRebuild = sceneChanged || !m_MarkersInitialized ||
        cameraPoints.size() != m_Keys.size() || targetPoints.size() != m_Keys.size();

    if (needsRebuild)
    {
        if (!sceneChanged)
        {
            for (auto object : cameraPoints) if (object) object->Destroy();
            for (auto object : targetPoints) if (object) object->Destroy();
        }

        for (size_t i = 0; i < m_Keys.size(); ++i)
        {
            auto cameraPoint = scene->CreateObject();
            cameraPoint->SetTag("MovieCameraPoint");
            auto cameraTransform = cameraPoint->AddComponent<CTransformComponent>();
            cameraTransform->Position = m_Keys[i].posV;
            D3DXVECTOR3 look = m_Keys[i].posR - m_Keys[i].posV;
            const float horizontal = sqrtf(look.x * look.x + look.z * look.z);
            cameraTransform->Rotation = D3DXVECTOR3(-atan2f(look.y, horizontal), atan2f(-look.x, -look.z), 0.0f);
            auto cameraModel = cameraPoint->AddComponent<CXModelRenderComponent>();
            cameraModel->SetLayer(RenderLayer::Model);
            cameraModel->Load("data/MODELS/camera.x");

            auto targetPoint = scene->CreateObject();
            targetPoint->SetTag("MovieCameraTarget");
            auto targetTransform = targetPoint->AddComponent<CTransformComponent>();
            targetTransform->Position = m_Keys[i].posR;
            auto targetModel = targetPoint->AddComponent<CXModelRenderComponent>();
            targetModel->SetLayer(RenderLayer::Model);
            targetModel->Load("data/MODELS/JumpStartPoint.x");
        }

        m_pMarkerScene = scene;
        m_MarkersInitialized = true;
        return;
    }

    for (size_t i = 0; i < m_Keys.size(); ++i)
    {
        auto cameraTransform = cameraPoints[i]->GetComponent<CTransformComponent>();
        auto targetTransform = targetPoints[i]->GetComponent<CTransformComponent>();
        if (cameraTransform)
        {
            cameraTransform->Position = m_Keys[i].posV;
            D3DXVECTOR3 look = m_Keys[i].posR - m_Keys[i].posV;
            const float horizontal = sqrtf(look.x * look.x + look.z * look.z);
            cameraTransform->Rotation = D3DXVECTOR3(atan2f(look.y, horizontal), atan2f(-look.x, -look.z), 0.0f);
        }
        if (targetTransform) targetTransform->Position = m_Keys[i].posR;
    }

#endif
}

//=============================================================================
// エディターの描画
//=============================================================================
#ifdef _DEBUG
void CMovieCamera::DrawEditor(CameraTransform& transform)
{
    if (!ImGui::TreeNode("Movie Camera Editor"))
    {
        return;
    }

    if (ImGui::Button("Add Keyframe"))
    {
        KeyFrame key{};
        key.posV = transform.posV;
        key.posR = transform.posR;
        key.rotation = transform.rotation;
        key.distance = transform.distance;
        key.duration = 1.0f;
        key.delay = 0.0f;
        key.easing = CEasing::EaseInOutSine;
        m_Keys.push_back(key);
        m_SelectedKey = m_Keys.size() - 1;
        m_EditorMessage = "Keyframe added from current camera";
    }

    ImGui::SameLine();
    if (ImGui::Button(m_IsPlaying ? "Stop" : "Play"))
    {
        if (m_IsPlaying) Stop(); else Start();
    }

    ImGui::SameLine();
    if (ImGui::Button("Save JSON"))
    {
        std::string path = OpenWindowsSaveFileDialog();
        if (!path.empty())
        {
            m_EditorMessage = Save(path.c_str()) ? "Saved camera animation" : "Could not save camera animation";
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Load JSON"))
    {
        std::string path = OpenWindowsOpenFileDialog();
        if (!path.empty())
        {
            m_EditorMessage = Load(path.c_str()) ? "Loaded camera animation" : "Could not load camera animation";
        }
    }

    if (!m_EditorMessage.empty()) ImGui::TextWrapped("%s", m_EditorMessage.c_str());
    ImGui::Separator();

    for (size_t i = 0; i < m_Keys.size(); ++i)
    {
        char label[48];
        sprintf_s(label, "Keyframe %d", static_cast<int>(i));
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Selectable(label, m_SelectedKey == i))
        {
            m_SelectedKey = i;
        }
        ImGui::PopID();
    }

    if (m_SelectedKey < m_Keys.size())
    {
        KeyFrame& key = m_Keys[m_SelectedKey];
        bool changed = false;
        ImGui::Separator();
        ImGui::Text("Camera position");
        changed |= ImGui::DragFloat3("Position", &key.posV.x, 1.0f);
        ImGui::Text("Look at");
        changed |= ImGui::DragFloat3("Target", &key.posR.x, 1.0f);
        changed |= ImGui::DragFloat3("Rotation", &key.rotation.x, 0.01f);
        changed |= ImGui::DragFloat("Distance", &key.distance, 1.0f);
        changed |= ImGui::DragFloat("Duration", &key.duration, 0.05f, 0.0f, 60.0f);
        changed |= ImGui::DragFloat("Extra pause", &key.delay, 0.05f, 0.0f, 60.0f);
        changed |= ImGui::Checkbox("Continue to next key without pause", &key.continuous);

        const char* easingNames[] = {
            "Linear", "EaseInSine", "EaseOutSine", "EaseInOutSine",
            "EaseInQuad", "EaseOutQuad", "EaseInOutQuad",
            "EaseInCubic", "EaseOutCubic", "EaseInOutCubic"
        };
        const std::string easingName = GetEasingName(key.easing);
        int easingIndex = 0;
        for (int i = 0; i < IM_ARRAYSIZE(easingNames); ++i)
        {
            if (easingName == easingNames[i]) easingIndex = i;
        }
        if (ImGui::Combo("Easing", &easingIndex, easingNames, IM_ARRAYSIZE(easingNames)))
        {
            key.easing = GetEasingFunction(easingNames[easingIndex]);
        }

        if (ImGui::Button("Set from current camera"))
        {
            key.posV = transform.posV;
            key.posR = transform.posR;
            key.rotation = transform.rotation;
            key.distance = transform.distance;
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Apply key to camera"))
        {
            transform.posV = key.posV;
            transform.posR = key.posR;
            transform.rotation = key.rotation;
            transform.distance = key.distance;
        }
        ImGui::SameLine();
        if (ImGui::Button("Delete keyframe"))
        {
            m_Keys.erase(m_Keys.begin() + m_SelectedKey);
            if (m_SelectedKey >= m_Keys.size() && !m_Keys.empty()) m_SelectedKey = m_Keys.size() - 1;
            else if (m_Keys.empty()) m_SelectedKey = 0;
            changed = true;
        }
        if (changed) UpdatePointObjects();
    }

    UpdatePointObjects();
    ImGui::TreePop();
}
#endif
std::string CMovieCamera::GetEasingName(const std::function<float(float)>& easing)
{
    if (easing.target<float(*)(float)>() == nullptr)
    {
        return "Linear";
    }

    auto func = *easing.target<float(*)(float)>();

    if (func == CEasing::Linear)
        return "Linear";

    if (func == CEasing::EaseInSine)
        return "EaseInSine";

    if (func == CEasing::EaseOutSine)
        return "EaseOutSine";

    if (func == CEasing::EaseInOutSine)
        return "EaseInOutSine";

    if (func == CEasing::EaseInQuad)
        return "EaseInQuad";

    if (func == CEasing::EaseOutQuad)
        return "EaseOutQuad";

    if (func == CEasing::EaseInOutQuad)
        return "EaseInOutQuad";

    if (func == CEasing::EaseInCubic)
        return "EaseInCubic";

    if (func == CEasing::EaseOutCubic)
        return "EaseOutCubic";

    if (func == CEasing::EaseInOutCubic)
        return "EaseInOutCubic";

    return "Linear";
}

//=============================================================================
// イージングファンクション
//=============================================================================
std::function<float(float)> CMovieCamera::GetEasingFunction(const std::string& name)
{
    if (name == "Linear")
        return CEasing::Linear;

    if (name == "EaseInSine")
        return CEasing::EaseInSine;

    if (name == "EaseOutSine")
        return CEasing::EaseOutSine;

    if (name == "EaseInOutSine")
        return CEasing::EaseInOutSine;

    if (name == "EaseInQuad")
        return CEasing::EaseInQuad;

    if (name == "EaseOutQuad")
        return CEasing::EaseOutQuad;

    if (name == "EaseInOutQuad")
        return CEasing::EaseInOutQuad;

    if (name == "EaseInCubic")
        return CEasing::EaseInCubic;

    if (name == "EaseOutCubic")
        return CEasing::EaseOutCubic;

    if (name == "EaseInOutCubic")
        return CEasing::EaseInOutCubic;

    // 不明の場合
    return CEasing::Linear;
}