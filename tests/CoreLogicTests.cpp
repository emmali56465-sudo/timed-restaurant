#include "core/GameWorld.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/Item.h"
#include "core/Order.h"
#include "core/Recipe.h"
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

void TestRecipeBookMatching() {
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::Plate;
  using restaurant::RecipeBook;
  using restaurant::RecipeId;

  RecipeBook book;
  ExpectTrue(book.GetAllRecipes().size() == 4, "RecipeBook should register 4 default recipes");

  // 1. 田园沙拉（反向装盘顺序也应匹配）
  Plate salad_plate;
  salad_plate.AddIngredient(Ingredient(IngredientType::kTomato, IngredientState::kChopped));
  salad_plate.AddIngredient(Ingredient(IngredientType::kLettuce, IngredientState::kChopped));
  const auto salad_match = book.Match(salad_plate);
  ExpectTrue(salad_match.has_value() && *salad_match == RecipeId::kGardenSalad,
             "Salad should match regardless of plating order");

  // 2. 香煎牛排
  Plate steak_plate;
  steak_plate.AddIngredient(Ingredient(IngredientType::kBeef, IngredientState::kCooked));
  const auto steak_match = book.Match(steak_plate);
  ExpectTrue(steak_match.has_value() && *steak_match == RecipeId::kPanSearedSteak,
             "Cooked beef should match Pan-Seared Steak");

  // 3. 经典汉堡（任意顺序）
  Plate burger_plate;
  burger_plate.AddIngredient(Ingredient(IngredientType::kLettuce, IngredientState::kChopped));
  burger_plate.AddIngredient(Ingredient(IngredientType::kBun, IngredientState::kRaw));
  burger_plate.AddIngredient(Ingredient(IngredientType::kBeef, IngredientState::kCooked));
  const auto burger_match = book.Match(burger_plate);
  ExpectTrue(burger_match.has_value() && *burger_match == RecipeId::kClassicBurger,
             "Bun + Cooked Beef + Chopped Lettuce should match Classic Burger");

  // 4. 烧焦菜品与不完整组合应判无效
  Plate burnt_plate;
  burnt_plate.AddIngredient(Ingredient(IngredientType::kBeef, IngredientState::kBurnt));
  ExpectTrue(!book.Match(burnt_plate).has_value(), "Burnt beef must not match any recipe");

  Plate partial_plate;
  partial_plate.AddIngredient(Ingredient(IngredientType::kLettuce, IngredientState::kChopped));
  ExpectTrue(!book.Match(partial_plate).has_value(),
             "Single chopped lettuce should not match any full recipe");

  // 5. 菜谱元数据可用于界面展示所需食材和加工方式
  const auto* burger_info = book.FindById(RecipeId::kClassicBurger);
  ExpectTrue(burger_info != nullptr && !burger_info->prep_summary.empty(),
             "Recipe info should provide prep_summary for HUD");
}

void TestOrderManagerSchedulingAndPriority() {
  using restaurant::EventType;
  using restaurant::GameEvent;
  using restaurant::GameEventBus;
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::OrderManager;
  using restaurant::Plate;
  using restaurant::RecipeBook;
  using restaurant::RecipeId;
  using restaurant::ServeResult;

  RecipeBook book;
  GameEventBus bus;
  std::vector<GameEvent> events;
  bus.Subscribe([&events](const GameEvent& e) { events.push_back(e); });

  OrderManager manager(book, {RecipeId::kGardenSalad, RecipeId::kPanSearedSteak}, 4, 30.0f);

  // 1. 同菜品两张订单，各自独立倒计时（每道菜统一 65s）
  ExpectTrue(manager.SpawnOrder(RecipeId::kGardenSalad, bus), "Should spawn 1st salad order");
  ExpectTrue(manager.GetActiveOrders().front().total_time == 65.0f,
             "Each recipe order duration should be unified to 65s");
  manager.Update(10.0f, bus);  // 第 1 张剩余 55s
  ExpectTrue(manager.SpawnOrder(RecipeId::kGardenSalad, bus), "Should spawn 2nd salad order");
  ExpectTrue(manager.GetActiveOrders().size() == 2, "Should have 2 active salad orders");
  const int first_order_id = manager.GetActiveOrders()[0].order_id;
  const int second_order_id = manager.GetActiveOrders()[1].order_id;
  ExpectTrue(manager.GetActiveOrders()[0].remaining_time <
                 manager.GetActiveOrders()[1].remaining_time,
             "Orders should have independent remaining times");

  // 2. 交付 1 份沙拉：只结算剩余时间最短的第 1 张，第 2 张保留
  Plate salad_plate;
  salad_plate.AddIngredient(Ingredient(IngredientType::kLettuce, IngredientState::kChopped));
  salad_plate.AddIngredient(Ingredient(IngredientType::kTomato, IngredientState::kChopped));
  const auto outcome = manager.TryServe(salad_plate, bus);
  ExpectTrue(outcome.result == ServeResult::kSuccess, "Serving salad should succeed");
  ExpectTrue(outcome.completed_order_id.has_value() &&
                 *outcome.completed_order_id == first_order_id,
             "Should match the most urgent (shortest remaining time) order");
  ExpectTrue(outcome.score_delta >= 100, "Score delta should include base score");
  ExpectTrue(manager.GetActiveOrders().size() == 1 &&
                 manager.GetActiveOrders()[0].order_id == second_order_id,
             "Only one order should be settled; second salad order must remain");

  // 3. 错单（当前没有牛排订单）与烧焦菜品均不得分
  const int score_before_wrong = manager.GetTotalScore();
  Plate steak_plate;
  steak_plate.AddIngredient(Ingredient(IngredientType::kBeef, IngredientState::kCooked));
  const auto wrong_outcome = manager.TryServe(steak_plate, bus);
  ExpectTrue(wrong_outcome.result == ServeResult::kWrongOrder && wrong_outcome.score_delta == 0,
             "Wrong order must not award score");

  Plate burnt_plate;
  burnt_plate.AddIngredient(Ingredient(IngredientType::kBeef, IngredientState::kBurnt));
  const auto burnt_outcome = manager.TryServe(burnt_plate, bus);
  ExpectTrue(burnt_outcome.result == ServeResult::kBurntOrInvalid &&
                 burnt_outcome.score_delta == 0,
             "Burnt dish must not award score");
  ExpectTrue(manager.GetTotalScore() == score_before_wrong,
             "Total score must remain unchanged after wrong/burnt serves");
  ExpectTrue(manager.GetWrongServeCount() == 2, "Wrong serve count should be 2");

  // 4. 订单超时自动移除并触发 kOrderExpired，且不加分
  manager.Update(70.0f, bus);
  ExpectTrue(manager.GetExpiredCount() == 1, "Expired order should be counted");
  bool saw_expired_event = false;
  for (const auto& e : events) {
    if (e.type == EventType::kOrderExpired) {
      saw_expired_event = true;
      break;
    }
  }
  ExpectTrue(saw_expired_event, "Expiring an order should emit kOrderExpired");

  // 5. Reset() 彻底恢复初始状态
  manager.Reset();
  ExpectTrue(manager.GetActiveOrders().empty() && manager.GetTotalScore() == 0 &&
                 manager.GetCompletedCount() == 0 && manager.GetExpiredCount() == 0 &&
                 manager.GetWrongServeCount() == 0 && manager.GetCurrentCombo() == 0 &&
                 manager.GetMaxCombo() == 0 && manager.GetComboBonus() == 0,
             "Reset() should restore initial empty state");
}

void TestComboScoringAndBreaks() {
  using restaurant::EventType;
  using restaurant::GameEvent;
  using restaurant::GameEventBus;
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::OrderManager;
  using restaurant::Plate;
  using restaurant::RecipeBook;
  using restaurant::RecipeId;

  RecipeBook book;
  GameEventBus bus;
  std::vector<GameEvent> events;
  bus.Subscribe([&events](const GameEvent& event) { events.push_back(event); });
  OrderManager manager(book, {RecipeId::kGardenSalad}, 4, 30.0f);

  auto make_salad = [] {
    Plate plate;
    plate.AddIngredient(
        Ingredient(IngredientType::kLettuce, IngredientState::kChopped));
    plate.AddIngredient(
        Ingredient(IngredientType::kTomato, IngredientState::kChopped));
    return plate;
  };

  for (int i = 0; i < 3; ++i) {
    ExpectTrue(manager.SpawnOrder(RecipeId::kGardenSalad, bus),
               "Combo test should spawn a salad order");
  }

  const auto first = manager.TryServe(make_salad(), bus);
  ExpectTrue(first.result == restaurant::ServeResult::kSuccess &&
                 manager.GetCurrentCombo() == 1 && manager.GetMaxCombo() == 1 &&
                 manager.GetComboBonus() == 0,
             "First successful serve should start a combo without a bonus");

  const auto second = manager.TryServe(make_salad(), bus);
  ExpectTrue(second.result == restaurant::ServeResult::kSuccess &&
                 manager.GetCurrentCombo() == 2 && manager.GetMaxCombo() == 2 &&
                 manager.GetComboBonus() == OrderManager::kComboBonusStep,
             "Second consecutive serve should award the first combo bonus");
  ExpectTrue(!events.empty() &&
                 events.back().type == EventType::kOrderCompleted &&
                 events.back().message.find("COMBO x2") != std::string::npos,
             "Combo score event should expose the current streak to the HUD");

  const auto third = manager.TryServe(make_salad(), bus);
  ExpectTrue(third.result == restaurant::ServeResult::kSuccess &&
                 manager.GetCurrentCombo() == 3 && manager.GetMaxCombo() == 3 &&
                 manager.GetComboBonus() == OrderManager::kComboBonusStep * 3,
             "Combo bonus should grow with each consecutive successful serve");

  Plate steak_plate;
  steak_plate.AddIngredient(
      Ingredient(IngredientType::kBeef, IngredientState::kCooked));
  const auto wrong = manager.TryServe(steak_plate, bus);
  ExpectTrue(wrong.result == restaurant::ServeResult::kWrongOrder &&
                 manager.GetCurrentCombo() == 0 && manager.GetMaxCombo() == 3,
             "Wrong order should break the current combo but preserve the best");

  ExpectTrue(manager.SpawnOrder(RecipeId::kGardenSalad, bus),
             "Combo test should spawn a fresh salad order after a break");
  const auto restarted = manager.TryServe(make_salad(), bus);
  ExpectTrue(restarted.result == restaurant::ServeResult::kSuccess &&
                 manager.GetCurrentCombo() == 1,
             "A successful serve after a break should restart the combo at one");

  ExpectTrue(manager.SpawnOrder(RecipeId::kGardenSalad, bus),
             "Combo test should spawn an order that can expire");
  manager.Update(70.0f, bus);
  ExpectTrue(manager.GetExpiredCount() >= 1 && manager.GetCurrentCombo() == 0,
             "An expired order should reset the active combo");

  OrderManager burnt_manager(book, {RecipeId::kGardenSalad}, 4, 30.0f);
  ExpectTrue(burnt_manager.SpawnOrder(RecipeId::kGardenSalad, bus),
             "Burnt combo test should spawn a salad order");
  burnt_manager.TryServe(make_salad(), bus);
  ExpectTrue(burnt_manager.GetCurrentCombo() == 1,
             "Burnt combo test should establish a streak");
  Plate burnt_plate;
  burnt_plate.AddIngredient(
      Ingredient(IngredientType::kBeef, IngredientState::kBurnt));
  const auto burnt = burnt_manager.TryServe(burnt_plate, bus);
  ExpectTrue(burnt.result == restaurant::ServeResult::kBurntOrInvalid &&
                 burnt_manager.GetCurrentCombo() == 0,
             "Serving burnt or invalid food should break the combo");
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

void TestTwoLevelConfigsAndInvalidLevelException() {
  using restaurant::LevelId;
  using restaurant::LoadLevel;
  using restaurant::RecipeId;

  const auto street = LoadLevel(LevelId::kStreetKitchen);
  const auto twin = LoadLevel(LevelId::kTwinIsland);

  ExpectTrue(street.target_score != twin.target_score,
             "Two maps should have distinct target scores");
  ExpectTrue(street.order_pool.size() == 3 && twin.order_pool.size() == 4,
             "Street Kitchen should serve 3 recipes and Twin Island should serve 4");

  bool twin_has_burger = false;
  for (const auto id : twin.order_pool) {
    if (id == RecipeId::kClassicBurger) {
      twin_has_burger = true;
      break;
    }
  }
  ExpectTrue(twin_has_burger, "Twin Island order pool must include Classic Burger");

  bool threw_on_invalid = false;
  try {
    (void)LoadLevel(static_cast<LevelId>(999));
  } catch (const std::invalid_argument&) {
    threw_on_invalid = true;
  }
  ExpectTrue(threw_on_invalid, "Invalid LevelId must throw std::invalid_argument");
}

void TestGameWorldPauseResumeResetAndFinish() {
  using restaurant::EventType;
  using restaurant::GameEvent;
  using restaurant::GameState;
  using restaurant::GameWorld;
  using restaurant::LevelId;
  using restaurant::Station;
  using restaurant::StationType;

  GameWorld world(LevelId::kStreetKitchen);
  std::vector<GameEvent> events;
  world.GetEvents().Subscribe([&events](const GameEvent& e) { events.push_back(e); });

  // 1. 推进 1 秒，自动生成初始订单并扣除关卡时间
  const float initial_time = world.GetRemainingTime();
  world.Tick(1.0f);
  ExpectTrue(world.GetRemainingTime() < initial_time,
             "Level remaining time should decrease during active play");
  ExpectTrue(world.GetOrderManager() != nullptr &&
                 !world.GetOrderManager()->GetActiveOrders().empty(),
             "OrderManager should spawn initial order on Tick");

  // 2. 暂停时：关卡倒计时、订单倒计时均完全冻结，玩家移动也被拦截
  world.Pause();
  ExpectTrue(world.GetState() == GameState::kPaused, "World should enter kPaused");
  const float paused_level_time = world.GetRemainingTime();
  const float paused_order_time =
      world.GetOrderManager()->GetActiveOrders().front().remaining_time;
  const auto paused_pos = world.GetPlayer().GetPosition();

  world.Update({1.0f, 0.0f}, 5.0f);
  world.Tick(5.0f);
  ExpectTrue(world.GetRemainingTime() == paused_level_time,
             "Level countdown must freeze while paused");
  ExpectTrue(world.GetOrderManager()->GetActiveOrders().front().remaining_time ==
                 paused_order_time,
             "Order countdown must freeze while paused");
  ExpectTrue(world.GetPlayer().GetPosition().x == paused_pos.x &&
                 world.GetPlayer().GetPosition().y == paused_pos.y,
             "Player position must not move while paused");

  // 3. 继续后恢复计时
  world.Resume();
  ExpectTrue(world.GetState() == GameState::kPlaying, "World should resume kPlaying");
  world.Tick(2.0f);
  ExpectTrue(world.GetRemainingTime() < paused_level_time,
             "Level countdown should resume after Resume()");
  ExpectTrue(world.GetOrderManager()->GetActiveOrders().front().remaining_time <
                 paused_order_time,
             "Order countdown should resume after Resume()");

  // 4. Reset() 彻底恢复初始状态
  world.Reset();
  ExpectTrue(world.GetState() == GameState::kPlaying, "Reset should set state to kPlaying");
  ExpectTrue(world.GetRemainingTime() == world.GetTimeLimit(),
             "Reset should restore full level time");
  ExpectTrue(world.GetScore() == 0 && world.GetOrderManager()->GetActiveOrders().empty(),
             "Reset should clear score and active orders");

  // 5. 计时归零触发 kLevelFinished 与结算快照
  world.Tick(world.GetTimeLimit() + 1.0f);
  ExpectTrue(world.GetState() == GameState::kFinished,
             "World should enter kFinished when time runs out");
  const auto result = world.GetResult();
  ExpectTrue(result.finished && !result.cleared && result.remaining_seconds == 0,
             "GameResult should report finished=true and cleared=false at 0 score");
  bool saw_finish_event = false;
  for (const auto& e : events) {
    if (e.type == EventType::kLevelFinished) {
      saw_finish_event = true;
      break;
    }
  }
  ExpectTrue(saw_finish_event, "Finishing level must emit kLevelFinished event");
}

void TestFacingStationNearbyFallback() {
  using restaurant::KitchenMap;
  using restaurant::LevelId;
  using restaurant::LoadLevel;
  using restaurant::Player;
  using restaurant::StationType;

  const KitchenMap map(LoadLevel(LevelId::kStreetKitchen));

  // 站在生菜箱 (2,7) 正下方并横向向右移动（面朝右而非面朝上），仍应选中紧贴的生菜箱
  Player near_crate({2.4f, 6.65f});
  near_crate.Move({1.0f, 0.0f}, 0.02f, map.Solids());
  const auto* target = map.FacingStation(near_crate);
  ExpectTrue(target != nullptr && target->type == StationType::kIngredientCrate &&
                 target->pos.x == 2 && target->pos.y == 7,
             "Standing flush below crate while facing sideways should still target it");

  // 站在开阔地板中央时不应误选中任何工位
  Player open_floor({8.5f, 3.5f});
  ExpectTrue(map.FacingStation(open_floor) == nullptr,
             "Player in open aisle should not target any distant station");
}

void TestTwoPlayerCoopCollaboration() {
  using restaurant::GameWorld;
  using restaurant::LevelId;

  GameWorld world(LevelId::kStreetKitchen, 2);
  ExpectTrue(world.GetPlayerCount() == 2, "2P world should spawn 2 players");
  ExpectTrue(world.GetResult().player_count == 2,
             "GameResult should preserve player_count == 2");

  // 显式生成 1 张 Garden Salad 订单，确保随机出单模式下双人协作测试稳定覆盖
  ExpectTrue(world.GetOrderManager() != nullptr &&
                 world.GetOrderManager()->SpawnOrder(
                     restaurant::RecipeId::kGardenSalad, world.GetEvents()),
             "2P world should spawn an active Garden Salad order");

  auto move_to_north_station = [&](std::size_t idx, float target_x) {
    const auto p0 = world.GetPlayer(idx).GetPosition();
    world.MovePlayer(idx, {0.0f, 1.0f}, (5.5f - p0.y) / 3.0f);
    const auto p1 = world.GetPlayer(idx).GetPosition();
    const float dx = target_x - p1.x;
    if (std::abs(dx) > 0.01f) {
      world.MovePlayer(idx, {dx > 0 ? 1.0f : -1.0f, 0.0f}, std::abs(dx) / 3.0f);
    }
    world.MovePlayer(idx, {0.0f, 1.0f}, 1.0f);
  };

  // P1 取生菜，P2 同时取餐盘（两人各自独立持物）
  move_to_north_station(0, 2.5f);
  world.Interact(0);
  move_to_north_station(1, 13.5f);
  world.Interact(1);
  ExpectTrue(world.HeldName(0) == "Raw Lettuce", "P1 should hold Raw Lettuce");
  ExpectTrue(world.HeldName(1) == "Empty Plate", "P2 should hold Empty Plate");

  // P1 到切菜板 (7,7) 放生菜并切好
  move_to_north_station(0, 7.5f);
  world.Chop(2.1f, 0);
  ExpectTrue(world.HeldName(0) == "empty", "P1 auto-placed lettuce onto board");

  // P2 带着盘子到切菜板直接盛走 P1 切好的生菜
  move_to_north_station(1, 7.5f);
  world.Interact(1);
  ExpectTrue(world.HeldName(1) == "Plate(Chopped Lettuce)",
             "P2 should plate P1's chopped lettuce");

  // P1 取番茄并切好，P2 再盛走合成 Garden Salad
  move_to_north_station(0, 3.5f);
  world.Interact(0);
  move_to_north_station(0, 7.5f);
  world.Chop(2.1f, 0);
  world.Interact(1);
  ExpectTrue(world.HeldName(1) == "Garden Salad",
             "P1 + P2 collaboration should complete a Garden Salad");

  // P2 走到东墙出餐口 (14,5) 交付得分
  const auto p2 = world.GetPlayer(1).GetPosition();
  world.MovePlayer(1, {0.0f, -1.0f}, (p2.y - 5.5f) / 3.0f);
  const auto p2_mid = world.GetPlayer(1).GetPosition();
  world.MovePlayer(1, {1.0f, 0.0f}, (13.7f - p2_mid.x) / 3.0f);
  world.Interact(1);
  ExpectTrue(world.GetScore() >= 100,
             "2P co-op delivery should award Garden Salad score");

  // 暂停冻结双人移动，Reset 彻底恢复两人状态
  world.Pause();
  const auto p1_paused = world.GetPlayer(0).GetPosition();
  const auto p2_paused = world.GetPlayer(1).GetPosition();
  world.MovePlayer(0, {1.0f, 0.0f}, 1.0f);
  world.MovePlayer(1, {-1.0f, 0.0f}, 1.0f);
  ExpectTrue(world.GetPlayer(0).GetPosition().x == p1_paused.x &&
                 world.GetPlayer(1).GetPosition().x == p2_paused.x,
             "Pause must freeze both P1 and P2");

  world.Reset();
  ExpectTrue(world.GetPlayerCount() == 2 && world.GetScore() == 0 &&
                 world.HeldName(0) == "empty" && world.HeldName(1) == "empty",
             "Reset must restore clean 2P initial state");
}

// 油炸锅：土豆切条 -> 炸熟 -> 装盘匹配薯条菜谱；炸过头会烧焦。
void TestFryerCookingAndFriesRecipe() {
  using restaurant::EventType;
  using restaurant::Fryer;
  using restaurant::GameEvent;
  using restaurant::GameEventBus;
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::Item;
  using restaurant::Plate;
  using restaurant::RecipeBook;
  using restaurant::RecipeId;
  using restaurant::Stove;

  GameEventBus bus;
  std::vector<GameEvent> events;
  bus.Subscribe([&events](const GameEvent& e) { events.push_back(e); });

  Fryer fryer({0, 1}, 3.0f, 4.0f);
  Stove stove({1, 1});

  // 生土豆不能直接下锅，也不能走灶台路径
  std::unique_ptr<Item> hand =
      std::make_unique<Ingredient>(IngredientType::kPotato, IngredientState::kRaw);
  ExpectTrue(!static_cast<const Ingredient*>(hand.get())->CanCook(),
             "Potato must not be cookable on the stove");
  ExpectTrue(!stove.Interact(hand, bus), "Stove should reject raw potato");
  ExpectTrue(!fryer.Interact(hand, bus), "Raw potato cannot be fried");
  ExpectTrue(hand != nullptr, "Rejected raw potato should remain in hand");

  // 切好的土豆可以下锅
  static_cast<Ingredient*>(hand.get())->Chop();
  ExpectTrue(!static_cast<const Ingredient*>(hand.get())->CanCook(),
             "Chopped potato still must not be cookable on the stove");
  ExpectTrue(fryer.Interact(hand, bus), "Chopped potato should be placed in fryer");
  ExpectTrue(hand == nullptr && fryer.IsOccupied(), "Fryer should hold the potato");

  // 炸满 3 秒：变熟、进入烧焦倒计时，但还不该发烧焦事件
  fryer.Update(3.0f, bus);
  const auto* fried = static_cast<const Ingredient*>(fryer.GetItem());
  ExpectTrue(fried != nullptr && fried->GetState() == IngredientState::kCooked,
             "Potato should be cooked at exactly fry_duration");
  ExpectTrue(fryer.IsBurningWarning(), "Cooked fries should trigger burn warning");
  const auto burn_events_before = std::count_if(
      events.begin(), events.end(),
      [](const GameEvent& e) { return e.type == EventType::kItemBurnt; });
  ExpectTrue(burn_events_before == 0,
             "Reaching cooked state must not emit burn event yet");

  // 装盘并匹配薯条菜谱
  Plate plate;
  ExpectTrue(plate.AddIngredient(*fried), "Cooked fries should be plateable");
  RecipeBook book;
  const auto matched = book.Match(plate);
  ExpectTrue(matched.has_value() && *matched == RecipeId::kFrenchFries,
             "Plate with cooked potato should match French Fries");

  // 再放满宽限期：刚好烧焦并只发一次事件
  fryer.Update(4.0f, bus);
  const auto* burnt = static_cast<const Ingredient*>(fryer.GetItem());
  ExpectTrue(burnt != nullptr && burnt->IsBurnt(),
             "Fries left in fryer for the full grace period should burn");
  const auto burn_count = std::count_if(
      events.begin(), events.end(),
      [](const GameEvent& e) { return e.type == EventType::kItemBurnt; });
  ExpectTrue(burn_count == 1, "Burning should emit exactly one kItemBurnt event");

  // 已经烧焦后再 Update 不应重复发事件
  fryer.Update(2.0f, bus);
  const auto burn_count_after = std::count_if(
      events.begin(), events.end(),
      [](const GameEvent& e) { return e.type == EventType::kItemBurnt; });
  ExpectTrue(burn_count_after == burn_count,
             "Repeated updates on burnt food must not emit more events");
}

void TestRandomOrderSpawningAndUnifiedDuration() {
  using restaurant::GameEventBus;
  using restaurant::OrderManager;
  using restaurant::RecipeBook;
  using restaurant::RecipeId;

  RecipeBook book;
  for (const auto id : {RecipeId::kGardenSalad, RecipeId::kPanSearedSteak,
                        RecipeId::kClassicBurger, RecipeId::kFrenchFries}) {
    const auto* recipe = book.FindById(id);
    ExpectTrue(recipe != nullptr && recipe->order_duration == 65.0f,
               "All recipes should have a unified 65s order duration");
  }

  const std::vector<RecipeId> pool = {
      RecipeId::kGardenSalad, RecipeId::kPanSearedSteak,
      RecipeId::kClassicBurger, RecipeId::kFrenchFries};
  auto collect_sequence = [&](std::uint32_t seed) {
    OrderManager manager(book, pool, 4, 1.0f, seed);
    GameEventBus bus;
    std::vector<RecipeId> seq;
    for (int i = 0; i < 12; ++i) {
      manager.Reset();
      OrderManager step_mgr(book, pool, 4, 1.0f, seed + static_cast<std::uint32_t>(i));
      step_mgr.Update(1.0f, bus);
      ExpectTrue(!step_mgr.GetActiveOrders().empty(),
                 "Random OrderManager should spawn an initial order");
      seq.push_back(step_mgr.GetActiveOrders().front().recipe_id);
    }
    return seq;
  };

  const auto seq_a = collect_sequence(101);
  const auto seq_b = collect_sequence(99991);
  ExpectTrue(seq_a != seq_b,
             "Different random seeds should produce different order sequences");
}

void TestTakeoutOrdersAndPackingStation() {
  using restaurant::GameEventBus;
  using restaurant::Ingredient;
  using restaurant::IngredientState;
  using restaurant::IngredientType;
  using restaurant::Item;
  using restaurant::OrderManager;
  using restaurant::PackingStation;
  using restaurant::Plate;
  using restaurant::RecipeBook;
  using restaurant::RecipeId;
  using restaurant::ServeResult;
  using restaurant::ServingWindow;
  using restaurant::TrashBin;

  GameEventBus bus;
  RecipeBook book;
  PackingStation pack_station({14, 4});

  // 1. 空手、生食材、空盘、烧焦盘均不允许打包
  std::unique_ptr<Item> held;
  ExpectTrue(!pack_station.Interact(held, bus),
             "Empty-handed interact on empty packing station should fail");

  held = std::make_unique<Ingredient>(IngredientType::kLettuce,
                                      IngredientState::kChopped);
  ExpectTrue(!pack_station.Interact(held, bus),
             "Packing station should reject unplated ingredients");

  held = std::make_unique<Plate>();
  ExpectTrue(!pack_station.Interact(held, bus),
             "Packing station should reject an empty plate");

  auto burnt_plate = std::make_unique<Plate>();
  burnt_plate->AddIngredient(
      Ingredient(IngredientType::kBeef, IngredientState::kBurnt));
  held = std::move(burnt_plate);
  ExpectTrue(!pack_station.Interact(held, bus),
             "Packing station should reject burnt dishes");

  // 2. 放入成品田园沙拉 -> 长按 Action 打包 1.5s -> 变为 IsPacked()
  auto make_salad_item = []() -> std::unique_ptr<Item> {
    auto plate = std::make_unique<Plate>();
    plate->AddIngredient(
        Ingredient(IngredientType::kLettuce, IngredientState::kChopped));
    plate->AddIngredient(
        Ingredient(IngredientType::kTomato, IngredientState::kChopped));
    return plate;
  };

  held = make_salad_item();
  ExpectTrue(pack_station.Interact(held, bus) && held == nullptr,
             "Packing station should accept a valid plated dish");
  ExpectTrue(pack_station.Action(0.75f, bus), "Packing action should advance");
  ExpectTrue(pack_station.GetProgress().has_value() &&
                 *pack_station.GetProgress() > 0.4f &&
                 *pack_station.GetProgress() < 0.6f,
             "Packing progress should be around 50% halfway through");
  ExpectTrue(pack_station.Action(0.8f, bus), "Packing action should complete");
  ExpectTrue(!pack_station.GetProgress().has_value(),
             "Packing progress should clear once packed");

  ExpectTrue(pack_station.Interact(held, bus) && held != nullptr,
             "Should pick up packed dish from packing station");
  auto* packed_plate = static_cast<Plate*>(held.get());
  ExpectTrue(packed_plate->IsPacked(), "Picked-up dish should be marked packed");
  ExpectTrue(!packed_plate->CanAdd(
                 Ingredient(IngredientType::kBun, IngredientState::kRaw)),
             "Packed takeout dish must not accept extra ingredients");

  // Clone 保留打包状态；TrashBin Clear 恢复未打包空盘
  auto cloned = packed_plate->Clone();
  ExpectTrue(static_cast<const Plate*>(cloned.get())->IsPacked(),
             "Plate::Clone should preserve packed state");
  TrashBin trash({14, 2});
  ExpectTrue(trash.Interact(cloned, bus) && cloned != nullptr,
             "TrashBin should clear packed plate contents");
  ExpectTrue(static_cast<const Plate*>(cloned.get())->IsEmpty() &&
                 !static_cast<const Plate*>(cloned.get())->IsPacked(),
             "Cleared plate should be empty and unpacked");

  // 3. 外带订单匹配与 +30 外带加分规则 + 未打包友好拦截
  OrderManager manager(book, {RecipeId::kGardenSalad}, 4, 30.0f, 42, 0.0f);
  ExpectTrue(manager.SpawnOrder(RecipeId::kGardenSalad, bus, /*is_takeout=*/true),
             "Should spawn a takeout Garden Salad order");

  int returned_plates = 0;
  ServingWindow window(
      {14, 5},
      [&](const Plate& p) { return manager.TryServe(p, bus).result; },
      [&]() { ++returned_plates; });

  // 未打包直接送外带订单 -> kNeedsPacking，0 分，且出餐口保留手里餐盘方便回去打包
  std::unique_ptr<Item> unpacked_salad = make_salad_item();
  ExpectTrue(!window.Interact(unpacked_salad, bus),
             "Serving unpacked dish for takeout order should be rejected");
  ExpectTrue(unpacked_salad != nullptr && manager.GetTotalScore() == 0 &&
                 returned_plates == 0,
             "NeedsPacking rejection should keep dish in hand and award 0 points");

  // 送入已打包的田园沙拉 -> 成功并获得基础分 + 小费 + 30 外带加分
  ExpectTrue(window.Interact(held, bus) && held == nullptr && returned_plates == 1,
             "Serving packed dish for takeout order should succeed");
  ExpectTrue(manager.GetTotalScore() >= 100 + OrderManager::kTakeoutBonus,
             "Takeout delivery should include +30 takeout bonus");

  // 4. 堂食订单却送了打包菜 -> kUnexpectedPacking，0 分
  ExpectTrue(manager.SpawnOrder(RecipeId::kGardenSalad, bus, /*is_takeout=*/false),
             "Should spawn a dine-in Garden Salad order");
  auto packed_wrong = std::make_unique<Plate>();
  packed_wrong->AddIngredient(
      Ingredient(IngredientType::kLettuce, IngredientState::kChopped));
  packed_wrong->AddIngredient(
      Ingredient(IngredientType::kTomato, IngredientState::kChopped));
  packed_wrong->MarkPacked();
  const auto unexpected = manager.TryServe(*packed_wrong, bus);
  ExpectTrue(unexpected.result == ServeResult::kUnexpectedPacking &&
                 unexpected.score_delta == 0,
             "Packed dish must not satisfy a dine-in order");
}

int main() {
  TestGameWorldDelivery();
  TestTwoLevelConfigsAndInvalidLevelException();
  TestGameWorldPauseResumeResetAndFinish();
  TestFacingStationNearbyFallback();
  TestTwoPlayerCoopCollaboration();
  TestGridPosAndSpecOperators();
  TestEventBusPubSub();
  TestIngredientStateTransitions();
  TestPlateOperationsAndPolymorphism();
  TestPhase1StationsWorkflow();
  TestStoveCookingBurningAndTrashBin();
  TestFryerCookingAndFriesRecipe();
  TestRecipeBookMatching();
  TestOrderManagerSchedulingAndPriority();
  TestRandomOrderSpawningAndUnifiedDuration();
  TestTakeoutOrdersAndPackingStation();
  TestComboScoringAndBreaks();

  if (g_failed_checks == 0) {
    std::cout << "[PASS] All core logic tests passed.\n";
    return 0;
  }
  std::cerr << "[SUMMARY] " << g_failed_checks << " check(s) failed.\n";
  return 1;
}
