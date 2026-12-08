#ifndef TIMED_RESTAURANT_CORE_RECIPE_H_
#define TIMED_RESTAURANT_CORE_RECIPE_H_

#include <optional>
#include <string>
#include <vector>

#include "core/Item.h"
#include "core/Types.h"

namespace restaurant {

// ============================================================================
// Recipe（菜谱数据定义）
// 设计说明：
// - 数据驱动设计：新增一道菜只需调用 RecipeBook::RegisterRecipe() 注册一条数据，
//   无需修改工位或订单匹配逻辑（符合开闭原则 OCP）。
// - prep_summary 供 HudLayer 在订单卡片中直接展示所需食材与加工方式。
// ============================================================================
struct Recipe {
  RecipeId id = RecipeId::kGardenSalad;
  std::string name;
  std::vector<IngredientSpec> required_ingredients;
  std::string prep_summary;
  int base_score = 100;
  float order_duration = 45.0f;
};

// ============================================================================
// RecipeBook（菜谱注册表与餐盘匹配器）
// 默认注册 3 道递进菜品：
// 1. 田园沙拉（Garden Salad）     ：合并 2 种食材（切好生菜 + 切好番茄）
// 2. 香煎牛排（Pan-Seared Steak） ：依次经过切配 + 加热两类工位（煎熟牛肉）
// 3. 经典汉堡（Classic Burger）   ：多食材合并 + 多工位加工（面包 + 熟牛肉 + 切生菜）
// ============================================================================
class RecipeBook {
 public:
  RecipeBook();

  // 注册新菜谱（若同 RecipeId 已存在则覆盖更新）。
  void RegisterRecipe(Recipe recipe);

  // 根据餐盘内容判定菜品：
  // - 空盘、含烧焦食材、或食材多重集合不匹配任何菜谱时返回 std::nullopt。
  // - 忽略食材放入餐盘的先后顺序。
  std::optional<RecipeId> Match(const Plate& plate) const;

  const Recipe* FindById(RecipeId id) const;
  const std::vector<Recipe>& GetAllRecipes() const { return recipes_; }

 private:
  static bool MatchesSpecs(std::vector<IngredientSpec> lhs,
                           std::vector<IngredientSpec> rhs);

  std::vector<Recipe> recipes_;
};

}  // namespace restaurant

#endif  // TIMED_RESTAURANT_CORE_RECIPE_H_
