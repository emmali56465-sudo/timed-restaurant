#include "core/Station.h"

#include <algorithm>
#include <utility>

namespace restaurant {

namespace {

bool IsPlateAndIngredientPair(const Item* first, const Item* second) {
  if (!first || !second) {
    return false;
  }
  const ItemCategory c1 = first->GetCategory();
  const ItemCategory c2 = second->GetCategory();
  return (c1 == ItemCategory::kPlate && c2 == ItemCategory::kIngredient) ||
         (c1 == ItemCategory::kIngredient && c2 == ItemCategory::kPlate);
}

std::string ExplainPlateRejection(const Plate& plate,
                                  const Ingredient& ingredient) {
  if (plate.IsPacked()) {
    return "Dish is already packed for takeout!";
  }
  if (plate.GetIngredients().size() >= Plate::kMaxIngredients) {
    return "Plate is full!";
  }
  if (ingredient.CanChop()) {
    return "Chop " + ToString(ingredient.GetType()) + " on BOARD first!";
  }
  if (ingredient.CanCook()) {
    return "Cook " + ToString(ingredient.GetType()) + " on STOVE first!";
  }
  if (ingredient.CanFry()) {
    return "Fry " + ToString(ingredient.GetType()) + " in FRYER first!";
  }
  return "Cannot plate " + ingredient.GetDisplayName();
}

}  // namespace

// ============================================================================
// Station (Base)
// ============================================================================

Station::Station(StationType type, GridPos pos) : type_(type), pos_(pos) {}

bool Station::Action(float /*dt*/, GameEventBus& /*event_bus*/) {
  return false;
}

void Station::Update(float /*dt*/, GameEventBus& /*event_bus*/) {}

bool Station::TryCombineWithPlate(std::unique_ptr<Item>& held_item,
                                  GameEventBus& event_bus) {
  if (!IsPlateAndIngredientPair(item_.get(), held_item.get())) {
    return false;
  }

  if (item_->GetCategory() == ItemCategory::kPlate) {
    auto* plate = static_cast<Plate*>(item_.get());
    const auto* ingredient = static_cast<const Ingredient*>(held_item.get());
    if (plate->AddIngredient(*ingredient)) {
      held_item.reset();
      return true;
    }
    EmitWarning(event_bus, ExplainPlateRejection(*plate, *ingredient));
    return false;
  }

  auto* plate = static_cast<Plate*>(held_item.get());
  const auto* ingredient = static_cast<const Ingredient*>(item_.get());
  if (plate->AddIngredient(*ingredient)) {
    item_.reset();
    return true;
  }
  EmitWarning(event_bus, ExplainPlateRejection(*plate, *ingredient));
  return false;
}

void Station::EmitWarning(GameEventBus& event_bus,
                          const std::string& message) const {
  event_bus.Emit({EventType::kFeedbackWarning, message, 0, pos_});
}

// ============================================================================
// Counter
// ============================================================================

Counter::Counter(GridPos pos) : Station(StationType::kCounter, pos) {}

bool Counter::Interact(std::unique_ptr<Item>& held_item,
                       GameEventBus& event_bus) {
  if (!item_ && !held_item) {
    EmitWarning(event_bus, "Nothing to pick up");
    return false;
  }
  if (!item_ && held_item) {
    item_ = std::move(held_item);
    return true;
  }
  if (item_ && !held_item) {
    held_item = std::move(item_);
    return true;
  }
  if (IsPlateAndIngredientPair(item_.get(), held_item.get())) {
    return TryCombineWithPlate(held_item, event_bus);
  }
  EmitWarning(event_bus, "Counter is already occupied");
  return false;
}

// ============================================================================
// IngredientCrate
// ============================================================================

IngredientCrate::IngredientCrate(GridPos pos, IngredientType ingredient_type)
    : Station(StationType::kIngredientCrate, pos),
      ingredient_type_(ingredient_type) {}

bool IngredientCrate::Interact(std::unique_ptr<Item>& held_item,
                               GameEventBus& event_bus) {
  if (!item_ && !held_item) {
    held_item =
        std::make_unique<Ingredient>(ingredient_type_, IngredientState::kRaw);
    return true;
  }
  if (item_ && !held_item) {
    held_item = std::move(item_);
    return true;
  }
  if (!item_ && held_item) {
    item_ = std::move(held_item);
    return true;
  }
  if (IsPlateAndIngredientPair(item_.get(), held_item.get())) {
    return TryCombineWithPlate(held_item, event_bus);
  }
  EmitWarning(event_bus, "Crate is already occupied");
  return false;
}

// ============================================================================
// ChoppingBoard
// ============================================================================

ChoppingBoard::ChoppingBoard(GridPos pos, float chop_duration)
    : Station(StationType::kChoppingBoard, pos),
      chop_duration_(chop_duration) {}

bool ChoppingBoard::Interact(std::unique_ptr<Item>& held_item,
                             GameEventBus& event_bus) {
  if (!item_ && !held_item) {
    EmitWarning(event_bus, "Place a choppable ingredient here");
    return false;
  }
  if (item_ && !held_item) {
    held_item = std::move(item_);
    chop_elapsed_ = 0.0f;
    return true;
  }
  if (!item_ && held_item) {
    if (held_item->GetCategory() == ItemCategory::kIngredient) {
      const auto* ingredient = static_cast<const Ingredient*>(held_item.get());
      if (ingredient->CanChop()) {
        item_ = std::move(held_item);
        chop_elapsed_ = 0.0f;
        return true;
      }
    }
    EmitWarning(event_bus, "This item cannot be chopped");
    return false;
  }
  if (item_->GetCategory() == ItemCategory::kIngredient &&
      held_item->GetCategory() == ItemCategory::kPlate) {
    if (TryCombineWithPlate(held_item, event_bus)) {
      chop_elapsed_ = 0.0f;
      return true;
    }
    return false;
  }
  EmitWarning(event_bus, "Chopping board is already occupied");
  return false;
}

bool ChoppingBoard::Action(float dt, GameEventBus& /*event_bus*/) {
  if (dt <= 0.0f || !item_ || item_->GetCategory() != ItemCategory::kIngredient) {
    return false;
  }
  auto* ingredient = static_cast<Ingredient*>(item_.get());
  if (!ingredient->CanChop()) {
    return false;
  }
  chop_elapsed_ += dt;
  if (chop_elapsed_ >= chop_duration_) {
    ingredient->Chop();
    chop_elapsed_ = 0.0f;
  }
  return true;
}

std::optional<float> ChoppingBoard::GetProgress() const {
  if (!item_ || item_->GetCategory() != ItemCategory::kIngredient) {
    return std::nullopt;
  }
  const auto* ingredient = static_cast<const Ingredient*>(item_.get());
  if (!ingredient->CanChop() || chop_elapsed_ <= 0.0f) {
    return std::nullopt;
  }
  return std::clamp(chop_elapsed_ / chop_duration_, 0.0f, 1.0f);
}

// ============================================================================
// TimedProcessingStation
// ============================================================================

TimedProcessingStation::TimedProcessingStation(
    StationType type, GridPos pos, ProcessingKind kind, float process_duration,
    float burn_grace_duration)
    : Station(type, pos),
      kind_(kind),
      process_duration_(process_duration),
      burn_grace_duration_(burn_grace_duration) {}

bool TimedProcessingStation::CanProcess(const Ingredient& ingredient) const {
  return kind_ == ProcessingKind::kCook ? ingredient.CanCook()
                                        : ingredient.CanFry();
}

bool TimedProcessingStation::FinishProcess(Ingredient& ingredient) const {
  return kind_ == ProcessingKind::kCook ? ingredient.MarkCooked()
                                        : ingredient.MarkFried();
}

const char* TimedProcessingStation::EmptyWarning() const {
  return kind_ == ProcessingKind::kCook
             ? "Place chopped beef on the stove"
             : "Place chopped potato in the fryer";
}

const char* TimedProcessingStation::InvalidHeldWarning() const {
  return kind_ == ProcessingKind::kCook
             ? "Only chopped beef can be cooked"
             : "Only chopped potato can be fried";
}

const char* TimedProcessingStation::OccupiedWarning() const {
  return kind_ == ProcessingKind::kCook ? "Stove is already occupied"
                                        : "Fryer is already occupied";
}

const char* TimedProcessingStation::BurntMessage() const {
  return kind_ == ProcessingKind::kCook ? "Food burnt on the stove!"
                                        : "Food burnt in the fryer!";
}

bool TimedProcessingStation::Interact(std::unique_ptr<Item>& held_item,
                                      GameEventBus& event_bus) {
  if (!item_ && !held_item) {
    EmitWarning(event_bus, EmptyWarning());
    return false;
  }
  if (item_ && !held_item) {
    held_item = std::move(item_);
    process_elapsed_ = 0.0f;
    burn_elapsed_ = 0.0f;
    return true;
  }
  if (!item_ && held_item) {
    if (held_item->GetCategory() == ItemCategory::kIngredient) {
      const auto* ingredient = static_cast<const Ingredient*>(held_item.get());
      if (CanProcess(*ingredient)) {
        item_ = std::move(held_item);
        process_elapsed_ = 0.0f;
        burn_elapsed_ = 0.0f;
        return true;
      }
    }
    EmitWarning(event_bus, InvalidHeldWarning());
    return false;
  }
  if (item_->GetCategory() == ItemCategory::kIngredient &&
      held_item->GetCategory() == ItemCategory::kPlate) {
    if (TryCombineWithPlate(held_item, event_bus)) {
      process_elapsed_ = 0.0f;
      burn_elapsed_ = 0.0f;
      return true;
    }
    return false;
  }
  EmitWarning(event_bus, OccupiedWarning());
  return false;
}

void TimedProcessingStation::Update(float dt, GameEventBus& event_bus) {
  if (dt <= 0.0f || !item_ || item_->GetCategory() != ItemCategory::kIngredient) {
    return;
  }
  auto* ingredient = static_cast<Ingredient*>(item_.get());
  if (CanProcess(*ingredient)) {
    process_elapsed_ += dt;
    if (process_elapsed_ >= process_duration_) {
      const float overflow = process_elapsed_ - process_duration_;
      FinishProcess(*ingredient);
      process_elapsed_ = process_duration_;
      burn_elapsed_ += overflow;
    }
  } else if (ingredient->GetState() == IngredientState::kCooked) {
    burn_elapsed_ += dt;
  }

  if (ingredient->GetState() == IngredientState::kCooked &&
      burn_elapsed_ >= burn_grace_duration_) {
    ingredient->MarkBurnt();
    burn_elapsed_ = burn_grace_duration_;
    event_bus.Emit({EventType::kItemBurnt, BurntMessage(), 0, pos_});
  }
}

std::optional<float> TimedProcessingStation::GetProgress() const {
  if (!item_ || item_->GetCategory() != ItemCategory::kIngredient) {
    return std::nullopt;
  }
  const auto* ingredient = static_cast<const Ingredient*>(item_.get());
  if (CanProcess(*ingredient)) {
    return std::clamp(process_elapsed_ / process_duration_, 0.0f, 1.0f);
  }
  if (ingredient->GetState() == IngredientState::kCooked) {
    return std::clamp(burn_elapsed_ / burn_grace_duration_, 0.0f, 1.0f);
  }
  return std::nullopt;
}

bool TimedProcessingStation::IsBurningWarning() const {
  if (!item_ || item_->GetCategory() != ItemCategory::kIngredient) {
    return false;
  }
  const auto* ingredient = static_cast<const Ingredient*>(item_.get());
  return ingredient->GetState() == IngredientState::kCooked;
}

// ============================================================================
// Stove / Fryer
// ============================================================================

Stove::Stove(GridPos pos, float cook_duration, float burn_grace_duration)
    : TimedProcessingStation(StationType::kStove, pos,
                             TimedProcessingStation::ProcessingKind::kCook,
                             cook_duration, burn_grace_duration) {}

Fryer::Fryer(GridPos pos, float fry_duration, float burn_grace_duration)
    : TimedProcessingStation(StationType::kFryer, pos,
                             TimedProcessingStation::ProcessingKind::kFry,
                             fry_duration, burn_grace_duration) {}

// ============================================================================
// PackingStation
// ============================================================================

PackingStation::PackingStation(GridPos pos, float pack_duration)
    : Station(StationType::kPackingStation, pos),
      pack_duration_(pack_duration) {}

bool PackingStation::Interact(std::unique_ptr<Item>& held_item,
                              GameEventBus& event_bus) {
  if (!item_ && !held_item) {
    EmitWarning(event_bus, "Place a plated dish to pack");
    return false;
  }

  if (item_ && !held_item) {
    held_item = std::move(item_);
    pack_elapsed_ = 0.0f;
    return true;
  }

  if (!item_ && held_item) {
    if (held_item->GetCategory() != ItemCategory::kPlate) {
      EmitWarning(event_bus, "Plate the dish before packing");
      return false;
    }
    const auto* plate = static_cast<const Plate*>(held_item.get());
    if (plate->IsEmpty()) {
      EmitWarning(event_bus, "Plate is empty, nothing to pack");
      return false;
    }
    if (plate->HasBurnt()) {
      EmitWarning(event_bus, "Cannot pack burnt food");
      return false;
    }
    if (plate->IsPacked()) {
      EmitWarning(event_bus, "Already packed for takeout");
      return false;
    }
    item_ = std::move(held_item);
    pack_elapsed_ = 0.0f;
    return true;
  }

  EmitWarning(event_bus, "Packing station is occupied");
  return false;
}

bool PackingStation::Action(float dt, GameEventBus& event_bus) {
  if (dt <= 0.0f) {
    return false;
  }
  if (!item_ || item_->GetCategory() != ItemCategory::kPlate) {
    EmitWarning(event_bus, "Place a plated dish to pack");
    return false;
  }
  auto* plate = static_cast<Plate*>(item_.get());
  if (!plate->CanPack()) {
    if (plate->IsPacked()) {
      EmitWarning(event_bus, "Already packed! Pick up and serve");
    } else {
      EmitWarning(event_bus, "Cannot pack this dish");
    }
    return false;
  }

  pack_elapsed_ += dt;
  if (pack_elapsed_ >= pack_duration_) {
    plate->MarkPacked();
    pack_elapsed_ = 0.0f;
  }
  return true;
}

std::optional<float> PackingStation::GetProgress() const {
  if (!item_ || item_->GetCategory() != ItemCategory::kPlate) {
    return std::nullopt;
  }
  const auto* plate = static_cast<const Plate*>(item_.get());
  if (!plate->CanPack() || pack_elapsed_ <= 0.0f) {
    return std::nullopt;
  }
  return std::clamp(pack_elapsed_ / pack_duration_, 0.0f, 1.0f);
}

// ============================================================================
// PlateDispenser
// ============================================================================

PlateDispenser::PlateDispenser(GridPos pos, int initial_plates)
    : Station(StationType::kPlateDispenser, pos),
      available_plates_(initial_plates) {}

void PlateDispenser::ReturnPlate() { ++available_plates_; }

bool PlateDispenser::Interact(std::unique_ptr<Item>& held_item,
                              GameEventBus& event_bus) {
  if (!held_item) {
    if (available_plates_ > 0) {
      --available_plates_;
      held_item = std::make_unique<Plate>();
      return true;
    }
    EmitWarning(event_bus, "No clean plates available");
    return false;
  }

  if (held_item->GetCategory() == ItemCategory::kPlate) {
    const auto* plate = static_cast<const Plate*>(held_item.get());
    if (plate->IsEmpty()) {
      held_item.reset();
      ++available_plates_;
      return true;
    }
  }

  EmitWarning(event_bus, "Hands are full");
  return false;
}

// ============================================================================
// ServingWindow
// ============================================================================

ServingWindow::ServingWindow(GridPos pos, ServeHandler serve_handler,
                             PlateReturnCallback on_plate_returned)
    : Station(StationType::kServingWindow, pos),
      serve_handler_(std::move(serve_handler)),
      on_plate_returned_(std::move(on_plate_returned)) {}

bool ServingWindow::Interact(std::unique_ptr<Item>& held_item,
                             GameEventBus& event_bus) {
  if (!held_item || held_item->GetCategory() != ItemCategory::kPlate) {
    EmitWarning(event_bus, "Please serve dishes on a plate");
    return false;
  }

  const auto* plate = static_cast<const Plate*>(held_item.get());
  if (plate->IsEmpty()) {
    EmitWarning(event_bus, "Cannot serve an empty plate");
    return false;
  }

  const ServeResult result =
      serve_handler_ ? serve_handler_(*plate) : ServeResult::kWrongOrder;
  switch (result) {
    case ServeResult::kSuccess:
      break;
    case ServeResult::kNeedsPacking:
      EmitWarning(event_bus, "Takeout order! Pack at PACK station first");
      return false;
    case ServeResult::kUnexpectedPacking:
      EmitWarning(event_bus, "Dine-in order! Serve without packing");
      break;
    case ServeResult::kWrongOrder:
      EmitWarning(event_bus, "Wrong order!");
      break;
    case ServeResult::kBurntOrInvalid:
      EmitWarning(event_bus, "Burnt or invalid dish!");
      break;
    case ServeResult::kEmptyOrNotPlate:
      EmitWarning(event_bus, "Invalid dish!");
      break;
  }

  held_item.reset();
  if (on_plate_returned_) {
    on_plate_returned_();
  }
  return true;
}

// ============================================================================
// TrashBin
// ============================================================================

TrashBin::TrashBin(GridPos pos) : Station(StationType::kTrashBin, pos) {}

bool TrashBin::Interact(std::unique_ptr<Item>& held_item,
                        GameEventBus& event_bus) {
  if (!held_item) {
    EmitWarning(event_bus, "Nothing to discard");
    return false;
  }
  if (held_item->GetCategory() == ItemCategory::kIngredient) {
    held_item.reset();
    return true;
  }
  auto* plate = static_cast<Plate*>(held_item.get());
  if (plate->IsEmpty()) {
    EmitWarning(event_bus, "Plate is already empty");
    return false;
  }
  plate->Clear();
  return true;
}

}  // namespace restaurant
