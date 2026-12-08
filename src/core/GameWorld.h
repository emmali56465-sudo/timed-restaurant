#pragma once

#include "core/KitchenMap.h"
#include "core/Station.h"

namespace restaurant {

class GameWorld {
 public:
  GameWorld();
  GameWorld(const GameWorld&) = delete;
  GameWorld& operator=(const GameWorld&) = delete;
  int GetScore() const { return score_; }
  void Interact();
  void Chop(float dt);
  std::string HeldName() const { return held_ ? held_->GetDisplayName() : "empty"; }
  void Update(Vec2f movement, float seconds);
  const Player& GetPlayer() const { return player_; }
  const KitchenMap& GetMap() const { return map_; }
  GameEventBus& GetEventBus() { return events_; }
  const MapTile* FacingStation() const;

 private:
  Station* Target();
  int score_ = 0;
  GameEventBus events_;
  std::unique_ptr<Item> held_;
  std::vector<std::unique_ptr<Station>> stations_;
  KitchenMap map_;
  Player player_{{4.5f, 4.5f}};
};

}  // namespace restaurant
