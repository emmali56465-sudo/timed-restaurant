#ifndef TIMED_RESTAURANT_CORE_TYPES_H_
#define TIMED_RESTAURANT_CORE_TYPES_H_

#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace restaurant {

// ============================================================================
// Core Enums
// ============================================================================

enum class IngredientType {
  kLettuce,
  kTomato,
  kBeef,
  kBun,
  kPotato,
};

enum class IngredientState {
  kRaw,
  kChopped,
  kCooked,
  kBurnt,
};

enum class ItemCategory {
  kIngredient,
  kPlate,
};

enum class StationType {
  kFloor,
  kWall,
  kCounter,
  kIngredientCrate,
  kChoppingBoard,
  kStove,
  kFryer,
  kPackingStation,
  kPlateDispenser,
  kServingWindow,
  kTrashBin,
};

enum class RecipeId {
  kGardenSalad,      // Lettuce(Chopped) + Tomato(Chopped)
  kPanSearedSteak,   // Beef(Chopped -> Cooked)
  kClassicBurger,    // Bun(Raw) + Beef(Cooked) + Lettuce(Chopped)
  kFrenchFries,      // Potato(Chopped -> Fried)
};

enum class GameState {
  kPlaying,
  kPaused,
  kFinished,
};

enum class ServeResult {
  kSuccess,
  kWrongOrder,
  kBurntOrInvalid,
  kEmptyOrNotPlate,
  kNeedsPacking,
  kUnexpectedPacking,
};

// ============================================================================
// Value Types & Operator Overloads
// ============================================================================

struct GridPos {
  int x = 0;
  int y = 0;

  bool operator==(const GridPos& other) const {
    return x == other.x && y == other.y;
  }

  bool operator!=(const GridPos& other) const { return !(*this == other); }

  GridPos operator+(const GridPos& other) const {
    return {x + other.x, y + other.y};
  }

  GridPos operator-(const GridPos& other) const {
    return {x - other.x, y - other.y};
  }
};

struct Vec2f {
  float x = 0.0f;
  float y = 0.0f;

  Vec2f operator+(const Vec2f& other) const { return {x + other.x, y + other.y}; }
  Vec2f operator-(const Vec2f& other) const { return {x - other.x, y - other.y}; }
  Vec2f operator*(float scalar) const { return {x * scalar, y * scalar}; }

  float Length() const { return std::sqrt(x * x + y * y); }

  Vec2f Normalized() const {
    const float len = Length();
    if (len <= 1e-6f) {
      return {0.0f, 0.0f};
    }
    return {x / len, y / len};
  }
};

struct IngredientSpec {
  IngredientType type = IngredientType::kLettuce;
  IngredientState state = IngredientState::kRaw;

  bool operator==(const IngredientSpec& other) const {
    return type == other.type && state == other.state;
  }

  bool operator!=(const IngredientSpec& other) const {
    return !(*this == other);
  }
};

// ============================================================================
// Event Bus (Decouples src/core logic from src/view Cocos2d-x UI)
// ============================================================================

enum class EventType {
  kFeedbackWarning,   // Invalid action, wrong order, burnt dish, etc.
  kOrderSpawned,      // New order added to active list
  kOrderCompleted,    // Order served successfully (value = score delta)
  kOrderExpired,      // Order timed out
  kItemBurnt,         // Food on a stove burned
  kLevelFinished,     // Level countdown reached zero
};

struct GameEvent {
  EventType type = EventType::kFeedbackWarning;
  std::string message;
  int int_value = 0;
  GridPos position{0, 0};
};

class GameEventBus {
 public:
  using Listener = std::function<void(const GameEvent&)>;

  void Subscribe(Listener listener) {
    listeners_.push_back(std::move(listener));
  }

  void ClearListeners() { listeners_.clear(); }

  void Emit(const GameEvent& event) const {
    for (const auto& listener : listeners_) {
      if (listener) {
        listener(event);
      }
    }
  }

 private:
  std::vector<Listener> listeners_;
};

// ============================================================================
// Display / Debug String Helpers
// ============================================================================

inline std::string ToString(IngredientType type) {
  switch (type) {
    case IngredientType::kLettuce:
      return "Lettuce";
    case IngredientType::kTomato:
      return "Tomato";
    case IngredientType::kBeef:
      return "Beef";
    case IngredientType::kBun:
      return "Bun";
    case IngredientType::kPotato:
      return "Potato";
  }
  return "Unknown";
}

inline std::string ToString(IngredientState state) {
  switch (state) {
    case IngredientState::kRaw:
      return "Raw";
    case IngredientState::kChopped:
      return "Chopped";
    case IngredientState::kCooked:
      return "Cooked";
    case IngredientState::kBurnt:
      return "Burnt";
  }
  return "Unknown";
}

inline std::string ToString(RecipeId recipe_id) {
  switch (recipe_id) {
    case RecipeId::kGardenSalad:
      return "Garden Salad";
    case RecipeId::kPanSearedSteak:
      return "Pan-Seared Steak";
    case RecipeId::kClassicBurger:
      return "Classic Burger";
    case RecipeId::kFrenchFries:
      return "French Fries";
  }
  return "Unknown";
}

}  // namespace restaurant

#endif  // TIMED_RESTAURANT_CORE_TYPES_H_
