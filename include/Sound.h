//=============================================================================
//
// サウンド処理 [Sound.h]
// Author : RIKU TANEKAWA
//
//=============================================================================
#ifndef _SOUND_H_// このマクロ定義がされていなかったら
#define _SOUND_H_// 2重インクルード防止のマクロ定義

#include <filesystem>
#include <mmdeviceapi.h> // Core Audio API

#undef ERROR

// Sound用の便利関数
namespace sound
{
	//*****************************************************************************
    // サウンドのスピードからボリュームを計算する関数 スピードがminSpeedの時はminVolume、maxSpeedの時はmaxVolumeを返す
    //*****************************************************************************
	inline constexpr float speedToVolume(float speed, float minSpeed, float maxSpeed, float minVolume = 0.0f, float maxVolume = 1.0f)
	{
		return std::clamp(minVolume + (speed - minSpeed) * (maxVolume - minVolume) / (maxSpeed - minSpeed), 0.0f, 1.0f);
	}
	//*****************************************************************************
	// サウンドのスピードからボリュームを計算する関数(反転) スピードがminSpeedの時はmaxVolume、maxSpeedの時はminVolumeを返す
	//*****************************************************************************
	inline constexpr float speedToVolumeReverse(float speed, float minSpeed, float maxSpeed, float minVolume = 0.0f, float maxVolume = 1.0f)
	{
		return std::clamp((maxVolume - (speed - minSpeed) * (maxVolume - minVolume) / (maxSpeed - minSpeed)), 0.0f, 1.0f);
	}
	//*****************************************************************************
	// サウンドのボリュームからピッチを計算する関数 ボリュームが0.0fの時はminPitch、1.0fの時はmaxPitchを返す
	//*****************************************************************************
	inline constexpr float volumeToPitch(float volume, float minPitch, float maxPitch)
	{
		volume = std::clamp(volume, 0.0f, 1.0f);
		return minPitch + volume * (maxPitch - minPitch);
	}
	//*****************************************************************************
	// サウンドのボリュームからピッチを計算する関数(反転) ボリュームが0.0fの時はmaxPitch、1.0fの時はminPitchを返す
	//*****************************************************************************
	inline constexpr float volumeToPitchReverse(float volume, float minPitch, float maxPitch)
	{
		volume = std::clamp(volume, 0.0f, 1.0f);
		return maxPitch - volume * (maxPitch - minPitch);
	}
}

//*****************************************************************************
// コールバッククラス
//*****************************************************************************
class CSound;
class EngineCallback : public IXAudio2EngineCallback
{
public:
	CSound* m_sound{};

	void OnProcessingPassStart() override {}
	void OnProcessingPassEnd() override {}

	// デバイスロスト(Bluetoothの接続切れなど)
	void OnCriticalError(HRESULT hr) override;
};

//*****************************************************************************
// サウンドクラス
//*****************************************************************************
class CSound
{
public:
	CSound();
	~CSound();

	//*************************************************************************
	// サウンドのカテゴリ
	//*************************************************************************
	enum class SoundCategory : int
	{
		BGM,
		SE,
		Max
	};

	//*************************************************************************
	// サウンド一覧
	//*************************************************************************
	enum class SOUND_LABEL : int
	{
		TITLE,					// タイトルBGM
		TUTORIAL,				// チュートリアルBGM
		MOVIE,					// ムービーBGM
		GAME,					// ゲームBGM
		RESULT,					// リザルトBGM
		SELECT,					// 選択SE
		ENTER,					// 決定SE
		SNOWBOARD,				// 滑っているときのSE
		LANDING,				// 着地SE
		THROW,					// 投擲SE
		GOAL,					// ゴール時SE
		JUMPWIND,				// ジャンプ時の風SE
		JUMP_PERFECT,			// ジャンプタイミングSE
		JUMP_GREAT,				// ジャンプタイミングSE
		JUMP_GOOD,				// ジャンプタイミングSE
		JUMP_BAD,				// ジャンプタイミングSE
		VOICE,					// 点を取った時の歓声SE
		JUMP,					// ジャンプ時SE
		SCORE_GET,				// スコア獲得SE
		SCORE_ADD,				// スコア加算SE
		CHARGE,					// チャージSE
		CHARGE2,				// チャージSE
		CHARGE3,				// チャージSE
		MAX
	};

	// ハンドル
	struct Handle
	{
		int index;
		uint64_t generation;

		static inline constexpr Handle Default()
		{
			return Handle{ 0,0 };
		}
		static inline constexpr Handle Identity()
		{
			return Handle{ -1,0 };
		}
		static inline constexpr Handle Invalid()
		{
			return Handle{ -1,0 };
		}
	};

	HRESULT Init	(HWND hWnd);
	void	Uninit	(void);
	void	Update	(void);

	void PauseAll	(void);
	void ResumeAll	(void);

	// 個別再生/停止関数
	bool Pause	(const Handle& handle);
	bool Resume	(const Handle& handle);

	// ラベル指定の一時停止/再開関数
	void Pause	(SOUND_LABEL label);
	void Resume	(SOUND_LABEL label);

	void Stop		(const Handle& handle);		// インデックス指定での停止(3Dサウンド)
	void StopByLabel(SOUND_LABEL label);		// ラベル指定での停止(2Dサウンド)
	void Stop		(void);
	Handle Play		(SOUND_LABEL label, float volume = 1.0f, float ratio = 1.0f);
	Handle Play3D	(SOUND_LABEL label, D3DXVECTOR3 soundPos, float minDistance = 50.0f, float maxDistance = 600.0f, float volume = 1.0f, float ratio = 1.0f);

	// 再生中かどうかの確認
	int		GetPlayingCount	(SOUND_LABEL label);		// その音が再生されている数を取得
	bool	IsPlaying		(const Handle& handle);		// そのインスタンスIDの音が再生されているか

	// 音量変更関数
	void SetMasterVolume	(float volume);
	void SetCategoryVolume	(SoundCategory category, float volume);
	void SetLabelVolume		(SOUND_LABEL label, float volume);
	bool SetInstanceVolume	(const Handle& handle, float volume);

	bool SetFrequencyRatio(const Handle& handle, float ratio); // ピッチ変更関数

	void UpdateListener		(D3DXVECTOR3 pos);
	bool UpdateSoundPosition(const Handle& handle, D3DXVECTOR3 pos);

	void DeviceLost(void) { m_deviceLost = true; }

private:
	static constexpr int MAX_SOUND_INSTANCE		= 32;	// 最大サウンド再生インスタンス数
	static constexpr int MAX_SIMULTANEOUS_PLAY	= 8;	// 最大同時再生数(同じラベルの音が重なりすぎないようにするための制限)
	static constexpr int OUTPUT_CHANNELS		= 4;    // 仮想スピーカー配置(FL,FR,RL,RR)
	static constexpr int MAX_INPUT_CHANNELS		= 2;    // 音源は最大ステレオまで想定

	//*****************************************************************************
	// コールバッククラス
	//*****************************************************************************
	struct SoundInstance;
	class VoiceCallback : public IXAudio2VoiceCallback
	{
	public:
		CSound::SoundInstance* instance{};

		void OnVoiceProcessingPassStart	(UINT32) override {}
		void OnVoiceProcessingPassEnd	(void) override {}
		void OnStreamEnd				(void) override {}
		void OnBufferStart				(void*) override {}
		void OnLoopEnd					(void*) override {}
		void OnVoiceError				(void*, HRESULT) override {}

		// 再生終了
		void OnBufferEnd(void* pBufferContext) override
		{
			if (!instance)
			{
				return;
			}

			// 世代check
			auto notifiedGen = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(pBufferContext));
			if (notifiedGen == instance->generation.load())
			{
				instance->active = false;
			}
		}
	};

	//*****************************************************************************
	// オーディオデバイス変更監視用クラス
	//*****************************************************************************
	class DeviceNotificationClient : public IMMNotificationClient
	{
	public:
		CSound* m_sound{};
		ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
		ULONG STDMETHODCALLTYPE Release() override { return 1; }
		HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, VOID** ppv) override
		{
			if (__uuidof(IUnknown) == riid || __uuidof(IMMNotificationClient) == riid)
			{
				*ppv = static_cast<IMMNotificationClient*>(this);
				return S_OK;
			}
			*ppv = nullptr;
			return E_NOINTERFACE;
		}
		// 既定のデバイスが変わったときにOSから裏側のスレッドで呼ばれる
		HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR) override
		{
			// 再生用(eRender)の既定デバイスが変わった場合
			if (flow == eRender && role == eConsole && m_sound)
			{
				m_sound->DeviceLost(); // 再構築フラグを立てる
			}
			return S_OK;
		}
		// 今回は使わない
		HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { return S_OK; }
		HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { return S_OK; }
		HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override { return S_OK; }
		HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override { return S_OK; }
	};
	DeviceNotificationClient m_deviceClient;            // 検知クライアントの実体
	IMMDeviceEnumerator* m_pDeviceEnumerator = nullptr; // デバイス管理インターフェース

	//*************************************************************************
	// サウンドデータ構造体
	//*************************************************************************
	struct SoundData
	{
		BYTE* pAudioData = nullptr;
		DWORD audioBytes = 0;
		WAVEFORMATEXTENSIBLE wfx = {};
	};

	struct SOUNDINFO
	{
		std::filesystem::path filePath;
		int loopCount;
		SoundCategory category; // サウンドのカテゴリ
		float baseVolume;       // この音の基本音量（0.0f～1.0f）
	};

	//*************************************************************************
    // 一つのサウンド再生インスタンス構造体
    //*************************************************************************
	struct SoundInstance
	{
		IXAudio2SourceVoice* pSourceVoice = nullptr;
		VoiceCallback callback;
		SOUND_LABEL label;
		std::atomic<bool> active = false;
		std::atomic<uint64_t> generation = 0;
		bool is3D = false;
		float minDistance = 0.0f, maxDistance = 0.0f;		// 最小距離と最大距離（距離減衰の範囲）
		X3DAUDIO_EMITTER emitter = {};
	};

private:
	HWND m_hWnd{};
	EngineCallback m_engineCallback;
	std::atomic<bool> m_deviceLost = false;
	float m_lostTime = 0.0f;

	//*************************************************************************
	// XAudio
	//*************************************************************************
	IXAudio2* m_pXAudio2;									// XAudio2オブジェクトへのインターフェイス
	IXAudio2MasteringVoice* m_pMasteringVoice;				// マスターボイス


	//*************************************************************************
	// X3DAudio
	//*************************************************************************
	X3DAUDIO_HANDLE m_X3DInstance;							// X3DAudio インスタンス
	X3DAUDIO_LISTENER m_Listener;							// リスナー（プレイヤーの位置）

	//*************************************************************************
	// サウンド管理
	//*************************************************************************
	float m_masterVolume;                                            // 全体の音量
	std::array<float, size_t(SoundCategory::Max)> m_categoryVolumes; // カテゴリごとの音量
	std::vector<SOUNDINFO> m_aSoundInfo;                             // サウンドの情報
	std::vector<SoundData> m_SoundData;                              // サウンドデータ
	std::array<SoundInstance, MAX_SOUND_INSTANCE> m_Instances;	     // インスタンス

	//*************************************************************************
	// 3D関連
	//*************************************************************************
	IXAudio2SubmixVoice* m_pSubmixVoice = nullptr;						// 3D仮想サラウンド用サブミックス
	int m_inputChannels = 0;                                            // 音源のチャンネル数
	FLOAT32 m_defaultMatrix[MAX_INPUT_CHANNELS * OUTPUT_CHANNELS] = {}; // デフォルト行列

private:
	void SetupInstance(void);  // 再生インスタンスのセットアップ
	void RemoveInstance(void); // 再生インスタンスの完全破棄
	HRESULT StartVoice(SOUND_LABEL label, SoundInstance& inst, uint64_t& gen, float volume, float ratio);
	HRESULT LoadWave(SOUND_LABEL label);
	HRESULT LoadOgg(SOUND_LABEL label);
	HRESULT CheckChunk(HANDLE hFile, DWORD format, DWORD* pChunkSize, DWORD* pChunkDataPosition);
	HRESULT ReadChunkData(HANDLE hFile, void* pBuffer, DWORD dwBuffersize, DWORD dwBufferoffset);
	void	CalculateCustomPanning(SoundInstance& inst, FLOAT32* matrix);
	void    LoadFileInfo(std::filesystem::path path);
	void    ResetInstance3D(SoundInstance& inst);
	void    ApplyPanning(SoundInstance& inst);    // パンニング計算とSetOutputMatrixの共通処理
	HRESULT SetupAudio(void);
	HRESULT LoadSound(void);
	void    SetDefaultVolume(void);
	void    RemoveAudio(void);
	void    UnloadSound(void);
	void AbandonOldAudio(IXAudio2* pOldXAudio2, IXAudio2MasteringVoice* pOldMasteringVoice,
		IXAudio2SubmixVoice* pOldSubmixVoice, std::array<IXAudio2SourceVoice*, MAX_SOUND_INSTANCE> oldVoices,
		EngineCallback* pEngineCallback);
	bool IsSafe(void) const 
	{
		return m_pXAudio2 != nullptr && !m_deviceLost.load() && m_lostTime <= 0.0f;
	}
};

#endif