#include "core/GameWorld.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace restaurant {

GameWorld::GameWorld() { BuildStations(true); }

GameWorld::GameWorld(LevelId level)
    : legacy_(false), config_(LoadLevel(level)), map_(config_), player_(config_.spawn) {
  order_manager_ = std::make_unique<OrderManager>(
      recipe_book_, config_.order_pool, OrderManager::kDefaultMaxActiveOrders,
      config_.order_interval);
  remaining_time_ = config_.time_limit;
  BuildStations(false);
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
                if (items.size() != 1 || items.front().GetType() != IngredientType::kLettuce ||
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

Station* GameWorld::Target() {
  const auto* tile = FacingStation();
  if (tile) {
    for (auto& station : stations_) {
      if (station->GetPos() == tile->pos) return station.get();
    }
  }
  return nullptr;
}

void GameWorld::Interact() {
  if (state_ != GameState::kPlaying) return;
  if (auto* station = Target()) station->Interact(held_, events_);
}

void GameWorld::Chop(float dt) {
  if (state_ != GameState::kPlaying) return;
  auto* station = Target();
  if (!station) return;
  // 体验优化：若手里正拿着可切食材站在空切菜板前按 E/K，自动放上切菜板并立刻开始切配。
  if (station->GetType() == StationType::kChoppingBoard && !station->IsOccupied() &&
      held_ != nullptr && held_->GetCategory() == ItemCategory::kIngredient &&
      static_cast<const Ingredient*>(held_.get())->CanChop()) {
    station->Interact(held_, events_);
  }
  station->Action(dt, events_);
}

void GameWorld::Update(Vec2f movement, float seconds) {
  if (state_ != GameState::kPlaying) return;
  player_.Move(movement, seconds, map_.Solids());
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
  held_.reset();
  score_ = 0;

  if (legacy_) {
    BuildStations(true);
    return;
  }

  remaining_time_ = config_.time_limit;
  map_ = KitchenMap(config_);
  player_ = Player(config_.spawn);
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

const MapTile* GameWorld::FacingStation() const {
  return map_.FacingStation(player_);
}

std::string GameWorld::HeldName() const {
  if (!held_) {
    return "empty";
  }
  if (held_->GetCategory() == ItemCategory::kPlate) {
    const auto* plate = static_cast<const Plate*>(held_.get());
    if (plate->IsEmpty()) {
      return "Empty Plate";
    }
    if (auto recipe_id = recipe_book_.Match(*plate)) {
      return ToString(*recipe_id);
    }
    std::string summary = "Plate(";
    const auto& items = plate->GetIngredients();
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (i > 0) summary += " + ";
      summary += items[i].GetDisplayName();
    }
    summary += ")";
    return summary;
  }
  return held_->GetDisplayName();
}

}  // namespace restaurant
