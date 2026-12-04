#include "core/GameWorld.h"
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "core/Item.h"
#include "core/Station.h"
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

void TestPhase1StationsWorkflow() {
  using restaurant::ChoppingBoard;
  using restaurant::Counter;
  using restaurant::EventType;
  using restaurant::GameEvent;
  using restaurant::GameEventBus;
  using restaurant::Ingredient;
  using restaurant::IngredientCrate;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::Item;
  using restaurant::ItemCategory;
  using restaurant::Plate;
  using restaurant::PlateDispenser;
  using restaurant::ServeResult;
  using restaurant::ServingWindow;

  GameEventBus bus;
  std::vector<GameEvent> events;
  bus.Subscribe([&events](const GameEvent& e) { events.push_back(e); });

  IngredientCrate lettuce_crate({0, 0}, IngredientType::kLettuce);
  ChoppingBoard board({1, 0}, 2.0f);
  Counter counter({2, 0});
  PlateDispenser dispenser({3, 0}, 2);

  int served_score = 0;
  ServingWindow window(
      {4, 0},
      [&](const Plate& plate) -> ServeResult {
        if (plate.HasBurnt()) {
          return ServeResult::kBurntOrInvalid;
        }
        const auto specs = plate.GetSpecs();
        if (specs.size() == 1 &&
            specs[0].type == IngredientType::kLettuce &&
            specs[0].state == IngredientState::kChopped) {
          served_score += 100;
          bus.Emit({EventType::kOrderCompleted, "Served!", 100, {4, 0}});
          return ServeResult::kSuccess;
        }
        return ServeResult::kWrongOrder;
      },
      [&]() { dispenser.ReturnPlate(); });

  std::unique_ptr<Item> hand;

  // 1. 取生菜
  ExpectTrue(lettuce_crate.Interact(hand, bus), "Should take lettuce from crate");
  ExpectTrue(hand != nullptr && hand->GetCategory() == ItemCategory::kIngredient,
             "Hand should hold an ingredient");

  // 2. 放上切菜板并切配（1.0s 进度 50%，再 1.0s 切好）
  ExpectTrue(board.Interact(hand, bus), "Should place raw lettuce on chopping board");
  ExpectTrue(hand == nullptr && board.IsOccupied(), "Board should hold the lettuce");
  ExpectTrue(board.Action(1.0f, bus), "Chopping progress should advance");
  ExpectTrue(board.GetProgress().has_value() && *board.GetProgress() > 0.49f &&
                 *board.GetProgress() < 0.51f,
             "Chopping progress should be ~50%");
  ExpectTrue(board.Action(1.0f, bus), "Chopping should complete at 2.0s");
  ExpectTrue(!board.GetProgress().has_value(),
             "Progress should clear after chopping completes");

  // 3. 拿盘子并直接从切菜板装盘
  ExpectTrue(dispenser.Interact(hand, bus), "Should take a clean plate");
  ExpectTrue(dispenser.GetAvailablePlates() == 1, "Remaining plates should be 1");
  ExpectTrue(board.Interact(hand, bus), "Should plate chopped lettuce from board");
  ExpectTrue(!board.IsOccupied(), "Board should be empty after plating");

  // 4. 在台面上放盘再取回
  ExpectTrue(counter.Interact(hand, bus), "Should place plate on counter");
  ExpectTrue(hand == nullptr && counter.IsOccupied(), "Counter should hold plate");
  ExpectTrue(counter.Interact(hand, bus), "Should pick plate back up");

  // 5. 送往出餐口交付并验证盘子回收与加分
  ExpectTrue(window.Interact(hand, bus), "ServingWindow should accept plated dish");
  ExpectTrue(hand == nullptr, "Hand should be empty after serving");
  ExpectTrue(served_score == 100, "Serving chopped lettuce should award 100 score");
  ExpectTrue(dispenser.GetAvailablePlates() == 2,
             "Served plate should be returned to PlateDispenser");

  // 6. 非法操作反馈：空手交餐
  const std::size_t before_events = events.size();
  ExpectTrue(!window.Interact(hand, bus), "Cannot serve empty-handed");
  ExpectTrue(events.size() == before_events + 1 &&
                 events.back().type == EventType::kFeedbackWarning,
             "Empty-handed serve should emit warning feedback");
}

void TestStoveCookingBurningAndTrashBin() {
  using restaurant::EventType;
  using restaurant::GameEvent;
  using restaurant::GameEventBus;
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::Item;
  using restaurant::Plate;
  using restaurant::Stove;
  using restaurant::TrashBin;

  GameEventBus bus;
  std::vector<GameEvent> events;
  bus.Subscribe([&events](const GameEvent& e) { events.push_back(e); });

  Stove stove({0, 1}, 4.0f, 5.0f);
  TrashBin trash({1, 1});

  // 生牛肉不能直接上灶台
  std::unique_ptr<Item> hand =
      std::make_unique<Ingredient>(IngredientType::kBeef, IngredientState::kRaw);
  ExpectTrue(!stove.Interact(hand, bus), "Raw beef cannot be placed on stove");
  ExpectTrue(hand != nullptr, "Rejected raw beef should remain in hand");

  // 切好牛肉上灶台
  static_cast<Ingredient*>(hand.get())->Chop();
  ExpectTrue(stove.Interact(hand, bus), "Chopped beef should be placed on stove");
  ExpectTrue(!stove.IsBurningWarning(), "Cooking beef should not warn yet");

  // 加热 2 秒 -> 进度 50%
  stove.Update(2.0f, bus);
  ExpectTrue(stove.GetProgress().has_value() && *stove.GetProgress() > 0.49f &&
                 *stove.GetProgress() < 0.51f,
             "Stove cooking progress should be 50% at 2s");

  // 再加热 2 秒 -> 变为熟肉并进入烧焦警告态
  stove.Update(2.0f, bus);
  ExpectTrue(stove.IsBurningWarning(), "Cooked beef on stove should trigger warning");
  ExpectTrue(static_cast<const Ingredient*>(stove.GetItem())->GetState() ==
                 IngredientState::kCooked,
             "Beef should be kCooked at 4s");

  // 未及时取出，再过 5 秒 -> 烧焦并触发 kItemBurnt 事件
  stove.Update(5.0f, bus);
  ExpectTrue(static_cast<const Ingredient*>(stove.GetItem())->IsBurnt(),
             "Beef left on stove past grace period should burn");
  ExpectTrue(!events.empty() && events.back().type == EventType::kItemBurnt,
             "Burning should emit kItemBurnt event");

  // 用餐盘装走烧焦物，再倒进垃圾桶（保留干净餐盘）
  std::unique_ptr<Item> plate_hand = std::make_unique<Plate>();
  ExpectTrue(stove.Interact(plate_hand, bus), "Plate can pick up burnt beef");
  ExpectTrue(!stove.IsOccupied(), "Stove should be empty after clearing burnt beef");
  ExpectTrue(static_cast<Plate*>(plate_hand.get())->HasBurnt(),
             "Plate should contain burnt beef");

  ExpectTrue(trash.Interact(plate_hand, bus), "TrashBin should empty dirty plate");
  ExpectTrue(plate_hand != nullptr &&
                 static_cast<Plate*>(plate_hand.get())->IsEmpty(),
             "TrashBin should keep the clean empty plate in hand");
}

}  // namespace

void TestGameWorldDelivery() {
  restaurant::GameWorld world;
  // Walk along the open aisle and turn north to interact at each station.
  auto approach = [&](float x) {
    const auto pos = world.GetPlayer().GetPosition();
    world.Update({0, -1}, (pos.y - 4.5f) / 3.0f);
    world.Update({x > pos.x ? 1.0f : -1.0f, 0}, std::abs(x - pos.x) / 3.0f);
    world.Update({0, 1}, 1.0f);
  };
  approach(3.5f); world.Interact();
  approach(6.5f); world.Interact(); world.Chop(2.1f);
  approach(9.5f); world.Interact();
  approach(6.5f); world.Interact();
  approach(12.5f); world.Interact();
  ExpectTrue(world.GetScore() == 10, "One chopped lettuce plate earns ten points");
  world.Interact();
  ExpectTrue(world.GetScore() == 10, "Empty hands cannot score twice");
}
int main() {
  TestGameWorldDelivery();
  TestGridPosAndSpecOperators();
  TestEventBusPubSub();
  TestIngredientStateTransitions();
  TestPlateOperationsAndPolymorphism();
  TestPhase1StationsWorkflow();
  TestStoveCookingBurningAndTrashBin();

  if (g_failed_checks == 0) {
    std::cout << "[PASS] All core logic tests passed.\n";
    return 0;
  }
  std::cerr << "[SUMMARY] " << g_failed_checks << " check(s) failed.\n";
  return 1;
}
