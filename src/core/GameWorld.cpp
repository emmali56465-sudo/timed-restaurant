#include "core/GameWorld.h"

namespace restaurant {

GameWorld::GameWorld() {
  for (const auto& tile : map_.Tiles()) {
    switch (tile.type) {
      case StationType::kIngredientCrate:
        stations_.push_back(std::make_unique<IngredientCrate>(tile.pos, IngredientType::kLettuce));
        break;
      case StationType::kChoppingBoard:
        stations_.push_back(std::make_unique<ChoppingBoard>(tile.pos));
        break;
      case StationType::kPlateDispenser:
        stations_.push_back(std::make_unique<PlateDispenser>(tile.pos));
        break;
      case StationType::kServingWindow:
        stations_.push_back(std::make_unique<ServingWindow>(tile.pos, [this](const Plate& plate) {
          const auto& items = plate.GetIngredients();
          if (items.size() != 1 || items.front().GetType() != IngredientType::kLettuce ||
              items.front().GetState() != IngredientState::kChopped) return ServeResult::kWrongOrder;
          score_ += 10;
          return ServeResult::kSuccess;
        }, [this] {
          for (auto& station : stations_)
            if (auto* rack = dynamic_cast<PlateDispenser*>(station.get())) { rack->ReturnPlate(); break; }
        }));
        break;
      default: break;
    }
  }
}

Station* GameWorld::Target() {
  const auto* tile = FacingStation();
  if (tile)
    for (auto& station : stations_)
      if (station->GetPos() == tile->pos) return station.get();
  return nullptr;
}

void GameWorld::Interact() {
  if (auto* station = Target()) station->Interact(held_, events_);
}

void GameWorld::Chop(float dt) {
  if (auto* station = Target()) station->Action(dt, events_);
}

void GameWorld::Update(Vec2f movement, float seconds) {
  player_.Move(movement, seconds, map_.Solids());
}

const MapTile* GameWorld::FacingStation() const {
  return map_.FacingStation(player_);
}

}  // namespace restaurant
