// 画面に出す文字列の一覧 (X マクロ)。 X(ID, 英語, 日本語) の形で、Loc.h と Loc.cpp から読み込まれる。
//   ・書式つきの文字列は、英語と日本語で 同じ種類の引数を 同じ順番で受け取ること
//     (%d = int, %.2f = double, %ls = 文字列(wchar_t), %hs = 文字列(char), %% = %)
//   ・新しい文字列は、ここに 1行足して Tr(Str::ID) で使う

// ---- 共通 ----
X(CommonSettings,     L"SETTINGS",      L"設定")
X(CommonOn,           L"ON",            L"ON")
X(CommonOff,          L"OFF",           L"OFF")
X(CommonBack,         L"BACK",          L"戻る")
X(CommonQuitToTitle,  L"QUIT TO TITLE", L"タイトルへ戻る")

// ---- タイトル ----
X(TitleSubtitle, L"BLUE CHICKEN(FIN)", L"ブルーチキン(完)")
X(TitleStart,    L"START",                L"ゲームスタート")
X(TitleQuit,     L"QUIT",                 L"終了")
X(TitleHint1,    L"KEYS AND PAD BUTTONS CAN BE CHANGED IN SETTINGS > KEY CONFIG",
                 L"キーやボタンは「設定」の「キーコンフィグ」で変更できます")
X(TitleHint2,    L"UP TO 6 PLAYERS (2 KEYBOARDS + 4 PADS). THE STARTER IS 1P",
                 L"最大6人まで (キーボード2 + パッド4)    スタートに使った入力が1Pになります")

// ---- CPU プレイヤー ----
X(RowCpu,      L"CPU %d",         L"CPU %d")                          // int CPU の番号 (1 から)
X(CpuNone,     L"OFF",            L"なし")
X(CpuWorker,   L"WORKER",         L"作業 (採掘・線路・橋)")
X(HudCpuLabel, L"CPU%d",          L"CPU%d")                           // int プレイヤー番号 (1 から)

// ---- 難易度 ----
X(RowDifficulty, L"DIFFICULTY", L"難易度")
X(DiffEasy,      L"EASY",       L"イージー")
X(DiffNormal,    L"NORMAL",     L"ノーマル")
X(DiffHard,      L"HARD",       L"ハード")
X(DiffHell,      L"HELL",       L"ヘル")
X(DiffCustom,    L"CUSTOM",     L"カスタム")
X(RowCustom,     L"CUSTOM DIFFICULTY", L"カスタム難易度の設定")

// ---- カスタム難易度の編集 ----
X(CustomTitle,   L"CUSTOM DIFFICULTY", L"カスタム難易度")
X(CustomSectionParams,   L"SETTINGS",           L"基本設定")
X(CustomSectionUpgrades, L"STARTING UPGRADES",  L"初期強化 (ゲーム開始時に持っている強化)")
X(CustomStartSpeed, L"TRAIN START SPEED",   L"列車の初速")
X(CustomAccel,      L"TRAIN ACCELERATION",  L"列車の加速度")
X(CustomStageStep,  L"SPEED UP PER CLEAR",  L"クリアごとの速度増加")
X(CustomBolts,      L"BOLTS ON THE MAP",    L"マップのボルトの数")
X(CustomObstacles,  L"OBSTACLES",           L"障害物の多さ")
X(CustomValueSpeed,   L"%.2f",    L"%.2f マス/秒")                      // double
X(CustomValueAccel,   L"%.3f",    L"%.3f マス/秒2")                     // double
X(CustomValueCount,   L"%d",      L"%d個")                              // int
X(CustomValuePercent, L"%d%%",    L"%d%%")                              // int
X(CustomLevel,        L"LV %d/%d", L"Lv %d/%d")                         // int レベル, 最大レベル
X(CustomRowCount,     L"%d / %d", L"%d / %d")                           // int 今の行, 全行数
X(CustomHint, L"UP / DOWN: SELECT    LEFT / RIGHT: CHANGE    ESC / B: BACK",
              L"上下: 選択    左右: 値を変更    Esc / B: 戻る")
X(TitleTutorial, L"TUTORIAL",   L"チュートリアル")

// ---- チュートリアル ----
X(TutorialLabel, L"TUTORIAL %d/%d", L"チュートリアル %d/%d")              // int ステップ番号, 全ステップ数
X(TutStep0,  L"WALK AROUND WITH THE MOVE KEYS OR STICK",          L"移動キーかスティックで 歩き回ってみよう")
X(TutStep1,  L"FACE A TREE, PRESS ACTION: PICK UP WOOD",          L"木の方を向いて アクションボタンで 木を拾おう")
X(TutStep2,  L"FACE THE CARGO WAGON (BROWN), PRESS ACTION: DEPOSIT", L"茶色の貨物車両に向かって アクションで 預けよう")
X(TutStep3,  L"FACE A ROCK, PRESS ACTION: GET IRON",              L"岩の方を向いて アクションボタンで 鉄を拾おう")
X(TutStep4,  L"DEPOSIT THE IRON IN THE CARGO WAGON TOO",          L"鉄も 貨物車両に預けよう")
X(TutStep5,  L"THE CRAFTER WAGON MAKES A TRACK. WAIT A MOMENT",   L"レール作成車両が 木と鉄から線路を作ります。少し待とう")
X(TutStep6,  L"FACE THE CRAFTER WAGON (TEAL), PRESS ACTION: TAKE", L"青緑のレール作成車両に向かって アクションで 取り出そう (手は空に)")
X(TutStep7,  L"FACE THE TILE AFTER THE TRACK END, PRESS PLACE",   L"線路の先端の隣のマスを向いて 設置ボタンで 線路を置こう")
X(TutStep8,  L"PICK UP WOOD AGAIN FOR A BRIDGE",                  L"橋を架けるために もう一度 木を拾おう")
X(TutStep9,  L"FACE THE WATER, PRESS PLACE: BUILD A BRIDGE",      L"水の方を向いて 設置ボタンで 橋を架けよう (木が必要)")
X(TutStep10, L"PICK UP ANYTHING, THEN PRESS DROP",                L"何か拾ってから 置くボタンで 地面に置いてみよう")
X(TutStep11, L"PICK IT UP AGAIN (WALK NEAR = AUTO PICKUP)",       L"もう一度拾おう (同じ物を持って近づくと 自動で拾えます)")
X(TutStep12, L"OPEN THE PAUSE MENU WITH ESC / START",             L"Esc / Start で ポーズメニューを開こう")
X(TutStep13, L"TUTORIAL COMPLETE! PAUSE > QUIT TO TITLE",         L"チュートリアル完了! ポーズ > タイトルへ戻る で終わります")

X(TitleHintUi,   L"R / Y: HIDE / SHOW THE MENU (WATCH THE DEMO)",
                 L"R / Y: メニューを消す・表示する (デモプレイを見る)")

// ---- ポーズ ----
X(PauseTitle,  L"PAUSED",              L"ポーズ")
X(PauseResume, L"RESUME",              L"再開")
X(PauseRetry,  L"RETRY STAGE",         L"ステージをやり直す")
X(PauseHint,   L"ESC / START: RESUME", L"Esc / Start: 再開")

// ---- 設定 ----
X(SettingsTitle, L"SETTINGS",          L"設定")
X(RowFullscreen, L"FULLSCREEN",        L"フルスクリーン")
X(RowVsync,      L"VSYNC",             L"垂直同期")
X(RowShowFps,    L"SHOW FPS",          L"FPS表示")
X(RowLanguage,   L"LANGUAGE",          L"言語")
X(RowMaster,     L"MASTER VOLUME",     L"全体の音量")
X(RowMusic,      L"MUSIC VOLUME",      L"BGMの音量")
X(RowSfx,        L"SFX VOLUME",        L"効果音の音量")
X(RowKeyConfig,  L"KEY CONFIG",        L"キーコンフィグ")
X(RowReset,      L"RESET TO DEFAULTS", L"初期設定に戻す")
X(LangEnglish,   L"ENGLISH",           L"ENGLISH")
X(LangJapanese,  L"日本語",            L"日本語")
X(SettingsHint,  L"UP / DOWN: SELECT    LEFT / RIGHT: CHANGE    ESC / B: BACK",
                 L"上下: 選択    左右: 変更    Esc / B: 戻る")

// ---- キーコンフィグ ----
X(KeyConfigTitle, L"KEY CONFIG",   L"キーコンフィグ")
X(PageKeyboard1,  L"KEYBOARD 1",   L"キーボード1")
X(PageKeyboard2,  L"KEYBOARD 2",   L"キーボード2")
X(PagePad,        L"GAMEPAD",      L"ゲームパッド")
X(KeyUp,          L"MOVE UP",      L"上へ移動")
X(KeyDown,        L"MOVE DOWN",    L"下へ移動")
X(KeyLeft,        L"MOVE LEFT",    L"左へ移動")
X(KeyRight,       L"MOVE RIGHT",   L"右へ移動")
X(KeyAction,      L"ACTION",       L"アクション")
X(KeyPlace,       L"PLACE",        L"設置")
X(KeyDrop,        L"DROP ITEM",    L"アイテムを置く")
X(KeyPressKey,    L"PRESS A KEY...",    L"キーを押してください...")
X(KeyPressButton, L"PRESS A BUTTON...", L"ボタンを押してください...")
X(KeyReserved,    L"THAT KEY IS RESERVED", L"そのキーは使えません")
X(KeyNote,        L"RESERVED: ESC, P, R, T, BACKSPACE, DELETE   (ESC = CANCEL)",
                  L"Esc P R T Backspace Delete は固定です (入力待ちの Esc で取りやめ)")
X(KeyHint,        L"UP / DOWN: SELECT   LEFT / RIGHT: DEVICE   ENTER: CHANGE   ESC: BACK",
                  L"上下: 選択   左右: 入力機器   決定: 変更   Esc: 戻る")

// ---- 持ち物の名前 ----
X(ItemEmpty,    L"EMPTY",    L"なし")
X(ItemWood,     L"WOOD",     L"木")
X(ItemIron,     L"IRON",     L"鉄")
X(ItemTrack,    L"TRACK",    L"線路")
X(ItemDynamite, L"DYNAMITE", L"ダイナマイト")

// ---- ゲーム中のHUD ----
// HudLine1: int ステージ, 木, 木の容量, 鉄, 鉄の容量
X(HudLine1, L"STAGE:%d  CARGO  WOOD:%d/%d  IRON:%d/%d",
            L"ステージ:%d  貨物  木:%d/%d  鉄:%d/%d")
// HudLine2: int 線路の数, 線路の容量, 敷いた線路の長さ (「/ 60」の表示は出さない), double 列車の速さ, int 列車用ボルト, int プレイヤー用ボルト (全員で共有)
X(HudLine2, L"TRACKS:%d/%d  RAIL:%d  TRAIN:%.2f  TRAIN BOLT:%d  PLAYER BOLT:%d",
            L"線路:%d/%d  敷設:%d  列車:%.2f  列車ボルト:%d  プレイヤーボルト:%d")
X(HudBrake,    L"BRAKE %dS  ",        L"ブレーキ%d秒  ")             // int 残り秒数
X(HudBridge,   L"BRIDGE (SLOW)  ",    L"橋で徐行中  ")
X(HudDynamite, L"DYNAMITE:%d/%d",     L"ダイナマイト:%d/%d")         // int 本数, 容量
X(HudHeld,     L"%ls x%d/%d",         L"%ls x%d/%d")                 // wchar_t* 物の名前, int 持っている数, 持てる数
// ヒント: char* キー名 (キーボード1), char* キー名 (キーボード2), char* パッドのボタン名
X(HudHintAction, L"ACTION: %hs / %hs / PAD %hs   (PICK UP, DEPOSIT, TAKE)",
                 L"アクション: %hs / %hs / パッド %hs   (拾う・預ける・取り出す)")
X(HudHintPlace,  L"PLACE: %hs / %hs / PAD %hs   (TRACK, BRIDGE, DYNAMITE)",
                 L"設置: %hs / %hs / パッド %hs   (線路・橋・ダイナマイト)")
X(HudHintDrop,   L"DROP: %hs / %hs / PAD %hs     PAUSE: ESC / START",
                 L"置く: %hs / %hs / パッド %hs     ポーズ: Esc / Start")
X(HudHintJoin,   L"JOIN: ACTION OR PLACE KEY, PAD A     (KEYS: SETTINGS > KEY CONFIG)",
                 L"参加: アクションか設置のキー、パッドのA     (キー変更: 設定 > キーコンフィグ)")
X(JoinPrompt,    L"PRESS ACTION KEY OR PAD A TO JOIN", L"アクションのキーかパッドのAで参加")
X(BannerStage,    L"STAGE %d",        L"ステージ %d")            // int
X(BannerRush,     L"GOAL RUSH!!",     L"ゴールラッシュ!!")
X(BannerDerailed, L"DERAILED!",       L"脱線!")
X(BannerGoal,     L"GOAL!",           L"ゴール!")

// ---- 結果画面 ----
X(ResultClear,   L"STAGE CLEAR", L"ステージクリア")
X(ResultOver,    L"GAME OVER",   L"ゲームオーバー")
X(ResultTracks,  L"TRACKS LAID: %d",       L"敷いた線路: %d")          // int
X(ResultDistance, L"DISTANCE: %d",         L"到達距離: %d")            // int 線路の長さ (「/ 60」の表示は出さない)
X(ResultBolts,   L"TRAIN BOLTS: %d   PLAYER BOLTS: %d", L"列車ボルト: %d   プレイヤーボルト: %d")   // int 列車用, int プレイヤー用 (全員で共有)
X(ResultScore,   L"SCORE: %d",             L"スコア: %d")              // int
X(ResultStagePlayers, L"STAGE: %d  PLAYERS: %d  %ls", L"ステージ: %d  人数: %d  難易度: %ls")   // int, int, wchar_t* 難易度の名前
X(ResultPromptClear, L"ENTER / A: UPGRADE SHOP      T / BACK: TITLE",
                     L"決定: 強化ショップへ      T / Back: タイトルへ")
X(ResultPromptOver,  L"ENTER / A: TITLE      R / Y: RETRY",
                     L"決定: タイトルへ      R / Y: やり直し")

// ---- 強化ショップ ----
X(ShopTitle,            L"UPGRADE SHOP",   L"強化ショップ")
X(ShopPagePlayer,       L"P%d",           L"プレイヤー%d")                       // int プレイヤー番号 (1 から)
X(ShopBoltsTrain,       L"TRAIN BOLTS: %d",  L"列車ボルト: %d")                // int
X(ShopBoltsPlayer,      L"PLAYER BOLTS (SHARED): %d", L"プレイヤーボルト (全員で共有): %d")   // int 全員で共有しているプレイヤー用ボルト
X(ShopPageWagonUpgrades, L"WAGON UPGRADES", L"車両強化")
X(ShopPageWagons,       L"ADD WAGONS",     L"車両追加")
X(ShopCost,    L"COST %d",     L"%dボルト")                           // int 値段
X(ShopMax,     L"MAX",         L"最大")
X(ShopOwned,   L"OWNED",       L"購入済み")
X(ShopNotOwned, L"NOT OWNED",  L"未購入")
X(ShopLocked,  L"NEEDS WAGON", L"要:車両")
X(ShopStart,   L"START NEXT STAGE", L"次のステージへ")
X(ShopDesc,    L"%ls   NOW: %ls",   L"%ls   現在: %ls")              // wchar_t* 効果の説明, wchar_t* 今の値
X(ShopHint,    L"LEFT / RIGHT: PAGE    UP / DOWN: SELECT    ENTER / A: BUY",
               L"左右: ページ切替    上下: 選択    決定: 購入")
// 今の値の表示
X(NowMultiplier, L"x%.2f",   L"x%.2f")                                // double 倍率
X(NowCount,      L"%d",      L"%d")                                   // int
X(NowPercent,    L"%d%%",    L"%d%%")                                 // int パーセント
X(NowSeconds,    L"%.1fS",   L"%.1f秒")                               // double 秒
X(NowRange,      L"%.0f",    L"%.0fマス")                             // double 範囲 (整数のマス数)

// ---- 強化の名前と効果 ----
X(UpMoveSpeed,      L"MOVE SPEED",     L"移動速度")
X(UpMoveSpeedFx,    L"PLAYERS MOVE FASTER", L"プレイヤーの移動が速くなる")
X(UpCarry,          L"CARRY CAPACITY", L"所持数")
X(UpCarryFx,        L"CARRY MORE ITEMS AT ONCE", L"一度に持てる数が増える")
X(UpYield,          L"HARVEST YIELD",  L"採取量アップ")
X(UpYieldFx,        L"CHANCE FOR EXTRA ITEMS WHEN PICKING UP", L"採取した時に獲得数が増える確率が上がる")
X(UpSmash,          L"SMASH CHANCE",   L"巻き込み破壊")
X(UpSmashFx,        L"CHANCE TO BREAK NEIGHBORING OBJECTS", L"採取した物の隣の木・岩も壊れる確率が上がる")
X(UpCraftSpeed,     L"CRAFT SPEED",    L"線路の作成速度")
X(UpCraftSpeedFx,   L"TRAIN CRAFTS TRACKS FASTER", L"レール作成車両が線路を速く作る")
X(UpTrackCap,       L"TRACK CAPACITY", L"線路の積載量")
X(UpTrackCapFx,     L"CRAFTER WAGON HOLDS MORE TRACKS", L"レール作成車両に線路をより多く溜められる")
X(UpCargoCap,       L"CARGO CAPACITY", L"貨物の積載量")
X(UpCargoCapFx,     L"CARGO WAGON HOLDS MORE WOOD AND IRON", L"貨物車両に木と鉄をより多く積める")
X(UpBrake,          L"TRAIN BRAKE",    L"列車のブレーキ")
X(UpBrakeFx,        L"THE TRAIN RUNS SLOWER (MORE TIME TO LAY RAILS)", L"列車が遅くなる (線路を敷く時間が増える)")
X(UpCollectorRange, L"COLLECTOR RANGE", L"回収範囲")
X(UpCollectorRangeFx, L"AUTO COLLECTOR REACHES FARTHER", L"自動回収車両の回収範囲が広がる")
X(UpMinerRange,     L"MINER RANGE",    L"採掘範囲")
X(UpMinerRangeFx,   L"MINING WAGON REACHES FARTHER", L"周囲採掘車両の採掘範囲が広がる")
X(UpDynamiteSpeed,  L"DYNAMITE SPEED", L"ダイナマイト作成速度")
X(UpDynamiteSpeedFx, L"DYNAMITE IS CRAFTED FASTER", L"ダイナマイトを速く作る")
X(UpDynamiteCount,  L"DYNAMITE COUNT", L"ダイナマイト作成個数")
X(UpDynamiteCountFx, L"MORE DYNAMITE PER CRAFT", L"1回の作成で作れる数が増える")
X(UpBlastRange,     L"BLAST RANGE",    L"爆発範囲")
X(UpBlastRangeFx,   L"EXPLOSIONS BREAK MORE UNBREAKABLE ROCKS", L"爆発で壊れる範囲が広がる")
X(UpCollectorWagon, L"AUTO COLLECTOR", L"自動回収車両")
X(UpCollectorWagonFx, L"WAGON AUTO-COLLECTS NEARBY ITEMS AND BOLTS", L"近くの落とし物とボルトを自動で回収する車両")
X(UpMinerWagon,     L"MINING WAGON",   L"周囲採掘車両")
X(UpMinerWagonFx,   L"WAGON AUTO-MINES NEARBY TREES AND ROCKS", L"近くの木と岩を自動で採掘する車両")
X(UpDynamiteWagon,  L"DYNAMITE WAGON", L"ダイナマイト車両")
X(UpDynamiteWagonFx, L"CRAFTS DYNAMITE TO BLAST UNBREAKABLE ROCKS", L"壊れない岩を爆破するダイナマイトを作る車両")
