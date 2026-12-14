#pragma once
#include <DirectXMath.h>
#include <cstdint>
#include <vector>
#include <functional>
#include "Config.h"
#include "Renderer.h"
#include "Upgrade.h"

// Unrailed! 風のプロトタイプ（最大6人のローカル協力プレイ: キーボード2 + パッド4）
//   - プレイヤーは 1種類の物 (木 / 鉄 / 線路) しか持てない。持っている物は頭の上とHUDに表示される
//   - 木・岩を採取して持つ → 貨物車両に預ける → レール作成車両が 木 + 鉄 から線路を作る
//     → 線路を取り出して持つ → 線路の先端に置く
//   - 持っている物は地面に置ける。地面の物は採取ボタンで拾える
//   - ステージクリア後のショップで、ボルトを使ってプレイヤー / 列車を強化したり、車両を買い足せる
//       車両: 自動回収 (近くの落とし物とボルトを集める) / 周囲採掘 (近くの木・岩を掘る) /
//             ダイナマイト作成 (壊れない岩を爆破できるダイナマイトを作る)
//   - 列車を遅くする手段: TRAIN BRAKE の強化 / ブレーキ結晶を拾う (一時的) / 橋の上は徐行
//   - 持っている物と同じ物が近くの地面に落ちていれば、通りがかりに自動で拾う
//   - 走り続ける列車の前に線路を敷き続ける。線路が途切れたらゲームオーバー
//   - 右端のゴール駅の入口まで線路を繋げばクリア → 次のステージへ (だんだん難しくなる)
//   - ステージ: 木 / 岩 / 壊れない岩の塊 / 水(木を持っていれば橋を架けられる) / 駅 / ボルト(拾うとスコア)
//   - 列車は固く、プレイヤーは車両をすり抜けられない (押し出される)

struct Input {                      // 1人ぶんの入力 (キーボード/パッド共通)
    float moveX = 0, moveZ = 0;     // 移動方向 -1..1 (アナログ対応)
    bool  harvest = false;          // 採取ボタン: 木・岩を拾う / 貨物車両に預ける / レール作成車両から線路を取り出す
    bool  place   = false;          // 設置ボタン: 線路を置く / 水の上なら橋を架ける
    bool  drop    = false;          // 置くボタン: 持っている物を向いているマスの地面に置く
    bool  restart = false;          // 今のステージをやり直す (キーボード R)
    int   faceX = 0, faceZ = 0;     // 0 以外なら、動かずに向きだけをこの方向 (上下左右) に変える (CPU が目的の物の方を向くのに使う)
};

struct IVec2 { int x = 0, z = 0; }; // マス座標

// プレイヤーが持てる物
enum class Item { None, Wood, Iron, Track, Dynamite };

// 列車の車両の種類 (先頭 = 機関車)。最初は 機関車 + 貨物 + レール作成 の3両で、残りはショップで買って連結する
enum class Wagon { Engine, Cargo, Crafter, Collector, Miner, Dynamite };
// CPU プレイヤーの役割 (人が足りない時の助っ人。決まった単純な動きを繰り返す)
enum class CpuRole {
    None,       // CPU ではない / 参加しない
    Worker,     // 作業: 木・岩の採掘 / 線路の敷設 / 橋を、状況を見て切り替える (線路がゴールまで繋がったら何もしない)
    Count
};
constexpr int kCpuRoleCount = (int)CpuRole::Count;
static_assert(kCpuRoleCount == cfg::kCpuRoleKinds, "CPU の役割の数が Config と合っていない");

struct HeldItem {                   // 持っている物 (1種類だけ。count 個)
    Item item  = Item::None;
    int  count = 0;
};

// マスの種類
enum class Tile : uint8_t {
    Grass,      // 草地 (歩ける / 線路を置ける)
    Tree,       // 木 (採取で木を得る。通れない)
    Rock,       // 岩 (採取で鉄を得る。通れない)
    HardRock,   // 壊れない岩の塊 (採取できない。通れない)
    Water,      // 水 (通れない / 線路も置けない。木があれば橋を架けられる)
    Bridge,     // 橋 (歩ける / 線路を置ける)
    Platform,   // 駅のホーム (歩ける / 線路を置ける)
    Building,   // スタート駅の建物 (通れない)
    Fence,      // ゴール駅の柵 (通れない)
};
enum class State { Playing, GameOver, Clear };

// ゲーム内で起きた出来事 (効果音などの演出用。Game は音を知らず、App が TakeEvents() で受け取って鳴らす)
enum class GameEvent {
    Harvest,        // 木・岩を採取した
    PlaceTrack,     // 線路を置いた
    BuildBridge,    // 橋を架けた
    Bolt,           // ボルトを拾った
    Deposit,        // 貨物車両に預けた
    Pickup,         // レール作成車両から線路を取り出した
    Craft,          // レール作成車両が線路を1本作った
    Deny,           // できない操作 (手がふさがっている・材料が無い など)
    Drop,           // 持っている物を地面に置いた
    Smash,          // 採取の巻き添えで隣の木・岩が壊れた
    Collect,        // 自動回収車両が回収した
    Explosion,      // ダイナマイトが爆発した
    BrakeCrystal,   // ブレーキ結晶を拾った (列車が一時的に遅くなる)
    Pushed,         // 列車に押された (押され始めた時だけ)
    Respawn,        // 挟まれてリスポーンした
    RushStart,      // ゴールラッシュが始まった
    Clear,          // ステージクリア
    GameOver,       // ゲームオーバー
};

class GamePainter;                  // 描画ヘルパ (Game.cpp 内で定義)

class Game {
public:
    static constexpr int W = cfg::kMapW;                 // マップの幅
    static constexpr int H = cfg::kMapH;                 // マップの奥行き
    static constexpr int MaxPlayers = cfg::kMaxPlayers;
    // 描画に使うメッシュのID (Renderer::AddMesh の戻り値)
    struct Meshes { int cube = -1, sphere = -1, pyramid = -1, hex = -1; };
    struct GroundItem {                     // 地面に落ちている物 (1マスに1山)
        IVec2    cell;
        HeldItem stack;
    };
    struct BoltItem {                       // 地面に落ちているボルト (列車用 / プレイヤー用)
        IVec2 cell;
        bool  forPlayer = false;            // true = プレイヤー用 (拾った人のボルトになる)、false = 列車用 (チーム共有)
    };
    struct Particle {                       // 見た目だけの破片 (木・岩を壊した時 / 橋を架けた時)
        float x = 0, y = 0, z = 0;          // 位置
        float vx = 0, vy = 0, vz = 0;       // 速度
        float age = 0, life = 1;            // 経過時間 / 消えるまでの時間
        float size = 0.1f, spin = 0;        // 大きさ / 回転
        cfg::Rgb color = { 1.0f, 1.0f, 1.0f };
        bool  ring = false;                 // true = 広がる波紋 (平たい円盤)。age が負の間は まだ出ていない (出るまでの遅れ)
        bool  streak = false;               // true = 水滴 (速いほど縦に伸びる)
    };
    struct Explosion {                      // 爆発の演出 (age が kExplosionSeconds になるまで)
        IVec2 cell;
        float age = 0;
        int   radius = 1;                   // 爆発の範囲 (大きさの演出に使う)
    };
    struct CarBox {                         // 列車の車両 1両ぶんの当たり判定 (向き付きの箱)
        Wagon type = Wagon::Engine;         // 車両の種類
        float x = 0, z = 0, yaw = 0;        // 中心の位置と向き
        float halfW = 0, halfL = 0;         // 幅・長さの半分 (判定の余白を含む)
    };

    // ---- ステージの開始 ----
    void Reset(uint32_t seed);              // 最初から (ステージ1・スコア0)。参加中のプレイヤーは維持
    void StartTutorial(uint32_t seed);      // チュートリアル用の専用ステージ (列車はゆっくりで、ゲームオーバーにならない)
    // 難易度 (0 = イージー, 1 = ノーマル, 2 = ハード, 3 = カスタム)。次に始めるステージから反映される。
    //   custom / customUpgrades はカスタムの時に使う (数値と、ゲーム開始時の強化のレベル)
    void SetDifficulty(int d, const cfg::DifficultyParams& custom, const int customUpgrades[kUpgradeCount]);
    int  Difficulty() const { return difficulty_; }
    bool IsTutorial() const { return tutorial_; }
    void NextStage(uint32_t seed);          // クリア後に次のステージへ (スコア・ボルト・貨物・持ち物は引き継ぐ)
    void RestartStage(uint32_t seed);       // 今のステージをやり直す (ステージ開始時の状態に戻す)

    int  AddPlayer();                       // 空きスロットに参加 (戻り値 = プレイヤー番号, 満員なら -1)
    void RemovePlayer(int idx);
    int  PlayerCount() const;               // 参加している全員 (CPU を含む)
    int  HumanCount() const;                // 参加している人 (CPU を除く)
    int  AddCpu(CpuRole role);              // CPU を 空いているスロットの後ろから入れる (戻り値 = プレイヤー番号, 満員なら -1)
    void ClearCpus();                       // CPU を全員外す
    bool PlayerIsCpu(int i) const { return players_[i].cpu; }
    CpuRole PlayerRole(int i) const { return players_[i].role; }

    void Update(float dt, const Input in[MaxPlayers]);   // ゲームの進行 (Playing 中だけ呼ぶ)
    void Animate(float dt) { animTime_ += dt; }          // 水・ボルト・旗のアニメ用の時計 (毎フレーム呼ぶ)
    void Render(Renderer& r, const Meshes& m) const;     // 世界を Submit する
    void Camera(DirectX::XMFLOAT3& eye, DirectX::XMFLOAT3& target) const;

    // シーン/HUD から参照する情報
    State GetState() const { return state_; }
    int   Stage() const    { return stage_; }
    int   Wood() const     { return cargoWood_; }        // 貨物車両に積んである木
    int   Iron() const     { return cargoIron_; }        // 貨物車両に積んである鉄
    int   Tracks() const   { return crafterTracks_; }    // レール作成車両にある線路 (取り出せる数)
    bool  PlayerActive(int i) const { return players_[i].active; }
    void  PlayerPosition(int i, float& x, float& z) const { x = players_[i].px; z = players_[i].pz; }
    HeldItem PlayerHeld(int i) const { return players_[i].held; }   // プレイヤー i が持っている物
    int   TrainBolts() const { return trainBolts_; }     // 列車用ボルト (チーム共有。列車・車両の強化に使う)
    int   PlayerBolts() const { return playerBolts_; }   // プレイヤー用ボルト (取得数は全員で共有。誰でも全部を、自分の強化に使える)
    int   PathLength() const { return (int)path_.size(); }
    int   Score() const;                                 // 通算スコア (前のステージぶん + 今のステージ)
    float CraftProgress() const;                         // 線路を作っている途中の進み具合 0..1

    // ---- 強化 (ステージクリア後のショップ) ----
    // プレイヤーの強化は「プレイヤーごと」(プレイヤー用ボルトで買う)。車両の強化・車両は列車に属する (列車用ボルトで買う)。
    //   player = プレイヤー番号。列車・車両の強化では -1 (省略) を渡す
    int  UpgradeLevel(Upgrade u, int player = -1) const; // 強化の今のレベル
    int  UpgradeCost(Upgrade u, int player = -1) const;  // 次のレベルの値段 (最大レベルなら -1)
    bool CanBuy(Upgrade u, int player = -1) const;       // 最大レベルでなく、ボルトが足りるか
    bool BuyUpgrade(Upgrade u, int player = -1);         // 購入する (買えたら true)
    // 強化を反映した、今の性能 (プレイヤーの強化はプレイヤーごと)
    float MoveSpeedMultiplier(int player) const;         // 移動速度の倍率
    int   CarryMax(int player) const;                    // 一度に持てる数
    float YieldChance(int player) const;                 // 採取で 1個増える確率 (0..1)
    float SmashChance(int player) const;                 // 採取した物の隣の木・岩が壊れる確率 (0..1)
    float CraftSeconds() const;                          // 線路を1本作る時間
    int   CrafterCapacity() const;                       // レール作成車両の線路の積載量
    int   CargoCapacity() const;                         // 貨物車両の積載量 (木・鉄それぞれ)
    float BrakeMultiplier() const;                       // TRAIN BRAKE による速度の倍率 (1 = 強化なし)
    float CollectorRadius() const;                       // 自動回収車両の回収範囲 (マス)
    float MinerRadius() const;                           // 周囲採掘車両の採掘範囲 (マス)
    float DynamiteSeconds() const;                       // ダイナマイトを1回作る時間
    int   DynamitePerCraft() const;                      // 1回に作れるダイナマイトの数
    int   DynamiteCapacity() const;                      // ダイナマイト作成車両の積載量
    int   BlastRadius() const;                           // 爆発の範囲 (爆心から何マスまで)
    bool  IsUpgradeAvailable(Upgrade u) const;           // 前提の車両を持っていて、買える状態か (ボルトは問わない)
    float TrainSpeed() const;               // 今の列車の速さ (ゴールラッシュ中は加速した値)
    bool  IsRushing() const;                // 線路がゴールまで繋がり、列車が全速力で向かっているか
    float SlowSeconds() const { return slowTimer_; }     // ブレーキ結晶で遅くなっている残り時間 (0 = 遅くなっていない)
    bool  OnBridge() const;                 // 機関車が橋を渡っている (徐行中)
    bool  HasWagon(Wagon w) const;          // その車両が連結されているか
    int   DynamiteStock() const { return dynamiteStock_; }   // ダイナマイト作成車両にある本数
    float DynamiteProgress() const;         // ダイナマイトを作っている途中の進み具合 0..1
    void  SetCameraX(float x) { camX_ = x; }             // タイトルのデモ表示用

    // 前回から起きた出来事を受け取る (受け取ると空になる)
    std::vector<GameEvent> TakeEvents() { std::vector<GameEvent> e; e.swap(events_); return e; }

private:
    struct Player {
        bool  active = false;
        float px = 0, pz = 0;               // 位置 (セル中心 = 整数座標)
        IVec2 face{ 1, 0 };                 // 向き
        bool  pushed = false;               // 前のフレームで列車に押されていたか (押され始めの検出用)
        HeldItem held;                      // 持っている物
        float noPickupTimer = 0;            // 置いた直後は自動で拾い直さない (残り時間)
        int   upgrades[kPlayerUpgradeCount] = {};   // このプレイヤーの強化のレベル (Upgrade の先頭の4つ)
        bool  cpu = false;                  // CPU か
        CpuRole role = CpuRole::None;       // CPU の役割
        float cpuTimer = 0;                 // CPU が次に動作するまでの待ち時間
        float cpuIdle = 0;                  // CPU が「仕事が見つからない」状態が続いている時間
        float cpuStuck = 0;                 // CPU が「動こうとしても進めない」状態が続いている時間
        float cpuLastX = 0, cpuLastZ = 0;   // 前フレームの位置 (進めているかの判定用)
        IVec2 cpuLastTarget = { -1, -1 };   // 今向かっている仕事の相手のマス (諦めた時に避ける)
        IVec2 cpuBan[cfg::kCpuBanSlots] = {};         // 諦めて、しばらく避ける相手のマス
        float cpuBanTime[cfg::kCpuBanSlots] = {};     // その残り時間 (0 以下 = 避けない)
    };

    // --- ステージ生成 ---
    void StartStage(uint32_t seed);         // 現在の stage_ でステージを作って開始状態にする
    void BuildTutorialStage();              // チュートリアルの地形 (決まった配置)
    void RebuildTrain();                    // 買った車両に合わせて train_ を作り直す
    void Emit(GameEvent e) { events_.push_back(e); }
    uint32_t Rand();
    float    Rand01();                      // 0 以上 1 未満の乱数
    void BuildStage();                      // 地形・線路・水・岩の塊・資源・ボルトをまとめて作る
    void ClearMap();                        // 全部草地にして、駅を置く
    void PlacePonds();
    void PlaceBoulders();
    void RemoveHazards();                   // 水と岩の塊を取り除く (配置の引き直し用)
    bool GoalReachable() const;             // 線路の先端からゴール駅の入口まで行けるか (水は橋で渡れる扱い)
    void ScatterResources();                // 木と岩
    void ScatterBolts();
    void ScatterCrystals();                 // ブレーキ結晶を置く
    static bool IsGateRow(int z);           // ゴール駅の入口の行か
    bool IsGoal(IVec2 c) const;             // ゴール駅の入口のマスか

    // --- 判定 ---
    bool InBounds(IVec2 c) const { return c.x >= 0 && c.z >= 0 && c.x < W && c.z < H; }
    bool Solid(float x, float z) const;
    bool Blocked(float x, float z) const;   // 体の四隅のどれかが歩けないマスに入るか
    void TryMove(Player& p, float dx, float dz);
    void CollectBolts(Player& p);
    IVec2 FaceCell(const Player& p) const;
    int   PlayerIndex(const Player& p) const { return (int)(&p - players_); }    // players_ の何番目か
    bool  FindHarvestTarget(const Player& p, IVec2& out) const;   // 採取する木・岩 (向いているマス優先。無ければ向いている先の範囲から)
    void  SyncCpuUpgrades();                // CPU の強化を 1P (最初の人) と同じにする

    // --- エフェクト (見た目だけの演出) ---
    float FxRand();                                                  // 0..1 (演出専用の乱数)
    void  AddParticle(const Particle& q);
    void  SpawnChips(float cx, float cz, float y0, int count, const cfg::Rgb& a, const cfg::Rgb& b, float sizeScale, float speedScale);
    void  SpawnTileBreakFx(IVec2 c, Tile t);                         // 木・岩・壊れない岩を壊した時の破片
    void  SpawnBridgeFx(IVec2 c);                                    // 橋を架けた時の水しぶき・板・波紋
    void  UpdateParticles(float dt);

    // --- CPU プレイヤー (人が足りない時の助っ人。決まった単純な動きを繰り返す) ---
    //   CPU はカメラに映る範囲の中の仕事だけをする (複数の CPU が遠くの仕事を取り合って、カメラを引っ張り合わないように)
    enum class CpuGo { NoRoute, Moving, Ready };                     // 立ち位置までの道が無い / 歩いている / 着いて向き終わった
    Input ThinkCpu(int idx, float dt);                               // CPU の今フレームの入力を決める (継続できない時は 持ち物を落として諦める)
    bool  ThinkWorker(Player& p, Input& in);                         // 作業: 採掘・線路の敷設・橋・落とし物を、状況を見て切り替える (仕事があれば true)
    bool  CpuMine(Player& p, Input& in, Item want, const IVec2* forced);   // want (木 / 鉄) の木・岩 まで歩いて採取する (行ける所があれば true)
    bool  CpuDeposit(Player& p, Input& in);                          // 貨物車両まで歩いて預ける
    bool  CpuTakeFromWagon(Player& p, Input& in, Wagon type);        // 車両まで歩いて取り出す
    bool  CpuPlaceAt(Player& p, Input& in, IVec2 target);            // target の隣まで歩いて、target に設置 (線路・橋)
    bool  CpuPickUpGround(Player& p, Input& in, Item item);          // 地面に落ちている item の山まで歩いて拾う
    void  CpuBan(Player& p, IVec2 t);                                // t (仕事の相手) を しばらく避ける
    bool  CpuBanned(const Player& p, IVec2 t) const;                 // t は避けている相手か
    // isStand(c, t): c が「t に作業できる立ち位置」なら true (t は作業する相手のマス)。そこまで歩き、着いたら t の方を向く
    CpuGo CpuGoAndFace(Player& p, const std::function<bool(IVec2, IVec2&)>& isStand, Input& in) const;
    bool  SearchWalk(IVec2 from, const std::function<bool(IVec2)>& isGoal, IVec2& next, IVec2* goalOut = nullptr) const;   // 幅優先探索で最初の一歩を求める
    bool  WalkableCell(IVec2 c) const;                               // 歩けるマスか
    bool  InCpuView(IVec2 c) const;                                  // CPU が仕事をしてよい範囲 (カメラに映る範囲の内側) か
    IVec2 CellOf(float x, float z) const { return { (int)floorf(x + cfg::kHalf), (int)floorf(z + cfg::kHalf) }; }
    int   FindWagonIndex(Wagon type) const;                          // 連結されている車両の番号 (無ければ -1)
    IVec2 WagonCell(int index) const;                                // その車両がいるマス
    bool  ForwardCell(IVec2& out) const;                             // 線路の先端からゴールまでの道筋 (手間が最小) を探して、次に線路を置くマス
    bool CanPlace(IVec2 c) const;           // 線路を置けるマスか
    // --- 持ち運びと貨車 ---
    bool CanCarry(const Player& p, Item it) const;   // 手が空いている / 同じ種類で持てる数に余裕がある
    void Give(Player& p, Item it);                   // 1個持たせる
    void TakeOne(Player& p);                         // 1個減らす (0個になったら手ぶら)
    int  FacedWagon(const Player& p) const;          // 向いている先の貨車 (貨物 / レール作成)。無ければ 0
    void DepositToCargo(Player& p);                  // 持っている木・鉄を貨物車両に預ける
    void TakeTracks(Player& p);                      // レール作成車両から線路を取り出す
    void TakeDynamite(Player& p);                    // ダイナマイト作成車両からダイナマイトを取り出す
    void Explode(IVec2 c);                           // ダイナマイトを爆発させる (壊れない岩を壊す)
    void AutoPickup(Player& p);                      // 持っている物と同じ種類が近くに落ちていれば自動で拾う
    void HarvestFacing(Player& p);                   // 向いているマスの 落ちている物 / 木・岩 を拾う
    void DropHeld(Player& p);                        // 持っている物を向いているマスの地面に置く

    // --- 地面の物 ---
    int  FindGroundItem(IVec2 c) const;              // マス c にある山の番号 (無ければ -1)
    void AddGroundItem(IVec2 c, Item it, int count); // 地面に置く (同じ種類の山があれば合わせる)
    bool PickUpGround(Player& p, int index);         // 山から持てるだけ拾う
    void SmashNeighbors(IVec2 c, const Player& p);                    // 強化の確率で、c の隣の木・岩も壊す (壊れた物は地面に落ちる)
    void PlaceFacing(Player& p);                     // 向いているマスに橋を架ける / 線路を置く
    int  StageRailScore() const;
    void TrainPoint(float t, float& x, float& z, float& yaw) const;
    float BaseSpeed() const;                // 列車の通常の速さ (加速 + ブレーキ強化 + 結晶 + 橋の徐行を反映)
    void UpdateWagons(float dt);            // 追加車両の自動動作
    void RunCollector(const CarBox& car, float dt);
    void RunMiner(const CarBox& car, float dt);
    void RunDynamiteCrafter(float dt);
    int  GetCars(CarBox cars[cfg::kMaxCars]) const;      // 全車両の判定用の箱を作る (戻り値 = 車両数)
    void ResolveTrainCollisions();          // プレイヤーを車両の外へ押し出す
    const CarBox* FirstCarOverlap(const CarBox* cars, int count, float x, float z, float radius) const;
    void RespawnPlayer(int idx);            // 挟まれて逃げ場が無い時: マルチ=他のプレイヤーの近く / ソロ=列車の近く
    bool PickRespawnSpot(const CarBox* cars, int count, float cx, float cz,
                         float minDist, float maxDist, float& outX, float& outZ);

    // --- 描画 ---
    void DrawTerrain(GamePainter& p) const;
    void DrawStations(GamePainter& p) const;
    void DrawBolts(GamePainter& p) const;
    void DrawTrack(GamePainter& p) const;
    void DrawTrain(GamePainter& p) const;
    void DrawPlayers(GamePainter& p) const;
    void DrawGroundItems(GamePainter& p) const;
    void DrawCrystals(GamePainter& p) const;
    void DrawExplosions(GamePainter& p) const;
    void DrawParticles(GamePainter& p) const;

    Tile  map_[H][W] = {};
    bool  onPath_[H][W] = {};
    std::vector<IVec2> path_;           // 線路のセル列 (列車はこの上を進む)
    std::vector<BoltItem> boltItems_;   // まだ拾われていないボルト (列車用 / プレイヤー用)
    std::vector<IVec2> crystals_;       // まだ拾われていないブレーキ結晶の位置
    std::vector<Explosion> explosions_; // 爆発の演出中のもの
    std::vector<Particle> particles_;   // 破片・水しぶきなどの演出 (見た目だけ)
    uint32_t fxSeed_ = 20240601u;       // 演出専用の乱数 (ゲームの乱数に影響しない)
    std::vector<Wagon> train_;          // 連結されている車両 (先頭 = 機関車)

    Player players_[MaxPlayers];
    int   cargoWood_ = 0, cargoIron_ = 0;            // 貨物車両の中身 (チーム共有)
    int   crafterTracks_ = 0;                        // レール作成車両にある線路
    float craftTimer_ = 0;                           // 線路を1本作るまでの経過時間
    int   dynamiteStock_ = 0;                        // ダイナマイト作成車両にあるダイナマイト
    float dynamiteTimer_ = 0;                        // ダイナマイトを1本作るまでの経過時間
    float collectTimer_ = 0, mineTimer_ = 0;         // 自動回収車両 / 採掘車両の動作間隔の計時
    float slowTimer_ = 0;                            // ブレーキ結晶の効果の残り時間
    int   trainBolts_ = 0;                           // 列車用ボルト (チーム共有。列車・車両の強化で消費する)
    int   playerBolts_ = 0;                          // プレイヤー用ボルト (全員で共有。プレイヤーの強化を買う時に消費する)
    int   playerBoltsAtStageStart_ = 0;              // やり直し用
    int   initialPlayerUpgrades_[kPlayerUpgradeCount] = {};   // ゲーム開始時のプレイヤーの強化 (カスタム難易度の初期強化)
    int   boltsCollected_ = 0;                       // これまでに拾ったボルトの総数 (スコア用。消費しても減らない)
    std::vector<GroundItem> groundItems_;            // 地面に落ちている物
    int   upgradeLevel_[kUpgradeCount] = {};         // 購入済みの強化のレベル (ゲームを最初からやり直すまで続く)

    // ステージ進行
    int   stage_ = 1;
    int   scoreBase_ = 0;               // 前のステージまでに確定した線路ぶんのスコア
    int   boltsAtStageStart_ = 0;       // やり直し用: ステージ開始時の状態 (ボルト・貨物・持ち物)
    int   boltsCollectedAtStageStart_ = 0;
    int   cargoWoodAtStageStart_ = 0, cargoIronAtStageStart_ = 0;
    int   dynamiteAtStageStart_ = 0;
    HeldItem heldAtStageStart_[MaxPlayers];
    int   pondCount_ = 0, boulderClusters_ = 0;      // このステージの池・岩の塊の数
    int   boltCount_ = 0;                            // このステージのボルトの数
    int   difficulty_ = cfg::kBaselineDifficulty;    // 難易度
    cfg::DifficultyParams customParams_ = cfg::kDefaultCustom;   // カスタムの数値
    int   customUpgrades_[kUpgradeCount] = {};       // カスタムの初期強化 (ゲーム開始時のレベル)
    bool  tutorial_ = false;                         // チュートリアル中か
    float trainAccel_ = 0;                           // 列車の加速量 (難易度で決まる)
    float trainStartSpeed_ = 0, trainMaxSpeed_ = 0;  // このステージの列車の速度

    float trainPos_ = 0;                // path_ 上の位置 (セル番号, 小数)
    float rushSpeed_ = 0;               // ゴールラッシュ中の列車の速さ
    bool  rushAnnounced_ = false;       // ゴールラッシュ開始のイベントを出したか
    std::vector<GameEvent> events_;     // まだ App が受け取っていない出来事
    float time_ = 0;                    // ステージの経過時間 (Playing 中のみ進む。列車の加速に使う)
    float animTime_ = 0;                // アニメ用の時計 (常に進む)
    float camX_ = 0;
    State state_ = State::Playing;
    uint32_t rng_ = 1;
};
