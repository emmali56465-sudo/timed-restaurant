#pragma once
#include "core/Player.h"


namespace restaurant {
struct LevelConfig;

// 地图格子。
// ingredient 仅对 kIngredientCrate 有意义，用来区分 4 种取料箱
// （生菜 / 番茄 / 牛肉 / 面包）；其他工位忽略该字段。
struct MapTile {
  GridPos pos;
  StationType type;
  IngredientType ingredient = IngredientType::kLettuce;
};

class KitchenMap {
 public:
  static constexpr int kColumns = 16;
  static constexpr int kRows = 9;

  // 第一阶段的固定测试地图，保留供既有单元测试使用。
  KitchenMap();
  // 按关卡配置构建；config.tiles 必须已包含围墙（LoadLevel 会补齐）。
  explicit KitchenMap(const LevelConfig& config);

  const std::vector<MapTile>& Tiles() const { return tiles_; }
  const std::vector<Aabb>& Solids() const { return solids_; }
  const MapTile* FacingStation(const Player& player) const;

 private:
  void Add(const MapTile& tile);
  void Add(int x, int y, StationType type);
  std::vector<MapTile> tiles_;
  std::vector<Aabb> solids_;
};
}  // namespace restaurant
