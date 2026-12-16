#pragma once

#include <cstddef>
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

// 世界顶层协调器（支持单人 1P 与同屏双人协作 2P）。
// 设计说明：
// - 只有一个时钟：Update()/Tick() 推进关卡倒计时、订单倒计时与所有工位加工计时，
//   暂停时整帧不调用，因此「暂停即全部冻结」是结构上保证的。
// - 由于 Station::Interact 仅接收 held_item 引用而不耦合 Player，
//   扩展为双人协作只需将玩家与手持物扩展为 vector，工位/菜谱/订单逻辑零改动。
class GameWorld {
 public:
  // 第一阶段的固定测试地图，保留给既有单元测试；正式游戏请用 LevelId 构造。
  GameWorld();
  // 按关卡与人数（1 或 2）构建完整世界：地图、工位、菜谱与订单系统、关卡倒计时。
  explicit GameWorld(LevelId level, int player_count = 1);
  GameWorld(const GameWorld&) = delete;
  GameWorld& operator=(const GameWorld&) = delete;

  // ---- 每帧驱动 ----
  void Update(Vec2f movement, float seconds);  // 单人快捷驱动：移动 P1 并推进时钟
  void MovePlayer(std::size_t player_index, Vec2f movement, float seconds);
  void Tick(float dt);  // 统一推进世界时钟（暂停时不应调用）

  // ---- 玩家操作（默认 player_index = 0，兼容单人调用） ----
  void Interact(std::size_t player_index = 0);
  void Chop(float dt, std::size_t player_index = 0);

  // ---- 状态控制 ----
  void Pause();
  void Resume();
  void Reset();  // 回到关卡初始状态（含所有玩家位置与手持物）

  // ---- 查询 ----
  int GetPlayerCount() const { return static_cast<int>(players_.size()); }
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
  OrderManager* GetOrderManager() { return order_manager_.get(); }
  const OrderManager* GetOrderManager() const { return order_manager_.get(); }
  const std::vector<std::unique_ptr<Station>>& GetStations() const {
    return stations_;
  }

  // 视图层订阅事件（错单/烧焦/超时/关卡结束）。
  GameEventBus& GetEvents() { return events_; }

  std::string HeldName(std::size_t player_index = 0) const;
  const Item* GetHeldItem(std::size_t player_index = 0) const;
  const Player& GetPlayer(std::size_t player_index = 0) const;
  const KitchenMap& GetMap() const { return map_; }
  const MapTile* FacingStation(std::size_t player_index = 0) const;

 private:
  Station* Target(std::size_t player_index);
  void InitPlayers();
  void BuildStations(bool legacy);
  void ReturnPlateToDispenser();

  bool legacy_ = true;
  int player_count_ = 1;
  GameState state_ = GameState::kPlaying;
  float remaining_time_ = 0.0f;

  LevelConfig config_{};
  RecipeBook recipe_book_;
  std::unique_ptr<OrderManager> order_manager_;

  int score_ = 0;
  GameEventBus events_;
  std::vector<Player> players_;
  std::vector<std::unique_ptr<Item>> held_items_;
  std::vector<std::unique_ptr<Station>> stations_;
  KitchenMap map_;
};

}  // namespace restaurant
