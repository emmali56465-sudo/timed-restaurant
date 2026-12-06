#pragma once

#include "core/Types.h"

namespace restaurant {

// Coordinates are in kitchen tiles, with +Y pointing up.
struct Aabb {
  Vec2f min;
  Vec2f max;
};

class Player {
 public:
  // Spawn at a free position, expressed as the center of the player's box.
  explicit Player(Vec2f spawn) : position_(spawn) {}

  Vec2f GetPosition() const { return position_; }
  Vec2f GetFacing() const { return facing_; }
  Aabb GetBounds() const;
  void Move(Vec2f input, float seconds, const std::vector<Aabb>& solids);

 private:
  Vec2f position_;
  Vec2f facing_{0, -1};
};

}  // namespace restaurant
