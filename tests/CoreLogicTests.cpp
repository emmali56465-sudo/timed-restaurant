#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "core/Item.h"
#include "core/Types.h"

namespace {

int g_failed_checks = 0;

void ExpectTrue(bool condition, const std::string& message) {
  if (!condition) {
    ++g_failed_checks;
    std::cerr << "[FAIL] " << message << "\n";
  }
}

void TestGridPosAndSpecOperators() {
  using restaurant::GridPos;
  using restaurant::IngredientSpec;
  using restaurant::IngredientState;
  using restaurant::IngredientType;

  const GridPos a{2, 3};
  const GridPos b{1, -1};
  ExpectTrue((a + b) == GridPos{3, 2}, "GridPos operator+ should add coordinates");
  ExpectTrue((a - b) == GridPos{1, 4}, "GridPos operator- should subtract coordinates");

  const IngredientSpec chopped_lettuce{IngredientType::kLettuce, IngredientState::kChopped};
  const IngredientSpec raw_lettuce{IngredientType::kLettuce, IngredientState::kRaw};
  ExpectTrue(chopped_lettuce != raw_lettuce,
             "IngredientSpec with different states should not be equal");
}

void TestEventBusPubSub() {
  using restaurant::EventType;
  using restaurant::GameEvent;
  using restaurant::GameEventBus;

  GameEventBus bus;
  std::vector<GameEvent> received;
  bus.Subscribe([&received](const GameEvent& event) { received.push_back(event); });

  bus.Emit({EventType::kOrderCompleted, "Garden Salad served", 100, {5, 0}});
  ExpectTrue(received.size() == 1, "EventBus should deliver emitted event to subscriber");
  if (!received.empty()) {
    ExpectTrue(received[0].type == EventType::kOrderCompleted, "Event type should match");
    ExpectTrue(received[0].int_value == 100, "Event int_value should match score delta");
  }
}

void TestIngredientStateTransitions() {
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;

  // 生菜：生 -> 切好，不可重复切，不可加热
  Ingredient lettuce(IngredientType::kLettuce);
  ExpectTrue(lettuce.CanChop(), "Raw lettuce should be choppable");
  ExpectTrue(!lettuce.IsPlateable(), "Raw lettuce should not be plateable");
  ExpectTrue(lettuce.Chop(), "Chop() should succeed on raw lettuce");
  ExpectTrue(lettuce.GetState() == IngredientState::kChopped,
             "Lettuce should be kChopped after Chop()");
  ExpectTrue(!lettuce.Chop(), "Chopped lettuce cannot be chopped twice");
  ExpectTrue(!lettuce.CanCook(), "Lettuce cannot be cooked");
  ExpectTrue(lettuce.IsPlateable(), "Chopped lettuce should be plateable");

  // 牛肉：生 -> 切好 -> 煎熟 -> 烧焦
  Ingredient beef(IngredientType::kBeef);
  ExpectTrue(!beef.CanCook(), "Raw beef must be chopped before cooking");
  ExpectTrue(beef.Chop(), "Raw beef should be choppable");
  ExpectTrue(beef.CanCook(), "Chopped beef should be cookable");
  ExpectTrue(beef.MarkCooked(), "Chopped beef should transition to kCooked");
  ExpectTrue(beef.IsPlateable(), "Cooked beef should be plateable");
  ExpectTrue(beef.MarkBurnt(), "Cooked beef can burn if left on stove");
  ExpectTrue(beef.IsBurnt(), "Beef should be marked burnt");

  // 面包：不可切不可煎，生面包直接可装盘
  Ingredient bun(IngredientType::kBun);
  ExpectTrue(!bun.CanChop(), "Bun cannot be chopped");
  ExpectTrue(!bun.CanCook(), "Bun cannot be cooked");
  ExpectTrue(bun.IsPlateable(), "Raw bun should be directly plateable");
}

void TestPlateOperationsAndPolymorphism() {
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::Item;
  using restaurant::ItemCategory;
  using restaurant::Plate;

  Plate plate;
  ExpectTrue(plate.IsEmpty(), "New plate should be empty");
  ExpectTrue(!plate.HasBurnt(), "Empty plate should not have burnt food");

  // 未切番茄不能装盘
  Ingredient raw_tomato(IngredientType::kTomato);
  ExpectTrue(!plate.AddIngredient(raw_tomato), "Raw tomato cannot be plated");

  // 切好生菜 + 生面包可以装盘
  Ingredient lettuce(IngredientType::kLettuce, IngredientState::kChopped);
  Ingredient bun(IngredientType::kBun, IngredientState::kRaw);
  ExpectTrue(plate.AddIngredient(lettuce), "Chopped lettuce should be added");
  ExpectTrue(plate.AddIngredient(bun), "Raw bun should be added");
  ExpectTrue(plate.GetSpecs().size() == 2, "Plate should report 2 specs");

  // 装入烧焦牛肉后 HasBurnt() 应为 true
  Ingredient burnt_beef(IngredientType::kBeef, IngredientState::kBurnt);
  ExpectTrue(plate.AddIngredient(burnt_beef), "Burnt beef can be plated");
  ExpectTrue(plate.HasBurnt(), "Plate should detect burnt ingredient");

  // 超过容量上限 (4) 应拒绝
  Ingredient chopped_tomato(IngredientType::kTomato, IngredientState::kChopped);
  ExpectTrue(plate.AddIngredient(chopped_tomato), "4th ingredient should fit");
  ExpectTrue(!plate.AddIngredient(bun), "5th ingredient should exceed kMaxIngredients");

  // 多态 Clone 验证
  std::unique_ptr<Item> cloned = plate.Clone();
  ExpectTrue(cloned->GetCategory() == ItemCategory::kPlate,
             "Cloned item should retain Plate category");

  // 清空餐盘
  plate.Clear();
  ExpectTrue(plate.IsEmpty(), "Plate should be empty after Clear()");
  ExpectTrue(!plate.HasBurnt(), "Cleared plate should no longer have burnt food");
}

}  // namespace

int main() {
  TestGridPosAndSpecOperators();
  TestEventBusPubSub();
  TestIngredientStateTransitions();
  TestPlateOperationsAndPolymorphism();

  if (g_failed_checks == 0) {
    std::cout << "[PASS] All core logic tests passed.\n";
    return 0;
  }
  std::cerr << "[SUMMARY] " << g_failed_checks << " check(s) failed.\n";
  return 1;
}
