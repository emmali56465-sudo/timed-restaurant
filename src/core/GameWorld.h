#pragma once

#include "core/KitchenMap.h"

namespace restaurant {

class GameWorld {
 public:
  void Update(Vec2f movement, float seconds);
  const Player& GetPlayer() const { return player_; }
  const KitchenMap& GetMap() const { return map_; }
  const MapTile* FacingStation() const;

 private:
  KitchenMap map_;
  Player player_{{4.5f, 4.5f}};
};

}  // namespace restaurant
