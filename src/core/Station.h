#pragma once

#include <functional>
#include <memory>
#include <optional>

#include "core/Item.h"
#include "core/Types.h"

namespace restaurant {

// ============================================================================
// Station（所有厨房工位的抽象基类）
// 设计说明：
// - 通过继承与多态统一管理 7 类不同交互行为的工位，避免庞大 switch-case。
// - Interact 仅依赖 std::unique_ptr<Item>& 与 GameEventBus&，不耦合 Player，
//   既方便独立单元测试，也天然支持后续扩展同屏双人协作。
// ============================================================================
class Station {
 public:
  Station(StationType type, GridPos pos);
  virtual ~Station() = default;

  StationType GetType() const { return type_; }
  GridPos GetPos() const { return pos_; }

  bool IsOccupied() const { return item_ != nullptr; }
  const Item* GetItem() const { return item_.get(); }

  // 主交互键（拾取 / 放置 / 装盘 / 出餐 / 丢弃）。返回 true 表示操作生效。
  virtual bool Interact(std::unique_ptr<Item>& held_item,
                        GameEventBus& event_bus) = 0;

  // 加工动作键（如切菜板持续切配）。默认无动作并返回 false。
  virtual bool Action(float dt, GameEventBus& event_bus);

  // 每帧时间推进（如灶台自动加热与超时烧焦）。暂停时 GameWorld 不调用该函数。
  virtual void Update(float dt, GameEventBus& event_bus);

  // 返回当前工位的加工/警告进度（0.0 ~ 1.0）；空闲时返回 std::nullopt。
  virtual std::optional<float> GetProgress() const { return std::nullopt; }

  // 是否处于即将烧焦的警告状态（供视图层闪烁提示）。
  virtual bool IsBurningWarning() const { return false; }

 protected:
  // 若台面物品与手持物品中一方为餐盘、另一方为食材，则尝试装盘合并。
  // 成功合并返回 true（食材会被消耗并移入餐盘）；否则返回 false。
  bool TryCombineWithPlate(std::unique_ptr<Item>& held_item,
                           GameEventBus& event_bus);

  void EmitWarning(GameEventBus& event_bus, const std::string& message) const;

  StationType type_;
  GridPos pos_;
  std::unique_ptr<Item> item_;
};

// ============================================================================
// Counter（普通台面 / 装盘台）
// - 支持放置物品、拾取物品，以及在台面上将已加工食材装入餐盘。
// ============================================================================
class Counter : public Station {
 public:
  explicit Counter(GridPos pos);

  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;
};

// ============================================================================
// IngredientCrate（取料箱）
// - 空手交互时无限生成指定种类的生食材；箱顶也可临时放回/取走物品。
// ============================================================================
class IngredientCrate : public Station {
 public:
  IngredientCrate(GridPos pos, IngredientType ingredient_type);

  IngredientType GetIngredientType() const { return ingredient_type_; }

  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;

 private:
  IngredientType ingredient_type_;
};

// ============================================================================
// ChoppingBoard（切菜板）
// - 放置可切配的生食材后，通过 Action(dt) 推进切配进度，满 100% 变为 kChopped。
// - 不会烧焦；切好后可直接拾取，或手持餐盘直接装盘。
// ============================================================================
class ChoppingBoard : public Station {
 public:
  static constexpr float kDefaultChopDuration = 2.0f;

  explicit ChoppingBoard(GridPos pos,
                         float chop_duration = kDefaultChopDuration);

  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;
  bool Action(float dt, GameEventBus& event_bus) override;
  std::optional<float> GetProgress() const override;

 private:
  float chop_duration_;
  float chop_elapsed_ = 0.0f;
};

// ============================================================================
// TimedProcessingStation（定时加工工位公共实现）
// - 统一处理取放、装盘、加工进度、烧焦宽限和警告。
// - 灶台与油炸锅通过 ProcessingKind 参数区分食材判定、完成动作和提示文字。
// ============================================================================
class TimedProcessingStation : public Station {
 protected:
  enum class ProcessingKind {
    kCook,
    kFry,
  };

  TimedProcessingStation(StationType type, GridPos pos, ProcessingKind kind,
                         float process_duration, float burn_grace_duration);

 public:
  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;
  void Update(float dt, GameEventBus& event_bus) override;
  std::optional<float> GetProgress() const override;
  bool IsBurningWarning() const override;

 private:
  bool CanProcess(const Ingredient& ingredient) const;
  bool FinishProcess(Ingredient& ingredient) const;
  const char* EmptyWarning() const;
  const char* InvalidHeldWarning() const;
  const char* OccupiedWarning() const;
  const char* BurntMessage() const;

  ProcessingKind kind_;
  float process_duration_;
  float burn_grace_duration_;
  float process_elapsed_ = 0.0f;
  float burn_elapsed_ = 0.0f;
};

// ============================================================================
// Stove（灶台 / 加热工位）
// ============================================================================
class Stove : public TimedProcessingStation {
 public:
  static constexpr float kDefaultCookDuration = 4.0f;
  static constexpr float kDefaultBurnGraceDuration = 5.0f;

  explicit Stove(GridPos pos, float cook_duration = kDefaultCookDuration,
                 float burn_grace_duration = kDefaultBurnGraceDuration);
};

// ============================================================================
// Fryer（油炸锅 / 炸制工位）
// ============================================================================
class Fryer : public TimedProcessingStation {
 public:
  static constexpr float kDefaultFryDuration = 3.0f;
  static constexpr float kDefaultBurnGraceDuration = 4.0f;

  explicit Fryer(GridPos pos, float fry_duration = kDefaultFryDuration,
                 float burn_grace_duration = kDefaultBurnGraceDuration);
};

// ============================================================================
// PackingStation（打包工位 / 外带餐盒封箱台）
// - 用于「外带订单」扩展：放入装好菜的餐盘后，长按操作键（Action）打包为外带餐盒。
// - 打包过程不会烧焦；已打包的餐盒不可继续加料，可直接送往出餐口交付外带订单。
// ============================================================================
class PackingStation : public Station {
 public:
  static constexpr float kDefaultPackDuration = 1.5f;

  explicit PackingStation(GridPos pos,
                          float pack_duration = kDefaultPackDuration);

  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;
  bool Action(float dt, GameEventBus& event_bus) override;
  std::optional<float> GetProgress() const override;

 private:
  float pack_duration_;
  float pack_elapsed_ = 0.0f;
};

// ============================================================================
// PlateDispenser（餐盘架）
// - 提供干净的空餐盘；出餐后可通过 ReturnPlate() 回收餐盘循环使用。
// ============================================================================
class PlateDispenser : public Station {
 public:
  static constexpr int kDefaultPlateCount = 4;

  explicit PlateDispenser(GridPos pos, int initial_plates = kDefaultPlateCount);

  int GetAvailablePlates() const { return available_plates_; }
  void ReturnPlate();

  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;

 private:
  int available_plates_;
};

// ============================================================================
// ServingWindow（出餐口）
// - 通过依赖注入回调 ServeHandler 与菜谱/订单系统解耦：
//   第一阶段可注入极简测试回调，第二阶段无缝对接 RecipeBook 与 OrderManager。
// ============================================================================
class ServingWindow : public Station {
 public:
  using ServeHandler = std::function<ServeResult(const Plate&)>;
  using PlateReturnCallback = std::function<void()>;

  ServingWindow(GridPos pos, ServeHandler serve_handler,
                PlateReturnCallback on_plate_returned = nullptr);

  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;

 private:
  ServeHandler serve_handler_;
  PlateReturnCallback on_plate_returned_;
};

// ============================================================================
// TrashBin（垃圾桶）
// - 手持食材直接丢弃；手持餐盘则倒掉盘中内容（含烧焦物）并保留干净餐盘。
// ============================================================================
class TrashBin : public Station {
 public:
  explicit TrashBin(GridPos pos);

  bool Interact(std::unique_ptr<Item>& held_item,
                GameEventBus& event_bus) override;
};

}  // namespace restaurant
