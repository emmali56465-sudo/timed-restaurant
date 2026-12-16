#include "core/Recipe.h"

#include <algorithm>
#include <tuple>
#include <utility>

namespace restaurant {

namespace {

bool CompareIngredientSpec(const IngredientSpec& a, const IngredientSpec& b) {
  return std::tie(a.type, a.state) < std::tie(b.type, b.state);
}

}  // namespace

RecipeBook::RecipeBook() {
  RegisterRecipe({
      RecipeId::kGardenSalad,
      "Garden Salad",
      {
          {IngredientType::kLettuce, IngredientState::kChopped},
          {IngredientType::kTomato, IngredientState::kChopped},
      },
      "Chop Lettuce + Chop Tomato",
      100,
      65.0f,
  });

  RegisterRecipe({
      RecipeId::kPanSearedSteak,
      "Pan-Seared Steak",
      {
          {IngredientType::kBeef, IngredientState::kCooked},
      },
      "Chop Beef -> Cook on Stove",
      150,
      65.0f,
  });

  RegisterRecipe({
      RecipeId::kClassicBurger,
      "Classic Burger",
      {
          {IngredientType::kBun, IngredientState::kRaw},
          {IngredientType::kBeef, IngredientState::kCooked},
          {IngredientType::kLettuce, IngredientState::kChopped},
      },
      "Bun + Cook Beef + Chop Lettuce",
      220,
      65.0f,
  });

  RegisterRecipe({
      RecipeId::kFrenchFries,
      "French Fries",
      {
          {IngredientType::kPotato, IngredientState::kCooked},
      },
      "Chop Potato + Fry",
      120,
      65.0f,
  });
}

void RecipeBook::RegisterRecipe(Recipe recipe) {
  auto it = std::find_if(
      recipes_.begin(), recipes_.end(),
      [&recipe](const Recipe& existing) { return existing.id == recipe.id; });
  if (it != recipes_.end()) {
    *it = std::move(recipe);
  } else {
    recipes_.push_back(std::move(recipe));
  }
}

std::optional<RecipeId> RecipeBook::Match(const Plate& plate) const {
  if (plate.IsEmpty() || plate.HasBurnt()) {
    return std::nullopt;
  }

  const auto plate_specs = plate.GetSpecs();
  for (const auto& recipe : recipes_) {
    if (MatchesSpecs(plate_specs, recipe.required_ingredients)) {
      return recipe.id;
    }
  }
  return std::nullopt;
}

const Recipe* RecipeBook::FindById(RecipeId id) const {
  auto it = std::find_if(
      recipes_.begin(), recipes_.end(),
      [id](const Recipe& recipe) { return recipe.id == id; });
  return it != recipes_.end() ? &(*it) : nullptr;
}

bool RecipeBook::MatchesSpecs(std::vector<IngredientSpec> lhs,
                              std::vector<IngredientSpec> rhs) {
  if (lhs.size() != rhs.size()) {
    return false;
  }
  std::sort(lhs.begin(), lhs.end(), CompareIngredientSpec);
  std::sort(rhs.begin(), rhs.end(), CompareIngredientSpec);
  return lhs == rhs;
}

}  // namespace restaurant
