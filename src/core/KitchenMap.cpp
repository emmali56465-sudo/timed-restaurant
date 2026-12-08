#include "core/KitchenMap.h"

#include <cassert>
#include <cmath>

#include "core/LevelConfig.h"

namespace restaurant {
KitchenMap::KitchenMap() {
  for (int x = 0; x < kColumns; ++x) {
    Add(x, 0, StationType::kWall);
    Add(x, kRows - 1, StationType::kWall);
  }
  for (int y = 1; y < kRows - 1; ++y) {
    Add(0, y, StationType::kWall);
    Add(kColumns - 1, y, StationType::kWall);
  }
  Add(3, 6, StationType::kIngredientCrate);
  Add(6, 6, StationType::kChoppingBoard);
  Add(9, 6, StationType::kPlateDispenser);
  Add(12, 6, StationType::kServingWindow);
}

KitchenMap::KitchenMap(const LevelConfig& config) {
  tiles_.reserve(config.tiles.size());
  solids_.reserve(config.tiles.size());
  for (const auto& tile : config.tiles) {
    Add(tile);
  }
}

void KitchenMap::Add(const MapTile& tile) {
  assert(tile.pos.x >= 0 && tile.pos.x < kColumns);
  assert(tile.pos.y >= 0 && tile.pos.y < kRows);
  tiles_.push_back(tile);
  const Vec2f min{static_cast<float>(tile.pos.x), static_cast<float>(tile.pos.y)};
  solids_.push_back({min, min + Vec2f{1, 1}});
}

void KitchenMap::Add(int x, int y, StationType type) {
  Add(MapTile{{x, y}, type, IngredientType::kLettuce});
}

const MapTile* KitchenMap::FacingStation(const Player& player) const {
  // Probe just ahead of the facing edge, within a quarter tile of reach.
  const auto box = player.GetBounds();
  const auto half = (box.max - box.min) * 0.5f;
  const auto facing = player.GetFacing();
  const auto center = player.GetPosition();
  GridPos target{static_cast<int>(std::floor(center.x + facing.x * (half.x + 0.25f))),
                 static_cast<int>(std::floor(center.y + facing.y * (half.y + 0.25f)))};
  for (const auto& tile : tiles_) {
    if (tile.pos == target && tile.type != StationType::kWall) return &tile;
  }
  return nullptr;
}
}  // namespace restaurant
