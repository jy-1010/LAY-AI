#pragma once
#include "Config.h"
#include "Loc.h"

// アップグレード (ステージクリア後のショップで、ボルトを使って購入する)。
//   ショップは 3ページ: ① プレイヤー ② 車両強化 (列車と各車両の強化) ③ 車両追加 (高額)
//   プレイヤーの強化は参加している全員に、車両の強化は列車に効く。
//   車両は購入すると列車に連結され、以降のステージでずっと使える (最大レベル 1 = 購入済み)。
//   追加車両の強化 (範囲・作成速度など) は、その車両を買ってからでないと買えない。

enum class Upgrade {
    // --- ① プレイヤー ---
    MoveSpeed,          // 移動速度
    CarryCapacity,      // 持てる量
    HarvestYield,       // 採取で獲得個数が増える確率
    SmashChance,        // 採取した物の隣の 木・岩 を壊す確率
    // --- ② 車両強化 ---
    CraftSpeed,         // 線路を作る速さ (レール作成車両)
    TrackCapacity,      // 線路の積載量 (レール作成車両)
    CargoCapacity,      // 貨物の積載量 (貨物車両)
    TrainBrake,         // 列車の速度を落とす
    CollectorRange,     // 回収範囲 (自動回収車両)
    MinerRange,         // 採掘範囲 (周囲採掘車両)
    DynamiteSpeed,      // 作成速度 (ダイナマイト作成車両)
    DynamiteCount,      // 1回に作れる個数 (ダイナマイト作成車両)
    BlastRange,         // 爆発範囲 (ダイナマイト)
    // --- ③ 車両追加 (高額) ---
    CollectorWagon,     // 自動回収車両: 近くに落ちている 木・鉄 とボルトを自動で回収する
    MinerWagon,         // 周囲採掘車両: 近くの 木・岩 を自動で採掘して貨物に入れる
    DynamiteWagon,      // ダイナマイト作成車両: 壊せない岩を壊すダイナマイトを作る
    Count
};
constexpr int kUpgradeCount = (int)Upgrade::Count;

// 区分 (ショップのページ・色分けに使う)
enum class UpgradeKind { Player, Train, Wagon };          // Train = 車両強化, Wagon = 車両追加

struct UpgradeInfo {
    Str         name;       // 表示名 (文字列の ID)
    Str         effect;     // 効果の説明 (文字列の ID)
    UpgradeKind kind;       // 区分
    Upgrade     needs;      // 先に買っておく必要がある車両 (Upgrade::Count = 必要なし)
    int         baseCost;   // 1レベル目の値段 (ボルト)
    int         costStep;   // レベルが上がるごとの値段の上乗せ
    int         maxLevel;   // 最大レベル
};

//   name                     effect                         kind                   needs                     base step max
inline constexpr UpgradeInfo kUpgradeInfo[kUpgradeCount] = {
    { Str::UpMoveSpeed,       Str::UpMoveSpeedFx,       UpgradeKind::Player, Upgrade::Count,          3, 2, 5 },
    { Str::UpCarry,           Str::UpCarryFx,           UpgradeKind::Player, Upgrade::Count,          4, 2, 4 },
    { Str::UpYield,           Str::UpYieldFx,           UpgradeKind::Player, Upgrade::Count,          4, 2, 5 },
    { Str::UpSmash,           Str::UpSmashFx,           UpgradeKind::Player, Upgrade::Count,          5, 2, 5 },
    { Str::UpCraftSpeed,      Str::UpCraftSpeedFx,      UpgradeKind::Train,  Upgrade::Count,          4, 2, 5 },
    { Str::UpTrackCap,        Str::UpTrackCapFx,        UpgradeKind::Train,  Upgrade::Count,          3, 2, 4 },
    { Str::UpCargoCap,        Str::UpCargoCapFx,        UpgradeKind::Train,  Upgrade::Count,          3, 2, 4 },
    { Str::UpBrake,           Str::UpBrakeFx,           UpgradeKind::Train,  Upgrade::Count,          5, 3, 5 },
    { Str::UpCollectorRange,  Str::UpCollectorRangeFx,  UpgradeKind::Train,  Upgrade::CollectorWagon, 6, 3, 5 },
    { Str::UpMinerRange,      Str::UpMinerRangeFx,      UpgradeKind::Train,  Upgrade::MinerWagon,     6, 3, 5 },
    { Str::UpDynamiteSpeed,   Str::UpDynamiteSpeedFx,   UpgradeKind::Train,  Upgrade::DynamiteWagon,  6, 3, 5 },
    { Str::UpDynamiteCount,   Str::UpDynamiteCountFx,   UpgradeKind::Train,  Upgrade::DynamiteWagon,  8, 6, 2 },
    { Str::UpBlastRange,      Str::UpBlastRangeFx,      UpgradeKind::Train,  Upgrade::DynamiteWagon,  8, 5, 3 },
    { Str::UpCollectorWagon,  Str::UpCollectorWagonFx,  UpgradeKind::Wagon,  Upgrade::Count,         14, 0, 1 },
    { Str::UpMinerWagon,      Str::UpMinerWagonFx,      UpgradeKind::Wagon,  Upgrade::Count,         16, 0, 1 },
    { Str::UpDynamiteWagon,   Str::UpDynamiteWagonFx,   UpgradeKind::Wagon,  Upgrade::Count,         18, 0, 1 },
};

// プレイヤーの強化は「プレイヤーごと」に持つ (そのプレイヤーのボルトで買う)。車両の強化と車両は列車に属する (列車用ボルトで買う)。
// プレイヤーの強化は enum の先頭に並べてあり、番号がそのまま プレイヤーごとの配列の添字になる。
constexpr int kPlayerUpgradeCount = 4;
static_assert(kUpgradeInfo[kPlayerUpgradeCount - 1].kind == UpgradeKind::Player &&
              kUpgradeInfo[kPlayerUpgradeCount].kind != UpgradeKind::Player, "プレイヤーの強化が先頭に並んでいない");
inline bool IsPlayerUpgrade(Upgrade u) { return (int)u < kPlayerUpgradeCount; }

// ショップのページの種類: プレイヤーごとのページ (人数ぶん) → 車両強化 → 車両追加
enum class ShopPageKind { Player, WagonUpgrades, WagonAdd };
inline ShopPageKind UpgradePageKind(Upgrade u)
{
    switch (kUpgradeInfo[(int)u].kind) {
    case UpgradeKind::Player: return ShopPageKind::Player;
    case UpgradeKind::Train:  return ShopPageKind::WagonUpgrades;
    default:                  return ShopPageKind::WagonAdd;
    }
}

// level レベルの時に、次のレベルを買うのに必要なボルト
inline int UpgradeCostAt(Upgrade u, int level)
{
    const UpgradeInfo& info = kUpgradeInfo[(int)u];
    return info.baseCost + info.costStep * level;
}
