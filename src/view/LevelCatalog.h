#pragma once

#include <string>

// Presentation metadata shared by the menu, game HUD, and result screen.
// Core gameplay settings remain owned by GameWorld/LevelConfig.
struct LevelPresentation {
  int id = 1;
  std::string name;
  std::string subtitle;
  std::string order_summary;
  int target_score = 400;
  float duration_seconds = 120.0f;
};

inline LevelPresentation GetLevelPresentation(int level_id) {
  if (level_id == 2) {
    return {
        2,
        "TWIN-ISLAND DINER",
        "Fast-food service across two prep islands",
        "Salad + Steak + Burger + Fries",
        650,
        150.0f,
    };
  }

  return {
      1,
      "CORNER BISTRO",
      "A compact U-shaped kitchen with a clockwise route",
      "Salad + Steak + Fries",
      400,
      120.0f,
  };
}
