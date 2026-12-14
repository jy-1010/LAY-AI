#pragma once
#include <string>
#include <vector>
#include "Renderer.h"
#include "Game.h"
#include "Input.h"
#include "Ui.h"
#include "Audio.h"
#include "Settings.h"

// シーン遷移:
//   Title ──START──▶ Playing(ステージ1) ──(列車が終端に到達)──▶ Clear / GameOver
//                                                    Clear ──▶ Shop (ボルトで強化) ──▶ 次のステージ
//     │  ▲               │  ▲  ▲                                    │
//     │  │          Esc/Start│  └─ Clear: Enter / A = 次のステージ ──┤
//     │  │               ▼  │     R / Y = 今のステージをやり直す ────┤
//     │  │            Paused ───RETRY / QUIT TO TITLE                │
//     │  └─────────── Clear: T / Back,  GameOver: Enter / A ─────────┘
//     └──SETTINGS──▶ Settings ◀──SETTINGS── Paused     (戻ると元の画面へ)
//   大きな遷移 (タイトル⇄ゲーム⇄結果) は「暗転 → シーン切替 → 明転」、
//   メニューの出し入れ (ポーズ / 設定) は即座に切り替える。
class App {
public:
    bool Init(HWND hwnd, UINT w, UINT h);       // ①ロード: 描画器・メッシュ・UI・設定・サウンド・ゲームの準備
    void Update(float dt, float realDt);        // シーンごとの更新 (dt = 上限付きの経過時間, realDt = 実際の経過時間)
    void Render();                              // ②描画: 3Dワールド → UI の2パス
    const std::wstring& LastError() const { return err_; }

private:
    enum class Scene { Title, Settings, KeyConfig, CustomDifficulty, Playing, Paused, Clear, Shop, GameOver };
    enum class Fade  { None, Out, In };         // Out = 暗転中, In = 明転中
    // Playing の始め方: 最初から / 次のステージ / 今のステージをやり直す
    enum class StartMode { New, Next, Retry, Tutorial };   // Tutorial = チュートリアルの専用ステージ

    // ---- 遷移 ----
    void Request(Scene next, StartMode mode = StartMode::New, const MenuInput* mi = nullptr);   // 暗転つきの遷移を要求
    void Enter(Scene s);                        // 暗転の底でシーンを切り替える (ゲームの開始処理を含む)
    void GoTo(Scene s, bool resetTime = true);  // 暗転なしで即切り替え (メニューの出し入れ用)
    void OpenSettings(Scene from);              // 設定を開く (閉じたら from に戻る)
    void CloseSettings();                       // 設定を保存して元の画面へ戻る
    void UpdateBgm();                           // シーンに合わせて BGM を切り替える

    // ---- 更新 ----
    void UpdateFade(float dt);
    void UpdateWindowSize();                    // ウィンドウのサイズ変化 (フルスクリーン切替を含む) に追従する
    void UpdateFps(float realDt);
    void StartDemo();                           // タイトル背景のデモプレイを始める (CPU 6台)
    void UpdateDemo(float dt);                  // タイトル背景のデモプレイを進める (終わったら次のデモ)
    void UpdateTitle(const MenuInput& mi);
    void UpdatePlaying(float dt, bool canInput);
    void UpdatePaused(const MenuInput& mi);
    void UpdateSettings(const MenuInput& mi);
    void UpdateResult(const MenuInput& mi);
    void UpdateShop(const MenuInput& mi);       // ステージクリア後の強化ショップ
    void UpdateKeyConfig(float dt, bool canInput);   // キーコンフィグ (キー入力待ちを含む)
    void CloseKeyConfig();                      // 設定を保存して設定画面へ戻る
    void MoveCursor(const MenuInput& mi, int count);   // 上下でカーソルを動かす (端はループ)
    std::vector<GameEvent> PlayGameEvents();    // ゲーム内の出来事を効果音にして、その出来事の一覧を返す
    void UpdateCustom(const MenuInput& mi);     // カスタム難易度の編集
    void OpenCustom(Scene from);                // カスタム難易度の編集画面を開く (閉じたら from に戻る)
    void CloseCustom();                         // 設定を保存して元の画面へ戻る
    void ApplyDifficulty();                     // 選んだ難易度 (カスタムの数値と初期強化を含む) を Game に渡す
    void StartTutorialProgress();               // チュートリアルの進行を最初に戻す
    void AdvanceTutorial(const std::vector<GameEvent>& events, bool pauseRequested);   // 出来事から 手順の達成を判定する

    // ---- 設定の反映 ----
    void ApplySettings();                       // フルスクリーン / 垂直同期 / 音量 を反映
    void SetFullscreen(bool on);                // 枠なしウィンドウで画面いっぱいにする / 元に戻す

    // ---- 描画 ----
    void DrawTitleUi();
    void DrawPlayingUi();
    void DrawPausedUi();
    void DrawSettingsUi();
    void DrawResultUi(bool clear);
    void DrawShopUi();
    void DrawCustomUi();
    void DrawTutorialPanel();
    void DrawMenuTexts(const wchar_t* const* texts, int count, float topY);   // 文字列そのものを並べるメニュー
    void DrawKeyConfigUi();
    void DrawMenu(const Str* items, int count, float topY);       // 縦に並べたメニュー (項目は文字列の ID)
    void DrawVolumeBar(float x, float y, int value, bool selected);

    HWND hwnd_ = nullptr;
    UINT w_ = 0, h_ = 0;                        // 現在の画面サイズ (ピクセル)

    Renderer     r_;
    Game::Meshes mesh_;
    Ui           ui_;
    Game         game_;
    InputManager input_;
    Audio        audio_;
    Settings     settings_;
    std::wstring settingsPath_;

    Scene scene_   = Scene::Title;
    Scene pending_ = Scene::Title;              // フェードアウト後に切り替える先
    Scene settingsReturn_ = Scene::Title;       // 設定を閉じた後に戻る画面
    StartMode startMode_ = StartMode::New;      // pending_ が Playing の時の始め方
    Fade  fade_    = Fade::None;
    float fadeA_   = 0.0f;                      // 暗幕の濃さ 0..1
    int   cursor_  = 0;                         // メニューのカーソル位置

    MenuInput pendingMenu_;                     // タイトルで決定した入力 (1P になるキーボード / パッド)
    bool  joinOnEnter_ = false;                 // 次のシーン開始時にプレイヤーを参加させるか
    float time_ = 0.0f;                         // シーン内経過時間 (点滅・バナー用)
    bool  demoRunning_ = false;                 // タイトル背景のデモプレイ中か (設定画面などから戻った時は続ける)
    float demoRestartTimer_ = 0.0f;             // デモが終わってから次を始めるまでの計時
    bool  titleUiHidden_ = false;               // タイトルのメニューを消して、デモプレイを見やすくしている
    float resultTimer_ = 0.0f;                  // ゲーム終了 → 結果画面までの待ち時間

    // フルスクリーン切替の復元用 / FPS 計測
    bool   fullscreen_ = false;
    LONG_PTR windowStyle_ = 0;
    RECT   windowRect_ = {};
    float  fpsTimer_ = 0.0f, fps_ = 0.0f;
    int    fpsFrames_ = 0;

    // 強化ショップ
    int   shopPage_ = 0;                        // 0 = プレイヤー, 1 = 車両強化, 2 = 車両追加

    // カスタム難易度の編集 / チュートリアル
    Scene customReturn_ = Scene::Title;         // 編集画面を閉じた後に戻る画面
    bool  tutorial_ = false;                    // チュートリアル中か
    int   tutorialStep_ = 0;                    // 今の手順 (0 始まり)
    float tutorialMoveDist_ = 0.0f;             // 「歩いてみよう」の移動距離の合計
    float tutorialLastX_ = 0.0f, tutorialLastZ_ = 0.0f;
    bool  tutorialHasLast_ = false;

    // キーコンフィグ
    int   keyPage_ = 0;                         // 0 = キーボード1, 1 = キーボード2, 2 = パッド
    bool  waitingKey_ = false;                  // 「次に押したキー / ボタンを割り当てる」待ち
    float keyMessageTimer_ = 0.0f;              // 「そのキーは使えません」を出している残り時間
    Str   keyMessage_ = Str::KeyReserved;       // 出しているメッセージ

    std::wstring err_;
};
