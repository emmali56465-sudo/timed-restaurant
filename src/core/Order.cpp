#include "core/Order.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <utility>

namespace restaurant {

namespace {

std::uint32_t MakeRandomSeed() {
  static std::atomic<std::uint32_t> counter{0};
  std::random_device rd;
  const auto now_ticks = static_cast<std::uint64_t>(
      std::chrono::steady_clock::now().time_since_epoch().count());
  const std::uint32_t mixed_time =
      static_cast<std::uint32_t>(now_ticks ^ (now_ticks >> 32));
  return rd() ^ mixed_time ^ (counter.fetch_add(1) * 0x9e3779b9u);
}

}  // namespace

OrderManager::OrderManager(const RecipeBook& recipe_book,
                           std::vector<RecipeId> allowed_recipes,
                           std::size_t max_active_orders, float spawn_interval,
                           std::optional<std::uint32_t> random_seed,
                           float takeout_chance)
    : recipe_book_(recipe_book),
      allowed_recipes_(std::move(allowed_recipes)),
      max_active_orders_(max_active_orders),
      spawn_interval_(spawn_interval),
      fixed_seed_(random_seed),
      takeout_chance_(std::clamp(takeout_chance, 0.0f, 1.0f)) {
  if (allowed_recipes_.empty()) {
    allowed_recipes_.push_back(RecipeId::kGardenSalad);
  }
  ReseedRng();
}

void OrderManager::Reset() {
  active_orders_.clear();
  spawn_elapsed_ = 0.0f;
  next_order_id_ = 1;
  ReseedRng();
  total_score_ = 0;
  completed_count_ = 0;
  expired_count_ = 0;
  wrong_serve_count_ = 0;
  current_combo_ = 0;
  max_combo_ = 0;
  combo_bonus_ = 0;
}

bool OrderManager::SpawnOrder(RecipeId recipe_id, GameEventBus& event_bus,
                              bool is_takeout) {
  if (active_orders_.size() >= max_active_orders_) {
    return false;
  }

  const Recipe* recipe = recipe_book_.FindById(recipe_id);
  const float duration = recipe ? recipe->order_duration : 65.0f;
  const std::string dish_name = recipe ? recipe->name : ToString(recipe_id);

  Order order;
  order.order_id = next_order_id_++;
  order.recipe_id = recipe_id;
  order.is_takeout = is_takeout;
  order.total_time = duration;
  order.remaining_time = duration;
  active_orders_.push_back(order);

  event_bus.Emit({EventType::kOrderSpawned,
                  (is_takeout ? "New takeout order: " : "New order: ") +
                      dish_name,
                  order.order_id,
                  {0, 0}});
  return true;
}

void OrderManager::Update(float dt, GameEventBus& event_bus) {
  if (dt <= 0.0f) {
    return;
  }

  // 1. 推进每张订单的独立倒计时，收集并移除已超时订单
  for (auto& order : active_orders_) {
    order.remaining_time -= dt;
  }

  auto expired_begin =
      std::remove_if(active_orders_.begin(), active_orders_.end(),
                     [&](const Order& order) {
                       if (!order.IsExpired()) {
                         return false;
                       }
                       ++expired_count_;
                       const Recipe* recipe =
                           recipe_book_.FindById(order.recipe_id);
                       const std::string name =
                           recipe ? recipe->name : ToString(order.recipe_id);
                       event_bus.Emit({EventType::kOrderExpired,
                                       "Order expired: " + name, order.order_id,
                                       {0, 0}});
                       return true;
                     });
  if (expired_begin != active_orders_.end()) {
    current_combo_ = 0;
  }
  active_orders_.erase(expired_begin, active_orders_.end());

  // 2. 按间隔补充新订单；若当前一张订单都没有，则立即补充 1 张避免冷场
  if (active_orders_.empty()) {
    SpawnOrder(PickNextRecipe(), event_bus, PickIsTakeout());
    spawn_elapsed_ = 0.0f;
    return;
  }

  if (active_orders_.size() < max_active_orders_) {
    spawn_elapsed_ += dt;
    while (spawn_elapsed_ >= spawn_interval_ &&
           active_orders_.size() < max_active_orders_) {
      spawn_elapsed_ -= spawn_interval_;
      SpawnOrder(PickNextRecipe(), event_bus, PickIsTakeout());
    }
  } else {
    spawn_elapsed_ = 0.0f;
  }
}

OrderServeOutcome OrderManager::TryServe(const Plate& plate,
                                         GameEventBus& event_bus) {
  if (plate.IsEmpty()) {
    current_combo_ = 0;
    return {ServeResult::kEmptyOrNotPlate, 0, std::nullopt, std::nullopt};
  }

  if (plate.HasBurnt()) {
    ++wrong_serve_count_;
    current_combo_ = 0;
    return {ServeResult::kBurntOrInvalid, 0, std::nullopt, std::nullopt};
  }

  const auto matched_recipe = recipe_book_.Match(plate);
  if (!matched_recipe.has_value()) {
    ++wrong_serve_count_;
    current_combo_ = 0;
    return {ServeResult::kBurntOrInvalid, 0, std::nullopt, std::nullopt};
  }

  // 在所有未超时且堂食/外带类型一致的同菜品订单中，选择剩余时间最短的一张
  const bool plate_packed = plate.IsPacked();
  auto best_it = active_orders_.end();
  bool has_opposite_mode_order = false;
  for (auto it = active_orders_.begin(); it != active_orders_.end(); ++it) {
    if (it->recipe_id != *matched_recipe || it->IsExpired()) {
      continue;
    }
    if (it->is_takeout != plate_packed) {
      has_opposite_mode_order = true;
      continue;
    }
    if (best_it == active_orders_.end() ||
        it->remaining_time < best_it->remaining_time) {
      best_it = it;
    }
  }

  if (best_it == active_orders_.end()) {
    ++wrong_serve_count_;
    current_combo_ = 0;
    if (has_opposite_mode_order) {
      return {plate_packed ? ServeResult::kUnexpectedPacking
                           : ServeResult::kNeedsPacking,
              0, matched_recipe, std::nullopt};
    }
    return {ServeResult::kWrongOrder, 0, matched_recipe, std::nullopt};
  }

  const Recipe* recipe = recipe_book_.FindById(*matched_recipe);
  const int base_score = recipe ? recipe->base_score : 100;
  const int time_tip =
      static_cast<int>(best_it->GetTimeRatio() * kMaxTimeTipBonus);
  const int takeout_bonus = best_it->is_takeout ? kTakeoutBonus : 0;
  ++current_combo_;
  max_combo_ = std::max(max_combo_, current_combo_);
  const int combo_bonus =
      current_combo_ >= 2
          ? std::min((current_combo_ - 1) * kComboBonusStep, kMaxComboBonus)
          : 0;
  combo_bonus_ += combo_bonus;
  const int score_delta = base_score + time_tip + takeout_bonus + combo_bonus;
  const int completed_id = best_it->order_id;
  const bool completed_takeout = best_it->is_takeout;
  const std::string dish_name =
      recipe ? recipe->name : ToString(*matched_recipe);

  active_orders_.erase(best_it);
  total_score_ += score_delta;
  ++completed_count_;

  event_bus.Emit({EventType::kOrderCompleted,
                  (completed_takeout ? "Served [TO-GO] " : "Served ") +
                      dish_name + " (+" + std::to_string(score_delta) +
                      (combo_bonus > 0
                           ? ")  COMBO x" + std::to_string(current_combo_)
                           : ")"),
                  score_delta,
                  {0, 0}});
  return {ServeResult::kSuccess, score_delta, matched_recipe, completed_id};
}

void OrderManager::ReseedRng() {
  rng_.seed(fixed_seed_.has_value() ? *fixed_seed_ : MakeRandomSeed());
}

RecipeId OrderManager::PickNextRecipe() {
  std::uniform_int_distribution<std::size_t> dist(
      0, allowed_recipes_.size() - 1);
  return allowed_recipes_[dist(rng_)];
}

bool OrderManager::PickIsTakeout() {
  if (takeout_chance_ <= 0.0f) {
    return false;
  }
  if (takeout_chance_ >= 1.0f) {
    return true;
  }
  std::bernoulli_distribution dist(takeout_chance_);
  return dist(rng_);
}

}  // namespace restaurant
