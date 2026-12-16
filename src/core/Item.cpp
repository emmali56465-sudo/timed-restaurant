#include "core/Item.h"

#include <algorithm>

namespace restaurant {

// ============================================================================
// Ingredient
// ============================================================================

Ingredient::Ingredient(IngredientType type, IngredientState state)
    : type_(type), state_(state) {}

ItemCategory Ingredient::GetCategory() const { return ItemCategory::kIngredient; }

std::string Ingredient::GetDisplayName() const {
  return ToString(state_) + " " + ToString(type_);
}

std::unique_ptr<Item> Ingredient::Clone() const {
  return std::make_unique<Ingredient>(type_, state_);
}

bool Ingredient::CanChop() const {
  if (state_ != IngredientState::kRaw) {
    return false;
  }
  switch (type_) {
    case IngredientType::kLettuce:
    case IngredientType::kTomato:
    case IngredientType::kBeef:
    case IngredientType::kPotato:
      return true;
    case IngredientType::kBun:
      return false;
  }
  return false;
}

bool Ingredient::Chop() {
  if (!CanChop()) {
    return false;
  }
  state_ = IngredientState::kChopped;
  return true;
}

bool Ingredient::CanCook() const {
  return type_ == IngredientType::kBeef && state_ == IngredientState::kChopped;
}

bool Ingredient::MarkCooked() {
  if (!CanCook()) {
    return false;
  }
  state_ = IngredientState::kCooked;
  return true;
}

bool Ingredient::MarkBurnt() {
  if (type_ != IngredientType::kBeef && type_ != IngredientType::kPotato) {
    return false;
  }
  if (state_ == IngredientState::kCooked || state_ == IngredientState::kChopped) {
    state_ = IngredientState::kBurnt;
    return true;
  }
  return false;
}

bool Ingredient::CanFry() const {
  return type_ == IngredientType::kPotato && state_ == IngredientState::kChopped;
}

bool Ingredient::MarkFried() {
  if (!CanFry()) {
    return false;
  }
  state_ = IngredientState::kCooked;
  return true;
}

bool Ingredient::IsPlateable() const {
  if (state_ == IngredientState::kBurnt) {
    return true;
  }
  switch (type_) {
    case IngredientType::kLettuce:
    case IngredientType::kTomato:
      return state_ == IngredientState::kChopped;
    case IngredientType::kBeef:
      return state_ == IngredientState::kCooked;
    case IngredientType::kBun:
      return state_ == IngredientState::kRaw;
    case IngredientType::kPotato:
      return state_ == IngredientState::kCooked;
  }
  return false;
}

// ============================================================================
// Plate
// ============================================================================

ItemCategory Plate::GetCategory() const { return ItemCategory::kPlate; }

std::string Plate::GetDisplayName() const {
  if (ingredients_.empty()) {
    return "Empty Plate";
  }
  const std::string base = "Plate(" + std::to_string(ingredients_.size()) + ")";
  return packed_ ? "Packed " + base : base;
}

std::unique_ptr<Item> Plate::Clone() const {
  auto copy = std::make_unique<Plate>();
  copy->ingredients_ = ingredients_;
  copy->packed_ = packed_;
  return copy;
}

bool Plate::CanAdd(const Ingredient& ingredient) const {
  if (packed_ || ingredients_.size() >= kMaxIngredients) {
    return false;
  }
  return ingredient.IsPlateable();
}

bool Plate::AddIngredient(const Ingredient& ingredient) {
  if (!CanAdd(ingredient)) {
    return false;
  }
  ingredients_.push_back(ingredient);
  return true;
}

std::vector<IngredientSpec> Plate::GetSpecs() const {
  std::vector<IngredientSpec> specs;
  specs.reserve(ingredients_.size());
  for (const auto& item : ingredients_) {
    specs.push_back(item.GetSpec());
  }
  return specs;
}

bool Plate::HasBurnt() const {
  return std::any_of(ingredients_.begin(), ingredients_.end(),
                     [](const Ingredient& item) { return item.IsBurnt(); });
}

bool Plate::CanPack() const {
  return !packed_ && !ingredients_.empty() && !HasBurnt();
}

bool Plate::MarkPacked() {
  if (!CanPack()) {
    return false;
  }
  packed_ = true;
  return true;
}

void Plate::Clear() {
  ingredients_.clear();
  packed_ = false;
}

}  // namespace restaurant
