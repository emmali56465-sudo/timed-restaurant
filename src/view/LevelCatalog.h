#pragma once

#include <string>

// Display-only metadata shared by the menu, game HUD, and result screen.
// Gameplay values such as target score and time limit come from LoadLevel().
struct LevelPresentation {
  int id = 1;
  std::string name;
  std::string subtitle;
  std::string order_summary;
};

inline LevelPresentation GetLevelPresentation(int level_id) {
  if (level_id == 2) {
    return {
        2,
        "TWIN-ISLAND DINER",
        "Fast-food service across two prep islands",
        "Salad + Steak + Burger + Fries",
    };
  }

  return {
      1,
      "CORNER BISTRO",
      "A compact U-shaped kitchen with a clockwise route",
      "Salad + Steak + Fries",
  };
}
