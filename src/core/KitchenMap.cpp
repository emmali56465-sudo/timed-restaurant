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
  const auto box = player.GetBounds();
  const auto half = (box.max - box.min) * 0.5f;
  const auto facing = player.GetFacing();
  const auto center = player.GetPosition();

  auto find_station_at = [this](GridPos pos) -> const MapTile* {
    for (const auto& tile : tiles_) {
      if (tile.pos == pos && tile.type != StationType::kWall) {
        return &tile;
      }
    }
    return nullptr;
  };

  // 1. 优先探测角色正前方（放宽至 0.45 格，避免“视觉贴近却够不到”）。
  const GridPos forward{
      static_cast<int>(std::floor(center.x + facing.x * (half.x + 0.45f))),
      static_cast<int>(std::floor(center.y + facing.y * (half.y + 0.45f)))};
  if (const auto* direct = find_station_at(forward)) {
    return direct;
  }

  // 2. 兜底：若正前方是空地（例如横走/斜走停在北排取料箱正下方），
  //    自动选择紧贴角色四周（0.38 格内）最近的一个可交互工位。
  constexpr Vec2f kDirs[4] = {{0.0f, 1.0f}, {0.0f, -1.0f}, {1.0f, 0.0f}, {-1.0f, 0.0f}};
  const MapTile* best = nullptr;
  float best_dist_sq = 1e9f;
  for (const auto& dir : kDirs) {
    const GridPos probe{
        static_cast<int>(std::floor(center.x + dir.x * (half.x + 0.38f))),
        static_cast<int>(std::floor(center.y + dir.y * (half.y + 0.38f)))};
    const auto* candidate = find_station_at(probe);
    if (candidate == nullptr) {
      continue;
    }
    const float dx = (static_cast<float>(candidate->pos.x) + 0.5f) - center.x;
    const float dy = (static_cast<float>(candidate->pos.y) + 0.5f) - center.y;
    const float dist_sq = dx * dx + dy * dy;
    if (dist_sq < best_dist_sq) {
      best_dist_sq = dist_sq;
      best = candidate;
    }
  }
  return best;
}
}  // namespace restaurant
