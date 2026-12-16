#ifndef TIMED_RESTAURANT_CORE_ORDER_H_
#define TIMED_RESTAURANT_CORE_ORDER_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

#include "core/Item.h"
#include "core/Recipe.h"
#include "core/Types.h"

namespace restaurant {

// ============================================================================
// Order（单张限时订单）
// 每张订单拥有独立编号、目标菜品及独立倒计时。
// ============================================================================
struct Order {
  int order_id = 0;
  RecipeId recipe_id = RecipeId::kGardenSalad;
  bool is_takeout = false;
  float total_time = 65.0f;
  float remaining_time = 65.0f;

  float GetTimeRatio() const {
    if (total_time <= 0.0f) {
      return 0.0f;
    }
    return std::clamp(remaining_time / total_time, 0.0f, 1.0f);
  }

  bool IsExpired() const { return remaining_time <= 0.0f; }
};

struct OrderServeOutcome {
  ServeResult result = ServeResult::kWrongOrder;
  int score_delta = 0;
  std::optional<RecipeId> matched_recipe;
  std::optional<int> completed_order_id;
};

// ============================================================================
// OrderManager（多订单调度与计分管理器）
// 核心规则（与项目文档保持严格一致）：
// 1. 同局可同时存在多张订单（默认上限 4 张），各自拥有独立剩余时间。
// 2. 相同菜品存在多张订单时，按【剩余时间最短（最紧急优先）】匹配，且仅结算 1 张。
// 3. 错单、烧焦菜品、不可识别菜品与已超时订单均不加分，并通过 GameEventBus 发出反馈。
// ============================================================================
class OrderManager {
 public:
  static constexpr std::size_t kDefaultMaxActiveOrders = 4;
  static constexpr float kDefaultSpawnInterval = 12.0f;
  static constexpr int kMaxTimeTipBonus = 30;
  static constexpr int kTakeoutBonus = 30;
  static constexpr float kDefaultTakeoutChance = 0.40f;
  static constexpr int kComboBonusStep = 10;
  static constexpr int kMaxComboBonus = 50;

  OrderManager(const RecipeBook& recipe_book,
               std::vector<RecipeId> allowed_recipes,
               std::size_t max_active_orders = kDefaultMaxActiveOrders,
               float spawn_interval = kDefaultSpawnInterval,
               std::optional<std::uint32_t> random_seed = std::nullopt,
               float takeout_chance = kDefaultTakeoutChance);

  // 重置所有订单、计时与统计数据（关卡重新开始时调用）。
  void Reset();

  // 手动生成一张指定菜品的订单（若已达上限返回 false）；is_takeout=true 为外带订单。
  bool SpawnOrder(RecipeId recipe_id, GameEventBus& event_bus,
                  bool is_takeout = false);

  // 推进所有活跃订单的倒计时并按间隔生成新订单（暂停时不应调用）。
  void Update(float dt, GameEventBus& event_bus);

  // 尝试交付一盘菜品：
  // - 烧焦/无法识别 -> kBurntOrInvalid（0 分）
  // - 无匹配活跃订单 -> kWrongOrder（0 分）
  // - 匹配成功 -> 仅结算剩余时间最短的一张订单并加分 -> kSuccess
  OrderServeOutcome TryServe(const Plate& plate, GameEventBus& event_bus);

  const std::vector<Order>& GetActiveOrders() const { return active_orders_; }
  const RecipeBook& GetRecipeBook() const { return recipe_book_; }

  int GetTotalScore() const { return total_score_; }
  int GetCompletedCount() const { return completed_count_; }
  int GetExpiredCount() const { return expired_count_; }
  int GetWrongServeCount() const { return wrong_serve_count_; }
  int GetCurrentCombo() const { return current_combo_; }
  int GetMaxCombo() const { return max_combo_; }
  int GetComboBonus() const { return combo_bonus_; }

 private:
  RecipeId PickNextRecipe();
  bool PickIsTakeout();
  void ReseedRng();

  const RecipeBook& recipe_book_;
  std::vector<RecipeId> allowed_recipes_;
  std::size_t max_active_orders_;
  float spawn_interval_;
  std::optional<std::uint32_t> fixed_seed_;
  float takeout_chance_;
  std::mt19937 rng_;

  std::vector<Order> active_orders_;
  float spawn_elapsed_ = 0.0f;
  int next_order_id_ = 1;

  int total_score_ = 0;
  int completed_count_ = 0;
  int expired_count_ = 0;
  int wrong_serve_count_ = 0;
  int current_combo_ = 0;
  int max_combo_ = 0;
  int combo_bonus_ = 0;
};

}  // namespace restaurant

#endif  // TIMED_RESTAURANT_CORE_ORDER_H_
