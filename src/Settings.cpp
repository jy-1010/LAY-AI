#include "Settings.h"
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <cwchar>

namespace {

// ini のセクション名 / キー名
const wchar_t* const kSectionDisplay = L"Display";
const wchar_t* const kSectionAudio   = L"Audio";
const wchar_t* const kKeyFullscreen  = L"Fullscreen";
const wchar_t* const kKeyVsync       = L"VSync";
const wchar_t* const kKeyShowFps     = L"ShowFps";
const wchar_t* const kKeyLanguage    = L"Language";
const wchar_t* const kKeyDifficulty  = L"Difficulty";
const wchar_t* const kSectionCustom  = L"Custom";
const wchar_t* const kSectionCpu     = L"Cpu";
const wchar_t* const kKeyCpuFmt      = L"Role%d";
const wchar_t* const kKeyStartSpeed  = L"StartSpeedMilli";    // 小数は整数 (1000倍など) にして保存する
const wchar_t* const kKeyAccel       = L"AccelMilli";
const wchar_t* const kKeyStageStep   = L"StageStepMilli";
const wchar_t* const kKeyBolts       = L"Bolts";
const wchar_t* const kKeyObstacle    = L"ObstaclePercent";
const wchar_t* const kKeyUpgradeFmt  = L"Upgrade%d";
constexpr float kMilli = 1000.0f;                              // 小数 → 整数の倍率
constexpr float kPercentScale = 100.0f;
constexpr size_t kKeyNameChars = 24;
const wchar_t* const kKeyMaster      = L"MasterVolume";
const wchar_t* const kKeyMusic       = L"MusicVolume";
const wchar_t* const kKeySfx         = L"SfxVolume";

constexpr size_t kIntBufferChars = 16;      // 整数を文字列にする作業用バッファ

int  ReadInt(const std::wstring& path, const wchar_t* section, const wchar_t* key, int fallback)
{
    return (int)GetPrivateProfileIntW(section, key, fallback, path.c_str());
}

void WriteInt(const std::wstring& path, const wchar_t* section, const wchar_t* key, int value)
{
    wchar_t buf[kIntBufferChars];
    swprintf_s(buf, L"%d", value);
    WritePrivateProfileStringW(section, key, buf, path.c_str());
}

int ClampVolume(int v) { return std::min(std::max(v, 0), cfg::audio::kVolumeSteps); }

// キー配置の ini 上の名前
const wchar_t* const kSectionKeyboard[2] = { L"Keyboard1", L"Keyboard2" };
const wchar_t* const kSectionGamepad     = L"Gamepad";
const wchar_t* const kActionKeys[kKeyActionCount] = { L"Up", L"Down", L"Left", L"Right", L"Action", L"Place", L"Drop" };
constexpr int kPadFirstAction = (int)KeyAction::Action;      // パッドで変更できる操作の先頭 (Action, Place, Drop)

} // namespace

void Settings::ResetToDefaults()
{
    const Settings keep = *this;            // キー配置と難易度 (カスタムを含む) はそのまま残す
    *this = Settings();
    keys = keep.keys;
    difficulty = keep.difficulty;
    custom = keep.custom;
    memcpy(customUpgrades, keep.customUpgrades, sizeof(customUpgrades));
    memcpy(cpuRoles, keep.cpuRoles, sizeof(cpuRoles));
}

void Settings::Load(const std::wstring& path)
{
    fullscreen   = ReadInt(path, kSectionDisplay, kKeyFullscreen, fullscreen ? 1 : 0) != 0;
    vsync        = ReadInt(path, kSectionDisplay, kKeyVsync,      vsync ? 1 : 0)      != 0;
    showFps      = ReadInt(path, kSectionDisplay, kKeyShowFps,    showFps ? 1 : 0)    != 0;
    {
        const int lang = ReadInt(path, kSectionDisplay, kKeyLanguage, (int)language);
        if (lang >= 0 && lang < (int)Language::Count) language = (Language)lang;
    }
    difficulty = std::min(std::max(ReadInt(path, kSectionDisplay, kKeyDifficulty, difficulty), 0), cfg::kDifficultyCount - 1);

    for (int i = 0; i < cfg::kMaxCpuPlayers; ++i) {                  // CPU の役割
        wchar_t name[kKeyNameChars];
        swprintf_s(name, kKeyCpuFmt, i);
        cpuRoles[i] = std::min(std::max(ReadInt(path, kSectionCpu, name, cpuRoles[i]), 0), cfg::kCpuRoleKinds - 1);
    }

    // カスタム難易度 (範囲外の値は、範囲に収める)
    auto clampF = [](float v, const cfg::FloatRange& r) { return std::min(std::max(v, r.min), r.max); };
    custom.trainStartSpeed = clampF((float)ReadInt(path, kSectionCustom, kKeyStartSpeed, (int)(custom.trainStartSpeed * kMilli + cfg::kHalf)) / kMilli, cfg::kCustomStartSpeed);
    custom.trainAccel      = clampF((float)ReadInt(path, kSectionCustom, kKeyAccel,      (int)(custom.trainAccel * kMilli + cfg::kHalf)) / kMilli, cfg::kCustomAccel);
    custom.stageSpeedStep  = clampF((float)ReadInt(path, kSectionCustom, kKeyStageStep,  (int)(custom.stageSpeedStep * kMilli + cfg::kHalf)) / kMilli, cfg::kCustomStageStep);
    custom.boltCount       = std::min(std::max(ReadInt(path, kSectionCustom, kKeyBolts, custom.boltCount), cfg::kCustomBoltMin), cfg::kCustomBoltMax);
    custom.obstacleScale   = clampF((float)ReadInt(path, kSectionCustom, kKeyObstacle, (int)(custom.obstacleScale * kPercentScale + cfg::kHalf)) / kPercentScale, cfg::kCustomObstacle);
    for (int i = 0; i < kUpgradeCount; ++i) {
        wchar_t name[kKeyNameChars];
        swprintf_s(name, kKeyUpgradeFmt, i);
        customUpgrades[i] = std::min(std::max(ReadInt(path, kSectionCustom, name, customUpgrades[i]), 0), kUpgradeInfo[i].maxLevel);
    }
    masterVolume = ClampVolume(ReadInt(path, kSectionAudio, kKeyMaster, masterVolume));
    musicVolume  = ClampVolume(ReadInt(path, kSectionAudio, kKeyMusic,  musicVolume));
    sfxVolume    = ClampVolume(ReadInt(path, kSectionAudio, kKeySfx,    sfxVolume));

    // キー配置: 不正な値 (使えないキー・ボタン) は既定値のままにする
    for (int d = 0; d < 2; ++d)
        for (int a = 0; a < kKeyActionCount; ++a) {
            const int vk = ReadInt(path, kSectionKeyboard[d], kActionKeys[a], keys.keyboard[d][a]);
            if (IsCapturableKey(vk) && !IsReservedKey(vk)) keys.keyboard[d][a] = vk;
        }
    for (int a = 0; a < kPadActionCount; ++a) {
        const unsigned mask = (unsigned)ReadInt(path, kSectionGamepad, kActionKeys[kPadFirstAction + a], (int)keys.padButton[a]);
        if (IsPadButtonAssignable(mask)) keys.padButton[a] = mask;
    }
}

void Settings::Save(const std::wstring& path) const
{
    WriteInt(path, kSectionDisplay, kKeyFullscreen, fullscreen ? 1 : 0);
    WriteInt(path, kSectionDisplay, kKeyVsync,      vsync ? 1 : 0);
    WriteInt(path, kSectionDisplay, kKeyShowFps,    showFps ? 1 : 0);
    WriteInt(path, kSectionDisplay, kKeyLanguage,   (int)language);
    WriteInt(path, kSectionDisplay, kKeyDifficulty, difficulty);
    for (int i = 0; i < cfg::kMaxCpuPlayers; ++i) {
        wchar_t name[kKeyNameChars];
        swprintf_s(name, kKeyCpuFmt, i);
        WriteInt(path, kSectionCpu, name, cpuRoles[i]);
    }
    WriteInt(path, kSectionCustom, kKeyStartSpeed, (int)(custom.trainStartSpeed * kMilli + cfg::kHalf));
    WriteInt(path, kSectionCustom, kKeyAccel,      (int)(custom.trainAccel * kMilli + cfg::kHalf));
    WriteInt(path, kSectionCustom, kKeyStageStep,  (int)(custom.stageSpeedStep * kMilli + cfg::kHalf));
    WriteInt(path, kSectionCustom, kKeyBolts,      custom.boltCount);
    WriteInt(path, kSectionCustom, kKeyObstacle,   (int)(custom.obstacleScale * kPercentScale + cfg::kHalf));
    for (int i = 0; i < kUpgradeCount; ++i) {
        wchar_t name[kKeyNameChars];
        swprintf_s(name, kKeyUpgradeFmt, i);
        WriteInt(path, kSectionCustom, name, customUpgrades[i]);
    }
    WriteInt(path, kSectionAudio, kKeyMaster, masterVolume);
    WriteInt(path, kSectionAudio, kKeyMusic,  musicVolume);
    WriteInt(path, kSectionAudio, kKeySfx,    sfxVolume);
    for (int d = 0; d < 2; ++d)
        for (int a = 0; a < kKeyActionCount; ++a) WriteInt(path, kSectionKeyboard[d], kActionKeys[a], keys.keyboard[d][a]);
    for (int a = 0; a < kPadActionCount; ++a)
        WriteInt(path, kSectionGamepad, kActionKeys[kPadFirstAction + a], (int)keys.padButton[a]);
}
