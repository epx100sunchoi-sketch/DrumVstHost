#pragma once

#include "Common.h"
#include "Dsp.h"

// 녹음 한 번(테이크)은 폴더 하나다.
//   믹스.wav  들리던 그대로(24비트)
//   드럼.wav  볼륨을 적용하기 전의 드럼(32비트 실수) — 다듬기 창에서 다시 섞는다
//   원곡.wav  볼륨을 적용하기 전의 원곡(32비트 실수)
//   원곡 드럼.wav  원곡.wav 안에 들어 있는 원곡 드럼(32비트 실수). 드럼을 분리한 곡을 녹음했거나, 다듬기 창에서
//                  '원곡 드럼 분리'를 했을 때만 있다. 원곡.wav − 이것 = 드럼을 뺀 원곡.
//   정보.xml  녹음할 때의 볼륨·지연, 다듬기 창에서 마지막으로 쓴 값
//   연주.mid · 연주 원본.mid  연주한 MIDI(TakeMidi.h). 이지드러머 등에서 고친 MIDI로 드럼.wav를 다시 만들 수 있다.
//   드럼 (녹음 그대로).wav  드럼.wav를 고친 MIDI로 다시 만들었을 때만 있다(처음 녹음한 드럼, '녹음 그대로 되돌리기')
namespace TakeFiles
{
// 새로 만들 때의 이름(화면 언어에 따라 한국어·영어)
inline juce::String mix()  { return lang::pick ("믹스.wav", "mix.wav"); }
inline juce::String drum() { return lang::pick ("드럼.wav", "drums.wav"); }
inline juce::String song() { return lang::pick ("원곡.wav", "song.wav"); }
inline juce::String songDrums() { return lang::pick ("원곡 드럼.wav", "song drums.wav"); }
inline juce::String info() { return lang::pick ("정보.xml", "info.xml"); }
inline juce::String midi() { return lang::pick ("연주.mid", "performance.mid"); }
inline juce::String rawMidi() { return lang::pick ("연주 원본.mid", "performance (raw).mid"); }
inline juce::String currentMidi() { return lang::pick ("연주 (고친 뒤).mid", "performance (current).mid"); }
inline juce::String recordedDrum() { return lang::pick ("드럼 (녹음 그대로).wav", "drums (as recorded).wav"); }
inline juce::String preGhostMidi() { return lang::pick ("연주 (고스트 전).mid", "performance (before ghosts).mid"); }

// 읽을 때: 다른 언어로 녹음한 폴더도 그대로 읽는다.
inline juce::File drumIn (const juce::File& folder) { return dataChild (folder, "드럼.wav", "drums.wav"); }
inline juce::File songIn (const juce::File& folder) { return dataChild (folder, "원곡.wav", "song.wav"); }
inline juce::File songDrumsIn (const juce::File& folder) { return dataChild (folder, "원곡 드럼.wav", "song drums.wav"); }
inline juce::File infoIn (const juce::File& folder) { return dataChild (folder, "정보.xml", "info.xml"); }
inline juce::File midiIn (const juce::File& folder) { return dataChild (folder, "연주.mid", "performance.mid"); }
inline juce::File rawMidiIn (const juce::File& folder) { return dataChild (folder, "연주 원본.mid", "performance (raw).mid"); }

// 지금 드럼.wav를 만든 연주(박자 맞추기·고친 MIDI를 반영한 상태, 모듈 음 그대로). 다시 만들 때마다 새로 쓰고,
// '지금 킷 소리로 다시 만들기'가 이 파일을 쓴다(없으면 연주 원본). '녹음 그대로 되돌리기'가 지운다.
inline juce::File currentMidiIn (const juce::File& folder) { return dataChild (folder, "연주 (고친 뒤).mid", "performance (current).mid"); }
inline juce::File recordedDrumIn (const juce::File& folder) { return dataChild (folder, "드럼 (녹음 그대로).wav", "drums (as recorded).wav"); }

// 고스트를 넣기 전의 연주. 고스트를 다시 고르면 이 연주에 새로 넣어 쌓이지 않게 한다(박자를 맞추면 이것도 같이 맞춘다).
inline juce::File preGhostMidiIn (const juce::File& folder) { return dataChild (folder, "연주 (고스트 전).mid", "performance (before ghosts).mid"); }
}

struct TakeInfo
{
    double sampleRate = 0.0;
    juce::int64 lengthSamples = 0;
    float drumVolume = 1.0f, songVolume = 0.7f;   // 녹음할 때의 볼륨(0~1, 화면의 0~100)
    float latencyMs = -1.0f;                      // 녹음할 때의 추정 지연
    juce::String songName;
    juce::String title;     // '지난 녹음'에서 사용자가 붙인 이름. 원곡 이름(songName)은 드럼 분리 재사용에 그대로 쓴다
    bool hasTitle = false;  // 이름을 붙였는가(비워 둔 것도 이름이다: 그때는 곡 이름도 보이지 않는다)
    juce::String displayName() const   { return hasTitle ? title : songName; }
    juce::Time recordedAt;

    // 연주 MIDI(TakeMidi.h). 틱 0 = 녹음 시각 midiStart초. midiBrand는 DrumModule::Brand(음 번호를 바꾸는 표)
    bool hasMidi = false, midiFromSong = false;
    double midiStart = 0.0, midiBpm = 0.0;
    int midiBrand = 0, midiBeatsPerBar = 4;
    juce::String midiApplied;   // 적용된 보정 기록, '|'로 이음: quantize:<박>:<세기%> ghosts:<양> edited kit

    // 다듬기 창에서 마지막으로 쓴 값
    bool edited = false;
    float editDrum = 1.0f, editSong = 0.7f;
    float editToneLow = 0.0f, editToneMid = 0.0f, editToneHigh = 0.0f;       // 드럼 소리 다듬기(EQ dB)
    float editToneDrive = 0.0f, editToneComp = 0.0f, editToneReverb = 0.0f;  // 드라이브·컴프·리버브(0~1)
    int editTonePreset = 0;                                                  // 고른 프리셋(노브 더블클릭 기본값)
    float editSongDrums = 1.0f;                   // 원곡에 남길 원곡 드럼(1 = 녹음 그대로, 0 = 뺌)
    int offsetMs = 0;
    juce::int64 trimStart = 0, trimEnd = 0;

    bool load (const juce::File& folder);
    bool save (const juce::File& folder) const;
    double getLengthSeconds() const noexcept   { return sampleRate > 0.0 ? (double) lengthSamples / sampleRate : 0.0; }
};

bool isTakeFolder (const juce::File&);
// 녹음 폴더·완성본 이름에 붙이는 곡 제목(파일 이름에 쓸 수 없는 글자는 빼고 50자까지, 없으면 빈 글자)
juce::String songPartForName (const juce::String& songName);
juce::String cleanTakeName (const juce::String& name);   // 붙여 넣은 탭·줄바꿈 같은 제어 문자를 빈칸으로
juce::Array<juce::File> findRecentTakes (const juce::File& recordFolder, int maxCount);

//==============================================================================
// 다듬기 창의 '드럼 소리 다듬기': 드럼 스템에만 거는 톤 사슬(EQ → 드라이브 → 컴프레서 → 리버브).
// 메인 창 믹서의 드럼 채널과 같은 소리가 나도록 Engine::Strip과 같은 값으로 돈다.
struct MixTone
{
    void prepare (double sampleRate);
    void process (float* left, float* right, int numSamples,
                  float low, float mid, float high, float drive, float comp, float reverbAmount) noexcept;

    mixdsp::ToneEq eq;
    mixdsp::Saturator sat;
    mixdsp::Compressor compressor;
    mixdsp::PlateReverb reverb;
    bool reverbOn = false;
    double rate = 0.0;
};

//==============================================================================
// 녹음 다듬기: 드럼·원곡을 메모리에 올려 두고 볼륨·타이밍·구간을 바꿔 가며 미리 듣고 저장한다.
class TakePlayer
{
public:
    static std::shared_ptr<TakePlayer> load (const juce::File& folder, juce::String& error);

    TakeInfo info;

    const juce::File& getFolder() const noexcept               { return folder; }
    double getSampleRate() const noexcept                      { return rate; }
    juce::int64 getLength() const noexcept                     { return length; }
    double getLengthSeconds() const noexcept                   { return (double) length / rate; }
    const std::vector<float>& getDrumPeaks() const noexcept    { return drumPeaks; }
    const std::vector<float>& getSongPeaks() const noexcept    { return songPeaks; }

    // 화면이 바꾸고 오디오 스레드가 읽는 값
    std::atomic<float> drumGain { 1.0f }, songGain { 0.49f };   // 실제 배율
    std::atomic<float> songDrumAmount { 1.0f };                  // 원곡에 남길 원곡 드럼(0~1). 원곡 드럼 파일이 있을 때만 쓴다
    std::atomic<int> offsetSamples { 0 };                        // + 이면 드럼을 뒤로(늦게) 민다

    // 드럼 소리 다듬기(드럼 스템에만). 미리 듣기와 완성본 저장에 똑같이 적용되고, 녹음 파일은 그대로 둔다.
    std::atomic<float> toneLow { 0.0f }, toneMid { 0.0f }, toneHigh { 0.0f };    // EQ dB
    std::atomic<float> toneDrive { 0.0f }, toneComp { 0.0f }, toneReverb { 0.0f };   // 0~1
    std::atomic<int> tonePreset { 0 };                                                // 고른 프리셋
    bool toneIsNeutral() const noexcept;

    // 원곡 드럼(원곡.wav 안에 든 드럼)이 있는지. 있으면 songDrumAmount로 원곡 드럼만 줄이거나 뺄 수 있다.
    bool hasSongDrums() const noexcept                         { return songDrumsReady.load (std::memory_order_acquire); }

    // 메시지 스레드: '원곡 드럼 분리'로 만든 파일을 붙인다(한 번만). 길이·샘플 속도가 원곡과 같아야 한다.
    bool attachSongDrums (const juce::File& file, juce::String& error);
    std::atomic<juce::int64> trimStart { 0 }, trimEnd { 0 };
    std::atomic<juce::int64> position { 0 };
    std::atomic<bool> playing { false };

    void seek (juce::int64 samplePosition) noexcept;

    // 오디오 스레드: 미리 듣기 소리를 더한다. outputRate는 지금 소리 장치의 샘플레이트다.
    // 녹음 때와 다르면(예: 44.1kHz 녹음을 48kHz 장치로 들을 때) 속도·음높이가 바뀌지 않게 변환해서 읽는다.
    void renderAdding (float* left, float* right, int numSamples, double outputRate) noexcept;

    // 완성본 저장. 구간 앞뒤는 짧게 페이드하고, 넘치지 않게 리미터를 건다.
    enum class ExportFormat { wav24, mp3 };
    static constexpr int mp3Kbps = 320;
    bool exportMix (const juce::File& destination, ExportFormat, juce::String& error) const;

private:
    TakePlayer() = default;

    juce::File folder;
    juce::AudioBuffer<float> drum, song, songDrums;
    std::atomic<bool> songDrumsReady { false };   // songDrums를 다 채운 뒤에만 true가 된다(그 뒤로는 바꾸지 않는다)
    double rate = 44100.0;
    juce::int64 length = 0;
    std::vector<float> drumPeaks, songPeaks;

    static bool readStereo (const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate);
    float songDrumGainFor (float songGainValue) const noexcept;   // 원곡 드럼에 곱할 배율(0 이하: 그만큼 뺀다)

    // 드럼 소리 다듬기: 드럼만 scratch에 모아 톤을 걸고 좌우에 더한다(오디오 스레드 전용)
    void toneInto (float* left, float* right, float* scratchL, float* scratchR, int numSamples, double outputRate) noexcept;
    MixTone previewTone;
    juce::AudioBuffer<float> toneScratch;
    double toneRate = 0.0;

    std::atomic<juce::int64> seekRequest { -1 };
    float currentDrumGain = -1.0f, currentSongGain = -1.0f;   // 오디오 스레드 전용(값을 부드럽게 바꾼다)
    float currentSongDrumGain = 0.0f;
    double readFraction = 0.0;                                // 오디오 스레드 전용: 변환해서 읽을 때 position 뒤의 소수 부분
};
