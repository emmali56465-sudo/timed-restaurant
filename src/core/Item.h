#ifndef TIMED_RESTAURANT_CORE_ITEM_H_
#define TIMED_RESTAURANT_CORE_ITEM_H_

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "core/Types.h"

namespace restaurant {

// ============================================================================
// Item（所有可拾取/放置物品的抽象基类）
// 设计说明：
// - Player 和 Station 均通过 std::unique_ptr<Item> 持有物品，确保唯一所有权。
// - 利用继承与多态统一管理 Ingredient（食材）和 Plate（餐盘）。
// ============================================================================
class Item {
 public:
  virtual ~Item() = default;

  // 返回物品大类（食材 / 餐盘），便于工位交互时判断类型。
  virtual ItemCategory GetCategory() const = 0;

  // 返回用于界面显示或调试日志的名称，例如 "Chopped Lettuce" 或 "Plate(2)"。
  virtual std::string GetDisplayName() const = 0;

  // 多态深拷贝接口（原型模式），用于按需复制物品。
  virtual std::unique_ptr<Item> Clone() const = 0;
};

// ============================================================================
// Ingredient（食材类）
// 状态流转：
// - 生菜 / 番茄：kRaw --(Chop)--> kChopped
// - 牛肉：      kRaw --(Chop)--> kChopped --(Cook)--> kCooked --(Burn)--> kBurnt
// - 面包：      kRaw（无需切配或加热，可直接装盘）
// ============================================================================
class Ingredient : public Item {
 public:
  explicit Ingredient(IngredientType type,
                      IngredientState state = IngredientState::kRaw);

  ItemCategory GetCategory() const override;
  std::string GetDisplayName() const override;
  std::unique_ptr<Item> Clone() const override;

  IngredientType GetType() const { return type_; }
  IngredientState GetState() const { return state_; }
  IngredientSpec GetSpec() const { return {type_, state_}; }

  // 是否可以放到切菜板上切配（生菜、番茄、牛肉、土豆在 kRaw 状态下可切）。
  bool CanChop() const;
  // 执行切配：若 CanChop() 为 true，将状态转为 kChopped 并返回 true。
  bool Chop();

  // 是否可以放到灶台上加热（牛肉在 kChopped 状态下可煎）。
  bool CanCook() const;
  // 加热完成：若 CanCook() 为 true，将状态转为 kCooked 并返回 true。
  bool MarkCooked();

  // 是否可以放进油炸锅（土豆切条后可炸）。
  bool CanFry() const;
  // 炸制完成：若 CanFry() 为 true，将状态转为 kCooked 并返回 true。
  bool MarkFried();

  // 超时烧焦：若当前为 kCooked（或正在加热的食材），转为 kBurnt 并返回 true。
  bool MarkBurnt();

  bool IsBurnt() const { return state_ == IngredientState::kBurnt; }

  // 是否允许装入餐盘（已切好的生菜/番茄、煎熟的牛肉、生面包，或烧焦物均可装盘）。
  bool IsPlateable() const;

 private:
  IngredientType type_;
  IngredientState state_;
};

// ============================================================================
// Plate（餐盘类，通过组合持有多个已加工食材）
// 设计说明：
// - 餐盘可容纳多种食材用于组合成菜品（如田园沙拉、经典汉堡）。
// - 丢入垃圾桶时调用 Clear() 清空盘中内容并保留干净餐盘。
// ============================================================================
class Plate : public Item {
 public:
  static constexpr std::size_t kMaxIngredients = 4;

  Plate() = default;

  ItemCategory GetCategory() const override;
  std::string GetDisplayName() const override;
  std::unique_ptr<Item> Clone() const override;

  // 判断当前餐盘是否还能加入该食材（检查容量上限与 IsPlateable()）。
  bool CanAdd(const Ingredient& ingredient) const;

  // 将食材加入餐盘；若不满足 CanAdd() 则返回 false。
  bool AddIngredient(const Ingredient& ingredient);

  const std::vector<Ingredient>& GetIngredients() const { return ingredients_; }

  // 提取所有食材的 (type, state) 规格列表，供 RecipeBook 匹配菜谱使用。
  std::vector<IngredientSpec> GetSpecs() const;

  bool IsEmpty() const { return ingredients_.empty(); }

  // 判断餐盘中是否包含任意烧焦食材。
  bool HasBurnt() const;

  // 外带打包状态：非空且未烧焦的成品餐盘可在 PackingStation 打包为外带餐盒。
  bool IsPacked() const { return packed_; }
  bool CanPack() const;
  bool MarkPacked();

  // 清空盘中所有食材（保留空餐盘并清除打包状态）。
  void Clear();

 private:
  std::vector<Ingredient> ingredients_;
  bool packed_ = false;
};

}  // namespace restaurant

#endif  // TIMED_RESTAURANT_CORE_ITEM_H_
