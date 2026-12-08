#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/GameResult.h"
#include "core/KitchenMap.h"
#include "core/LevelConfig.h"
#include "core/Order.h"
#include "core/Recipe.h"
#include "core/Station.h"

namespace restaurant {

// 世界顶层协调器。
// 设计说明：
// - 只有一个时钟：Update()/Tick() 推进关卡倒计时、订单倒计时与所有工位加工计时，
//   暂停时整帧不调用，因此「暂停即全部冻结」是结构上保证的，不靠各计时器自己判断。
// - 逻辑层零 Cocos 依赖，可脱离图形环境做单元测试。
class GameWorld {
 public:
  // 第一阶段的固定测试地图，保留给既有单元测试；正式游戏请用 LevelId 构造。
  GameWorld();
  // 按关卡构建完整世界：地图、工位、菜谱与订单系统、关卡倒计时。
  explicit GameWorld(LevelId level);
  GameWorld(const GameWorld&) = delete;
  GameWorld& operator=(const GameWorld&) = delete;

  // ---- 每帧驱动 ----
  void Update(Vec2f movement, float seconds);  // 移动玩家并推进世界时钟
  void Tick(float dt);                         // 只推进世界时钟（暂停时不应调用）

  // ---- 玩家操作 ----
  void Interact();
  void Chop(float dt);

  // ---- 状态控制 ----
  void Pause();
  void Resume();
  void Reset();  // 回到关卡初始状态

  // ---- 查询 ----
  int GetScore() const;
  GameState GetState() const { return state_; }
  float GetRemainingTime() const { return remaining_time_; }
  float GetTimeLimit() const { return config_.time_limit; }
  int GetTargetScore() const { return config_.target_score; }
  bool IsCleared() const { return GetScore() >= config_.target_score; }
  int GetCurrentCombo() const;
  int GetMaxCombo() const;

  // 汇总本局结算数据（供 ResultScene 使用）。
  GameResult GetResult() const;
  const LevelConfig& GetConfig() const { return config_; }
  const RecipeBook& GetRecipeBook() const { return recipe_book_; }
  const OrderManager* GetOrderManager() const { return order_manager_.get(); }
  const std::vector<std::unique_ptr<Station>>& GetStations() const { return stations_; }

  // 视图层订阅事件（错单/烧焦/超时/关卡结束）。
  GameEventBus& GetEvents() { return events_; }

  std::string HeldName() const { return held_ ? held_->GetDisplayName() : "empty"; }
  // 视图层用来显示手持物图标（nullptr 表示空手）。
  const Item* GetHeldItem() const { return held_.get(); }
  const Player& GetPlayer() const { return player_; }
  const KitchenMap& GetMap() const { return map_; }
  const MapTile* FacingStation() const;

 private:
  Station* Target();
  void BuildStations(bool legacy);
  void ReturnPlateToDispenser();

  bool legacy_ = true;
  GameState state_ = GameState::kPlaying;
  float remaining_time_ = 0.0f;

  LevelConfig config_{};
  RecipeBook recipe_book_;
  std::unique_ptr<OrderManager> order_manager_;

  int score_ = 0;
  GameEventBus events_;
  std::unique_ptr<Item> held_;
  std::vector<std::unique_ptr<Station>> stations_;
  KitchenMap map_;
  Player player_{{4.5f, 4.5f}};
};

}  // namespace restaurant
