#pragma once
#include <string>
#include "Config.h"
#include "KeyBindings.h"
#include "Loc.h"
#include "Upgrade.h"

// ユーザー設定。settings.ini (exe と同じフォルダ) に保存し、次回起動時に読み込む。
//   ・画面     : フルスクリーン / 垂直同期 / FPS表示
//   ・サウンド : 全体 / BGM / 効果音 の音量 (0 .. cfg::audio::kVolumeSteps)
struct Settings {
    bool fullscreen = cfg::settings::kDefaultFullscreen;   // フルスクリーン (枠なしウィンドウで画面いっぱい)
    bool vsync      = cfg::settings::kDefaultVsync;        // 垂直同期 (ONでティアリング防止)
    bool showFps    = cfg::settings::kDefaultShowFps;      // 画面右上にFPSを表示
    Language language = (Language)cfg::settings::kDefaultLanguage;   // 表示言語 (English / 日本語)
    int  difficulty = cfg::settings::kDefaultDifficulty;             // 難易度 (0 = イージー, 1 = ノーマル, 2 = ハード, 3 = カスタム)
    int  cpuRoles[cfg::kMaxCpuPlayers] = {};                         // CPU の役割 (0 = なし, 1 = 採掘, 2 = レール敷設, 3 = 爆破)
    cfg::DifficultyParams custom = cfg::kDefaultCustom;              // カスタム難易度の数値
    int  customUpgrades[kUpgradeCount] = {};                         // カスタム難易度の「初期強化」 (強化ごとの開始時のレベル)
    int  masterVolume = cfg::settings::kDefaultMasterVolume;
    int  musicVolume  = cfg::settings::kDefaultMusicVolume;
    int  sfxVolume    = cfg::settings::kDefaultSfxVolume;
    KeyBindings keys;                              // キー配置 (キーコンフィグ)

    void ResetToDefaults();                       // 画面・サウンドの設定を初期値に戻す (キー配置と難易度はそのまま)
    void Load(const std::wstring& path);          // ファイルが無い/項目が無ければ既定値のまま
    void Save(const std::wstring& path) const;
};
