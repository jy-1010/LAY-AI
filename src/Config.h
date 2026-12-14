#pragma once
// =============================================================================
// Config.h : ゲーム全体の設定値。マジックナンバーはここに集約する。
//   ・数値を調整したい時は、まずこのファイルを見ること
//   ・単位: 長さ = マス (タイル1枚 = 1.0)、時間 = 秒、角度 = ラジアン
//   ・ワールド座標: x = 右、y = 上、z = 画面の奥 (左手系。Direct3D と同じ)
//   ・色は 0..1 の RGB
// =============================================================================
#include <cstdint>

namespace cfg {

struct Rgb  { float r, g, b; };            // 色 (不透明)
struct Rgba { float r, g, b, a; };         // 色 (a = 不透明度)
struct Vec2f { float x, z; };              // 地面上の位置

// 汎用の定数
constexpr float kHalf    = 0.5f;           // 「半分」(中心位置の計算用)
constexpr float kOpaque  = 1.0f;           // 不透明 (アルファ = 1)
constexpr float kPi      = 3.14159265f;
constexpr float kTwoPi   = kPi * 2.0f;
constexpr float kTileSize = 1.0f;          // タイル1枚の一辺

// ============================ ウィンドウ / 描画 ==============================
constexpr unsigned kWindowWidth  = 1280;   // ウィンドウの描画領域 (ピクセル)
constexpr unsigned kWindowHeight = 720;
constexpr float    kMaxFrameDt   = 0.05f;  // 1フレームの最大経過時間 (ウィンドウ移動などで dt が跳ねるのを防ぐ)
constexpr float    kFovY         = kPi / 4.0f;   // 垂直視野角 (45度)
constexpr float    kNearZ        = 0.1f;   // カメラのニアクリップ
constexpr float    kFarZ         = 200.0f; // カメラのファークリップ
constexpr Rgb      kSkyColor     = { 0.55f, 0.75f, 0.95f };   // 背景 (空) の色
constexpr unsigned kSwapChainBuffers = 1;  // スワップチェーンのバッファ数
constexpr unsigned kVSyncInterval    = 1;  // Present の垂直同期間隔 (1 = 60Hz同期)

// メッシュごとの最大インスタンス数 (バッファのサイズ。1フレームに描ける数の上限)
constexpr unsigned kMaxCubeInstances    = 65536;  // 地面・幹・線路・列車・建物・UI文字 (UI の文字は 1ドット(日本語は横の連なり) = 1個で、HUD だけで1万個を超える)
constexpr unsigned kMaxSphereInstances  = 1024;   // 岩・頭・影
constexpr unsigned kMaxPyramidInstances = 1024;   // 木の葉・屋根
constexpr unsigned kMaxHexInstances     = 512;    // ボルトの頭

// ============================ メッシュ生成 ===================================
namespace mesh {
constexpr float kHalfExtent   = 0.5f;      // 単位メッシュは 1x1x1 (中心が原点) なので、中心から面までは 0.5
constexpr int   kSphereSlices = 20;        // 球の経線の分割数
constexpr int   kSphereStacks = 12;        // 球の緯線の分割数
constexpr int   kHexSides     = 6;         // 六角柱の辺の数
constexpr int   kCubeFaces      = 6;         // 立方体の面の数
constexpr int   kQuadCorners    = 4;         // 四角形の頂点数
constexpr int   kPyramidSides   = 4;         // 四角錐の側面の数
constexpr int   kTriangleCorners = 3;        // 三角形の頂点数
constexpr float kVerticalNormalThreshold = 0.5f;   // 法線の y 成分がこれより大きい面は「ほぼ水平な面」とみなす
}

// ============================ ステージ =======================================
constexpr int kMapW       = 60;            // マップの幅 (マス)。x = 0 .. kMapW-1
constexpr int kMapH       = 15;            // マップの奥行き (マス)。z = 0 .. kMapH-1
constexpr int kMaxPlayers = 6;             // 同時プレイ人数の上限 (キーボード2 + XInput パッド4)
constexpr int kMaxPads    = 4;             // XInput パッドの最大接続数
constexpr int kRailRow    = kMapH / 2;     // 線路が走る行 (z)
constexpr int kGateHalfRows = 1;           // ゴール駅の入口 = kRailRow ± この値 (3マス幅)
constexpr int kSafeMaxX   = 9;             // x がこれ以下のスタート地帯には資源・水・ボルトを置かない
constexpr int kGoalColumn = kMapW - 1;     // ゴール駅の入口がある列 (マップの右端)
constexpr int kResourceMinX = kSafeMaxX + 1;   // 木・岩・水・ボルトを置く x の範囲 (スタート地帯の次の列から…
constexpr int kResourceMaxX = kGoalColumn - 1; //                                     ゴール列の手前まで)
constexpr int kInitialRailLength = 9;      // 最初から敷いてある線路の長さ (x = 0 .. 8)
constexpr float kInitialTrainPos = 2.0f;   // 列車の初期位置 (線路上のマス番号)
constexpr int kInitialTracks     = 5;      // 各ステージの開始時に、レール作成車両に入っている線路の数

// 資源の配置 (確率は % )
constexpr int kPercent    = 100;           // 百分率の分母
constexpr int kTreeChance = 12;            // 草地1マスが木になる確率
constexpr int kRockChance = 11;            // 草地1マスが岩 (= 鉄の採取元) になる確率

// スタート駅 (左端)
constexpr int kStartStationCols = 2;                 // 建物の幅 (x = 0..1)
constexpr int kStartStationRows = 2;                 // 建物の奥行き
constexpr int kStartStationRow0 = kRailRow - 3;      // 建物の最初の行 (z)。線路の少し奥側
constexpr int kStartPlatformMaxX = 2;                // ホームは x = 0 .. この値
constexpr int kStartPlatformHalfRows = 1;            // ホームは線路の行 ± この値

// 水 (池)
constexpr int   kPondCount     = 5;        // 池の数
constexpr float kPondMinRadius = 1.0f;     // 池の半径 (最小)
constexpr float kPondMaxRadius = 2.2f;     // 池の半径 (最大)
constexpr int   kPondMinX = kSafeMaxX + 3; // 池の中心 x の範囲
constexpr int   kPondMaxX = kMapW - 4;
constexpr int   kPondMinZ = 1;             // 池の中心 z の範囲
constexpr int   kPondMaxZ = kMapH - 2;
constexpr int   kPondRetryMax = 12;        // ゴールに行けなくなる配置だった時の引き直し回数

// ボルト
constexpr int   kBoltMaxAttempts = 1000;   // 置き場所の抽選回数の上限
constexpr float kBoltPickupRadius = 0.6f;  // この距離まで近づくと拾える

// スコア
constexpr int kScorePerRail   = 10;        // 敷いた線路 1本あたり
constexpr int kScorePerBolt   = 50;        // ボルト 1個あたり
constexpr int kScoreClearBonus = 500;      // クリアボーナス

// ステージ進行 (ゴールすると次のステージへ。ステージが進むほど難しくなる)
constexpr float kTrainSpeedCap  = 1.60f;   // 最高速の上限
constexpr int   kPondPerStage   = 1;       // ステージが進むごとに増える池の数
constexpr int   kPondMaxCount   = 9;       // 池の数の上限

// 壊れない岩の塊 (採取できず通れない。ランダムウォークで数マスの塊にする)
constexpr int kBoulderClusters    = 3;     // 最初のステージの塊の数
constexpr int kBoulderPerStage    = 1;     // ステージが進むごとに増える塊の数
constexpr int kBoulderMaxClusters = 8;     // 塊の数の上限
constexpr int kBoulderClusterCells = 3;    // 1つの塊を作るマス数 (重なると小さくなる)

// 橋 (木を持っているプレイヤーが、水に向かって設置ボタンを押すと架けられる)
constexpr int kWoodPerBridge = 1;          // 橋1マスに必要な木 (プレイヤーが持っている木から使う)

// 物の持ち運びと貨車 (プレイヤーは 1種類の物しか持てない)
constexpr int   kCarryMax        = 3;      // プレイヤーが一度に持てる数 (同じ種類だけ)
constexpr int   kCargoCapacity   = 20;     // 貨物車両に預けられる数 (木・鉄それぞれ)
constexpr int   kCrafterCapacity = 8;      // レール作成車両に溜められる線路の数
constexpr float kCraftSeconds    = 2.0f;   // レール作成車両が線路1本を作る時間 (貨物車両に 木 + 鉄 がある間)
constexpr float kInteractReach   = 0.9f;   // 貨車に触れる距離 (プレイヤーの中心から向いている方向)
constexpr float kInteractPad     = 0.15f;  // 貨車に触れる判定を広げる余白

// 列車の当たり判定 (プレイヤーとの衝突)
constexpr int   kMaxCars       = 6;        // 追加の車両 (自動回収・採掘・ダイナマイト) を全て買った時の車両数
constexpr float kTrainCollisionPad = 0.05f;   // 判定を車体より少し大きくする
constexpr float kPushOutEpsilon    = 1e-4f;   // 中心が箱の内側かどうかの判定に使う微小値 (距離の2乗)
constexpr float kPushOutMargin     = 0.02f;   // 押し出す時に余分に離す距離 (すぐ再衝突しないように)
constexpr float kPushOutTolerance  = 0.005f;  // この程度のめり込みは「接している」とみなす (浮動小数の誤差対策)
constexpr int   kPushIterations    = 4;       // 1フレームに押し出しを繰り返す最大回数

// リスポーン (列車に挟まれて逃げ場が無かった時)
constexpr float kRespawnMinDist     = 1.0f;   // マルチ: 他のプレイヤーからこれ以上離れた所に出す
constexpr float kRespawnMaxDist     = 2.5f;   //         ただし この範囲の中で
constexpr float kRespawnTrainRadius = 3.0f;   // ソロ: 列車の先頭からこの範囲の中に出す
constexpr float kRespawnWidenStep   = 1.0f;   // 置ける場所が無い時に範囲を広げる幅
constexpr float kRespawnWidenMax    = 4.0f;   //                              広げる最大量

// ゴールラッシュ (線路がゴール駅まで繋がったら、列車が加速して一気にゴールする)
constexpr float kGoalRushAccel    = 4.0f;     // 加速 (マス/秒 毎秒)
constexpr float kGoalRushMaxSpeed = 6.0f;     // 最高速 (マス/秒)

// ============================ 難易度 =========================================
// 難易度: イージー / ノーマル / ハード / カスタム。タイトルと設定で選ぶ。ステージの作り方と、列車の速さに反映される。
struct DifficultyParams {
    float trainStartSpeed;   // 列車の初速 (マス/秒。ステージ1)
    float trainAccel;        // 加速度 (マス/秒 毎秒)
    float stageSpeedStep;    // ステージをクリアするごとの、初速の増加量 (マス/秒)
    int   boltCount;         // マップに置くボルトの数
    float obstacleScale;     // 障害物 (池・壊れない岩の塊) の多さの倍率
};
constexpr int kPresetDifficultyCount = 4;                    // イージー / ノーマル / ハード / ヘル
constexpr int kDifficultyCustom = kPresetDifficultyCount;    // カスタム: 数値と初期強化をゲーム内で自分で決める
constexpr int kDifficultyCount  = kPresetDifficultyCount + 1;
constexpr int kBaselineDifficulty = 2;                       // 「ハード」: ほかの定数 (kTrainMaxSpeed など) はこの難易度を基準にしている
inline constexpr DifficultyParams kDifficulty[kPresetDifficultyCount] = {
    //  初速   加速度  増加量  ボルト 障害物
    { 0.05f, 0.003f, 0.05f, 30, 0.3f },    // イージー: 一人でもクリアできる
    { 0.20f, 0.004f, 0.03f, 24, 0.5f },    // ノーマル
    { 0.30f, 0.006f, 0.05f, 16, 1.0f },    // ハード
    { 0.45f, 0.010f, 0.08f, 10, 1.6f },    // ヘル
};
inline constexpr DifficultyParams kDefaultCustom = { 0.30f, 0.006f, 0.05f, 16, 1.0f };   // カスタムの初期値 (ハードと同じ)

// カスタムで選べる範囲 (min .. max を step 刻み)
struct FloatRange { float min, max, step; };
inline constexpr FloatRange kCustomStartSpeed = { 0.10f, 1.00f, 0.05f };   // 初速
inline constexpr FloatRange kCustomAccel      = { 0.000f, 0.020f, 0.001f };// 加速度
inline constexpr FloatRange kCustomStageStep  = { 0.00f, 0.20f, 0.01f };   // ステージクリアごとの増加量
inline constexpr FloatRange kCustomObstacle   = { 0.0f, 2.0f, 0.1f };      // 障害物の多さ (倍率)
constexpr int kCustomBoltMin = 0, kCustomBoltMax = 40, kCustomBoltStep = 1;   // マップのボルトの数

// ============================ チュートリアル =================================
// 手順を順に体験できる専用のステージ。列車はごくゆっくり進み、終端で止まるだけで、ゲームオーバーにはならない。
constexpr float kTutorialTrainSpeed = 0.05f;   // 列車の速さ (マス/秒)
constexpr float kTutorialTrainPos   = 5.0f;    // 列車の初期位置 (貨車がプレイヤーの近くに来る)
constexpr float kTutorialMoveGoal   = 2.0f;    // 「歩いてみよう」が達成になる移動距離 (マス)
namespace tutorial {
// 木 / 岩 / 池 の位置 (マス座標)。スタート付近に必要な物だけを置く
inline constexpr Vec2f kTrees[] = { {4, 3}, {5, 3}, {6, 3}, {9, 4}, {10, 4} };
inline constexpr Vec2f kRocks[] = { {4, 11}, {5, 11}, {6, 11} };
constexpr int kWaterMinX = 11, kWaterMaxX = 12;    // 線路が通る行 (z = 7) を横切る川。橋を架けて渡る
constexpr int kWaterMinZ = 5,  kWaterMaxZ = 9;
}

// ============================ エフェクト (見た目だけの演出) =====================
// 木・岩を壊した時の破片 (木のかけら・葉・岩のかけら) と、橋を架けた時の水しぶき・板・波紋。ゲームの進行には関係しない。
namespace fx {
constexpr int   kMaxParticles = 800;          // 同時に出せる破片の数の上限 (超えたら出さない)
constexpr float kGravity   = 14.0f;           // 破片が落ちる加速度 (マス/秒2)
constexpr float kBounce    = 0.35f;           // 地面で跳ね返る時の速さの割合
constexpr float kFriction  = 0.65f;           // 地面で跳ね返る時に 横の速さが残る割合
constexpr float kGroundY   = 0.06f;           // 地面の高さ (破片の中心がこれより下に行かない)
constexpr float kSpinSpeed = 9.0f;            // 破片の回転 (rad/秒)
// 破片 (かけら)
constexpr float kChipSpeed = 2.8f;            // 横に飛ぶ速さの目安 (マス/秒)
constexpr float kChipUp    = 4.2f;            // 上に飛び出す速さの目安
constexpr float kChipLife  = 0.85f, kLifeJitter = 0.35f;     // 消えるまでの時間 / ばらつき
constexpr float kChipSize  = 0.16f, kSizeJitter = 0.10f;     // 大きさ / ばらつき
constexpr float kSpawnSpread = 0.45f;         // 出る位置のばらつき (マス)
constexpr int   kTreeChips = 8, kLeafChips = 8;              // 木: 幹のかけら / 葉
constexpr float kTreeChipY = 0.5f, kLeafChipY = 1.1f;        // 出る高さ
constexpr int   kRockChips = 12;                             // 岩のかけら
constexpr float kRockChipY = 0.4f;
constexpr int   kBoulderChips = 20;                          // 壊れない岩 (ダイナマイトで爆破)
constexpr float kBoulderSize = 1.5f, kBoulderSpeed = 1.25f;  // かけらの大きさ / 勢いの倍率
// 橋: 水しぶき = 周りに広がる「王冠」の水滴 + 真上に上がる水柱 + 2重の波紋。板のかけらは少しだけ
constexpr int   kPlankChips = 4;              // 橋の板のかけら
constexpr int   kCrownDrops = 20;             // 王冠状に広がる水滴の数
constexpr float kCrownSide = 2.4f, kCrownUp = 3.6f, kCrownLife = 0.60f;     // 横に広がる速さ / 上向きの初速 / 消えるまで
constexpr int   kColumnDrops = 6;             // 真上に上がる水柱の水滴の数
constexpr float kColumnUp = 6.5f, kColumnSide = 0.5f, kColumnLife = 0.85f;
constexpr float kDropSize = 0.09f;            // 水滴の大きさ
constexpr float kStreakStretch = 0.22f, kStreakMax = 1.8f;    // 水滴は速いほど縦に伸びる (速さ × この値、最大この倍)
constexpr float kStreakWidth = 0.7f;          // 伸びた水滴の幅の割合
constexpr int   kRingCount = 2;               // 波紋の数
constexpr float kRingDelay = 0.18f;           // 2つ目以降の波紋が出る遅れ (秒)
constexpr float kRingLife = 0.60f, kRingStart = 0.4f, kRingEnd = 2.3f;      // 波紋 (広がる円盤)
constexpr float kRingHeight = 0.07f, kRingY = 0.14f;
constexpr Rgb   kWaterDropColor = { 0.65f, 0.88f, 1.00f };
constexpr Rgb   kRingColor      = { 0.75f, 0.93f, 1.00f };
constexpr Rgb   kFoamColor      = { 0.94f, 0.98f, 1.00f };   // しぶきの白い泡
}

// ============================ ゲームバランス =================================
constexpr float kPlayerSpeed  = 5.0f;      // プレイヤーの移動速度 (マス/秒)
constexpr float kPlayerRadius = 0.3f;      // 当たり判定の半径
constexpr float kTrainMaxSpeed   = 0.85f;  // 列車の最高速 (難易度「ふつう」の時。ほかの難易度は初速の差だけずれる)
constexpr float kWagonSpacing    = 1.1f;   // 車両どうしの間隔 (線路上のマス数)
constexpr int   kWoodPerTrack    = 1;      // 線路1本に必要な木
constexpr int   kIronPerTrack    = 1;      // 線路1本に必要な鉄
constexpr int   kInventoryShowMax = 8;     // 貨車の上に積んで表示する最大個数

// 採取の当たり判定 (向いているマスの木・岩が優先。無ければ、向いている先のこの範囲にある木・岩を採取する)
constexpr float kHarvestProbeDistance = 0.9f;  // プレイヤーの中心から 向いている先へ この距離の点を中心にする
constexpr float kHarvestRadius        = 1.15f; // その点から この距離以内にある 木・岩 が採取の対象 (以前は向いている1マスだけ)

// CPU プレイヤー (人が足りない時の助っ人。決まった単純な動きを繰り返す)
constexpr float kCpuActionInterval = 0.45f;    // 1回動作してから 次に動作するまでの間隔 (秒)
constexpr float kCpuArriveDist     = 0.20f;    // 目的のマスの中心から この距離以内なら 着いたとみなす
constexpr float kCpuAvoidRadius    = 0.30f;    // CPU は 列車の車両にこの距離まで近づくマスを通らない (列車に押されないように)
constexpr int   kMaxCpuPlayers     = 3;        // 設定で決められる CPU の数
constexpr int   kCpuRoleKinds      = 2;        // CPU の役割の種類 (なし / 作業。Game.h の CpuRole と同じ数)
// CPU の線路の道筋: 線路の先端からゴールまでを、マスごとの手間 (1マス = 1 + 追加の手間) が最小になるように探す (ダイクストラ法)。
//   行き止まりに入り込まないよう、ゴールまでの道全体を見て 次に置くマスを決める
constexpr int   kCpuClearCost      = 6;        // 追加の手間: 木・岩を片付ける
constexpr int   kCpuBridgeCost     = 2;        //             水に橋を架ける (迂回するより手間が小さければ、橋を架ける)
constexpr int   kCpuHardRockCost   = 40;       //             壊れない岩 (CPU は壊せないので、ほぼ選ばない)
// CPU が「継続できない」時の諦め方: 持っている物を落として、次の仕事を探す
constexpr float kCpuGiveUpSeconds  = 1.5f;     // 仕事が見つからない / 動こうとしても進めない 状態が これだけ続いたら諦める
constexpr float kCpuStuckSpeed     = 0.5f;     // 動こうとしているのに これより遅い (マス/秒) なら、進めていない
constexpr float kCpuBanSeconds     = 8.0f;     // 諦めた仕事の相手 (木・岩・落とした物) を、しばらく避ける時間
constexpr int   kCpuBanSlots       = 4;        // 避けておく相手の数
constexpr float kCpuZoneBack       = 4.0f;     // CPU の仕事の範囲: 機関車の位置から後ろ (マス)
constexpr float kCpuZoneAhead      = 8.0f;     //                    機関車の位置から前 (マス)。CPU が全員 前の端にいても、カメラに貨車 (預ける・線路を取る場所) が映り続けるように、カメラの幅 (22) よりずっと狭くする
constexpr float kCpuViewMargin     = 0.0f;     // CPU はカメラに映る範囲 (カメラ中心 ± kCamRange) の内側の仕事だけをする。範囲の縁から内側にこの距離

// 地面の物の自動回収 (持っている物と同じ種類が近くに落ちていれば、通りがかりに勝手に拾う)
constexpr float kAutoPickupRadius   = 0.9f;   // この距離以内に入ると拾う (プレイヤーの中心 → 山の中心)
constexpr float kDropPickupCooldown = 1.0f;   // 置いた直後に拾い直さない時間

// 列車を遅くする手段 (強化 = TRAIN BRAKE のほかに、次の 2つの出来事がある)
constexpr float kBridgeSlowFactor   = 0.7f;   // 機関車が橋を渡っている間の速度の倍率 (橋は徐行)
constexpr float kCrystalSlowFactor  = 0.5f;   // ブレーキ結晶を拾った後の速度の倍率
constexpr float kCrystalSlowSeconds = 8.0f;   // その続く時間
constexpr int   kCrystalCount       = 3;      // マップに置くブレーキ結晶の数

// 追加の車両 (ショップで高額で購入。連結されると以降のステージでずっと使える)
constexpr float kCollectInterval = 0.25f;     // 自動回収車両: 回収する間隔
constexpr float kCollectorRadius = 3.0f;      //                回収する範囲 (車両の中心から)
constexpr float kMineInterval    = 1.5f;      // 周囲採掘車両: 1本・1個 採掘する間隔
constexpr float kMinerRadius     = 3.0f;      //                採掘する範囲
constexpr int   kDynamiteWood     = 1;        // ダイナマイト作成車両: 1本に必要な 木
constexpr int   kDynamiteIron     = 2;        //                        1本に必要な 鉄
constexpr float kDynamiteSeconds  = 5.0f;     //                        1本を作る時間
constexpr int   kDynamiteCapacity = 4;        //                        溜められる本数
constexpr float kExplosionSeconds = 0.4f;     // 爆発の演出の長さ
constexpr int   kBlastRadius      = 1;        // 爆発の範囲の初期値 (爆心から上下左右に何マスまで = ひし形)

// アップグレード (ステージクリア後にボルトで購入。購入すると 全員のプレイヤー / 列車 に効く)
namespace upgrade {
constexpr float kBaseMultiplier    = 1.0f;   // 強化前の倍率 (そのまま)
constexpr float kMoveSpeedStep     = 0.12f;  // プレイヤー: 移動速度 +12% / レベル
constexpr int   kCarryStep         = 1;      // プレイヤー: 持てる数 +1 / レベル
constexpr float kYieldChanceStep   = 0.15f;  // プレイヤー: 採取で 1個増える確率 +15% / レベル
constexpr float kSmashChanceStep   = 0.12f;  // プレイヤー: 採取した物の隣の 木・岩 も壊れる確率 +12% / レベル
constexpr float kCraftSpeedStep    = 0.25f;  // 列車: 線路を作る速さ +25% / レベル
constexpr int   kTrackCapacityStep = 2;      // 列車: 線路の積載量 +2 / レベル
constexpr int   kCargoCapacityStep = 10;     // 列車: 貨物の積載量 +10 / レベル (木・鉄それぞれ)
constexpr float kBrakeStep         = 0.08f;  // 列車: 速度 -8% / レベル
constexpr float kBrakeMinFactor    = 0.5f;   // 列車: ブレーキでも これ以下には遅くならない
constexpr float kCollectorRangeStep = 1.0f;  // 自動回収車両: 回収範囲 +1マス / レベル
constexpr float kMinerRangeStep     = 1.0f;  // 周囲採掘車両: 採掘範囲 +1マス / レベル
constexpr float kDynamiteSpeedStep  = 0.25f; // ダイナマイト作成車両: 作る速さ +25% / レベル
constexpr int   kDynamiteCountStep  = 1;     // ダイナマイト作成車両: 1回に作れる数 +1 / レベル (積載量も増える)
constexpr int   kDynamiteCapacityStep = 2;   //                       積載量 +2 / レベル
constexpr int   kBlastRadiusStep    = 1;     // ダイナマイト作成車両: 爆発範囲 +1マス / レベル
}

// プレイヤーの出現位置 (参加順)
inline constexpr Vec2f kSpawn[kMaxPlayers] = { {8, 5}, {7, 5}, {8, 4}, {7, 4}, {8, 6}, {7, 6} };   // スタート地帯 (x <= kSafeMaxX) の中
// プレイヤーの色 (青・赤・緑・黄)
inline constexpr Rgb kPlayerColors[kMaxPlayers] = {
    { 0.20f, 0.45f, 0.90f }, { 0.90f, 0.30f, 0.30f }, { 0.30f, 0.80f, 0.35f }, { 0.95f, 0.80f, 0.20f },   // 青 / 赤 / 緑 / 黄
    { 0.65f, 0.40f, 0.90f }, { 0.95f, 0.55f, 0.15f },                                                     // 紫 / 橙
};

// ============================ カメラ =========================================
constexpr float kCamRange       = 11.0f;   // プレイヤーはカメラ中心から ±この距離までしか離れられない
constexpr float kCamMinX        = 11.0f;   // カメラ中心 x の最小値 (スタート駅が映る)
constexpr float kCamEndMargin   = 9.0f;    // カメラ中心 x の最大値 = kMapW - この値 (ゴール駅が映る)
constexpr float kCamFollowSpeed = 4.0f;    // カメラの追従の速さ (大きいほど速い)
constexpr float kCamHeight  = 15.0f;       // カメラの高さ (y)
constexpr float kCamEyeZ    = -2.0f;       // カメラの z (手前側)
constexpr float kCamTargetZ = (float)kRailRow;   // 注視点の z

// ============================ アニメーション =================================
namespace anim {
constexpr float kWaveSpeed = 2.0f;         // 水面の波の速さ
constexpr float kWaveFreqX = 0.7f;         // 水面の波の x 方向の細かさ
constexpr float kWaveFreqZ = 0.5f;         // 水面の波の z 方向の細かさ
constexpr float kWaveAmp   = 0.06f;        // 水面の明るさの揺れ幅
constexpr float kBoltSpinSpeed = 2.5f;     // ボルトの回転速度 (rad/秒)
constexpr float kBoltBobSpeed  = 3.0f;     // ボルトの上下運動の速さ
constexpr float kBoltBobAmp    = 0.12f;    // ボルトの上下運動の幅
constexpr float kBoltPhaseStep = 0.8f;     // ボルトごとの位相ずらし (動きをそろえない)
constexpr float kMagnetSpinSpeed = 3.0f;    // 自動回収車両の磁石の回転 (rad/秒)
constexpr float kDrillSpinSpeed  = 4.0f;    // 採掘車両のドリルの回転 (rad/秒)
constexpr float kFlagSwaySpeed = 2.0f;     // 旗のなびく速さ
constexpr float kFlagSwayAmp   = 0.25f;    // 旗のなびく角度 (rad)
}

// ============================ 見た目 (サイズ / 色) ===========================
namespace vis {
// --- 地面 ---
constexpr float kTileThickness = 0.4f;     // 地面スラブの厚み (上面は y = 0)
constexpr int   kCheckerModulo = 2;        // 市松模様の周期
constexpr Rgb kGrassLight    = { 0.34f, 0.68f, 0.31f };
constexpr Rgb kGrassDark     = { 0.30f, 0.62f, 0.28f };
constexpr Rgb kPlatformColor = { 0.72f, 0.72f, 0.74f };   // 駅のホーム
constexpr Rgb kWaterColor    = { 0.20f, 0.45f, 0.85f };
constexpr float kWaterSink   = 0.08f;      // 水面は地面より少し低い
// --- 木 ---
constexpr float kTrunkWidth  = 0.25f;      // 幹の太さ
constexpr float kTrunkHeight = 0.9f;
constexpr Rgb   kTrunkColor  = { 0.45f, 0.28f, 0.12f };
constexpr float kLeavesLowSize   = 0.95f;  // 下段の葉 (四角錐): 幅
constexpr float kLeavesLowHeight = 0.9f;   //                    高さ
constexpr float kLeavesLowY      = 1.35f;  //                    中心の高さ
constexpr Rgb   kLeavesLowColor  = { 0.12f, 0.45f, 0.15f };
constexpr float kLeavesHighSize   = 0.70f; // 上段の葉
constexpr float kLeavesHighHeight = 0.70f;
constexpr float kLeavesHighY      = 1.85f;
constexpr Rgb   kLeavesHighColor  = { 0.18f, 0.55f, 0.20f };
// --- 岩 ---
constexpr float kRockWidth  = 0.85f;
constexpr float kRockHeight = 0.65f;
constexpr float kRockY      = 0.32f;
constexpr Rgb   kRockColor  = { 0.50f, 0.53f, 0.60f };
constexpr float kOreSize    = 0.30f;       // 岩に埋まった鉄鉱石のこぶ
constexpr float kOreOffsetX = 0.18f;
constexpr float kOreOffsetZ = -0.10f;
constexpr float kOreY       = 0.45f;
constexpr Rgb   kOreColor   = { 0.90f, 0.60f, 0.35f };
// --- 壊れない岩の塊 (壊せる岩より大きく暗い。上に青い結晶が生えている) ---
constexpr float kBoulderSize   = 1.05f;    // 本体の球 (幅)
constexpr float kBoulderHeight = 1.0f;
constexpr float kBoulderY      = 0.45f;
constexpr Rgb   kBoulderColor  = { 0.33f, 0.34f, 0.40f };
constexpr float kBoulderBumpSize    = 0.55f;   // 横のこぶ
constexpr float kBoulderBumpOffsetX = 0.28f;
constexpr float kBoulderBumpOffsetZ = -0.22f;
constexpr float kBoulderBumpY       = 0.80f;
constexpr Rgb   kBoulderBumpColor   = { 0.42f, 0.43f, 0.50f };
constexpr float kBoulderSpikeSize   = 0.35f;   // 結晶 (壊せない目印)
constexpr float kBoulderSpikeHeight = 0.6f;
constexpr float kBoulderSpikeY      = 1.0f;
constexpr Rgb   kBoulderSpikeColor  = { 0.55f, 0.70f, 0.95f };
// --- 橋 (水の上の木の床。四隅に杭) ---
constexpr float kBridgeDeckThickness = 0.12f;
constexpr float kBridgeDeckY         = -0.01f;   // 床の中心の高さ (上面が y = 0.05)
constexpr Rgb   kBridgeDeckColor     = { 0.62f, 0.45f, 0.25f };
constexpr int   kBridgeSlatCount     = 4;        // 床板の本数
constexpr float kBridgeSlatWidth     = 0.96f;
constexpr float kBridgeSlatHeight    = 0.03f;
constexpr float kBridgeSlatThickness = 0.10f;
constexpr float kBridgeSlatStep      = 0.25f;    // 床板の間隔
constexpr float kBridgeSlatY         = 0.065f;
constexpr Rgb   kBridgeSlatColor     = { 0.52f, 0.36f, 0.18f };
constexpr float kBridgePostSize   = 0.10f;       // 四隅の杭
constexpr float kBridgePostHeight = 0.22f;
constexpr float kBridgePostOffset = 0.42f;
constexpr float kBridgePostY      = 0.11f;
constexpr Rgb   kBridgePostColor  = { 0.40f, 0.27f, 0.12f };
// --- 柵 (ゴール駅の入口以外の列) ---
constexpr float kFenceThickness = 0.30f;
constexpr float kFenceHeight    = 0.70f;
constexpr Rgb   kFenceColor     = { 0.55f, 0.42f, 0.28f };
// --- 線路 ---
constexpr float kSleeperSize      = 0.9f;  // 枕木 (正方形)
constexpr float kSleeperThickness = 0.05f;
constexpr float kSleeperY         = 0.05f;
constexpr Rgb   kSleeperColor     = { 0.55f, 0.38f, 0.20f };
constexpr float kRailWidth  = 0.07f;       // レール
constexpr float kRailHeight = 0.07f;
constexpr float kRailLength = 1.0f;
constexpr float kRailGauge  = 0.22f;       // 中心からレールまでの距離
constexpr float kRailY      = 0.10f;
constexpr Rgb   kRailColor  = { 0.72f, 0.72f, 0.75f };
// --- 列車 ---
constexpr float kEngineWidth = 0.70f, kEngineHeight = 0.50f, kEngineLength = 1.00f, kEngineY = 0.40f;
constexpr Rgb   kEngineColor = { 0.80f, 0.20f, 0.20f };
constexpr float kCabWidth = 0.62f, kCabHeight = 0.40f, kCabLength = 0.40f, kCabY = 0.80f, kCabZ = -0.25f;
constexpr Rgb   kCabColor = { 0.55f, 0.12f, 0.12f };
constexpr float kChimneyWidth = 0.16f, kChimneyHeight = 0.35f, kChimneyY = 0.85f, kChimneyZ = 0.30f;
constexpr Rgb   kChimneyColor = { 0.10f, 0.10f, 0.10f };
constexpr float kWagonWidth = 0.70f, kWagonHeight = 0.45f, kWagonLength = 0.95f, kWagonY = 0.35f;
constexpr Rgb   kStorageWagonColor = { 0.60f, 0.45f, 0.20f };    // 1両目: 木と鉄の倉庫
constexpr Rgb   kCrafterWagonColor = { 0.20f, 0.55f, 0.60f };    // 2両目: 線路の加工車
constexpr float kCargoSize    = 0.16f;     // 積み荷 (木・鉄) の立方体
constexpr float kCargoLength  = 0.09f;
constexpr float kCargoY       = 0.66f;
constexpr float kCargoOffsetX = 0.15f;     // 木は左列(-)、鉄は右列(+)
constexpr float kCargoZStart  = -0.38f;    // 積み荷を並べ始める位置
constexpr float kCargoZStep   = 0.10f;
constexpr Rgb   kIronColor    = { 0.60f, 0.65f, 0.75f };
constexpr float kTrackItemWidth = 0.50f, kTrackItemHeight = 0.07f, kTrackItemY = 0.62f;   // 積まれた線路
constexpr Rgb   kTrackItemColor = { 0.80f, 0.62f, 0.35f };
// --- レール作成車両の進行バー (車体の側面) ---
constexpr float kCraftBarSideX    = 0.36f;     // 車体の側面の外側
constexpr float kCraftBarY        = 0.32f;
constexpr float kCraftBarThickness = 0.04f;
constexpr float kCraftBarFillThickness = 0.06f;   // 塗り部分は背景より少し厚くして重なりのちらつきを防ぐ
constexpr float kCraftBarHeight   = 0.08f;
constexpr float kCraftBarLength   = 0.80f;     // 満タンの長さ
constexpr float kCraftBarZ0       = -0.40f;    // バーの始まり (車両の後ろ側)
constexpr Rgb   kCraftBarColor    = { 0.30f, 1.00f, 0.50f };
constexpr Rgb   kCraftBarBgColor  = { 0.10f, 0.25f, 0.28f };
// --- 追加の車両 ---
constexpr Rgb   kCollectorWagonColor = { 0.90f, 0.55f, 0.15f };    // 自動回収: オレンジ (上で磁石が回る)
constexpr Rgb   kMinerWagonColor     = { 0.45f, 0.48f, 0.55f };    // 周囲採掘: 灰色 (上でドリルが回る)
constexpr Rgb   kDynamiteWagonColor  = { 0.60f, 0.15f, 0.15f };    // ダイナマイト作成: 暗い赤
constexpr float kMagnetSize = 0.45f, kMagnetHeight = 0.10f, kMagnetY = 0.68f;     // 磁石 (六角の円盤)
constexpr Rgb   kMagnetColor = { 0.85f, 0.85f, 0.95f };
constexpr float kDrillSize = 0.30f, kDrillHeight = 0.45f, kDrillY = 0.82f;        // ドリル (四角錐)
constexpr Rgb   kDrillColor = { 0.95f, 0.85f, 0.30f };
constexpr float kDynamiteStickWidth = 0.12f, kDynamiteStickLength = 0.20f;        // ダイナマイトの束 (貨車の上に並べる)
constexpr float kDynamiteStickY = 0.66f, kDynamiteStickOffsetX = 0.10f;
constexpr float kDynamiteStickStep = 0.20f;       // 束を並べる間隔 (車両の前後方向)
constexpr Rgb   kDynamiteColor = { 0.90f, 0.15f, 0.15f };
// --- ブレーキ結晶 (拾うと列車が一時的に遅くなる) ---
constexpr float kCrystalBaseY = 0.55f, kCrystalSize = 0.30f, kCrystalHeight = 0.50f;
constexpr Rgb   kCrystalColor = { 0.35f, 0.90f, 1.00f };
constexpr Rgb   kPlayerBoltHeadColor = { 0.45f, 1.00f, 0.55f };   // プレイヤー用ボルトの頭 (列車用は金色)
constexpr Rgb   kCpuMarkColor = { 0.80f, 0.82f, 0.88f };            // CPU の頭の上の印
constexpr float kCpuMarkSize = 0.18f, kCpuMarkY = 1.28f;
// --- 爆発 (ダイナマイト) ---
constexpr float kExplosionStartSize = 0.6f, kExplosionEndSize = 2.6f, kExplosionY = 0.5f;
constexpr float kExplosionRadiusGrow = 0.8f;   // 爆発範囲が 1マス広がるごとに 最後の大きさに足す量
constexpr Rgb   kExplosionColor = { 1.00f, 0.60f, 0.15f };
// --- プレイヤーが持っている物 (頭の上に積んで表示) ---
constexpr float kHeldItemSize  = 0.24f;        // 木・鉄の立方体
constexpr float kHeldItemStep  = 0.20f;        // 積む間隔
constexpr float kHeldItemBaseY = 1.62f;        // 最下段の高さ
constexpr float kHeldTrackWidth = 0.40f, kHeldTrackHeight = 0.08f, kHeldTrackLength = 0.24f;   // 線路 (平たい板)
// --- 地面に置かれた物 / 壊れた物が落とした物 (小さな山にして表示) ---
constexpr float kGroundItemSize    = 0.22f;
constexpr float kGroundItemSpacing = 0.26f;    // 山を作る間隔
constexpr float kGroundItemBaseY   = 0.14f;    // 一番下の高さ
constexpr int   kGroundItemColumns = 2;        // 1段に並べる数 (2 x 2)
constexpr int   kGroundItemShowMax = 12;       // 表示する最大個数
// --- プレイヤー ---
constexpr float kPlayerBodyWidth = 0.45f, kPlayerBodyHeight = 0.65f, kPlayerBodyDepth = 0.35f, kPlayerBodyY = 0.40f;
constexpr float kPlayerHeadSize = 0.38f, kPlayerHeadY = 0.90f;
constexpr Rgb   kSkinColor = { 0.95f, 0.78f, 0.60f };
constexpr float kPlayerNoseWidth = 0.12f, kPlayerNoseHeight = 0.12f, kPlayerNoseLength = 0.20f;   // 向きの目印
constexpr float kPlayerNoseY = 0.90f, kPlayerNoseZ = 0.22f;
constexpr Rgb   kNoseColor = { 1.00f, 0.40f, 0.20f };
constexpr float kMarkerWidth = 0.30f, kMarkerThickness = 0.06f, kMarkerY = 1.30f;   // 頭上のプレイヤー色の目印
// --- 向いているセルのハイライト ---
constexpr float kHighlightSize = 0.95f;
constexpr float kHighlightThickness = 0.02f;
constexpr float kHighlightY = 0.045f;
constexpr float kHighlightLayerStep = 0.004f;   // 複数人が同じセルを向いても重ならないよう、人ごとに少し持ち上げる
constexpr Rgb   kHighlightPlaceColor   = { 0.60f, 1.00f, 0.60f };   // 線路を置ける
constexpr Rgb   kHighlightHarvestColor = { 1.00f, 0.90f, 0.40f };   // 採取できる
constexpr Rgb   kHighlightBridgeColor  = { 0.40f, 0.75f, 1.00f };   // 橋を架けられる
// --- 駅 ---
constexpr float kStationWallHeight = 1.2f;       // スタート駅の壁の高さ
constexpr Rgb   kStationWallColor  = { 0.85f, 0.75f, 0.60f };
constexpr Rgb   kStationRoofColor  = { 0.75f, 0.25f, 0.20f };
constexpr float kRoofOverhang   = 0.3f;          // 屋根が壁からはみ出す量 (片側)
constexpr float kRoofGrow       = kRoofOverhang * 2.0f;   // 屋根の幅は壁より両側ぶん大きい
constexpr float kStartRoofHeight = 0.9f;
constexpr float kDoorThickness  = 0.06f;
constexpr Rgb   kDoorColor      = { 0.30f, 0.18f, 0.10f };
constexpr float kStartDoorWidth = 0.6f, kStartDoorHeight = 0.8f;
constexpr float kSignHeight     = 0.30f;         // 看板
constexpr float kStartSignWidth = 1.2f;
constexpr Rgb   kSignColor      = { 0.95f, 0.78f, 0.20f };
constexpr float kGoalDepth      = 3.0f;          // ゴール駅 (マップの右端の外側に建つ)
constexpr float kGoalWidth      = 5.0f;
constexpr float kGoalWallHeight = 1.8f;
constexpr float kGoalRoofHeight = 1.2f;
constexpr float kGoalDoorWidth  = 2.0f, kGoalDoorHeight = 1.2f;
constexpr float kPoleWidth = 0.08f, kPoleHeight = 1.2f;    // 旗ざお
constexpr Rgb   kPoleColor = { 0.60f, 0.60f, 0.62f };
constexpr float kFlagLength = 0.7f, kFlagHeight = 0.4f, kFlagThickness = 0.04f;
constexpr Rgb   kFlagColor = { 0.90f, 0.25f, 0.20f };
// --- ボルト ---
constexpr float kBoltBaseY = 0.55f;              // 浮いている高さの基準
constexpr float kBoltHeadSize = 0.36f, kBoltHeadHeight = 0.14f, kBoltHeadY = 0.12f;      // 六角の頭 (基準からの高さ)
constexpr float kBoltShaftWidth = 0.14f, kBoltShaftHeight = 0.34f, kBoltShaftY = -0.12f; // ねじ部
constexpr Rgb   kBoltHeadColor  = { 1.00f, 0.82f, 0.15f };
constexpr Rgb   kBoltShaftColor = { 0.85f, 0.65f, 0.10f };
constexpr float kBoltShadowSize = 0.45f, kBoltShadowHeight = 0.02f, kBoltShadowY = 0.03f;
constexpr Rgb   kBoltShadowColor = { 0.12f, 0.30f, 0.12f };
}

// ============================ 入力 (メニュー操作) ===========================
namespace input {
constexpr float kMenuRepeatDelay    = 0.40f;  // 押しっぱなしで連続入力が始まるまでの時間
constexpr float kMenuRepeatInterval = 0.08f;  // 連続入力の間隔
constexpr float kMenuStickThreshold = 0.5f;   // スティックを「倒した」とみなす大きさ (0..1)
}

// ============================ 設定 / サウンド ================================
namespace audio {
constexpr int   kVolumeSteps = 10;            // 音量の段階数 (0 = 無音, 10 = 最大)
constexpr float kVolumeCurve = 2.0f;          // 段階 → 音量の曲線 (2乗: 小さい側を細かく)
constexpr unsigned kSampleRate = 44100;       // サンプリング周波数 (Hz)
constexpr int   kSfxVoices   = 16;            // 効果音の同時発音数
// 合成する音の大きさ (0..1)
constexpr float kSfxAmplitude  = 0.35f;
constexpr float kLeadAmplitude = 0.16f;       // BGM: メロディ
constexpr float kBassAmplitude = 0.20f;       // BGM: ベース
constexpr float kHatAmplitude  = 0.05f;       // BGM: ハイハット
constexpr float kAttackSeconds  = 0.004f;     // 音の立ち上がり (プチノイズ防止)
constexpr float kReleaseSeconds = 0.012f;     // 音の終わりの減衰
constexpr float kPulseDuty = 0.25f;           // パルス波のデューティ比 (メロディ用)
constexpr float kNoteGateRatio = 0.92f;       // 音符の長さのうち実際に鳴らす割合 (隙間を作る)
constexpr float kBgmLeadDecay = 3.0f;         // メロディの減衰の速さ
constexpr float kBgmBassDecay = 1.5f;         // ベースの減衰の速さ
constexpr float kHatSeconds   = 0.03f;        // ハイハットの長さ
constexpr float kHatDecay     = 60.0f;        // ハイハットの減衰の速さ
constexpr float kBgmMenuBpm = 90.0f;          // タイトル/設定のBGMのテンポ
constexpr float kBgmPlayBpm = 132.0f;         // ゲーム中のBGMのテンポ
constexpr int   kMidiA4 = 69;                 // MIDIノート番号 (A4 = 440Hz)
constexpr float kFreqA4 = 440.0f;
constexpr int   kSemitonesPerOctave = 12;
constexpr float kTriangleGain = 4.0f;         // 三角波: 位相 0..0.5 を -1..1 に広げる倍率
constexpr uint32_t kNoiseSeed = 0x12345678u;  // ノイズ用乱数の種
constexpr float kTailSeconds = 0.05f;         // 効果音の最後に足す余韻の長さ
constexpr float kSampleToInt = 32767.0f;      // -1..1 → 16bit整数
}

namespace settings {
constexpr bool kDefaultFullscreen = false;
constexpr bool kDefaultVsync      = true;
constexpr bool kDefaultShowFps    = false;
constexpr int  kDefaultLanguage   = 1;        // 0 = English, 1 = 日本語
constexpr int  kDefaultDifficulty = 1;        // 0 = イージー, 1 = ノーマル, 2 = ハード, 3 = ヘル, 4 = カスタム
constexpr int  kDefaultMasterVolume = 8;      // 0..audio::kVolumeSteps
constexpr int  kDefaultMusicVolume  = 6;
constexpr int  kDefaultSfxVolume    = 8;
}
constexpr unsigned kMinimizedSleepMs = 50;    // 最小化中の待ち時間 (CPUを使い続けないように)

// ============================ UI =============================================
namespace ui {
// 日本語の文字: 16x16 ドットの文字を、英語の 5x7 ドット文字と同じ高さになるよう縮めて描く
constexpr int   kJpCellDots = 16;                       // 日本語の文字の一辺 (ドット)
constexpr float kJpDotScale = 7.0f / 16.0f;             // 1ドットの大きさ = 英語の 1ドット × この倍率 (5x7 の高さ 7 に 16 ドットを収める)
// UI は縦 kVirtualHeight の仮想座標で配置する (横幅は画面の縦横比で決まる)。
// 画面サイズ (フルスクリーンなど) が変わっても、配置と文字の大きさは同じ比率で拡縮される
constexpr float kVirtualHeight = 720.0f;

// 文字 (5x7 のドット文字を立方体のインスタンスで描く)
constexpr int   kGlyphCols    = 5;         // 1文字の横ドット数
constexpr int   kGlyphRows    = 7;         // 縦ドット数
constexpr int   kGlyphAdvance = 6;         // 次の文字までの送り (横ドット数 + 字間1)
constexpr float kPixelFill    = 0.92f;     // 1ドットの大きさ (隣との隙間を少し空ける)
constexpr float kShadowAlpha  = 0.55f;     // 文字の影の濃さ
constexpr float kShadowOffset = 0.5f;      // 影のずれ (ドット単位)
constexpr float kRectThickness = 0.04f;    // UI 矩形の奥行きの厚み
// 奥行き (正射影の z: 0 = 手前, 1 = 奥)。半透明は遠い物から Submit する
constexpr float kZDim    = 0.9f;           // 暗幕
constexpr float kZShadow = 0.6f;           // 文字の影
constexpr float kZText   = 0.5f;           // 文字
constexpr float kZFade   = 0.1f;           // フェード用の暗幕 (最前面)

// 文字色
constexpr Rgb kColorGold  = { 1.00f, 0.85f, 0.30f };
constexpr Rgb kColorWhite = { 1.00f, 1.00f, 1.00f };
constexpr Rgb kColorGray  = { 0.80f, 0.85f, 0.90f };
constexpr Rgb kColorRed   = { 1.00f, 0.35f, 0.30f };
constexpr Rgb kColorGreen = { 0.55f, 1.00f, 0.55f };
constexpr Rgb kColorBarOff = { 0.25f, 0.28f, 0.32f };  // 音量バーの空きマス
constexpr Rgb kColorCyan   = { 0.45f, 0.95f, 1.00f };  // 列車が遅くなっている表示
// 暗幕の色 (a = 濃さ)
constexpr Rgba kTitleDim = { 0.00f, 0.00f, 0.00f, 0.45f };
constexpr Rgba kClearDim = { 0.00f, 0.12f, 0.04f, 0.55f };
constexpr Rgba kOverDim  = { 0.18f, 0.00f, 0.00f, 0.60f };
constexpr Rgba kPauseDim    = { 0.00f, 0.00f, 0.00f, 0.55f };
constexpr Rgba kSettingsDim = { 0.00f, 0.00f, 0.00f, 0.70f };

// シーン遷移 / 演出
constexpr float kFadeTime    = 0.40f;      // 暗転/明転にかける時間
constexpr float kResultDelay = 1.20f;      // ゲーム終了から結果画面に切り替わるまで
constexpr float kOrthoNearZ = 0.0f;     // UI の正射影の手前/奥の z
constexpr float kOrthoFarZ  = 1.0f;
constexpr float kBlinkPeriod = 1.2f;       // 「PRESS ...」の点滅の周期
constexpr float kBlinkOnTime = 0.8f;       // 周期のうち表示している時間
constexpr float kDemoRestartDelay = 3.0f;    // タイトル背景のデモプレイが終わって (クリア / 脱線) から、次のデモを始めるまで (秒)

// タイトル画面のレイアウト (y = 画面上端からのピクセル, px = 1ドットの大きさ)
constexpr float kTitleLogoY = 130, kTitleLogoPx = 16;
constexpr float kTitleSubY = 280, kTitleSubPx = 5;
constexpr float kTitleHint1Y = 596, kTitleHint2Y = 628, kTitleHint3Y = 660, kTitleHintPx = 3;
// ゲーム中のHUD
constexpr float kHudX = 20;
constexpr float kHudLine1Y = 16, kHudLine1Px = 4;
constexpr float kHudLine2Y = 52, kHudLine2Px = 3;
constexpr float kHudLine3Y = 80, kHudLine3Px = 3;     // 列車の状態 (減速中・ダイナマイトの本数)
constexpr float kHudPlayerTopY = 112;      // プレイヤーごとの「持ち物」表示の1行目
constexpr float kHudPlayerStep = 30, kHudPlayerPx = 3;
constexpr float kHudSwatchSize = 18, kHudSwatchGap = 10;   // 色見本の四角の大きさ / 文字との間隔
constexpr float kHudBottomMargin = 36;
constexpr float kHudHintStep = 28;         // 画面下の操作ヒントの行間     // 画面下端から「JOIN」表示までの距離
constexpr float kBannerY = 260, kBannerPx = 12;   // 「DERAILED! / GOAL!」「STAGE n」
constexpr float kStageBannerTime = 1.5f;          // ステージ開始時に「STAGE n」を出しておく時間
constexpr float kBannerPulseSpeed = 8.0f;         // 「GOAL RUSH!!」の脈動の速さ
constexpr float kBannerPulseAmp   = 0.08f;        // 脈動の大きさ (文字の大きさの ±8%)
// 結果画面
constexpr float kResultTitleY = 130, kResultTitlePx = 16;
constexpr float kResultLine1Y = 290, kResultLine1Px = 6;   // 距離 / 線路の数
constexpr float kResultLine2Y = 350, kResultLine2Px = 5;   // ボルト
constexpr float kResultLine3Y = 410, kResultLine3Px = 6;   // スコア
constexpr float kResultLine4Y = 470, kResultLine4Px = 4;   // 人数
constexpr float kResultPromptY = 540, kResultPromptPx = 4;
// チュートリアルの案内パネル (HUD の下。半透明の背景に、ステップ番号と、今やること)
constexpr float kTutorialPanelY = 292, kTutorialPanelH = 96;
constexpr float kTutorialLabelY = 300, kTutorialLabelPx = 4;
constexpr float kTutorialTextY  = 344, kTutorialTextPx  = 4;
constexpr Rgba  kTutorialDim    = { 0.00f, 0.00f, 0.00f, 0.55f };
// メニュー (タイトル / ポーズ)
constexpr int kMaxMenuItems = 8;                                    // 縦に並べるメニューの最大項目数
constexpr float kMenuTopY = 332, kMenuStep = 54, kMenuPx = 5;       // タイトルのメニュー
constexpr float kPauseTitleY = 130, kPauseTitlePx = 12;             // 「PAUSED」
constexpr float kPauseMenuTopY = 290;                               // ポーズのメニュー (間隔・大きさは kMenuStep / kMenuPx)
constexpr float kPauseHintY = 600, kHintPx = 3;                     // 操作ヒント
// 強化ショップ (3ページ: プレイヤー / 車両強化 / 車両追加。上のタブを左右で切り替える)
constexpr float kShopTitleY = 28, kShopTitlePx = 8;
constexpr float kShopBoltsY = 92, kShopBoltsPx = 5;
constexpr float kShopTabY = 138, kShopTabPx = 3, kShopTabGap = 30;
constexpr float kShopTopY = 190, kShopRowStep = 32;
constexpr float kShopTextPx = 3;
constexpr float kShopPanelWidth = 900;                              // 項目を並べる幅 (画面中央に置く)
constexpr float kShopBarOffset = 340, kShopCostOffset = 600;        // 左端から レベルバー / 値段 までの距離
constexpr float kShopCellW = 18, kShopCellH = 18, kShopCellGap = 5; // レベルバーの1マス
constexpr float kShopDescY = 610, kShopHintY = 655;
// キーコンフィグ画面
constexpr float kKeyTitleY = 40, kKeyTitlePx = 9;
constexpr float kKeyTabY = 130, kKeyTabPx = 4, kKeyTabGap = 40;     // 「KEYBOARD 1 / KEYBOARD 2 / GAMEPAD」の切替
constexpr float kKeyRowTopY = 210, kKeyRowStep = 46, kKeyTextPx = 4;
constexpr float kKeyPanelWidth = 760, kKeyValueOffset = 400;        // 項目を並べる幅 / 左端からキー名までの距離
constexpr float kKeyMessageY = 590, kKeyHintY = 650;
constexpr float kKeyMessageSeconds = 1.5f;                          // 「そのキーは使えません」を出しておく時間
// カスタム難易度の編集画面 (行が多いので、カーソルに合わせてスクロールする一覧)
constexpr float kCustomTitleY = 36, kCustomTitlePx = 8;
constexpr float kCustomSectionY = 112, kCustomSectionPx = 4;        // 今いる区分の見出し (基本設定 / 初期強化)
constexpr float kCustomTopY = 160, kCustomRowStep = 36, kCustomTextPx = 3;
constexpr int   kCustomVisibleRows = 12;                            // 一度に見える行数
constexpr float kCustomPanelWidth = 900;
constexpr float kCustomValueOffset = 520;                           // 左端から値の列までの距離
constexpr float kCustomHintY = 640, kCustomCountY = 112;
// 設定画面
constexpr float kSettingsTitleY = 60, kSettingsTitlePx = 10;
constexpr float kSettingsTopY = 140, kSettingsRowStep = 32, kSettingsTextPx = 4;
constexpr float kSettingsPanelWidth = 820;                          // 項目を並べる幅 (画面中央に置く)
constexpr float kSettingsValueOffset = 520;                         // 左端から値の列までの距離
constexpr float kVolumeCellW = 24, kVolumeCellH = 26, kVolumeCellGap = 6;   // 音量バーの1マス
constexpr float kVolumeNumberGap = 14;                              // バーと数字の間
constexpr float kSettingsHintY = 650;
constexpr float kFpsMargin = 16, kFpsPx = 3;                        // 画面右上の FPS 表示
constexpr float kFpsInterval = 0.5f;                                 // FPS を更新する間隔 (秒)
constexpr float kJoinPromptPx = 6;                                  // 「PRESS ... TO JOIN」
}

} // namespace cfg
