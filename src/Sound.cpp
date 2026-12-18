//=============================================================================
//
// サウンド処理 [Sound.cpp]
// Author : RIKU TANEKAWA
//
//=============================================================================

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "Sound.h"
#include "Manager.h"
#include "algorithm"
#include "MathConstants.h"
#include <string>
#include <Json.hpp>
#include <comdef.h>
#include "TimeSystem.h"
#include "Camera.h"
#include <thread>

// OGG用stbライブラリ
#undef STB_VORBIS_HEADER_ONLY

#pragma warning(push)
#pragma warning(disable : 4244) // データが失われる可能性の警告
#pragma warning(disable : 4245) // signed/unsigned の不一致の警告
#pragma warning(disable : 4456) // 以前のローカル宣言を隠蔽する警告
#pragma warning(disable : 4457) // 関数パラメーターを隠蔽する警告
#pragma warning(disable : 4701) // 初期化されていない可能性のあるローカル変数を使用する警告

#include "stb_vorbis.c"

#pragma warning(pop)

using namespace MathConst;

namespace SoundParam
{
	constexpr const char* INFO_FILE = "data/sound_info.json";

	constexpr float	MASTER_VOLUME	= 6.0f;		// マスターボリューム (0.0f～1.0f)
	constexpr float	BGM_VOLUME		= 1.0f;		// BGMの基本音量 (0.0f～1.0f)
	constexpr float	SE_VOLUME		= 1.0f;		// SEの基本音量 (0.0f～1.0f)

	constexpr float MIN_BACK_VOLUME			= 0.3f;		// 後ろの聞こえる最低値
	constexpr float CURVE_DISTANCE_SCALER	= 150.0f;	// カーブ範囲
}

//=============================================================================
// コンストラクタ
//=============================================================================
CSound::CSound() : 
	m_pXAudio2			(nullptr),
	m_pMasteringVoice	(nullptr),
	m_categoryVolumes	({ 1.0f, 1.0f }) // カテゴリごとのボリューム（初期値は1.0f）
{
	// 値のクリア
	m_Listener = {};					// リスナーの位置
}
//=============================================================================
// デストラクタ
//=============================================================================
CSound::~CSound()
{
	// なし
}
//=============================================================================
// 初期化処理
//=============================================================================
HRESULT CSound::Init(HWND hWnd)
{
	m_hWnd = hWnd;
	if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED)))
	{
		MessageBox(m_hWnd, "Comの作成に失敗！", "警告！", MB_ICONWARNING);
		CoUninitialize();
		return E_FAIL;
	}

	// オーディオデバイス変更の通知を受け取る設定
	HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IMMDeviceEnumerator), (void**)&m_pDeviceEnumerator);
	if (SUCCEEDED(hr))
	{
		m_deviceClient.m_sound = this;
		m_pDeviceEnumerator->RegisterEndpointNotificationCallback(&m_deviceClient);
	}

	// Audioの生成
	SetupAudio();

	// サウンドデータの読み込み
	LoadSound();

	// 音量の初期設定
	SetDefaultVolume();

	// インスタンスをセットアップ
	SetupInstance();

	return S_OK;
}
//=============================================================================
// 終了処理
//=============================================================================
void CSound::Uninit(void)
{
	// 全てのSoundInstanceを停止・破棄
	RemoveInstance();

	// Audioを破棄
	RemoveAudio();

	// サウンドデータを開放
	UnloadSound();

	// 通知の解除とインターフェースの解放
	if (m_pDeviceEnumerator)
	{
		m_pDeviceEnumerator->UnregisterEndpointNotificationCallback(&m_deviceClient);
		m_pDeviceEnumerator->Release();
		m_pDeviceEnumerator = nullptr;
	}

	// COMライブラリの終了処理
	CoUninitialize();
}

//=============================================================================
// 更新処理
//=============================================================================
void CSound::Update()
{
	// デバイスロストの検知
	if (m_deviceLost.exchange(false))
	{
		// OS側のデバイス切り替え完了を待つため、約1秒分（60フレーム想定）待機させる
		m_lostTime = 1.0f;
	}

	// 再構築
	if (m_lostTime > 0)
	{
		m_lostTime -= CManager::Instance()->GetTimeSystem()->GetDeltaTime();
		if (m_lostTime <= 0.0f)
		{
			std::array<IXAudio2SourceVoice*, MAX_SOUND_INSTANCE> oldVoices{};
			for (size_t i = 0; i < m_Instances.size(); ++i)
			{
				oldVoices[i] = m_Instances[i].pSourceVoice;
				m_Instances[i].pSourceVoice = nullptr;
				m_Instances[i].active = false;
			}
			AbandonOldAudio(m_pXAudio2, m_pMasteringVoice, m_pSubmixVoice, oldVoices, &m_engineCallback);
			m_pXAudio2 = nullptr;
			m_pMasteringVoice = nullptr;
			m_pSubmixVoice = nullptr;

			// 再構築
			if (SUCCEEDED(SetupAudio()))
			{
				SetupInstance();
				SetMasterVolume(m_masterVolume);
			}
			else
			{
				// さらに待機
				m_lostTime = 0.5f;
			}
		}
		return;
	}

	// 再生が終了したSoundInstanceを削除
	for (auto it = m_Instances.begin(); it != m_Instances.end(); ++it)
	{
		if (!it->active) continue;

		// 3D再生中ならパンニングを再計算
		if (it->is3D)
		{
			ApplyPanning(*it);
		}
	}
}

//=============================================================================
// 再生インスタンスのセットアップ
//=============================================================================
void CSound::SetupInstance(void)
{
	// 全SourceVoiceの出力先をサブミックスボイスに固定
	XAUDIO2_SEND_DESCRIPTOR sendDesc = { 0, m_pSubmixVoice };
	XAUDIO2_VOICE_SENDS sendList = { 1, &sendDesc };

	for (auto& inst : m_Instances)
	{
		// 既存のSourceVoiceがあれば破棄
		if (inst.pSourceVoice)
		{
			inst.pSourceVoice->Stop();
			inst.pSourceVoice->DestroyVoice();
			inst.pSourceVoice = nullptr;
		}

		// SourceVoiceの生成
		inst.callback.instance = &inst;
		HRESULT hr = m_pXAudio2->CreateSourceVoice(
			&inst.pSourceVoice,
			&m_SoundData[0].wfx.Format, // 最初のサウンドのフォーマットを使用(各サウンドのフォーマットを統一)
			0,
			XAUDIO2_MAX_FREQ_RATIO,
			&inst.callback,
			&sendList);

		assert(SUCCEEDED(hr));
		assert(inst.pSourceVoice);
		(void)(hr);

		inst.active = false;
	}

	// デフォルト出力行列を取得
	if (!m_Instances.empty() && m_Instances[0].pSourceVoice)
	{
		m_Instances[0].pSourceVoice->GetOutputMatrix(
			m_pSubmixVoice, m_inputChannels, OUTPUT_CHANNELS, m_defaultMatrix);
	}
}
//=============================================================================
// 再生インスタンスの完全破棄
//=============================================================================
void CSound::RemoveInstance(void)
{
	for (auto& inst : m_Instances)
	{
		if (inst.pSourceVoice)
		{
			inst.pSourceVoice->Stop();
			inst.pSourceVoice->DestroyVoice();
			inst.pSourceVoice = nullptr;
		}
		inst.active = false;
	}
}

//=============================================================================
// SourceVoice再生 共通処理
//=============================================================================
HRESULT CSound::StartVoice(SOUND_LABEL label, SoundInstance& inst, uint64_t& gen, float volume, float ratio)
{
	// ソースがない
	if (!inst.pSourceVoice)
	{
		return E_FAIL;
	}

	HRESULT hr{};

	// 既存のバッファを停止してクリア
	hr = inst.pSourceVoice->Stop();
	if (FAILED(hr)) return hr;
	hr = inst.pSourceVoice->FlushSourceBuffers();
	if (FAILED(hr)) return hr;

	XAUDIO2_BUFFER buffer = {};
	buffer.AudioBytes = m_SoundData[(int)label].audioBytes;
	buffer.pAudioData = m_SoundData[(int)label].pAudioData;

	// 世代を更新して埋め込む
	uint64_t newgGen = inst.generation.fetch_add(1) + 1;
	buffer.pContext = reinterpret_cast<void*>(static_cast<uintptr_t>(newgGen));
	gen = newgGen;

	const int loop = m_aSoundInfo[(int)label].loopCount;

	if (loop == -1 || loop == XAUDIO2_LOOP_INFINITE)
	{// ループ時
		buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
	}
	else
	{// ループじゃない時
		buffer.LoopCount = loop;
		buffer.Flags = XAUDIO2_END_OF_STREAM;
	}

	// 失敗時
	hr = inst.pSourceVoice->SubmitSourceBuffer(&buffer);
	if (FAILED(hr)) return hr;

	// 音量設定（カテゴリ・ラベル・インスタンスの音量を掛け合わせる）
	auto category = m_aSoundInfo[(int)label].category;
	float categoryVolume = m_categoryVolumes[int(category)];
	float labelVolume = m_aSoundInfo[int(label)].baseVolume;
	float finalVolume = categoryVolume * labelVolume * volume;
	hr = inst.pSourceVoice->SetVolume(std::clamp(finalVolume, 0.0f, 1.0f));
	if (FAILED(hr)) return hr;

	// ピッチ設定
	hr = inst.pSourceVoice->SetFrequencyRatio(std::clamp(ratio, XAUDIO2_MIN_FREQ_RATIO, XAUDIO2_MAX_FREQ_RATIO));
	if (FAILED(hr)) return hr;

	// 再生開始
	return inst.pSourceVoice->Start();
}

//=============================================================================
// 2Dセグメント再生(再生中なら停止)
//=============================================================================
CSound::Handle CSound::Play(SOUND_LABEL label, float volume, float ratio)
{
	// デバイスロスト中は音を鳴らさない
	if (!IsSafe()) return Handle::Invalid();

	if (label < SOUND_LABEL(0) || label >= SOUND_LABEL::MAX)
	{
		return Handle::Invalid();
	}

	// 同じラベルが重なりすぎないようにする (古いものを止める)
	if (GetPlayingCount(label) >= MAX_SIMULTANEOUS_PLAY)
	{
		// labelで一番古いものを止める
		for (auto it = m_Instances.begin(); it != m_Instances.end(); ++it)
		{
			if (it->active && it->label == label && it->pSourceVoice != nullptr)
			{
				it->pSourceVoice->Stop();
				it->pSourceVoice->FlushSourceBuffers();
				it->active = false;
				break;
			}
		}
	}

	// 配列から空いているインスタンスを探す
	int id{ -1 };
	for (size_t i = 0; i < m_Instances.size(); i++)
	{
		if (!m_Instances[i].active)
		{
			id = int(i);
			break;
		}
	}
	if (id == -1)
	{
		assert(false);
		return Handle::Invalid(); // 空きがない場合はInvalidを返す
	}
	
	auto& inst = m_Instances[id];
	inst.label = label;

	// アクティブにする
	inst.active = true;

	// 3Dオーディオデータを初期化する
	ResetInstance3D(inst);

	// Voiceの生成と再生
	uint64_t gen;
	if (FAILED(StartVoice(label, inst, gen, volume, ratio)))
	{
		inst.active = false;
		assert(false);
		return Handle::Invalid();
	} 

	return Handle{ id,gen };
}
//=============================================================================
// 3Dセグメント再生(再生中なら停止)
//=============================================================================
CSound::Handle CSound::Play3D(SOUND_LABEL label, D3DXVECTOR3 soundPos, float minDistance, float maxDistance, float volume, float ratio)
{
	// デバイスロスト中は音を鳴らさない
	if (!IsSafe()) return Handle::Invalid();

	if (label < SOUND_LABEL(0) || label >= SOUND_LABEL::MAX)
	{
		return Handle::Invalid();
	}

	// 同じラベルが重なりすぎないようにする (古いものを止める)
	if (GetPlayingCount(label) >= MAX_SIMULTANEOUS_PLAY)
	{
		// labelで一番古いものを止める
		for (auto it = m_Instances.begin(); it != m_Instances.end(); ++it)
		{
			if (it->active && it->label == label && it->pSourceVoice != nullptr)
			{
				it->pSourceVoice->Stop();
				it->pSourceVoice->FlushSourceBuffers();
				it->active = false;
				break;
			}
		}
	}

	// 配列から空いているインスタンスを探す
	int id{ -1 };
	for (size_t i = 0; i < m_Instances.size(); i++)
	{
		if (!m_Instances[i].active)
		{
			id = int(i);
			break;
		}
	}
	if (id == -1)
	{
		assert(false);
		return Handle::Invalid(); // 空きがない場合は-1を返す
	}

	auto& inst = m_Instances[id];
	inst.label = label;
	inst.is3D = true;

	// エミッター設定
	inst.emitter.Position = { soundPos.x, soundPos.y, soundPos.z };
	inst.emitter.Velocity = { 0.0f, 0.0f, 0.0f };
	inst.emitter.ChannelCount = 1;
	inst.emitter.CurveDistanceScaler = SoundParam::CURVE_DISTANCE_SCALER;

	// 距離範囲を保存
	inst.minDistance = minDistance;
	inst.maxDistance = maxDistance;

	// アクティブにする
	inst.active = true;

	// Voiceの生成と再生
	uint64_t gen;
	if (FAILED(StartVoice(label, inst, gen, volume, ratio)))
	{
		inst.active = false;
		assert(false);
		return Handle::Invalid();
	}

	// 3Dパンニング行列を計算
	ApplyPanning(inst);

	return Handle{ id,gen };
}

//=============================================================================
// そのインスタンスIDの音が再生されているか
//=============================================================================
bool CSound::IsPlaying(const Handle& handle)
{
	// インスタンスIDが範囲外の場合はfalseを返す
	if (handle.index < 0 || handle.index >= static_cast<int>(m_Instances.size()))
	{
		return false;
	}

	// 世代が変わっている場合は再生されていない
	if (handle.generation != m_Instances[handle.index].generation)
	{
		return false;
	}

	// バッファがキューにあれば再生中
	return m_Instances[handle.index].active;
}
//=============================================================================
// その音が再生されている数を取得 sato
//=============================================================================
int CSound::GetPlayingCount(SOUND_LABEL label)
{
	int count = 0;
	for (auto& inst : m_Instances)
	{
		// ラベルが一致し、かつ再生中のインスタンスをカウント
		if (inst.label == label && inst.pSourceVoice&& inst.active)
		{
			++count;
		}
	}
	return count;
}

//=============================================================================
// 全体の音量変更
//=============================================================================
void CSound::SetMasterVolume(float volume)
{
	// 0.0f～1.0fの範囲にクランプ
	m_masterVolume = std::clamp(volume, 0.0f, 100.0f);
	if (IsSafe() && m_pMasteringVoice)
	{
		m_pMasteringVoice->SetVolume(m_masterVolume);
	}
}

//=============================================================================
// カテゴリ・ラベル・インスタンスごとの音量変更
//=============================================================================
void CSound::SetCategoryVolume(SoundCategory category, float volume)
{
	m_categoryVolumes[int(category)] = std::clamp(volume, 0.0f, 1.0f);
}
void CSound::SetLabelVolume(SOUND_LABEL label, float volume)
{
	m_aSoundInfo[int(label)].baseVolume = std::clamp(volume, 0.0f, 1.0f);
}
bool CSound::SetInstanceVolume(const Handle& handle, float volume)
{
	// インスタンスIDが範囲外または再生していない
	if (handle.index < 0 || handle.index >= static_cast<int>(m_Instances.size()) ||
		handle.generation != m_Instances[handle.index].generation || !m_Instances[handle.index].active)
	{
		return false;
	}

	// 音量を0.0f～1.0fの範囲にクランプして適用
	if (IsSafe() && m_Instances[handle.index].pSourceVoice)
	{
		m_Instances[handle.index].pSourceVoice->SetVolume(std::clamp(volume, 0.0f, 1.0f));
		return true;
	}

	return false;
}

//=============================================================================
// ピッチ変更
//=============================================================================
bool CSound::SetFrequencyRatio(const Handle& handle, float ratio)
{
	// インスタンスIDが範囲外または再生していない
	if (handle.index < 0 || handle.index >= static_cast<int>(m_Instances.size()) ||
		handle.generation != m_Instances[handle.index].generation || !m_Instances[handle.index].active)
	{
		return false;
	}

	// ピッチをクランプして適用
	if (IsSafe() && m_Instances[handle.index].pSourceVoice)
	{
		m_Instances[handle.index].pSourceVoice->SetFrequencyRatio(std::clamp(ratio, XAUDIO2_MIN_FREQ_RATIO, XAUDIO2_MAX_FREQ_RATIO));
		return true;
	}

	return false;
}

//=============================================================================
// 一時停止
//=============================================================================
void CSound::PauseAll(void)
{
	if (!IsSafe()) return;
	for (auto& inst : m_Instances)
	{
		if (inst.pSourceVoice)
		{
			inst.pSourceVoice->Stop(0); // フラグ0で一時停止
		}
	}
}
//=============================================================================
// 再開
//=============================================================================
void CSound::ResumeAll(void)
{
	if (!IsSafe()) return;
	for (auto& inst : m_Instances)
	{
		if (inst.pSourceVoice)
		{
			inst.pSourceVoice->Start(0); // フラグ0で再開
		}
	}
}
//=============================================================================
// 一時停止
//=============================================================================
bool CSound::Pause(const Handle& handle)
{
	// インスタンスIDが範囲外または再生していない
	if (handle.index < 0 || handle.index >= static_cast<int>(m_Instances.size()) ||
		handle.generation != m_Instances[handle.index].generation || !m_Instances[handle.index].active)
	{
		return false;
	}

	if (IsSafe() && m_Instances[handle.index].pSourceVoice)
	{
		m_Instances[handle.index].pSourceVoice->Stop(0); // フラグ0で一時停止
		return true;
	}

	return false;
}
//=============================================================================
// 再開
//=============================================================================
bool CSound::Resume(const Handle& handle)
{
	// インスタンスIDが範囲外または再生していない
	if (handle.index < 0 || handle.index >= static_cast<int>(m_Instances.size()) ||
		handle.generation != m_Instances[handle.index].generation || !m_Instances[handle.index].active)
	{
		return false;
	}

	if (IsSafe() && m_Instances[handle.index].pSourceVoice)
	{
		m_Instances[handle.index].pSourceVoice->Start(0); // フラグ0で再開
		return true;
	}

	return false;
}
//=============================================================================
// 一時停止
//=============================================================================
void CSound::Pause(SOUND_LABEL label)
{
	if (!IsSafe()) return;
	for (auto it = m_Instances.begin(); it != m_Instances.end(); )
	{
		if (it->label == label)
		{
			if (it->pSourceVoice)
			{
				it->pSourceVoice->Stop(0); // フラグ0で一時停止
			}
		}
		++it;
	}
}
//=============================================================================
// 再開
//=============================================================================
void CSound::Resume(SOUND_LABEL label)
{
	if (!IsSafe()) return;
	for (auto it = m_Instances.begin(); it != m_Instances.end(); )
	{
		if (it->label == label)
		{
			if (it->pSourceVoice)
			{
				it->pSourceVoice->Start(0); // フラグ0で再開
			}
		}
		++it;
	}
}

//=============================================================================
// セグメント停止(インデックス指定)
//=============================================================================
void CSound::Stop(const Handle& handle)
{
	// インスタンスIDが範囲外または再生していない
	if (handle.index < 0 || handle.index >= static_cast<int>(m_Instances.size()) ||
		handle.generation != m_Instances[handle.index].generation || !m_Instances[handle.index].active)
	{
		return;
	}

	// インスタンスを停止
	if (IsSafe() && m_Instances[handle.index].pSourceVoice)
	{
		m_Instances[handle.index].pSourceVoice->Stop();
		m_Instances[handle.index].pSourceVoice->FlushSourceBuffers();
		m_Instances[handle.index].active = false;
	}
}
//=============================================================================
// セグメント停止(ラベル指定)
//=============================================================================
void CSound::StopByLabel(SOUND_LABEL label)
{
	if (!IsSafe()) return;
	for (auto it = m_Instances.begin(); it != m_Instances.end(); ++it)
	{
		if (it->label == label)
		{
			if (it->pSourceVoice)
			{
				it->pSourceVoice->Stop(0);
				it->pSourceVoice->FlushSourceBuffers();
				it->active = false;
			}
		}
	}
}
//=============================================================================
// セグメント停止(全て)
//=============================================================================
void CSound::Stop(void)
{
	if (!IsSafe()) return;
	for (auto& inst : m_Instances)
	{
		if (!inst.pSourceVoice) continue;

		inst.pSourceVoice->Stop(0);
		inst.pSourceVoice->FlushSourceBuffers();
		inst.active = false;
	}
}
//=============================================================================
// カスタムパンニング
//=============================================================================
void CSound::CalculateCustomPanning(SoundInstance& inst, FLOAT32* matrix)
{
	// プレイヤーの向き（前方向ベクトル）
	D3DXVECTOR3 front = m_Listener.OrientFront;
	D3DXVECTOR3 up = m_Listener.OrientTop;

	// 正規化x
	D3DXVec3Normalize(&front, &front);

	// 上方向ベクトル（通常は (0, 1, 0)）
	D3DXVec3Normalize(&up, &up);

	// 右方向ベクトル = front × up（外積で求める）
	D3DXVECTOR3 right;
	D3DXVec3Cross(&right, &up, &front);
	D3DXVec3Normalize(&right, &right);

	// リスナー → 音源のベクトル
	D3DXVECTOR3 toEmitter =
	{
		inst.emitter.Position.x - m_Listener.Position.x,
		inst.emitter.Position.y - m_Listener.Position.y,
		inst.emitter.Position.z - m_Listener.Position.z
	};

	// 距離を計算
	float distance = D3DXVec3Length(&toEmitter);

	// 距離減衰
	const float range = inst.maxDistance - inst.minDistance;

	float volumeScale = 1.0f - ((distance - inst.minDistance) / range);

	volumeScale = std::clamp(volumeScale, 0.0f, 1.0f);

	// 距離が極端に近い場合は正規化しない
	if (distance < 0.001f)
	{
		toEmitter = front; // 正面
	}
	else
	{
		// 方向ベクトルを正規化
		D3DXVec3Normalize(&toEmitter, &toEmitter);
	}

	// 左右・前後パンニング因子
	float panLR = D3DXVec3Dot(&right, &toEmitter);	// -1 (左) ～ 1 (右)
	float panFB = D3DXVec3Dot(&front, &toEmitter);	// -1 (後) ～ 1 (前)

	// 方向補正
	float lrWeight = panLR * HALF;					// -0.5 ～ +0.5
	float fbWeight = panFB * HALF + HALF;			// 0（背後）～1（正面）

	// 背後でも最低限音が残るように補正
	const float minVolume = SoundParam::MIN_BACK_VOLUME;

	fbWeight = fbWeight * (1.0f - minVolume) + minVolume;

	float backWeight = 1.0f - fbWeight;

	// 音量設定
	float frontLeft = (HALF - lrWeight) * fbWeight * volumeScale;
	float frontRight = (HALF + lrWeight) * fbWeight * volumeScale;
	float rearLeft = (HALF - lrWeight) * backWeight * volumeScale;
	float rearRight = (HALF + lrWeight) * backWeight * volumeScale;

	// 音量マトリックスにセット（4ch: FL, FR, RL, RR）
	FLOAT32 speakerGains[OUTPUT_CHANNELS] = { frontLeft, frontRight, rearLeft, rearRight };
	for (int s = 0; s < m_inputChannels; ++s)
	{
		for (int d = 0; d < OUTPUT_CHANNELS; ++d)
		{
			matrix[s * OUTPUT_CHANNELS + d] = speakerGains[d];
		}
	}
}
//=============================================================================
// リスナー(カメラ)の更新処理
//=============================================================================
void CSound::UpdateListener(D3DXVECTOR3 pos)
{
	// カメラの取得
	CCamera* pCamera = CManager::Instance()->GetCamera();

	// カメラの向きベクトルを計算
	D3DXVECTOR3 forward = pCamera->GetForward();

	// 正規化して代入
	D3DXVec3Normalize(&forward, &forward);

	m_Listener.OrientFront = forward;
	m_Listener.OrientTop = { 0.0f, 1.0f, 0.0f };
	m_Listener.Position = pos;// リスナー
}
//=============================================================================
// 音源の位置更新処理
//=============================================================================
bool CSound::UpdateSoundPosition(const Handle& handle, D3DXVECTOR3 pos)
{
	// インスタンスIDが範囲外または再生していないまたは3Dではない
	if (handle.index < 0 || handle.index >= static_cast<int>(m_Instances.size()) ||
		handle.generation != m_Instances[handle.index].generation || !m_Instances[handle.index].active || !m_Instances[handle.index].is3D)
	{
		return false;
	}

	// 音源の現在位置を適用
	m_Instances[handle.index].emitter.Position = pos;

	return true;
}
//=============================================================================
// チャンクのチェック
//=============================================================================
HRESULT CSound::CheckChunk(HANDLE hFile, DWORD format, DWORD* pChunkSize, DWORD* pChunkDataPosition)
{
	HRESULT hr = S_OK;
	DWORD dwRead;
	DWORD dwChunkType;
	DWORD dwChunkDataSize;
	DWORD dwRIFFDataSize = 0;
	DWORD dwFileType;
	DWORD dwBytesRead = 0;
	DWORD dwOffset = 0;

	if (SetFilePointer(hFile, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
	{// ファイルポインタを先頭に移動
		return HRESULT_FROM_WIN32(GetLastError());
	}

	while (hr == S_OK)
	{
		if (ReadFile(hFile, &dwChunkType, sizeof(DWORD), &dwRead, NULL) == 0)
		{// チャンクの読み込み
			hr = HRESULT_FROM_WIN32(GetLastError());
		}

		if (ReadFile(hFile, &dwChunkDataSize, sizeof(DWORD), &dwRead, NULL) == 0)
		{// チャンクデータの読み込み
			hr = HRESULT_FROM_WIN32(GetLastError());
		}

		switch (dwChunkType)
		{
		case 'FFIR':
			dwRIFFDataSize = dwChunkDataSize;
			dwChunkDataSize = 4;
			if (ReadFile(hFile, &dwFileType, sizeof(DWORD), &dwRead, NULL) == 0)
			{// ファイルタイプの読み込み
				hr = HRESULT_FROM_WIN32(GetLastError());
			}
			break;

		default:
			if (SetFilePointer(hFile, dwChunkDataSize, NULL, FILE_CURRENT) == INVALID_SET_FILE_POINTER)
			{// ファイルポインタをチャンクデータ分移動
				return HRESULT_FROM_WIN32(GetLastError());
			}
		}

		dwOffset += sizeof(DWORD) * 2;
		if (dwChunkType == format)
		{
			*pChunkSize = dwChunkDataSize;
			*pChunkDataPosition = dwOffset;

			return S_OK;
		}

		dwOffset += dwChunkDataSize;
		if (dwBytesRead >= dwRIFFDataSize)
		{
			return S_FALSE;
		}
	}

	return S_OK;
}
//=============================================================================
// チャンクデータの読み込み
//=============================================================================
HRESULT CSound::ReadChunkData(HANDLE hFile, void* pBuffer, DWORD dwBuffersize, DWORD dwBufferoffset)
{
	DWORD dwRead;

	if (SetFilePointer(hFile, dwBufferoffset, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
	{// ファイルポインタを指定位置まで移動
		return HRESULT_FROM_WIN32(GetLastError());
	}

	if (ReadFile(hFile, pBuffer, dwBuffersize, &dwRead, NULL) == 0)
	{// データの読み込み
		return HRESULT_FROM_WIN32(GetLastError());
	}

	return S_OK;
}
//=============================================================================
// WAVEの読み込み
//=============================================================================
HRESULT CSound::LoadWave(SOUND_LABEL label)
{
	if (label < SOUND_LABEL(0) || label >= SOUND_LABEL::MAX)
	{
		return E_FAIL;
	}

	HANDLE hFile = CreateFileA(
		m_aSoundInfo[int(label)].filePath.string().c_str(),
		GENERIC_READ, FILE_SHARE_READ,
		NULL, OPEN_EXISTING,
		0, NULL);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		return E_FAIL;
	}

	DWORD dwChunkSize;
	DWORD dwChunkPosition;

	// "RIFF" チャンクチェック
	if (FAILED(CheckChunk(hFile, 'FFIR', &dwChunkSize, &dwChunkPosition)))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	// "fmt " チャンク
	if (FAILED(CheckChunk(hFile, ' tmf', &dwChunkSize, &dwChunkPosition)))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	WAVEFORMATEXTENSIBLE wfx = {};
	if (FAILED(ReadChunkData(hFile, &wfx, dwChunkSize, dwChunkPosition)))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	// "data" チャンク
	if (FAILED(CheckChunk(hFile, 'atad', &dwChunkSize, &dwChunkPosition)))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	BYTE* pDataBuffer = new BYTE[dwChunkSize];
	if (FAILED(ReadChunkData(hFile, pDataBuffer, dwChunkSize, dwChunkPosition)))
	{
		delete[] pDataBuffer;
		CloseHandle(hFile);
		return E_FAIL;
	}

	// SoundDataに保持
	SoundData data{};
	data.pAudioData = pDataBuffer; // 読み込んだPCMデータのバッファ
	data.audioBytes = dwChunkSize; // データのバイト数
	data.wfx = wfx;				   // フォーマット情報
	m_SoundData.at(int(label)) = data;

	CloseHandle(hFile);
	return S_OK;
}
//=============================================================================
// OGGの読み込み
//=============================================================================
HRESULT CSound::LoadOgg(SOUND_LABEL label)
{
	if (label < SOUND_LABEL(0) || label >= SOUND_LABEL::MAX)
	{
		return E_FAIL;
	}

	// 読み込んたデータを受け取
	int channels, sampleRate;
	short* decodedData;

	// Oggを生データに展開 (Wavが生データ)
	int len = stb_vorbis_decode_filename(m_aSoundInfo[int(label)].filePath.string().c_str(), &channels, &sampleRate, &decodedData);
	if (len <= 0) return E_FAIL;

	// データサイズの計算 (サンプル数 × チャンネル数 × 16bit(2バイト))
	DWORD audioBytes = len * channels * sizeof(short);

	// 生データをwavと同じBYTE列にする
	BYTE* pDataBuffer = new BYTE[audioBytes];
	memcpy(pDataBuffer, decodedData, audioBytes);

	// stb_vorbis_decode_filenameは内部でmallocしているのでfree
	free(decodedData);

	// WAVEFORMATEXTENSIBLE作成
	WAVEFORMATEXTENSIBLE wfx = {};
	wfx.Format.wFormatTag = WAVE_FORMAT_PCM;            // PCM生データ
	wfx.Format.nChannels = WORD(channels);              // チャンネル数 (1 or 2)
	wfx.Format.nSamplesPerSec = WORD(sampleRate);       // サンプリングレート (例: 44100)
	wfx.Format.wBitsPerSample = 16;                     // 16ビット音声
	wfx.Format.nBlockAlign = (wfx.Format.nChannels * wfx.Format.wBitsPerSample) / 8;
	wfx.Format.nAvgBytesPerSec = wfx.Format.nSamplesPerSec * wfx.Format.nBlockAlign;
	wfx.Format.cbSize = 0;

	// SoundDataに保持
	SoundData data{};
	data.pAudioData = pDataBuffer; // 読み込んだPCMデータのバッファ
	data.audioBytes = audioBytes;  // データのバイト数
	data.wfx = wfx;				   // フォーマット情報
	m_SoundData.at(int(label)) = data;

	return S_OK;
}

//=============================================================================
// 外部ファイルのデータでSOUNDINFOを上書きする関数
//=============================================================================
void CSound::LoadFileInfo(std::filesystem::path path)
{
	// ファイルを開く
	std::ifstream file(path);
	if (!file.is_open())
	{
		auto debugstr = "次のファイルが存在しません\n" + path.string();
		MessageBoxA(
			nullptr,
			debugstr.c_str(),
			"Error",
			MB_OK | MB_ICONWARNING);
		OutputDebugStringA(debugstr.c_str());
		throw std::runtime_error(debugstr);
	}

	// Jsonにする
	nlohmann::json json;
	file >> json;

	// ファイルを閉じる
	file.close();

	// エラーチェック↓

	// サウンドデータが足りない!!
	if (json.size() < size_t(SOUND_LABEL::MAX))
	{
#ifdef _DEBUG
		auto debugstr = std::format("[Error] サウンドデータが少なすぎます！要素を追加するかSound.hのSOUND_LABELを整理してください！\nJsonファイル:{} 現在のLABEL数:{} 現在のJsonの要素数: {}", path.string(), size_t(SOUND_LABEL::MAX), json.size());
#else
		auto debugstr = std::format("[Error] サウンドデータが少なすぎます！要素を追加してください！\nJsonファイル:{} 音楽の数:{} 現在のJsonの要素数: {}", path.string(), size_t(SOUND_LABEL::MAX), json.size());
#endif // _DEBUG
		MessageBoxA(
			nullptr,
			debugstr.c_str(),
			"Error",
			MB_OK | MB_ICONWARNING);
		OutputDebugStringA(debugstr.c_str());
		throw std::runtime_error(debugstr);
	}
	// サウンドデータが多い
	if (json.size() > size_t(SOUND_LABEL::MAX))
	{
#ifdef _DEBUG
		auto debugstr = std::format("[Warning] サウンドデータが多過ぎます！超過分は処理されません！ 必要な場合は対応するSound.hのLABELを追加してください！\nJsonファイル:{} 現在のLABEL数:{} 現在のJsonの要素数:{}", path.string(), size_t(SOUND_LABEL::MAX), json.size());
#else
		auto debugstr = std::format("[Warning] サウンドデータが多過ぎます！超過分は処理されません！\nJsonファイル:{} 音楽の数:{} 現在のJsonの要素数: {}", path.string(), size_t(SOUND_LABEL::MAX), json.size());
#endif // _DEBUG
		MessageBoxA(
			nullptr,
			debugstr.c_str(),
			"Warning",
			MB_OK | MB_ICONWARNING);
		OutputDebugStringA(debugstr.c_str());
	}

	// エラーチェック↑

	// 読み込む
	m_aSoundInfo.resize(std::min(size_t(SOUND_LABEL::MAX), json.size()));
	for (size_t cnt = 0; cnt < m_aSoundInfo.size(); ++cnt)
	{
		auto info = json[cnt];

		auto base = m_aSoundInfo[cnt];

		m_aSoundInfo[cnt].filePath = std::string(info["filePath"]);
		m_aSoundInfo[cnt].loopCount = info["loopCount"];
		m_aSoundInfo[cnt].category = info["category"] == "BGM" ? SoundCategory::BGM : SoundCategory::SE;
		m_aSoundInfo[cnt].baseVolume = info["baseVolume"];
	}

	// サウンドデータの要素数を合わせる
	m_SoundData.resize(m_aSoundInfo.size());
}

//=============================================================================
// 3Dデータを初期化する関数
//=============================================================================
void CSound::ResetInstance3D(SoundInstance& inst)
{
	inst.emitter = {};
	inst.minDistance = 0.0f;
	inst.maxDistance = 0.0f;
	inst.is3D = false;

	if (inst.pSourceVoice)
	{
		inst.pSourceVoice->SetOutputMatrix(m_pSubmixVoice, m_inputChannels, OUTPUT_CHANNELS, m_defaultMatrix);
	}
}

//=============================================================================
// パンニング計算とSetOutputMatrixの共通処理
//=============================================================================
void CSound::ApplyPanning(SoundInstance& inst)
{
	if (!inst.pSourceVoice) return;

	FLOAT32 matrix[MAX_INPUT_CHANNELS * OUTPUT_CHANNELS] = {};
	CalculateCustomPanning(inst, matrix);
	inst.pSourceVoice->SetOutputMatrix(m_pSubmixVoice, m_inputChannels, OUTPUT_CHANNELS, matrix);
}

// 初期化
HRESULT CSound::SetupAudio(void)
{
	HRESULT hr;
	hr = XAudio2Create(&m_pXAudio2, 0);
	if (FAILED(hr))
	{
		MessageBox(m_hWnd, "XAudio2オブジェクトの作成に失敗！", "警告！", MB_ICONWARNING);
		return hr;
	}
	m_engineCallback.m_sound = this;
	m_pXAudio2->RegisterForCallbacks(&m_engineCallback);

	XAUDIO2_DEVICE_DETAILS deviceDetails;
	hr = m_pXAudio2->GetDeviceDetails(0, &deviceDetails);
	if (FAILED(hr))
	{
		MessageBox(m_hWnd, "デバイス情報の取得に失敗！", "警告！", MB_ICONWARNING);
		m_pXAudio2->Release();
		m_pXAudio2 = nullptr;
		return hr;
	}

	UINT32 channels = deviceDetails.OutputFormat.Format.nChannels;
	UINT32 sampleRate = deviceDetails.OutputFormat.Format.nSamplesPerSec;

	hr = m_pXAudio2->CreateMasteringVoice(&m_pMasteringVoice, channels, sampleRate);
	if (FAILED(hr))
	{
		MessageBox(m_hWnd, "マスターボイスの生成に失敗！", "警告！", MB_ICONWARNING);
		m_pXAudio2->Release();
		m_pXAudio2 = nullptr;
		return hr;
	}

	// 3D用の仮想サブミックスボイス
	hr = m_pXAudio2->CreateSubmixVoice(&m_pSubmixVoice, OUTPUT_CHANNELS, sampleRate, 0, 0, nullptr, nullptr);
	if (FAILED(hr))
	{
		MessageBox(m_hWnd, "サブミックスボイスの生成に失敗！", "警告！", MB_ICONWARNING);
		m_pMasteringVoice->DestroyVoice();
		m_pMasteringVoice = nullptr;
		m_pXAudio2->Release();
		m_pXAudio2 = nullptr;
		return hr;
	}

	X3DAudioInitialize(deviceDetails.OutputFormat.dwChannelMask, X3DAUDIO_SPEED_OF_SOUND, m_X3DInstance);

	return S_OK;
}
HRESULT CSound::LoadSound(void)
{
	HRESULT hr;

	m_Listener.Position = { 0.0f, 0.0f, 0.0f };
	m_Listener.OrientFront = { 0.0f, 0.0f, 1.0f };
	m_Listener.OrientTop = { 0.0f, 1.0f, 0.0f };
	m_Listener.Velocity = { 0.0f, 0.0f, 0.0f };

	// サウンド情報を外部ファイルから読み取る
	LoadFileInfo(SoundParam::INFO_FILE);

	for (int nCnt = 0; nCnt < int(SOUND_LABEL::MAX); ++nCnt)
	{
		std::string filename = m_aSoundInfo[nCnt].filePath.string();

		if (filename.find(".ogg") != std::string::npos)
		{
			hr = LoadOgg(SOUND_LABEL(nCnt));
		}
		else
		{
			hr = LoadWave(SOUND_LABEL(nCnt));
		}

		if (FAILED(hr))
		{
			char msg[128];
			sprintf_s(msg, "サウンドの読み込みに失敗: %s", m_aSoundInfo[nCnt].filePath.string().c_str());
			MessageBox(m_hWnd, msg, "Error", MB_OK);
			Uninit();
			return hr;
		}
	}

	// 全音源のチャンネル数を取得(全音源で統一されている前提) 
	m_inputChannels = m_SoundData[0].wfx.Format.nChannels;
//#ifdef _DEBUG
//	for (const auto& data : m_SoundData)
//	{
//		assert(data.wfx.Format.nChannels == m_inputChannels && "全ての音源のnChannelsは統一してください");
//
//		assert(data.wfx.Format.nSamplesPerSec ==
//			m_SoundData[0].wfx.Format.nSamplesPerSec && "全ての音源のnSamplesPerSecは統一してください");
//
//		assert(data.wfx.Format.wBitsPerSample ==
//			m_SoundData[0].wfx.Format.wBitsPerSample && "全ての音源のwBitsPerSampleは統一してください");
//	}
//#endif
	return S_OK;
}
void CSound::SetDefaultVolume(void)
{
	// マスターボリュームの初期設定
	SetMasterVolume(SoundParam::MASTER_VOLUME);

	// カテゴリーごとの初期ボリューム設定
	SetCategoryVolume(SoundCategory::BGM, SoundParam::BGM_VOLUME); // BGM
	SetCategoryVolume(SoundCategory::SE, SoundParam::SE_VOLUME);   // SE
}
void CSound::RemoveAudio(void)
{
	// サブミックスボイスの破棄
	if (m_pSubmixVoice)
	{
		m_pSubmixVoice->DestroyVoice();
		m_pSubmixVoice = nullptr;
	}

	// マスターボイスの破棄
	if (m_pMasteringVoice)
	{
		m_pMasteringVoice->DestroyVoice();
		m_pMasteringVoice = nullptr;
	}

	// XAudio2オブジェクトの開放
	if (m_pXAudio2)
	{
		m_pXAudio2->UnregisterForCallbacks(&m_engineCallback);
		m_pXAudio2->Release();
		m_pXAudio2 = nullptr;
	}
}
void CSound::UnloadSound(void)
{
	// 各サウンドのオーディオデータ解放
	for (int nCnt = 0; nCnt < int(SOUND_LABEL::MAX); ++nCnt)
	{
		if (m_SoundData[nCnt].pAudioData)
		{
			delete[] m_SoundData[nCnt].pAudioData;
			m_SoundData[nCnt].pAudioData = nullptr;
		}
	}
}

//=============================================================================
// デバイスロスト(Bluetoothの接続切れなど)
//=============================================================================
void EngineCallback::OnCriticalError(HRESULT hr)
{
#ifdef _DEBUG
	std::string str = std::format("HRESULT = 0x{:08X}\n", static_cast<unsigned int>(hr));
	OutputDebugStringA(str.c_str());
	_com_error err(hr);
	OutputDebugStringA(err.ErrorMessage());
#else
	(void)hr;
#endif // _DEBUG

	if (m_sound)
		m_sound->DeviceLost();
}

void CSound::AbandonOldAudio(IXAudio2* pOldXAudio2, IXAudio2MasteringVoice* pOldMasteringVoice,
	IXAudio2SubmixVoice* pOldSubmixVoice, std::array<IXAudio2SourceVoice*, MAX_SOUND_INSTANCE> oldVoices,
	EngineCallback* pEngineCallback)
{
	std::thread([=]()
		{
			for (auto* v : oldVoices)
			{
				if (v)
				{
					v->Stop();
					v->DestroyVoice();
				}
			}
			if (pOldSubmixVoice)    pOldSubmixVoice->DestroyVoice();
			if (pOldMasteringVoice) pOldMasteringVoice->DestroyVoice();
			if (pOldXAudio2)
			{
				pOldXAudio2->UnregisterForCallbacks(pEngineCallback);
				pOldXAudio2->Release();
			}
		}).detach();
}