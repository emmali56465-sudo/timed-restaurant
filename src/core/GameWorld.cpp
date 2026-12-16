#include "core/GameWorld.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace restaurant {

GameWorld::GameWorld() {
  players_.emplace_back(Vec2f{4.5f, 4.5f});
  held_items_.resize(1);
  BuildStations(true);
}

GameWorld::GameWorld(LevelId level, int player_count)
    : legacy_(false),
      player_count_(std::clamp(player_count, 1, 2)),
      config_(LoadLevel(level)),
      map_(config_) {
  order_manager_ = std::make_unique<OrderManager>(
      recipe_book_, config_.order_pool, OrderManager::kDefaultMaxActiveOrders,
      config_.order_interval);
  remaining_time_ = config_.time_limit;
  InitPlayers();
  BuildStations(false);
}

void GameWorld::InitPlayers() {
  players_.clear();
  held_items_.clear();
  players_.emplace_back(config_.spawn);
  if (player_count_ >= 2) {
    players_.emplace_back(config_.spawn_p2);
  }
  held_items_.resize(players_.size());
}

void GameWorld::BuildStations(bool legacy) {
  stations_.clear();
  for (const auto& tile : map_.Tiles()) {
    switch (tile.type) {
      case StationType::kIngredientCrate:
        stations_.push_back(std::make_unique<IngredientCrate>(
            tile.pos, legacy ? IngredientType::kLettuce : tile.ingredient));
        break;
      case StationType::kChoppingBoard:
        stations_.push_back(std::make_unique<ChoppingBoard>(tile.pos));
        break;
      case StationType::kStove:
        stations_.push_back(std::make_unique<Stove>(tile.pos));
        break;
      case StationType::kFryer:
        stations_.push_back(std::make_unique<Fryer>(tile.pos));
        break;
      case StationType::kPackingStation:
        stations_.push_back(std::make_unique<PackingStation>(tile.pos));
        break;
      case StationType::kCounter:
        stations_.push_back(std::make_unique<Counter>(tile.pos));
        break;
      case StationType::kPlateDispenser:
        stations_.push_back(std::make_unique<PlateDispenser>(tile.pos));
        break;
      case StationType::kTrashBin:
        stations_.push_back(std::make_unique<TrashBin>(tile.pos));
        break;
      case StationType::kServingWindow:
        stations_.push_back(std::make_unique<ServingWindow>(
            tile.pos,
            [this, legacy](const Plate& plate) {
              if (legacy) {
                // 第一阶段行为：只认「切好的生菜」，用于既有单元测试。
                const auto& items = plate.GetIngredients();
                if (items.size() != 1 ||
                    items.front().GetType() != IngredientType::kLettuce ||
                    items.front().GetState() != IngredientState::kChopped) {
                  return ServeResult::kWrongOrder;
                }
                score_ += 10;
                return ServeResult::kSuccess;
              }
              return order_manager_->TryServe(plate, events_).result;
            },
            [this] { ReturnPlateToDispenser(); }));
        break;
      default:
        break;
    }
  }
}

void GameWorld::ReturnPlateToDispenser() {
  for (auto& station : stations_) {
    if (auto* rack = dynamic_cast<PlateDispenser*>(station.get())) {
      rack->ReturnPlate();
      return;
    }
  }
}

Station* GameWorld::Target(std::size_t player_index) {
  const auto* tile = FacingStation(player_index);
  if (tile) {
    for (auto& station : stations_) {
      if (station->GetPos() == tile->pos) return station.get();
    }
  }
  return nullptr;
}

void GameWorld::Interact(std::size_t player_index) {
  if (state_ != GameState::kPlaying || player_index >= held_items_.size()) {
    return;
  }
  if (auto* station = Target(player_index)) {
    station->Interact(held_items_[player_index], events_);
  }
}

void GameWorld::Chop(float dt, std::size_t player_index) {
  if (state_ != GameState::kPlaying || player_index >= held_items_.size()) {
    return;
  }
  auto* station = Target(player_index);
  if (!station) return;
  auto& held = held_items_[player_index];
  // 体验优化：若手里正拿着可切食材站在空切菜板前，或拿着可打包餐盘站在空打包台前按操作键，
  // 自动放上工位并立刻开始切配/打包。
  if (station->GetType() == StationType::kChoppingBoard && !station->IsOccupied() &&
      held != nullptr && held->GetCategory() == ItemCategory::kIngredient &&
      static_cast<const Ingredient*>(held.get())->CanChop()) {
    station->Interact(held, events_);
  } else if (station->GetType() == StationType::kPackingStation &&
             !station->IsOccupied() && held != nullptr &&
             held->GetCategory() == ItemCategory::kPlate &&
             static_cast<const Plate*>(held.get())->CanPack()) {
    station->Interact(held, events_);
  }
  station->Action(dt, events_);
}

void GameWorld::MovePlayer(std::size_t player_index, Vec2f movement,
                           float seconds) {
  if (state_ != GameState::kPlaying || player_index >= players_.size()) {
    return;
  }
  players_[player_index].Move(movement, seconds, map_.Solids());
}

void GameWorld::Update(Vec2f movement, float seconds) {
  if (state_ != GameState::kPlaying) return;
  MovePlayer(0, movement, seconds);
  Tick(seconds);
}

void GameWorld::Tick(float dt) {
  if (legacy_ || state_ != GameState::kPlaying || dt <= 0.0f) return;

  remaining_time_ = std::max(0.0f, remaining_time_ - dt);
  if (remaining_time_ <= 0.0f) {
    state_ = GameState::kFinished;
    GameEvent event;
    event.type = EventType::kLevelFinished;
    event.message = "Level finished";
    events_.Emit(event);
    return;
  }

  order_manager_->Update(dt, events_);
  for (auto& station : stations_) {
    station->Update(dt, events_);
  }
}

void GameWorld::Pause() {
  if (state_ == GameState::kPlaying) state_ = GameState::kPaused;
}

void GameWorld::Resume() {
  if (state_ == GameState::kPaused) state_ = GameState::kPlaying;
}

void GameWorld::Reset() {
  state_ = GameState::kPlaying;
  score_ = 0;

  if (legacy_) {
    players_.clear();
    players_.emplace_back(Vec2f{4.5f, 4.5f});
    held_items_.clear();
    held_items_.resize(1);
    BuildStations(true);
    return;
  }

  remaining_time_ = config_.time_limit;
  map_ = KitchenMap(config_);
  InitPlayers();
  order_manager_->Reset();
  BuildStations(false);
}

int GameWorld::GetScore() const {
  if (legacy_ || !order_manager_) return score_;
  return order_manager_->GetTotalScore();
}

int GameWorld::GetCurrentCombo() const {
  return order_manager_ ? order_manager_->GetCurrentCombo() : 0;
}

int GameWorld::GetMaxCombo() const {
  return order_manager_ ? order_manager_->GetMaxCombo() : 0;
}

GameResult GameWorld::GetResult() const {
  GameResult result;
  result.level = config_.id;
  result.player_count = GetPlayerCount();
  result.score = GetScore();
  result.target_score = config_.target_score;
  result.cleared = result.score >= config_.target_score;
  result.remaining_seconds = static_cast<int>(std::ceil(remaining_time_));
  result.finished = state_ == GameState::kFinished;

  if (order_manager_) {
    result.completed = order_manager_->GetCompletedCount();
    result.expired = order_manager_->GetExpiredCount();
    result.wrong = order_manager_->GetWrongServeCount();
    result.max_combo = order_manager_->GetMaxCombo();
    result.combo_bonus = order_manager_->GetComboBonus();
  }
  return result;
}

const Player& GameWorld::GetPlayer(std::size_t player_index) const {
  const std::size_t idx =
      player_index < players_.size() ? player_index : 0;
  return players_[idx];
}

const Item* GameWorld::GetHeldItem(std::size_t player_index) const {
  if (player_index >= held_items_.size()) {
    return nullptr;
  }
  return held_items_[player_index].get();
}

const MapTile* GameWorld::FacingStation(std::size_t player_index) const {
  if (player_index >= players_.size()) {
    return nullptr;
  }
  return map_.FacingStation(players_[player_index]);
}

std::string GameWorld::HeldName(std::size_t player_index) const {
  const Item* held = GetHeldItem(player_index);
  if (!held) {
    return "empty";
  }
  if (held->GetCategory() == ItemCategory::kPlate) {
    const auto* plate = static_cast<const Plate*>(held);
    if (plate->IsEmpty()) {
      return "Empty Plate";
    }
    if (auto recipe_id = recipe_book_.Match(*plate)) {
      return (plate->IsPacked() ? "Takeout " : "") + ToString(*recipe_id);
    }
    std::string summary = plate->IsPacked() ? "Packed(" : "Plate(";
    const auto& items = plate->GetIngredients();
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (i > 0) summary += " + ";
      summary += items[i].GetDisplayName();
    }
    summary += ")";
    return summary;
  }
  return held->GetDisplayName();
}

}  // namespace restaurant
