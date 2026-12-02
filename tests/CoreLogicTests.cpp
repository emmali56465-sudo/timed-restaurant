#include <iostream>
#include <string>
#include <vector>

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

}  // namespace

int main() {
  TestGridPosAndSpecOperators();
  TestEventBusPubSub();

  if (g_failed_checks == 0) {
    std::cout << "[PASS] All core logic tests passed.\n";
    return 0;
  }
  std::cerr << "[SUMMARY] " << g_failed_checks << " check(s) failed.\n";
  return 1;
}
