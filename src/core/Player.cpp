#include "core/Player.h"

#include <algorithm>
#include <cmath>

namespace restaurant {
namespace {
constexpr float kHalfSize = 0.3f;
constexpr float kSpeed = 3.0f;  // Tiles per second.

// Clip the whole requested displacement against the nearest blocking face.
// Touching parallel edges may slide past one another.
float ClipAxis(const Aabb& body, float delta, const std::vector<Aabb>& solids,
               bool horizontal) {
  const float leading = horizontal ? body.max.x : body.max.y;
  const float trailing = horizontal ? body.min.x : body.min.y;
  for (const auto& solid : solids) {
    const bool overlaps = horizontal
        ? body.min.y < solid.max.y && body.max.y > solid.min.y
        : body.min.x < solid.max.x && body.max.x > solid.min.x;
    if (!overlaps) continue;
    const float low = horizontal ? solid.min.x : solid.min.y;
    const float high = horizontal ? solid.max.x : solid.max.y;
    if (delta > 0 && leading <= low) delta = std::min(delta, low - leading);
    if (delta < 0 && trailing >= high) delta = std::max(delta, high - trailing);
  }
  return delta;
}
}  // namespace

Aabb Player::GetBounds() const {
  const Vec2f half{kHalfSize, kHalfSize};
  return {position_ - half, position_ + half};
}

void Player::Move(Vec2f input, float seconds, const std::vector<Aabb>& solids) {
  if (seconds <= 0 || (input.x == 0 && input.y == 0)) return;
  // Diagonal ties face horizontally so interaction has a single target.
  if (std::abs(input.x) >= std::abs(input.y)) {
    facing_ = {std::copysign(1.0f, input.x), 0};
  } else {
    facing_ = {0, std::copysign(1.0f, input.y)};
  }
  const auto step = input.Normalized() * (kSpeed * seconds);
  position_.x += ClipAxis(GetBounds(), step.x, solids, true);
  position_.y += ClipAxis(GetBounds(), step.y, solids, false);
}
}  // namespace restaurant
