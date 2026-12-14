#include "App.h"
#include "MeshGen.h"
#include "Loc.h"
#include <cmath>
#include <cwchar>
#include <vector>
#include <cstdio>
#include <algorithm>

using namespace DirectX;
namespace ui = cfg::ui;

namespace {

constexpr const wchar_t* kSettingsFileName = L"settings.ini";   // 設定の保存先 (exe と同じフォルダ)
constexpr size_t kTextBufferSize = 192;                         // 文字列の作業用バッファ (文字数)

// ---- メニューの項目 (文字列の ID と、カーソル位置の番号を同じ並びで定義する) ----
const Str kTitleItems[] = { Str::TitleStart, Str::TitleTutorial, Str::RowDifficulty, Str::CommonSettings, Str::TitleQuit };
enum TitleItem { kTitleStart, kTitleTutorial, kTitleDifficulty, kTitleSettings, kTitleQuit, kTitleItemCount };
static_assert(sizeof(kTitleItems) / sizeof(kTitleItems[0]) == kTitleItemCount, "タイトルの項目数が合っていない");

const Str kPauseItems[] = { Str::PauseResume, Str::PauseRetry, Str::CommonSettings, Str::CommonQuitToTitle };
enum PauseItem { kPauseResume, kPauseRetry, kPauseSettings, kPauseQuit, kPauseItemCount };
static_assert(sizeof(kPauseItems) / sizeof(kPauseItems[0]) == kPauseItemCount, "ポーズの項目数が合っていない");

const Str kRowLabels[] = { Str::RowFullscreen, Str::RowVsync, Str::RowShowFps, Str::RowLanguage, Str::RowDifficulty,
                           Str::RowCustom, Str::RowCpu, Str::RowCpu, Str::RowCpu, Str::RowMaster, Str::RowMusic,
                           Str::RowSfx, Str::RowKeyConfig, Str::RowReset, Str::CommonBack };
enum SettingsRow { kRowFullscreen, kRowVsync, kRowShowFps, kRowLanguage, kRowDifficulty, kRowCustom,
                   kRowCpu1, kRowCpu2, kRowCpu3,                       // CPU 1〜3 の役割 (ラベルは「CPU 1」のように番号つきで描く)
                   kRowMaster, kRowMusic, kRowSfx, kRowKeyConfig, kRowReset, kRowBack, kRowCount };
static_assert(kRowCpu3 - kRowCpu1 + 1 == cfg::kMaxCpuPlayers, "CPU の行の数が合っていない");

// CPU の役割の名前 (CpuRole の並び)
const Str kCpuRoleNames[cfg::kCpuRoleKinds] = { Str::CpuNone, Str::CpuWorker };
static_assert(sizeof(kRowLabels) / sizeof(kRowLabels[0]) == kRowCount, "設定の項目数が合っていない");

// 難易度の名前 (cfg::kDifficulty の並び + カスタム)
const Str kDifficultyNames[cfg::kDifficultyCount] = { Str::DiffEasy, Str::DiffNormal, Str::DiffHard, Str::DiffHell, Str::DiffCustom };

// カスタム難易度の編集画面の行: 基本設定 (5項目) → 初期強化 (強化の数だけ) → RESET → BACK
enum CustomRow { kCustomRowStartSpeed, kCustomRowAccel, kCustomRowStageStep, kCustomRowBolts, kCustomRowObstacles,
                 kCustomRowUpgradeFirst,
                 kCustomRowReset = kCustomRowUpgradeFirst + kUpgradeCount, kCustomRowBack, kCustomRowCount };
const Str kCustomParamLabels[] = { Str::CustomStartSpeed, Str::CustomAccel, Str::CustomStageStep,
                                   Str::CustomBolts, Str::CustomObstacles };

// チュートリアルの手順 (番号と、画面に出す説明を同じ並びで定義する)
enum TutorialStep { kTutMove, kTutPickWood, kTutDepositWood, kTutPickIron, kTutDepositIron, kTutWaitCraft,
                    kTutTakeTracks, kTutPlaceTrack, kTutPickWood2, kTutBuildBridge, kTutDrop, kTutPickUp,
                    kTutPause, kTutDone, kTutorialStepCount };
const Str kTutorialTexts[] = { Str::TutStep0, Str::TutStep1, Str::TutStep2, Str::TutStep3, Str::TutStep4,
                               Str::TutStep5, Str::TutStep6, Str::TutStep7, Str::TutStep8, Str::TutStep9,
                               Str::TutStep10, Str::TutStep11, Str::TutStep12, Str::TutStep13 };
static_assert(sizeof(kTutorialTexts) / sizeof(kTutorialTexts[0]) == kTutorialStepCount, "チュートリアルの手順の数が合っていない");

// min..max を step 刻みで dir 方向に 1つ動かす (誤差が溜まらないよう、刻みの番号に直して計算する)
float StepFloat(float v, const cfg::FloatRange& r, int dir)
{
    const float n = floorf(v / r.step + cfg::kHalf) + (float)dir;
    return std::min(std::max(n * r.step, r.min), r.max);
}

// キーコンフィグのページ (対象の入力) と、操作の名前
enum KeyPage { kKeyPageKeyboard1, kKeyPageKeyboard2, kKeyPagePad, kKeyPageCount };
const Str kKeyPageNames[] = { Str::PageKeyboard1, Str::PageKeyboard2, Str::PagePad };
static_assert(sizeof(kKeyPageNames) / sizeof(kKeyPageNames[0]) == kKeyPageCount, "キーコンフィグのページ数が合っていない");
const Str kKeyActionNames[kKeyActionCount] = { Str::KeyUp, Str::KeyDown, Str::KeyLeft, Str::KeyRight,
                                               Str::KeyAction, Str::KeyPlace, Str::KeyDrop };

// 強化ショップのページ: 人 (CPU を除く) ごとのページ → 車両強化 → 車両追加。
//   プレイヤーの強化はプレイヤーごと (そのプレイヤーのボルトで買う) なので、人数ぶんのページがある
struct ShopPage {
    ShopPageKind kind;
    int          player;     // kind が Player の時の プレイヤー番号
};
constexpr int kMaxShopPages = Game::MaxPlayers + 2;
std::vector<ShopPage> ShopPages(const Game& g)
{
    std::vector<ShopPage> pages;
    for (int i = 0; i < Game::MaxPlayers; ++i)
        if (g.PlayerActive(i) && !g.PlayerIsCpu(i)) pages.push_back({ ShopPageKind::Player, i });
    pages.push_back({ ShopPageKind::WagonUpgrades, -1 });
    pages.push_back({ ShopPageKind::WagonAdd, -1 });
    return pages;
}
// 1ページぶんの強化の一覧
std::vector<Upgrade> ShopItems(ShopPageKind kind)
{
    std::vector<Upgrade> items;
    for (int i = 0; i < kUpgradeCount; ++i)
        if (UpgradePageKind((Upgrade)i) == kind) items.push_back((Upgrade)i);
    return items;
}
// exe のあるフォルダ (末尾に \ を含む)
std::wstring ExeDirectory()
{
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring dir(buf);
    return dir.substr(0, dir.find_last_of(L"\\/") + 1);
}

// アセット(shaders\...)を探す: exeの隣 → 親フォルダ … の順に最大4階層上まで
// (VS の x64\Debug から実行しても、プロジェクト直下の shaders が見つかるように)
std::wstring FindAsset(const wchar_t* relative)
{
    const std::wstring dir = ExeDirectory();
    const wchar_t* up[] = { L"", L"..\\", L"..\\..\\", L"..\\..\\..\\", L"..\\..\\..\\..\\" };
    for (auto u : up) {
        std::wstring p = dir + u + relative;
        if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }
    return dir + relative;                                    // 見つからなければエラー表示用に既定パスを返す
}

// 持ち物の表示名 (文字列の ID) と色
void ItemInfo(Item it, Str& name, cfg::Rgb& color)
{
    switch (it) {
    case Item::Wood:     name = Str::ItemWood;     color = cfg::vis::kTrunkColor;     break;
    case Item::Iron:     name = Str::ItemIron;     color = cfg::vis::kIronColor;      break;
    case Item::Track:    name = Str::ItemTrack;    color = cfg::vis::kTrackItemColor; break;
    case Item::Dynamite: name = Str::ItemDynamite; color = cfg::vis::kDynamiteColor;  break;
    default:             name = Str::ItemEmpty;    color = cfg::ui::kColorBarOff;     break;
    }
}

// ショップで見せる、強化後の今の性能
void CurrentValueText(const Game& g, Upgrade u, int player, wchar_t* out, size_t size)
{
    const float percent = (float)cfg::kPercent;
    switch (u) {
    case Upgrade::MoveSpeed:      swprintf_s(out, size, Tr(Str::NowMultiplier), g.MoveSpeedMultiplier(player));                  break;
    case Upgrade::CarryCapacity:  swprintf_s(out, size, Tr(Str::NowCount),      g.CarryMax(player));                             break;
    case Upgrade::HarvestYield:   swprintf_s(out, size, Tr(Str::NowPercent),    (int)(g.YieldChance(player) * percent + cfg::kHalf)); break;
    case Upgrade::SmashChance:    swprintf_s(out, size, Tr(Str::NowPercent),    (int)(g.SmashChance(player) * percent + cfg::kHalf)); break;
    case Upgrade::CraftSpeed:     swprintf_s(out, size, Tr(Str::NowSeconds),    g.CraftSeconds());                         break;
    case Upgrade::TrackCapacity:  swprintf_s(out, size, Tr(Str::NowCount),      g.CrafterCapacity());                      break;
    case Upgrade::CargoCapacity:  swprintf_s(out, size, Tr(Str::NowCount),      g.CargoCapacity());                        break;
    case Upgrade::TrainBrake:     swprintf_s(out, size, Tr(Str::NowMultiplier), g.BrakeMultiplier());                      break;
    case Upgrade::CollectorRange: swprintf_s(out, size, Tr(Str::NowRange),      g.CollectorRadius());                      break;
    case Upgrade::MinerRange:     swprintf_s(out, size, Tr(Str::NowRange),      g.MinerRadius());                          break;
    case Upgrade::DynamiteSpeed:  swprintf_s(out, size, Tr(Str::NowSeconds),    g.DynamiteSeconds());                      break;
    case Upgrade::DynamiteCount:  swprintf_s(out, size, Tr(Str::NowCount),      g.DynamitePerCraft());                     break;
    case Upgrade::BlastRange:     swprintf_s(out, size, Tr(Str::NowCount),      g.BlastRadius());                          break;
    case Upgrade::CollectorWagon: swprintf_s(out, size, L"%ls", Tr(g.HasWagon(Wagon::Collector) ? Str::ShopOwned : Str::ShopNotOwned)); break;
    case Upgrade::MinerWagon:     swprintf_s(out, size, L"%ls", Tr(g.HasWagon(Wagon::Miner)     ? Str::ShopOwned : Str::ShopNotOwned)); break;
    case Upgrade::DynamiteWagon:  swprintf_s(out, size, L"%ls", Tr(g.HasWagon(Wagon::Dynamite)  ? Str::ShopOwned : Str::ShopNotOwned)); break;
    default:                      out[0] = L'\0';                                                                           break;
    }
}

// 点滅: 周期のうち前半だけ表示する
bool BlinkOn(float t)
{
    return fmodf(t, ui::kBlinkPeriod) < ui::kBlinkOnTime;
}

} // namespace

// ---------------------------------------------------------------------------
// 初期化 (① ロード)
// ---------------------------------------------------------------------------
bool App::Init(HWND hwnd, UINT w, UINT h)
{
    hwnd_ = hwnd; w_ = w; h_ = h;

    if (!r_.Init(hwnd, w, h) || !r_.LoadShader(FindAsset(L"shaders\\Instancing.hlsl"))) {
        err_ = r_.LastError().empty() ? L"初期化に失敗しました" : r_.LastError();
        return false;
    }
    // 形ごとにメッシュを1つ登録 (同じ形の物は全部インスタンスとして1回で描く)
    mesh_.cube    = r_.AddMesh(MakeCube(),      cfg::kMaxCubeInstances);      // 地面・幹・線路・列車・建物・UI
    mesh_.sphere  = r_.AddMesh(MakeSphere(),    cfg::kMaxSphereInstances);    // 岩・頭・影
    mesh_.pyramid = r_.AddMesh(MakePyramid(),   cfg::kMaxPyramidInstances);   // 木の葉・屋根
    mesh_.hex     = r_.AddMesh(MakeHexPrism(),  cfg::kMaxHexInstances);       // ボルトの頭
    if (mesh_.cube < 0 || mesh_.sphere < 0 || mesh_.pyramid < 0 || mesh_.hex < 0) {
        err_ = r_.LastError();
        return false;
    }
    ui_.Init(mesh_.cube, w, h);

    // 設定の読み込みとサウンドの準備 (サウンドが使えなくてもゲームは動く)
    settingsPath_ = ExeDirectory() + kSettingsFileName;
    settings_.Load(settingsPath_);
    audio_.Init();
    ApplySettings();

    Enter(Scene::Title);
    fade_ = Fade::In;                   // 起動時は暗転からフェードイン
    fadeA_ = 1.0f;
    return true;
}

// ---------------------------------------------------------------------------
// 設定の反映 / フルスクリーン
// ---------------------------------------------------------------------------
void App::ApplySettings()
{
    SetFullscreen(settings_.fullscreen);
    r_.SetVSync(settings_.vsync);
    SetLanguage(settings_.language);                    // 表示言語 (文字列と文字の描き方が切り替わる)
    audio_.SetVolumes(settings_.masterVolume, settings_.musicVolume, settings_.sfxVolume);
}

// 枠なしウィンドウでモニター全体に広げる (解像度は変えない)。戻す時は元の枠・位置・大きさに復元する
void App::SetFullscreen(bool on)
{
    if (on == fullscreen_) return;

    if (on) {
        windowStyle_ = GetWindowLongPtrW(hwnd_, GWL_STYLE);          // 元に戻す時のために覚えておく
        GetWindowRect(hwnd_, &windowRect_);
        MONITORINFO mon = { sizeof(mon) };
        GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &mon);
        SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(hwnd_, HWND_TOP, mon.rcMonitor.left, mon.rcMonitor.top,
                     mon.rcMonitor.right - mon.rcMonitor.left, mon.rcMonitor.bottom - mon.rcMonitor.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else {
        SetWindowLongPtrW(hwnd_, GWL_STYLE, windowStyle_);
        SetWindowPos(hwnd_, HWND_NOTOPMOST, windowRect_.left, windowRect_.top,
                     windowRect_.right - windowRect_.left, windowRect_.bottom - windowRect_.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
    fullscreen_ = on;
}

// ウィンドウの大きさが変わっていたら、描画バッファと UI の座標系を合わせる
void App::UpdateWindowSize()
{
    RECT rc;
    GetClientRect(hwnd_, &rc);
    const UINT cw = (UINT)(rc.right - rc.left), ch = (UINT)(rc.bottom - rc.top);
    if (cw == 0 || ch == 0) return;                                   // 最小化中
    if (cw == w_ && ch == h_) return;
    if (r_.Resize(cw, ch)) { w_ = cw; h_ = ch; ui_.SetScreen(cw, ch); }
}

void App::UpdateFps(float realDt)
{
    ++fpsFrames_;
    fpsTimer_ += realDt;
    if (fpsTimer_ >= ui::kFpsInterval) {
        fps_ = (float)fpsFrames_ / fpsTimer_;
        fpsFrames_ = 0;
        fpsTimer_ = 0.0f;
    }
}

// ---------------------------------------------------------------------------
// シーン遷移
// ---------------------------------------------------------------------------
// 暗転つきの遷移を要求する
void App::Request(Scene next, StartMode mode, const MenuInput* mi)
{
    if (fade_ == Fade::Out) return;                     // 遷移中は受け付けない
    pending_ = next;
    startMode_ = mode;
    joinOnEnter_ = (scene_ == Scene::Title && next == Scene::Playing);   // タイトルから始める時だけ参加者を登録
    if (mi) pendingMenu_ = *mi;
    fade_ = Fade::Out;
}

// 暗転の底で呼ばれる: シーンを切り替え、ゲームの開始処理をする
void App::Enter(Scene s)
{
    switch (s) {
    case Scene::Title:
        if (!demoRunning_) StartDemo();                 // 背景は CPU 6台のデモプレイ (設定画面などから戻った時は続ける)
        break;
    case Scene::Playing:
        demoRunning_ = false;                           // ゲームを始めたら、デモは終わり (タイトルに戻ったら また始める)
        switch (startMode_) {                           // 参加中のプレイヤーはどれでも維持される
        case StartMode::New:                                                            // ステージ1から
            tutorial_ = false;
            ApplyDifficulty();                                                          // 選んだ難易度 (カスタムなら初期強化も)
            game_.Reset((uint32_t)GetTickCount());
            game_.ClearCpus();                                                          // 設定した CPU を後ろのスロットから入れる (人は前から入る)
            for (int i = 0; i < cfg::kMaxCpuPlayers; ++i) game_.AddCpu((CpuRole)settings_.cpuRoles[i]);
            break;
        case StartMode::Tutorial:                                                       // チュートリアルの専用ステージ
            tutorial_ = true;
            StartTutorialProgress();
            game_.ClearCpus();                                                          // チュートリアルは CPU なし
            game_.StartTutorial((uint32_t)GetTickCount());
            break;
        case StartMode::Next:  game_.NextStage((uint32_t)GetTickCount());    break;     // 次のステージ (スコア・在庫を引き継ぎ)
        case StartMode::Retry:                                                          // 今のステージをやり直す
            if (tutorial_) { StartTutorialProgress(); game_.StartTutorial((uint32_t)GetTickCount()); }
            else           game_.RestartStage((uint32_t)GetTickCount());
            break;
        }
        if (joinOnEnter_) {                             // タイトルで「決定」した入力を 1P として参加させる
            input_.JoinFromMenu(game_, pendingMenu_);
            joinOnEnter_ = false;
        }
        resultTimer_ = 0.0f;
        break;
    case Scene::Settings:
    case Scene::KeyConfig:
    case Scene::CustomDifficulty:
    case Scene::Paused:
    case Scene::Shop:
        shopPage_ = 0;                                  // 最初のページ (プレイヤー) から
        break;
    case Scene::Clear:
    case Scene::GameOver:
        break;                                          // ゲームの状態はそのまま使う
    }
    GoTo(s);
}

// 暗転なしで切り替える。resetTime = false ならシーン内の時計を進めたままにする (ポーズからの再開用)
void App::GoTo(Scene s, bool resetTime)
{
    scene_ = s;
    cursor_ = 0;
    if (resetTime) time_ = 0.0f;
    UpdateBgm();
}

void App::OpenSettings(Scene from)
{
    settingsReturn_ = from;
    GoTo(Scene::Settings);
}

void App::CloseSettings()
{
    settings_.Save(settingsPath_);
    GoTo(settingsReturn_);
    cursor_ = (settingsReturn_ == Scene::Title) ? (int)kTitleSettings : (int)kPauseSettings;   // 開いた項目にカーソルを戻す
}

// シーンに合わせた BGM: タイトル/設定(ゲーム外) = メニュー曲, ゲーム中/ポーズ = ゲーム曲, 結果画面 = 無し
void App::UpdateBgm()
{
    Scene effective = scene_;
    if (scene_ == Scene::Settings || scene_ == Scene::KeyConfig) effective = settingsReturn_;   // 設定は開いた元の画面の曲を続ける
    if (scene_ == Scene::CustomDifficulty) effective = customReturn_;
    switch (effective) {
    case Scene::Title:
    case Scene::Shop:     audio_.PlayBgm(Bgm::Menu); break;
    case Scene::Playing:
    case Scene::Paused:   audio_.PlayBgm(Bgm::Play); break;
    default:              audio_.PlayBgm(Bgm::None); break;
    }
}

// ---------------------------------------------------------------------------
// 更新
// ---------------------------------------------------------------------------
void App::UpdateFade(float dt)
{
    if (fade_ == Fade::Out) {
        fadeA_ += dt / ui::kFadeTime;
        if (fadeA_ >= 1.0f) { fadeA_ = 1.0f; Enter(pending_); fade_ = Fade::In; }   // 真っ暗になったらシーンを切り替える
    } else if (fade_ == Fade::In) {
        fadeA_ -= dt / ui::kFadeTime;
        if (fadeA_ <= 0.0f) { fadeA_ = 0.0f; fade_ = Fade::None; }
    }
}

// タイトル背景のデモプレイを始める: CPU 6台 (最大人数) が、決まった動きで線路を敷いていく。
//   デモは「イージー」で行う (CPU だけでも進みやすい)。ゲームを始める時に、選んだ難易度で作り直される
void App::StartDemo()
{
    input_.ClearPlayers(game_);
    game_.ClearCpus();
    tutorial_ = false;
    game_.SetDifficulty(0, settings_.custom, settings_.customUpgrades);
    game_.Reset((uint32_t)GetTickCount());
    for (int i = 0; i < Game::MaxPlayers; ++i) game_.AddCpu(CpuRole::Worker);
    demoRestartTimer_ = 0.0f;
    demoRunning_ = true;
    titleUiHidden_ = false;
}

// デモプレイを進める。クリアしたら次のステージ、脱線したら最初から、を少し間を置いて繰り返す。デモの効果音は鳴らさない
void App::UpdateDemo(float dt)
{
    if (!demoRunning_ || game_.HumanCount() > 0) return;
    if (game_.GetState() == State::Playing) {
        Input in[Game::MaxPlayers];                                  // CPU だけなので、入力は空
        game_.Update(dt, in);
        game_.TakeEvents();                                          // 出来事は捨てる (効果音を鳴らさない)
        demoRestartTimer_ = 0.0f;
        return;
    }
    demoRestartTimer_ += dt;
    if (demoRestartTimer_ < ui::kDemoRestartDelay) return;
    demoRestartTimer_ = 0.0f;
    if (game_.GetState() == State::Clear) game_.NextStage((uint32_t)GetTickCount());
    else                                  game_.Reset((uint32_t)GetTickCount());
}

void App::MoveCursor(const MenuInput& mi, int count)
{
    if (mi.up)   { cursor_ = (cursor_ + count - 1) % count; audio_.PlaySfx(Sfx::Select); }
    if (mi.down) { cursor_ = (cursor_ + 1) % count;         audio_.PlaySfx(Sfx::Select); }
}

void App::Update(float dt, float realDt)
{
    time_ += dt;
    game_.Animate(dt);                                  // 水・ボルト・旗のアニメ (全シーン共通)
    UpdateFps(realDt);
    UpdateWindowSize();
    UpdateFade(dt);
    const bool canInput = (fade_ == Fade::None);        // 暗転中は入力を無視 (連打防止)

    switch (scene_) {
    case Scene::Title: {
        UpdateDemo(dt);
        const MenuInput mi = input_.PollMenu(hwnd_, dt);   // 入力は毎フレーム読む (押した/離したの状態を保つため)
        if (canInput) UpdateTitle(mi);
        break;
    }
    case Scene::Settings: {
        if (settingsReturn_ == Scene::Title) UpdateDemo(dt);
        const MenuInput mi = input_.PollMenu(hwnd_, dt);
        if (canInput) UpdateSettings(mi);
        break;
    }
    case Scene::KeyConfig:
        if (settingsReturn_ == Scene::Title) UpdateDemo(dt);
        UpdateKeyConfig(dt, canInput);
        break;
    case Scene::CustomDifficulty: {
        if (customReturn_ == Scene::Title) UpdateDemo(dt);
        const MenuInput mi = input_.PollMenu(hwnd_, dt);
        if (canInput) UpdateCustom(mi);
        break;
    }
    case Scene::Playing:
        UpdatePlaying(dt, canInput);
        break;
    case Scene::Paused: {
        const MenuInput mi = input_.PollMenu(hwnd_, dt);
        if (canInput) UpdatePaused(mi);
        break;
    }
    case Scene::Clear:
    case Scene::GameOver: {
        const MenuInput mi = input_.PollMenu(hwnd_, dt);
        if (canInput) UpdateResult(mi);
        break;
    }
    case Scene::Shop: {
        const MenuInput mi = input_.PollMenu(hwnd_, dt);
        if (canInput) UpdateShop(mi);
        break;
    }
    }
}

void App::UpdateTitle(const MenuInput& mi)
{
    if (mi.retry) {                                                              // R / Y: メニューを消す・表示する
        titleUiHidden_ = !titleUiHidden_;
        audio_.PlaySfx(Sfx::Select);
        return;
    }
    if (titleUiHidden_) return;                                                  // 消している間は、選択を動かさない (決定も無視)

    MoveCursor(mi, kTitleItemCount);

    // 難易度の行: 左右で イージー → ノーマル → ハード → カスタム
    const int dir = (mi.right ? 1 : 0) - (mi.left ? 1 : 0);
    if (cursor_ == kTitleDifficulty && dir != 0) {
        settings_.difficulty = (settings_.difficulty + dir + cfg::kDifficultyCount) % cfg::kDifficultyCount;
        audio_.PlaySfx(Sfx::Select);
        return;
    }
    if (!mi.confirm) return;

    audio_.PlaySfx(Sfx::Confirm);
    switch (cursor_) {
    case kTitleStart:                                                           // 決定した入力が 1P になる
        settings_.Save(settingsPath_);                                          // 選んだ難易度を保存
        Request(Scene::Playing, StartMode::New, &mi);
        break;
    case kTitleTutorial:
        Request(Scene::Playing, StartMode::Tutorial, &mi);
        break;
    case kTitleDifficulty:                                                      // 決定: カスタムなら編集画面へ、それ以外は次の難易度へ
        if (settings_.difficulty == cfg::kDifficultyCustom) OpenCustom(Scene::Title);
        else settings_.difficulty = (settings_.difficulty + 1) % cfg::kDifficultyCount;
        break;
    case kTitleSettings: OpenSettings(Scene::Title); break;
    case kTitleQuit:     settings_.Save(settingsPath_); PostQuitMessage(0); break;
    }
}

void App::UpdatePlaying(float dt, bool canInput)
{
    Input in[Game::MaxPlayers];
    bool pauseRequested = false;
    input_.Update(hwnd_, game_, settings_.keys, in, pauseRequested);    // 毎フレーム呼ぶ (参加/退出の判定を含む)

    // ポーズ: 操作があった時、またはウィンドウが前面でなくなった時
    if (canInput && game_.GetState() == State::Playing && (pauseRequested || GetForegroundWindow() != hwnd_)) {
        if (tutorial_ && pauseRequested) AdvanceTutorial({}, true);     // 「ポーズメニューを開こう」の手順
        audio_.PlaySfx(Sfx::Select);
        GoTo(Scene::Paused);
        return;
    }

    // 誰も参加していない間 (全員が退出/切断) は進行を止めて、参加を待つ
    if (fade_ != Fade::Out && game_.HumanCount() > 0) game_.Update(dt, in);
    const std::vector<GameEvent> events = PlayGameEvents();
    if (tutorial_) AdvanceTutorial(events, false);

    if (game_.GetState() == State::Playing) {
        resultTimer_ = 0.0f;
    } else if (fade_ == Fade::None) {                   // 脱線/ゴールを少し見せてから結果画面へ
        resultTimer_ += dt;
        if (resultTimer_ >= ui::kResultDelay)
            Request(game_.GetState() == State::Clear ? Scene::Clear : Scene::GameOver);
    }
}

// ---- チュートリアル ----
void App::StartTutorialProgress()
{
    tutorialStep_ = 0;
    tutorialMoveDist_ = 0.0f;
    tutorialHasLast_ = false;
}

// 出来事 (拾った / 預けた / 置いた など) と持ち物から、今の手順が達成されたか判定して、次へ進める
void App::AdvanceTutorial(const std::vector<GameEvent>& events, bool pauseRequested)
{
    if (tutorialStep_ >= kTutDone) return;                                  // 最後の「完了」では進まない

    auto has = [&](GameEvent e) {
        for (GameEvent x : events) if (x == e) return true;
        return false;
    };
    auto someoneHolds = [&](Item it) {
        for (int i = 0; i < Game::MaxPlayers; ++i)
            if (game_.PlayerActive(i) && game_.PlayerHeld(i).item == it && game_.PlayerHeld(i).count > 0) return true;
        return false;
    };

    bool done = false;
    switch (tutorialStep_) {
    case kTutMove:                                                          // 最初の参加者が歩いた距離を足していく
        for (int i = 0; i < Game::MaxPlayers; ++i) {
            if (!game_.PlayerActive(i)) continue;
            float x, z;
            game_.PlayerPosition(i, x, z);
            if (tutorialHasLast_) tutorialMoveDist_ += sqrtf((x - tutorialLastX_) * (x - tutorialLastX_) + (z - tutorialLastZ_) * (z - tutorialLastZ_));
            tutorialLastX_ = x; tutorialLastZ_ = z; tutorialHasLast_ = true;
            break;
        }
        done = tutorialMoveDist_ >= cfg::kTutorialMoveGoal;
        break;
    case kTutPickWood:     done = has(GameEvent::Harvest) && someoneHolds(Item::Wood); break;
    case kTutDepositWood:  done = has(GameEvent::Deposit);   break;
    case kTutPickIron:     done = has(GameEvent::Harvest) && someoneHolds(Item::Iron); break;
    case kTutDepositIron:  done = has(GameEvent::Deposit);   break;
    case kTutWaitCraft:    done = has(GameEvent::Craft);     break;           // レール作成車両が線路を作った
    case kTutTakeTracks:   done = someoneHolds(Item::Track); break;
    case kTutPlaceTrack:   done = has(GameEvent::PlaceTrack); break;
    case kTutPickWood2:    done = someoneHolds(Item::Wood);  break;           // 橋を架けるための木
    case kTutBuildBridge:  done = has(GameEvent::BuildBridge); break;
    case kTutDrop:         done = has(GameEvent::Drop);      break;
    case kTutPickUp:       done = has(GameEvent::Pickup);    break;
    case kTutPause:        done = pauseRequested;            break;
    default: break;
    }
    if (done) {
        ++tutorialStep_;
        audio_.PlaySfx(Sfx::Buy);                                           // 達成の音
    }
}

std::vector<GameEvent> App::PlayGameEvents()
{
    std::vector<GameEvent> events = game_.TakeEvents();
    for (GameEvent e : events) {
        switch (e) {
        case GameEvent::Harvest:     audio_.PlaySfx(Sfx::Harvest);  break;
        case GameEvent::PlaceTrack:  audio_.PlaySfx(Sfx::Place);    break;
        case GameEvent::BuildBridge: audio_.PlaySfx(Sfx::Bridge);   break;
        case GameEvent::Bolt:        audio_.PlaySfx(Sfx::Bolt);     break;
        case GameEvent::Deposit:     audio_.PlaySfx(Sfx::Deposit);  break;
        case GameEvent::Pickup:      audio_.PlaySfx(Sfx::Pickup);   break;
        case GameEvent::Craft:       audio_.PlaySfx(Sfx::Craft);    break;
        case GameEvent::Deny:        audio_.PlaySfx(Sfx::Deny);     break;
        case GameEvent::Drop:        audio_.PlaySfx(Sfx::Drop);     break;
        case GameEvent::Smash:       audio_.PlaySfx(Sfx::Smash);    break;
        case GameEvent::Collect:     audio_.PlaySfx(Sfx::Collect);  break;
        case GameEvent::Explosion:   audio_.PlaySfx(Sfx::Explosion); break;
        case GameEvent::BrakeCrystal: audio_.PlaySfx(Sfx::Brake);   break;
        case GameEvent::Pushed:      audio_.PlaySfx(Sfx::Pushed);   break;
        case GameEvent::Respawn:     audio_.PlaySfx(Sfx::Respawn);  break;
        case GameEvent::RushStart:   audio_.PlaySfx(Sfx::Rush);     break;
        case GameEvent::Clear:       audio_.PlayBgm(Bgm::None); audio_.PlaySfx(Sfx::Clear);    break;   // BGM を止めてジングル
        case GameEvent::GameOver:    audio_.PlayBgm(Bgm::None); audio_.PlaySfx(Sfx::GameOver); break;
        }
    }
    return events;
}

// 選んだ難易度を Game に渡す。カスタムの時は、数値と「初期強化」も渡す
void App::ApplyDifficulty()
{
    game_.SetDifficulty(settings_.difficulty, settings_.custom, settings_.customUpgrades);
}

// ---- ポーズ: RESUME / RETRY STAGE / SETTINGS / QUIT TO TITLE ----
void App::UpdatePaused(const MenuInput& mi)
{
    if (mi.pause || mi.cancel) {                        // Esc / P / Start / B で再開
        audio_.PlaySfx(Sfx::Back);
        GoTo(Scene::Playing, false);
        return;
    }
    MoveCursor(mi, kPauseItemCount);
    if (!mi.confirm) return;

    audio_.PlaySfx(Sfx::Confirm);
    switch (cursor_) {
    case kPauseResume:   GoTo(Scene::Playing, false);                 break;
    case kPauseRetry:    Request(Scene::Playing, StartMode::Retry);   break;
    case kPauseSettings: OpenSettings(Scene::Paused);                 break;
    case kPauseQuit:     Request(Scene::Title);                       break;
    }
}

// ---- 設定: 上下で項目を選び、左右で値を変える ----
void App::UpdateSettings(const MenuInput& mi)
{
    if (mi.cancel) {                                    // Esc / B で保存して戻る
        audio_.PlaySfx(Sfx::Back);
        CloseSettings();
        return;
    }
    MoveCursor(mi, kRowCount);

    const int dir = (mi.right ? 1 : 0) - (mi.left ? 1 : 0);     // 左右の入力 (-1, 0, +1)
    bool changed = false;
    auto toggle = [&](bool& value) {                            // ON/OFF の項目: 左右か決定で切り替え
        if (dir != 0 || mi.confirm) { value = !value; changed = true; }
    };
    auto stepVolume = [&](int& value) {                         // 音量の項目: 左右で 1段階ずつ
        const int next = std::min(std::max(value + dir, 0), cfg::audio::kVolumeSteps);
        if (dir != 0 && next != value) { value = next; changed = true; }
    };

    switch (cursor_) {
    case kRowFullscreen: toggle(settings_.fullscreen);      break;
    case kRowVsync:      toggle(settings_.vsync);           break;
    case kRowShowFps:    toggle(settings_.showFps);         break;
    case kRowLanguage:                                          // 言語: 左右か決定で English ⇄ 日本語
        if (dir != 0 || mi.confirm) {
            settings_.language = (settings_.language == Language::Japanese) ? Language::English : Language::Japanese;
            changed = true;
        }
        break;
    case kRowDifficulty:                                        // 難易度: 左右か決定で イージー → ノーマル → ハード → カスタム
        if (dir != 0 || mi.confirm) {
            settings_.difficulty = (settings_.difficulty + (dir != 0 ? dir : 1) + cfg::kDifficultyCount) % cfg::kDifficultyCount;
            changed = true;
        }
        break;
    case kRowCustom:                                            // カスタム難易度の編集画面へ
        if (mi.confirm) { audio_.PlaySfx(Sfx::Confirm); OpenCustom(Scene::Settings); return; }
        break;
    case kRowCpu1: case kRowCpu2: case kRowCpu3:                // CPU の役割: 左右か決定で なし → 採掘 → レール敷設 → 爆破
        if (dir != 0 || mi.confirm) {
            int& role = settings_.cpuRoles[cursor_ - kRowCpu1];
            role = (role + (dir != 0 ? dir : 1) + cfg::kCpuRoleKinds) % cfg::kCpuRoleKinds;
            changed = true;
        }
        break;
    case kRowMaster:     stepVolume(settings_.masterVolume); break;
    case kRowMusic:      stepVolume(settings_.musicVolume);  break;
    case kRowSfx:        stepVolume(settings_.sfxVolume);    break;
    case kRowKeyConfig:
        if (mi.confirm) {                                                   // キーコンフィグ画面へ
            audio_.PlaySfx(Sfx::Confirm);
            keyPage_ = kKeyPageKeyboard1;
            waitingKey_ = false;
            GoTo(Scene::KeyConfig);
            return;
        }
        break;
    case kRowReset:
        if (mi.confirm) { settings_.ResetToDefaults(); changed = true; }
        break;
    case kRowBack:
        if (mi.confirm) { audio_.PlaySfx(Sfx::Back); CloseSettings(); return; }
        break;
    }
    if (changed) {
        ApplySettings();
        audio_.PlaySfx(Sfx::Select);                    // 変更後の音量で確認音を鳴らす
    }
}

// ---- キーコンフィグ: 左右で対象の入力を切り替え、項目を決定すると「次に押したキー」を割り当てる ----
void App::CloseKeyConfig()
{
    settings_.Save(settingsPath_);
    waitingKey_ = false;
    GoTo(Scene::Settings);
    cursor_ = kRowKeyConfig;                                                // 開いた項目にカーソルを戻す
}

void App::UpdateKeyConfig(float dt, bool canInput)
{
    keyMessageTimer_ = std::max(0.0f, keyMessageTimer_ - dt);
    const bool padPage = (keyPage_ == kKeyPagePad);
    const int actionRows = padPage ? kPadActionCount : kKeyActionCount;    // 割り当てられる操作の数
    const int rowCount = actionRows + 2;                                   // + RESET + BACK
    KeyBindings& kb = settings_.keys;

    // ---- キー入力待ち: 次に押されたキー / ボタンを割り当てる (Esc で取りやめ) ----
    if (waitingKey_) {
        int vk = 0;
        unsigned button = 0;
        if (input_.CaptureKey(hwnd_, vk)) {
            if (vk == VK_ESCAPE) {
                waitingKey_ = false;
                audio_.PlaySfx(Sfx::Back);
            } else if (!padPage) {
                if (IsReservedKey(vk)) {                                    // 固定のキーは使えない
                    keyMessage_ = Str::KeyReserved;
                    keyMessageTimer_ = ui::kKeyMessageSeconds;
                    audio_.PlaySfx(Sfx::Deny);
                } else {
                    int* keys = kb.keyboard[keyPage_];
                    for (int act = 0; act < kKeyActionCount; ++act)         // 同じキーを使っている別の操作と入れ替える
                        if (act != cursor_ && keys[act] == vk) { keys[act] = keys[cursor_]; break; }
                    keys[cursor_] = vk;
                    waitingKey_ = false;
                    audio_.PlaySfx(Sfx::Confirm);
                }
            }
        }
        if (waitingKey_ && padPage && input_.CapturePadButton(button)) {
            for (int act = 0; act < kPadActionCount; ++act)
                if (act != cursor_ && kb.padButton[act] == button) { kb.padButton[act] = kb.padButton[cursor_]; break; }
            kb.padButton[cursor_] = button;
            waitingKey_ = false;
            audio_.PlaySfx(Sfx::Confirm);
        }
        return;                                                             // 待ち中はメニュー操作を読まない (押したキーを取りこぼさないため)
    }

    const MenuInput mi = input_.PollMenu(hwnd_, dt);
    if (!canInput) return;
    if (mi.cancel) { audio_.PlaySfx(Sfx::Back); CloseKeyConfig(); return; }

    MoveCursor(mi, rowCount);
    const int dir = (mi.right ? 1 : 0) - (mi.left ? 1 : 0);                // 左右: キーボード1 → キーボード2 → パッド
    if (dir != 0) {
        keyPage_ = (keyPage_ + dir + kKeyPageCount) % kKeyPageCount;
        const int newActionRows = (keyPage_ == kKeyPagePad) ? kPadActionCount : kKeyActionCount;
        cursor_ = std::min(cursor_, newActionRows + 1);                     // ページによって行数が違うので、はみ出さないように
        audio_.PlaySfx(Sfx::Select);
        return;
    }
    if (!mi.confirm) return;

    if (cursor_ < actionRows) {                                             // 操作を選んだ → 入力待ちへ
        waitingKey_ = true;
        audio_.PlaySfx(Sfx::Confirm);
    } else if (cursor_ == actionRows) {                                     // RESET: キー配置を全て初期値へ
        kb.ResetToDefaults();
        audio_.PlaySfx(Sfx::Confirm);
    } else {                                                                // BACK
        audio_.PlaySfx(Sfx::Back);
        CloseKeyConfig();
    }
}

// ---- カスタム難易度の編集: 基本設定の数値と、ゲーム開始時の強化 (初期強化) をゲーム内で決める ----
void App::OpenCustom(Scene from)
{
    customReturn_ = from;
    GoTo(Scene::CustomDifficulty);
}

void App::CloseCustom()
{
    settings_.Save(settingsPath_);
    GoTo(customReturn_);
    cursor_ = (customReturn_ == Scene::Title) ? (int)kTitleDifficulty : (int)kRowCustom;     // 開いた項目にカーソルを戻す
}

void App::UpdateCustom(const MenuInput& mi)
{
    if (mi.cancel) { audio_.PlaySfx(Sfx::Back); CloseCustom(); return; }
    MoveCursor(mi, kCustomRowCount);

    cfg::DifficultyParams& c = settings_.custom;
    int* levels = settings_.customUpgrades;
    const int dir = (mi.right ? 1 : 0) - (mi.left ? 1 : 0);

    if (dir != 0) {
        bool changed = true;
        switch (cursor_) {
        case kCustomRowStartSpeed: c.trainStartSpeed = StepFloat(c.trainStartSpeed, cfg::kCustomStartSpeed, dir); break;
        case kCustomRowAccel:      c.trainAccel      = StepFloat(c.trainAccel,      cfg::kCustomAccel,      dir); break;
        case kCustomRowStageStep:  c.stageSpeedStep  = StepFloat(c.stageSpeedStep,  cfg::kCustomStageStep,  dir); break;
        case kCustomRowBolts:
            c.boltCount = std::min(std::max(c.boltCount + dir * cfg::kCustomBoltStep, cfg::kCustomBoltMin), cfg::kCustomBoltMax);
            break;
        case kCustomRowObstacles:  c.obstacleScale   = StepFloat(c.obstacleScale,   cfg::kCustomObstacle,   dir); break;
        default:
            changed = false;
            if (cursor_ >= kCustomRowUpgradeFirst && cursor_ < kCustomRowUpgradeFirst + kUpgradeCount) {   // 初期強化のレベル
                const int i = cursor_ - kCustomRowUpgradeFirst;
                const UpgradeInfo& info = kUpgradeInfo[i];
                const bool locked = info.needs != Upgrade::Count && levels[(int)info.needs] == 0;          // 前提の車両が無い
                if (locked) { audio_.PlaySfx(Sfx::Deny); return; }
                const int next = std::min(std::max(levels[i] + dir, 0), info.maxLevel);
                if (next != levels[i]) {
                    levels[i] = next;
                    if (info.kind == UpgradeKind::Wagon && next == 0)                                     // 車両を外したら、その車両の強化も外す
                        for (int k = 0; k < kUpgradeCount; ++k)
                            if (kUpgradeInfo[k].needs == (Upgrade)i) levels[k] = 0;
                    changed = true;
                }
            }
            break;
        }
        if (changed) audio_.PlaySfx(Sfx::Select);
        return;
    }
    if (!mi.confirm) return;

    if (cursor_ == kCustomRowReset) {                                       // 初期値に戻す
        c = cfg::kDefaultCustom;
        for (int i = 0; i < kUpgradeCount; ++i) levels[i] = 0;
        audio_.PlaySfx(Sfx::Confirm);
    } else if (cursor_ == kCustomRowBack) {
        audio_.PlaySfx(Sfx::Back);
        CloseCustom();
    }
}

// ---- 結果画面 (ステージクリア / ゲームオーバー) ----
void App::UpdateResult(const MenuInput& mi)
{
    const bool cleared = (scene_ == Scene::Clear);
    if (mi.back) {                                                          // タイトルへ
        audio_.PlaySfx(Sfx::Back);
        Request(Scene::Title);
    } else if (mi.retry) {                                                  // 同じメンバーで今のステージをやり直す
        audio_.PlaySfx(Sfx::Confirm);
        Request(Scene::Playing, StartMode::Retry);
    } else if (mi.confirm) {
        audio_.PlaySfx(Sfx::Confirm);
        if (cleared) Request(Scene::Shop);                                  // クリア → 強化ショップへ (そこから次のステージへ)
        else         Request(Scene::Title);                                 // ゲームオーバー → タイトルへ
    }
}

void App::UpdateShop(const MenuInput& mi)
{
    // ページ: 人ごとのページ → 車両強化 → 車両追加。今のページの項目 + 操作 2つ (次のステージへ / タイトルへ)
    const std::vector<ShopPage> pages = ShopPages(game_);
    const int pageCount = (int)pages.size();
    shopPage_ = std::min(std::max(shopPage_, 0), pageCount - 1);         // 人が抜けてページが減っても はみ出さない
    const ShopPage page = pages[shopPage_];
    const std::vector<Upgrade> items = ShopItems(page.kind);
    const int itemCount = (int)items.size();
    MoveCursor(mi, itemCount + 2);

    // 左右でページ切替 (ページごとに項目の数が違うので、カーソルがはみ出さないようにする)
    const int dir = (mi.right ? 1 : 0) - (mi.left ? 1 : 0);
    if (dir != 0) {
        shopPage_ = (shopPage_ + dir + pageCount) % pageCount;
        cursor_ = std::min(cursor_, (int)ShopItems(pages[shopPage_].kind).size() + 1);
        audio_.PlaySfx(Sfx::Select);
        return;
    }
    if (!mi.confirm) return;

    if (cursor_ < itemCount) {                                              // 強化・車両を購入 (プレイヤーの強化は そのページのプレイヤーのボルトで)
        const int player = (page.kind == ShopPageKind::Player) ? page.player : -1;
        if (game_.BuyUpgrade(items[cursor_], player)) audio_.PlaySfx(Sfx::Buy);
        else                                          audio_.PlaySfx(Sfx::Deny);    // ボルト不足 / 最大レベル / 前提の車両が無い
        return;
    }
    audio_.PlaySfx(Sfx::Confirm);
    if (cursor_ == itemCount) Request(Scene::Playing, StartMode::Next);    // 次のステージへ (強化はそのまま続く)
    else                      Request(Scene::Title);
}

// ---------------------------------------------------------------------------
// 描画 (② 描画): 3Dのワールド → UI の2パス
// ---------------------------------------------------------------------------
void App::Render()
{
    if (IsIconic(hwnd_)) { Sleep(cfg::kMinimizedSleepMs); return; }   // 最小化中は描かない

    const float sky[4] = { cfg::kSkyColor.r, cfg::kSkyColor.g, cfg::kSkyColor.b, cfg::kOpaque };
    r_.BeginFrame(sky);

    // --- パス1: 3Dワールド (全シーン共通の背景) ---
    XMFLOAT3 eye, target;
    game_.Camera(eye, target);
    XMMATRIX view = XMMatrixLookAtLH(XMLoadFloat3(&eye), XMLoadFloat3(&target), XMVectorSet(0, 1, 0, 0));   // 上方向 = +Y
    XMMATRIX proj = XMMatrixPerspectiveFovLH(cfg::kFovY, (float)w_ / (float)h_, cfg::kNearZ, cfg::kFarZ);
    game_.Render(r_, mesh_);
    r_.Flush(view * proj, true, false, false);

    // --- パス2: UI (正射影 / ライティングなし / アルファブレンド) ---
    switch (scene_) {
    case Scene::Title:    DrawTitleUi();         break;
    case Scene::Settings: DrawSettingsUi();      break;
    case Scene::KeyConfig: DrawKeyConfigUi();    break;
    case Scene::CustomDifficulty: DrawCustomUi(); break;
    case Scene::Playing:  DrawPlayingUi();       break;
    case Scene::Paused:   DrawPausedUi();        break;
    case Scene::Clear:    DrawResultUi(true);    break;
    case Scene::Shop:     DrawShopUi();          break;
    case Scene::GameOver: DrawResultUi(false);   break;
    }

    if (settings_.showFps) {                                 // 画面右上に FPS
        char buf[kTextBufferSize];
        snprintf(buf, sizeof(buf), "FPS:%d", (int)(fps_ + cfg::kHalf));   // 四捨五入
        ui_.Text(r_, buf, ui_.Width() - ui_.TextWidth(buf, ui::kFpsPx) - ui::kFpsMargin, ui::kFpsMargin,
                 ui::kFpsPx, ToColor(ui::kColorGray));
    }
    if (fadeA_ > 0.0f)                                       // フェード用の暗幕 (最前面なので最後に Submit)
        ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), XMFLOAT4(0, 0, 0, fadeA_), ui::kZFade);
    r_.Flush(ui_.Projection(), false, true, true);

    r_.Present();
}

// 文字列そのものを縦に並べたメニュー。選んでいる項目は金色で「> 項目 <」と表示する
void App::DrawMenuTexts(const wchar_t* const* texts, int count, float topY)
{
    wchar_t buf[kTextBufferSize];
    for (int i = 0; i < count; ++i) {
        const bool selected = (i == cursor_);
        if (selected) swprintf_s(buf, L"> %ls <", texts[i]);
        else          swprintf_s(buf, L"%ls", texts[i]);
        ui_.TextCenter(r_, buf, topY + (float)i * ui::kMenuStep, ui::kMenuPx,
                       ToColor(selected ? ui::kColorGold : ui::kColorWhite));
    }
}

// 文字列の ID を並べたメニュー
void App::DrawMenu(const Str* items, int count, float topY)
{
    const wchar_t* texts[ui::kMaxMenuItems];
    for (int i = 0; i < count && i < ui::kMaxMenuItems; ++i) texts[i] = Tr(items[i]);
    DrawMenuTexts(texts, std::min(count, ui::kMaxMenuItems), topY);
}

void App::DrawTitleUi()
{
    if (titleUiHidden_) return;                                                  // メニューを消している間は、デモプレイだけを見せる
    ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kTitleDim), ui::kZDim);   // 背景を少し暗くする

    ui_.TextCenter(r_, "LAY", ui::kTitleLogoY, ui::kTitleLogoPx, ToColor(ui::kColorGold));    // ロゴは両言語とも同じ
    ui_.TextCenter(r_, Tr(Str::TitleSubtitle), ui::kTitleSubY, ui::kTitleSubPx, ToColor(ui::kColorWhite));

    // メニュー: 難易度の行は「難易度: ノーマル」のように今の値を見せる (左右で変更、カスタムは決定で編集)
    wchar_t rows[kTitleItemCount][kTextBufferSize];
    const wchar_t* texts[kTitleItemCount];
    for (int i = 0; i < kTitleItemCount; ++i) {
        if (i == kTitleDifficulty)
            swprintf_s(rows[i], L"%ls: %ls", Tr(Str::RowDifficulty), Tr(kDifficultyNames[settings_.difficulty]));
        else
            swprintf_s(rows[i], L"%ls", Tr(kTitleItems[i]));
        texts[i] = rows[i];
    }
    DrawMenuTexts(texts, kTitleItemCount, ui::kMenuTopY);

    ui_.TextCenter(r_, Tr(Str::TitleHint1), ui::kTitleHint1Y, ui::kTitleHintPx, ToColor(ui::kColorGray));
    ui_.TextCenter(r_, Tr(Str::TitleHint2), ui::kTitleHint2Y, ui::kTitleHintPx, ToColor(ui::kColorGray));
    ui_.TextCenter(r_, Tr(Str::TitleHintUi), ui::kTitleHint3Y, ui::kTitleHintPx, ToColor(ui::kColorGray));
}

void App::DrawPlayingUi()
{
    wchar_t buf[kTextBufferSize];

    // ---- 大きな表示 (最優先で先に出す) ----
    // 誰も参加していない時は参加を促す
    if (game_.HumanCount() == 0 && BlinkOn(time_))
        ui_.TextCenter(r_, Tr(Str::JoinPrompt), ui::kBannerY, ui::kJoinPromptPx, ToColor(ui::kColorWhite));

    // ステージ開始直後は「STAGE n」 (チュートリアルでは出さない)
    if (!tutorial_ && game_.GetState() == State::Playing && time_ < ui::kStageBannerTime) {
        swprintf_s(buf, Tr(Str::BannerStage), game_.Stage());
        ui_.TextCenter(r_, buf, ui::kBannerY, ui::kBannerPx, ToColor(ui::kColorWhite));
    }

    // 線路がゴールまで繋がり、列車が全速力で向かっている間「GOAL RUSH!!」(脈動する)
    if (game_.IsRushing()) {
        const float pulse = cfg::upgrade::kBaseMultiplier + ui::kBannerPulseAmp * sinf(time_ * ui::kBannerPulseSpeed);
        ui_.TextCenter(r_, Tr(Str::BannerRush), ui::kBannerY, ui::kBannerPx * pulse, ToColor(ui::kColorGold));
    }

    // 終了直後 (結果画面に切り替わるまでの間)
    if (game_.GetState() == State::GameOver)
        ui_.TextCenter(r_, Tr(Str::BannerDerailed), ui::kBannerY, ui::kBannerPx, ToColor(ui::kColorRed));
    else if (game_.GetState() == State::Clear)
        ui_.TextCenter(r_, Tr(Str::BannerGoal), ui::kBannerY, ui::kBannerPx, ToColor(ui::kColorGold));

    // チュートリアルの案内 (今やること)
    if (tutorial_) DrawTutorialPanel();

    // ---- HUD ----
    // チームの状態: 貨物車両の中身 (木・鉄 / 積載量)
    swprintf_s(buf, Tr(Str::HudLine1),
               game_.Stage(), game_.Wood(), game_.CargoCapacity(), game_.Iron(), game_.CargoCapacity());
    ui_.Text(r_, buf, ui::kHudX, ui::kHudLine1Y, ui::kHudLine1Px, ToColor(ui::kColorWhite));

    // レール作成車両の線路 / 線路の長さ / 列車 / ボルト (ショップで使える数)
    swprintf_s(buf, Tr(Str::HudLine2),
               game_.Tracks(), game_.CrafterCapacity(), game_.PathLength(), game_.TrainSpeed(), game_.TrainBolts(), game_.PlayerBolts());
    ui_.Text(r_, buf, ui::kHudX, ui::kHudLine2Y, ui::kHudLine2Px, ToColor(ui::kColorGray));

    // 列車の状態: 減速中 (ブレーキ結晶 / 橋) とダイナマイトの本数
    {
        wchar_t status[kTextBufferSize] = L"";
        size_t used = 0;
        const size_t capacity = sizeof(status) / sizeof(status[0]);
        if (game_.SlowSeconds() > 0.0f) {
            const int n = swprintf_s(status + used, capacity - used, Tr(Str::HudBrake), (int)ceilf(game_.SlowSeconds()));
            if (n > 0) used += (size_t)n;
        }
        if (game_.OnBridge()) {
            const int n = swprintf_s(status + used, capacity - used, L"%ls", Tr(Str::HudBridge));
            if (n > 0) used += (size_t)n;
        }
        if (game_.HasWagon(Wagon::Dynamite)) {
            const int n = swprintf_s(status + used, capacity - used, Tr(Str::HudDynamite),
                                     game_.DynamiteStock(), game_.DynamiteCapacity());
            if (n > 0) used += (size_t)n;
        }
        if (used > 0) {
            const bool slowed = game_.SlowSeconds() > 0.0f || game_.OnBridge();
            ui_.Text(r_, status, ui::kHudX, ui::kHudLine3Y, ui::kHudLine3Px,
                     ToColor(slowed ? ui::kColorCyan : ui::kColorGray));
        }
    }

    // プレイヤーごとの持ち物: [プレイヤー色] P1  [持ち物の色] 木 x2/3
    float rowY = ui::kHudPlayerTopY;
    for (int i = 0; i < Game::MaxPlayers; ++i) {
        if (!game_.PlayerActive(i)) continue;
        const HeldItem held = game_.PlayerHeld(i);
        Str itemName; cfg::Rgb itemColor;
        ItemInfo(held.item, itemName, itemColor);

        float x = ui::kHudX;
        ui_.Rect(r_, x, rowY, ui::kHudSwatchSize, ui::kHudSwatchSize, ToColor(cfg::kPlayerColors[i]), ui::kZText);
        x += ui::kHudSwatchSize + ui::kHudSwatchGap;

        if (game_.PlayerIsCpu(i)) swprintf_s(buf, Tr(Str::HudCpuLabel), i + 1);
        else                      swprintf_s(buf, L"P%d", i + 1);
        ui_.Text(r_, buf, x, rowY, ui::kHudPlayerPx, ToColor(ui::kColorWhite));
        x += ui_.TextWidth(buf, ui::kHudPlayerPx) + ui::kHudSwatchGap;

        ui_.Rect(r_, x, rowY, ui::kHudSwatchSize, ui::kHudSwatchSize, ToColor(itemColor), ui::kZText);
        x += ui::kHudSwatchSize + ui::kHudSwatchGap;

        if (held.item == Item::None) swprintf_s(buf, L"%ls", Tr(itemName));
        else                         swprintf_s(buf, Tr(Str::HudHeld), Tr(itemName), held.count, game_.CarryMax(i));
        if (game_.PlayerIsCpu(i)) {                                         // CPU は役割も出す
            wchar_t extra[kTextBufferSize];
            swprintf_s(extra, L"  %ls", Tr(kCpuRoleNames[(int)game_.PlayerRole(i)]));
            wcscat_s(buf, extra);
        }
        ui_.Text(r_, buf, x, rowY, ui::kHudPlayerPx,
                 ToColor(held.item == Item::None ? ui::kColorGray : ui::kColorWhite));
        rowY += ui::kHudPlayerStep;
    }

    // 操作のヒント (画面下。今のキー配置を表示する。下の行から順に積む)
    const KeyBindings& kb = settings_.keys;
    const int kA = (int)KeyAction::Action, kP = (int)KeyAction::Place, kD = (int)KeyAction::Drop;
    wchar_t hints[4][kTextBufferSize];
    swprintf_s(hints[0], Tr(Str::HudHintAction), KeyName(kb.keyboard[0][kA]).c_str(), KeyName(kb.keyboard[1][kA]).c_str(),
               PadButtonName(kb.padButton[0]).c_str());
    swprintf_s(hints[1], Tr(Str::HudHintPlace),  KeyName(kb.keyboard[0][kP]).c_str(), KeyName(kb.keyboard[1][kP]).c_str(),
               PadButtonName(kb.padButton[1]).c_str());
    swprintf_s(hints[2], Tr(Str::HudHintDrop),   KeyName(kb.keyboard[0][kD]).c_str(), KeyName(kb.keyboard[1][kD]).c_str(),
               PadButtonName(kb.padButton[2]).c_str());
    swprintf_s(hints[3], L"%ls", Tr(Str::HudHintJoin));
    const int hintCount = 4;
    for (int i = 0; i < hintCount; ++i) {
        const float y = ui_.Height() - ui::kHudBottomMargin - ui::kHudHintStep * (float)(hintCount - 1 - i);
        ui_.Text(r_, hints[i], ui::kHudX, y, ui::kHudLine2Px, ToColor(ui::kColorGray));
    }
}

// キーコンフィグ: 上に 対象の入力 (3種類) のタブ、下に 操作ごとの割り当て
void App::DrawKeyConfigUi()
{
    ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kSettingsDim), ui::kZDim);
    ui_.TextCenter(r_, Tr(Str::KeyConfigTitle), ui::kKeyTitleY, ui::kKeyTitlePx, ToColor(ui::kColorGold));

    // タブ (選んでいる入力だけ金色)
    float totalW = ui::kKeyTabGap * (float)(kKeyPageCount - 1);
    for (int i = 0; i < kKeyPageCount; ++i) totalW += ui_.TextWidth(Tr(kKeyPageNames[i]), ui::kKeyTabPx);
    float tabX = (ui_.Width() - totalW) * cfg::kHalf;
    for (int i = 0; i < kKeyPageCount; ++i) {
        ui_.Text(r_, Tr(kKeyPageNames[i]), tabX, ui::kKeyTabY, ui::kKeyTabPx,
                 ToColor(i == keyPage_ ? ui::kColorGold : ui::kColorBarOff));
        tabX += ui_.TextWidth(Tr(kKeyPageNames[i]), ui::kKeyTabPx) + ui::kKeyTabGap;
    }

    // 操作の一覧
    const bool padPage = (keyPage_ == kKeyPagePad);
    const int actionRows = padPage ? kPadActionCount : kKeyActionCount;
    const int firstPadAction = (int)KeyAction::Action;                      // パッドで変えられる操作の先頭
    const KeyBindings& kb = settings_.keys;
    const float panelX = (ui_.Width() - ui::kKeyPanelWidth) * cfg::kHalf;
    const float px = ui::kKeyTextPx;

    for (int row = 0; row < actionRows + 2; ++row) {
        const float y = ui::kKeyRowTopY + (float)row * ui::kKeyRowStep;
        const bool selected = (row == cursor_);
        const XMFLOAT4 color = ToColor(selected ? ui::kColorGold : ui::kColorWhite);
        if (selected) ui_.Text(r_, L">", panelX - ui_.MarkerWidth(px), y, px, color);

        if (row < actionRows) {
            ui_.Text(r_, Tr(kKeyActionNames[padPage ? firstPadAction + row : row]), panelX, y, px, color);
            if (waitingKey_ && selected) {                                   // 入力待ちは点滅
                if (BlinkOn(time_))
                    ui_.Text(r_, Tr(padPage ? Str::KeyPressButton : Str::KeyPressKey), panelX + ui::kKeyValueOffset, y, px, color);
            } else {
                const std::string name = padPage ? PadButtonName(kb.padButton[row]) : KeyName(kb.keyboard[keyPage_][row]);
                ui_.Text(r_, name.c_str(), panelX + ui::kKeyValueOffset, y, px, color);
            }
        } else {
            ui_.Text(r_, Tr(row == actionRows ? Str::RowReset : Str::CommonBack), panelX, y, px, color);
        }
    }

    // メッセージ / ヒント
    if (keyMessageTimer_ > 0.0f)
        ui_.TextCenter(r_, Tr(keyMessage_), ui::kKeyMessageY, ui::kHintPx, ToColor(ui::kColorRed));
    else
        ui_.TextCenter(r_, Tr(Str::KeyNote), ui::kKeyMessageY, ui::kHintPx, ToColor(ui::kColorGray));
    ui_.TextCenter(r_, Tr(Str::KeyHint), ui::kKeyHintY, ui::kHintPx, ToColor(ui::kColorGray));
}

// チュートリアルの案内パネル: ステップ番号と、今やること
void App::DrawTutorialPanel()
{
    ui_.Rect(r_, 0, ui::kTutorialPanelY, ui_.Width(), ui::kTutorialPanelH, ToColor(ui::kTutorialDim), ui::kZDim);
    wchar_t buf[kTextBufferSize];
    swprintf_s(buf, Tr(Str::TutorialLabel), std::min(tutorialStep_ + 1, (int)kTutorialStepCount), (int)kTutorialStepCount);
    ui_.TextCenter(r_, buf, ui::kTutorialLabelY, ui::kTutorialLabelPx, ToColor(ui::kColorGold));
    ui_.TextCenter(r_, Tr(kTutorialTexts[std::min(tutorialStep_, (int)kTutorialStepCount - 1)]),
                   ui::kTutorialTextY, ui::kTutorialTextPx, ToColor(ui::kColorWhite));
}

// カスタム難易度の編集: 行が多いので、カーソルに合わせてスクロールする一覧
void App::DrawCustomUi()
{
    ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kSettingsDim), ui::kZDim);
    ui_.TextCenter(r_, Tr(Str::CustomTitle), ui::kCustomTitleY, ui::kCustomTitlePx, ToColor(ui::kColorGold));

    wchar_t buf[kTextBufferSize];
    // 今いる区分の見出しと、行の番号
    const bool inUpgrades = cursor_ >= kCustomRowUpgradeFirst;
    ui_.Text(r_, Tr(inUpgrades ? Str::CustomSectionUpgrades : Str::CustomSectionParams),
             (ui_.Width() - ui::kCustomPanelWidth) * cfg::kHalf, ui::kCustomSectionY, ui::kCustomSectionPx, ToColor(ui::kColorGreen));
    swprintf_s(buf, Tr(Str::CustomRowCount), cursor_ + 1, (int)kCustomRowCount);
    ui_.Text(r_, buf, (ui_.Width() + ui::kCustomPanelWidth) * cfg::kHalf - ui_.TextWidth(buf, ui::kCustomTextPx), ui::kCustomCountY,
             ui::kCustomTextPx, ToColor(ui::kColorGray));

    // カーソルが見える範囲に収まるようにスクロール
    const int visible = std::min(ui::kCustomVisibleRows, (int)kCustomRowCount);
    const int first = std::min(std::max(cursor_ - visible / 2, 0), (int)kCustomRowCount - visible);

    const cfg::DifficultyParams& c = settings_.custom;
    const float panelX = (ui_.Width() - ui::kCustomPanelWidth) * cfg::kHalf;
    const float px = ui::kCustomTextPx;

    for (int n = 0; n < visible; ++n) {
        const int row = first + n;
        const float y = ui::kCustomTopY + (float)n * ui::kCustomRowStep;
        const bool selected = (row == cursor_);
        const float valueX = panelX + ui::kCustomValueOffset;

        // 初期強化の行: 前提の車両が無いものは暗く表示
        const int upIndex = row - kCustomRowUpgradeFirst;
        const bool isUpgrade = upIndex >= 0 && upIndex < kUpgradeCount;
        bool locked = false;
        if (isUpgrade) {
            const Upgrade needs = kUpgradeInfo[upIndex].needs;
            locked = needs != Upgrade::Count && settings_.customUpgrades[(int)needs] == 0;
        }
        const XMFLOAT4 color = ToColor(selected ? ui::kColorGold : (locked ? ui::kColorBarOff : ui::kColorWhite));
        if (selected) ui_.Text(r_, L">", panelX - ui_.MarkerWidth(px), y, px, color);

        if (row < kCustomRowUpgradeFirst) {                                   // 基本設定
            ui_.Text(r_, Tr(kCustomParamLabels[row]), panelX, y, px, color);
            switch (row) {
            case kCustomRowStartSpeed: swprintf_s(buf, Tr(Str::CustomValueSpeed), c.trainStartSpeed); break;
            case kCustomRowAccel:      swprintf_s(buf, Tr(Str::CustomValueAccel), c.trainAccel);      break;
            case kCustomRowStageStep:  swprintf_s(buf, Tr(Str::CustomValueSpeed), c.stageSpeedStep);  break;
            case kCustomRowBolts:      swprintf_s(buf, Tr(Str::CustomValueCount), c.boltCount);       break;
            default:                   swprintf_s(buf, Tr(Str::CustomValuePercent),
                                                  (int)(c.obstacleScale * (float)cfg::kPercent + cfg::kHalf)); break;
            }
            ui_.Text(r_, buf, valueX, y, px, color);
        } else if (isUpgrade) {                                               // 初期強化: レベルバー + Lv
            const UpgradeInfo& info = kUpgradeInfo[upIndex];
            ui_.Text(r_, Tr(info.name), panelX, y, px, color);
            const int level = settings_.customUpgrades[upIndex];
            const cfg::Rgb& on = (info.kind == UpgradeKind::Player) ? ui::kColorGold
                               : (info.kind == UpgradeKind::Train)  ? ui::kColorGreen : ui::kColorCyan;
            for (int k = 0; k < info.maxLevel; ++k)
                ui_.Rect(r_, valueX + (float)k * (ui::kShopCellW + ui::kShopCellGap), y,
                         ui::kShopCellW, ui::kShopCellH, ToColor(k < level ? on : ui::kColorBarOff), ui::kZText);
            if (locked) {
                ui_.Text(r_, Tr(Str::ShopLocked), valueX + (float)info.maxLevel * (ui::kShopCellW + ui::kShopCellGap) + ui::kVolumeNumberGap,
                         y, px, ToColor(ui::kColorRed));
            } else {
                swprintf_s(buf, Tr(Str::CustomLevel), level, info.maxLevel);
                ui_.Text(r_, buf, valueX + (float)info.maxLevel * (ui::kShopCellW + ui::kShopCellGap) + ui::kVolumeNumberGap,
                         y, px, color);
            }
        } else {                                                              // RESET / BACK
            ui_.Text(r_, Tr(row == kCustomRowReset ? Str::RowReset : Str::CommonBack), panelX, y, px, color);
        }
    }
    ui_.TextCenter(r_, Tr(Str::CustomHint), ui::kCustomHintY, ui::kHintPx, ToColor(ui::kColorGray));
}

void App::DrawPausedUi()
{
    // ゲーム画面 (止まったまま) の上に暗幕とメニュー
    ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kPauseDim), ui::kZDim);
    ui_.TextCenter(r_, Tr(Str::PauseTitle), ui::kPauseTitleY, ui::kPauseTitlePx, ToColor(ui::kColorWhite));
    DrawMenu(kPauseItems, kPauseItemCount, ui::kPauseMenuTopY);
    ui_.TextCenter(r_, Tr(Str::PauseHint), ui::kPauseHintY, ui::kHintPx, ToColor(ui::kColorGray));
}

// 音量バー: 1段階 = 1マス。選んでいる項目は金色、数字も添える
void App::DrawVolumeBar(float x, float y, int value, bool selected)
{
    const cfg::Rgb& on = selected ? ui::kColorGold : ui::kColorWhite;
    for (int k = 0; k < cfg::audio::kVolumeSteps; ++k) {
        const float cx = x + (float)k * (ui::kVolumeCellW + ui::kVolumeCellGap);
        ui_.Rect(r_, cx, y, ui::kVolumeCellW, ui::kVolumeCellH, ToColor(k < value ? on : ui::kColorBarOff), ui::kZText);
    }
    wchar_t buf[kTextBufferSize];
    swprintf_s(buf, L"%d", value);
    ui_.Text(r_, buf, x + (float)cfg::audio::kVolumeSteps * (ui::kVolumeCellW + ui::kVolumeCellGap) + ui::kVolumeNumberGap,
             y, ui::kSettingsTextPx, ToColor(on));
}

void App::DrawSettingsUi()
{
    ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kSettingsDim), ui::kZDim);
    ui_.TextCenter(r_, Tr(Str::SettingsTitle), ui::kSettingsTitleY, ui::kSettingsTitlePx, ToColor(ui::kColorGold));

    const float panelX = (ui_.Width() - ui::kSettingsPanelWidth) * cfg::kHalf;     // 項目の並びを画面中央に置く
    const float px = ui::kSettingsTextPx;
    for (int row = 0; row < kRowCount; ++row) {
        const float y = ui::kSettingsTopY + (float)row * ui::kSettingsRowStep;
        const bool selected = (row == cursor_);
        const XMFLOAT4 color = ToColor(selected ? ui::kColorGold : ui::kColorWhite);

        if (selected) ui_.Text(r_, L">", panelX - ui_.MarkerWidth(px), y, px, color);   // 選択中の印
        if (row >= kRowCpu1 && row <= kRowCpu3) {                            // 「CPU 1」のように番号をつける
            wchar_t label[kTextBufferSize];
            swprintf_s(label, Tr(Str::RowCpu), row - kRowCpu1 + 1);
            ui_.Text(r_, label, panelX, y, px, color);
        } else {
            ui_.Text(r_, Tr(kRowLabels[row]), panelX, y, px, color);
        }

        const float valueX = panelX + ui::kSettingsValueOffset;
        switch (row) {
        case kRowFullscreen: ui_.Text(r_, Tr(settings_.fullscreen ? Str::CommonOn : Str::CommonOff), valueX, y, px, color); break;
        case kRowVsync:      ui_.Text(r_, Tr(settings_.vsync      ? Str::CommonOn : Str::CommonOff), valueX, y, px, color); break;
        case kRowShowFps:    ui_.Text(r_, Tr(settings_.showFps    ? Str::CommonOn : Str::CommonOff), valueX, y, px, color); break;
        case kRowLanguage:   ui_.Text(r_, Tr(settings_.language == Language::Japanese ? Str::LangJapanese : Str::LangEnglish),
                                      valueX, y, px, color); break;
        case kRowDifficulty: ui_.Text(r_, Tr(kDifficultyNames[settings_.difficulty]), valueX, y, px, color); break;
        case kRowCpu1: case kRowCpu2: case kRowCpu3:
            ui_.Text(r_, Tr(kCpuRoleNames[settings_.cpuRoles[row - kRowCpu1]]), valueX, y, px, color); break;
        case kRowMaster:     DrawVolumeBar(valueX, y, settings_.masterVolume, selected); break;
        case kRowMusic:      DrawVolumeBar(valueX, y, settings_.musicVolume,  selected); break;
        case kRowSfx:        DrawVolumeBar(valueX, y, settings_.sfxVolume,    selected); break;
        default: break;                                      // KEY CONFIG / RESET / BACK は値なし
        }
    }
    ui_.TextCenter(r_, Tr(Str::SettingsHint), ui::kSettingsHintY, ui::kHintPx, ToColor(ui::kColorGray));
}

// 強化ショップ: 上のタブ (人ごと / 車両強化 / 車両追加) を左右で切り替え、
// 下に そのページの強化を並べる。プレイヤーの強化はプレイヤーごと (そのプレイヤーのボルト)、車両は列車用ボルトで買う
void App::DrawShopUi()
{
    ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kSettingsDim), ui::kZDim);
    ui_.TextCenter(r_, Tr(Str::ShopTitle), ui::kShopTitleY, ui::kShopTitlePx, ToColor(ui::kColorGold));

    const std::vector<ShopPage> pages = ShopPages(game_);
    const int pageCount = (int)pages.size();
    const int pageIndex = std::min(std::max(shopPage_, 0), pageCount - 1);
    const ShopPage page = pages[pageIndex];
    const bool playerPage = (page.kind == ShopPageKind::Player);
    const int player = playerPage ? page.player : -1;

    wchar_t buf[kTextBufferSize];
    // 今のページで使うボルト (プレイヤーのページ = そのプレイヤーのボルト / それ以外 = 列車用ボルト)
    if (playerPage) swprintf_s(buf, Tr(Str::ShopBoltsPlayer), game_.PlayerBolts());     // 全員で共有
    else            swprintf_s(buf, Tr(Str::ShopBoltsTrain), game_.TrainBolts());
    ui_.TextCenter(r_, buf, ui::kShopBoltsY, ui::kShopBoltsPx,
                   ToColor(playerPage ? ui::kColorGreen : ui::kColorGold));

    // ページのタブ (今のページだけ金色)
    wchar_t names[kMaxShopPages][kTextBufferSize];
    float totalW = ui::kShopTabGap * (float)(pageCount - 1);
    for (int i = 0; i < pageCount; ++i) {
        if (pages[i].kind == ShopPageKind::Player) swprintf_s(names[i], Tr(Str::ShopPagePlayer), pages[i].player + 1);
        else swprintf_s(names[i], L"%ls", Tr(pages[i].kind == ShopPageKind::WagonUpgrades ? Str::ShopPageWagonUpgrades : Str::ShopPageWagons));
        totalW += ui_.TextWidth(names[i], ui::kShopTabPx);
    }
    float tabX = (ui_.Width() - totalW) * cfg::kHalf;
    for (int i = 0; i < pageCount; ++i) {
        ui_.Text(r_, names[i], tabX, ui::kShopTabY, ui::kShopTabPx, ToColor(i == pageIndex ? ui::kColorGold : ui::kColorBarOff));
        tabX += ui_.TextWidth(names[i], ui::kShopTabPx) + ui::kShopTabGap;
    }

    const std::vector<Upgrade> items = ShopItems(page.kind);
    const float panelX = (ui_.Width() - ui::kShopPanelWidth) * cfg::kHalf;  // 項目の並びを画面中央に置く
    const float px = ui::kShopTextPx;
    float y = ui::kShopTopY;

    for (int i = 0; i < (int)items.size(); ++i) {
        const Upgrade u = items[i];
        const UpgradeInfo& info = kUpgradeInfo[(int)u];
        const bool selected = (cursor_ == i);
        const bool available = game_.IsUpgradeAvailable(u);                 // 前提の車両を持っているか
        const XMFLOAT4 color = ToColor(selected ? ui::kColorGold : (available ? ui::kColorWhite : ui::kColorBarOff));

        if (selected) ui_.Text(r_, L">", panelX - ui_.MarkerWidth(px), y, px, color);   // 選択中の印
        ui_.Text(r_, Tr(info.name), panelX, y, px, color);

        // レベルバー (1マス = 1レベル)
        const int level = game_.UpgradeLevel(u, player);
        const cfg::Rgb& on = (info.kind == UpgradeKind::Player) ? ui::kColorGold
                           : (info.kind == UpgradeKind::Train)  ? ui::kColorGreen : ui::kColorCyan;
        for (int k = 0; k < info.maxLevel; ++k)
            ui_.Rect(r_, panelX + ui::kShopBarOffset + (float)k * (ui::kShopCellW + ui::kShopCellGap), y,
                     ui::kShopCellW, ui::kShopCellH, ToColor(k < level ? on : ui::kColorBarOff), ui::kZText);

        // 右端: 最大 / 購入済み / 前提の車両が無い / 値段 (買えれば白、ボルト不足なら赤)
        const int cost = game_.UpgradeCost(u, player);
        const float costX = panelX + ui::kShopCostOffset;
        if (cost < 0) {
            ui_.Text(r_, Tr(info.kind == UpgradeKind::Wagon ? Str::ShopOwned : Str::ShopMax), costX, y, px,
                     ToColor(ui::kColorGreen));
        } else if (!available) {
            ui_.Text(r_, Tr(Str::ShopLocked), costX, y, px, ToColor(ui::kColorRed));
        } else {
            swprintf_s(buf, Tr(Str::ShopCost), cost);
            ui_.Text(r_, buf, costX, y, px, ToColor(game_.CanBuy(u, player) ? ui::kColorWhite : ui::kColorRed));
        }
        y += ui::kShopRowStep;
    }

    y += ui::kShopRowStep * cfg::kHalf;                                     // 強化と操作の間を少し空ける
    const Str actions[] = { Str::ShopStart, Str::CommonQuitToTitle };
    for (int action = 0; action < 2; ++action) {
        const bool selected = (cursor_ == (int)items.size() + action);
        const XMFLOAT4 color = ToColor(selected ? ui::kColorGold : ui::kColorWhite);
        if (selected) ui_.Text(r_, L">", panelX - ui_.MarkerWidth(px), y, px, color);
        ui_.Text(r_, Tr(actions[action]), panelX, y, px, color);
        y += ui::kShopRowStep;
    }

    // 選んでいる強化の説明と、今の性能
    if (cursor_ < (int)items.size()) {
        wchar_t now[kTextBufferSize];
        CurrentValueText(game_, items[cursor_], player, now, kTextBufferSize);
        swprintf_s(buf, Tr(Str::ShopDesc), Tr(kUpgradeInfo[(int)items[cursor_]].effect), now);
        ui_.TextCenter(r_, buf, ui::kShopDescY, ui::kHintPx, ToColor(ui::kColorWhite));
    }
    ui_.TextCenter(r_, Tr(Str::ShopHint), ui::kShopHintY, ui::kHintPx, ToColor(ui::kColorGray));
}

void App::DrawResultUi(bool clear)
{
    wchar_t buf[kTextBufferSize];

    if (clear) {
        ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kClearDim), ui::kZDim);
        ui_.TextCenter(r_, Tr(Str::ResultClear), ui::kResultTitleY, ui::kResultTitlePx, ToColor(ui::kColorGold));
        swprintf_s(buf, Tr(Str::ResultTracks), game_.PathLength());
        ui_.TextCenter(r_, buf, ui::kResultLine1Y, ui::kResultLine1Px, ToColor(ui::kColorGreen));
    } else {
        ui_.Rect(r_, 0, 0, ui_.Width(), ui_.Height(), ToColor(ui::kOverDim), ui::kZDim);
        ui_.TextCenter(r_, Tr(Str::ResultOver), ui::kResultTitleY, ui::kResultTitlePx, ToColor(ui::kColorRed));
        swprintf_s(buf, Tr(Str::ResultDistance), game_.PathLength());
        ui_.TextCenter(r_, buf, ui::kResultLine1Y, ui::kResultLine1Px, ToColor(ui::kColorWhite));
    }

    swprintf_s(buf, Tr(Str::ResultBolts), game_.TrainBolts(), game_.PlayerBolts());
    ui_.TextCenter(r_, buf, ui::kResultLine2Y, ui::kResultLine2Px, ToColor(ui::kColorGold));
    swprintf_s(buf, Tr(Str::ResultScore), game_.Score());
    ui_.TextCenter(r_, buf, ui::kResultLine3Y, ui::kResultLine3Px, ToColor(ui::kColorWhite));
    swprintf_s(buf, Tr(Str::ResultStagePlayers), game_.Stage(), game_.PlayerCount(), Tr(kDifficultyNames[game_.Difficulty()]));
    ui_.TextCenter(r_, buf, ui::kResultLine4Y, ui::kResultLine4Px, ToColor(ui::kColorGray));

    if (BlinkOn(time_))
        ui_.TextCenter(r_, Tr(clear ? Str::ResultPromptClear : Str::ResultPromptOver),
                       ui::kResultPromptY, ui::kResultPromptPx, ToColor(ui::kColorWhite));
}
