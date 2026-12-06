#pragma once
#include "core/Player.h"


namespace restaurant {
struct MapTile {
  GridPos pos;
  StationType type;
};

class KitchenMap {
 public:
  static constexpr int kColumns = 16;
  static constexpr int kRows = 9;
  KitchenMap();
  const std::vector<MapTile>& Tiles() const { return tiles_; }
  const std::vector<Aabb>& Solids() const { return solids_; }
  const MapTile* FacingStation(const Player& player) const;

 private:
  void Add(int x, int y, StationType type);
  std::vector<MapTile> tiles_;
  std::vector<Aabb> solids_;
};
}  // namespace restaurant
