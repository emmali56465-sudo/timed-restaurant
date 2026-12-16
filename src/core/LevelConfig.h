#pragma once

#include <vector>

#include "core/KitchenMap.h"
#include "core/Types.h"

namespace restaurant {

// 关卡编号：与 team_plan.md 第二阶段「2 张原创地图」对应。
enum class LevelId {
  kStreetKitchen,  // 关卡 1 · 街角小馆（U 型环绕）
  kTwinIsland,     // 关卡 2 · 双岛快餐店（双岛中转）
};

constexpr int kLevelCount = 2;

// 一张关卡的完整配置。
// 设计说明：
// - 地图布局与关卡数值全部集中在这里，新增/调整关卡不需要改 GameWorld 或工位代码。
// - tiles 为完整布局，必须包含四周围墙（由 LoadLevel 统一补齐）。
// - order_pool / order_interval 直接喂给 OrderManager，
//   time_limit / target_score 供 GameWorld 倒计时与 ResultScene 结算使用。
struct LevelConfig {
  LevelId id = LevelId::kStreetKitchen;
  const char* name = "";
  Vec2f spawn{8.5f, 3.5f};       // 玩家 1 出生点（格中心，单位：格）
  Vec2f spawn_p2{6.5f, 3.5f};    // 玩家 2 出生点（双人模式使用）
  float time_limit = 120.0f;     // 关卡总时长（秒）
  int target_score = 400;        // 达标分数
  float order_interval = 22.0f;  // 订单生成间隔（秒）
  std::vector<RecipeId> order_pool;
  std::vector<MapTile> tiles;
};

// 构建指定关卡的配置；非法 LevelId 抛 std::invalid_argument。
LevelConfig LoadLevel(LevelId level);

const char* ToString(LevelId level);

}  // namespace restaurant
