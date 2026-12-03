#include "core/GameWorld.h"

namespace restaurant {

void GameWorld::Update(Vec2f movement, float seconds) {
  player_.Move(movement, seconds, map_.Solids());
}

const MapTile* GameWorld::FacingStation() const {
  return map_.FacingStation(player_);
}

}  // namespace restaurant
