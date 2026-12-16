#include "core/LevelConfig.h"

#include <cassert>
#include <cmath>
#include <stdexcept>

namespace restaurant {
namespace {

using S = StationType;

void AddPerimeter(std::vector<MapTile>& tiles) {
  for (int x = 0; x < KitchenMap::kColumns; ++x) {
    tiles.push_back({{x, 0}, S::kWall});
    tiles.push_back({{x, KitchenMap::kRows - 1}, S::kWall});
  }
  for (int y = 1; y < KitchenMap::kRows - 1; ++y) {
    tiles.push_back({{0, y}, S::kWall});
    tiles.push_back({{KitchenMap::kColumns - 1, y}, S::kWall});
  }
}

bool HasTileAt(const std::vector<MapTile>& tiles, GridPos pos) {
  for (const auto& tile : tiles) {
    if (tile.pos == pos) return true;
  }
  return false;
}

bool HasStation(const std::vector<MapTile>& tiles, StationType type) {
  for (const auto& tile : tiles) {
    if (tile.type == type) return true;
  }
  return false;
}

// 关卡配置自检：把「地图写错」这类问题在调试期直接暴露出来。
// 覆盖课程要求里的三条硬指标：4 种取料箱、7 类工位、出生点可站立。
void Validate(const LevelConfig& config) {
  assert(config.time_limit > 0.0f);
  assert(config.target_score > 0);
  assert(!config.order_pool.empty());

  const GridPos spawn_tile{static_cast<int>(std::floor(config.spawn.x)),
                           static_cast<int>(std::floor(config.spawn.y))};
  assert(!HasTileAt(config.tiles, spawn_tile));
  const GridPos spawn_p2_tile{static_cast<int>(std::floor(config.spawn_p2.x)),
                              static_cast<int>(std::floor(config.spawn_p2.y))};
  assert(!HasTileAt(config.tiles, spawn_p2_tile));

  bool seen[5] = {false, false, false, false, false};
  int crate_count = 0;
  for (const auto& tile : config.tiles) {
    if (tile.type != S::kIngredientCrate) continue;
    ++crate_count;
    switch (tile.ingredient) {
      case IngredientType::kLettuce: seen[0] = true; break;
      case IngredientType::kTomato: seen[1] = true; break;
      case IngredientType::kBeef: seen[2] = true; break;
      case IngredientType::kBun: seen[3] = true; break;
      case IngredientType::kPotato: seen[4] = true; break;
    }
  }
  assert(crate_count == 5);
  assert(seen[0] && seen[1] && seen[2] && seen[3] && seen[4]);

  assert(HasStation(config.tiles, S::kChoppingBoard));
  assert(HasStation(config.tiles, S::kStove));
  assert(HasStation(config.tiles, S::kFryer));
  assert(HasStation(config.tiles, S::kPackingStation));
  assert(HasStation(config.tiles, S::kCounter));
  assert(HasStation(config.tiles, S::kPlateDispenser));
  assert(HasStation(config.tiles, S::kServingWindow));
  assert(HasStation(config.tiles, S::kTrashBin));
}

}  // namespace

LevelConfig LoadLevel(LevelId level) {
  LevelConfig config;
  config.id = level;

  switch (level) {
    case LevelId::kStreetKitchen:
      // 关卡 1 · 街角小馆：取料 → 切配 → 加热 → 装盘 → 出餐沿北墙一字排开，
      // 再沿东墙向下折返（U 型环绕），玩家动线最短。
      config.name = "Street Kitchen";
      config.spawn = {6.5f, 3.5f};
      config.spawn_p2 = {9.5f, 3.5f};
      config.time_limit = 120.0f;
      config.target_score = 400;
      config.order_interval = 22.0f;
      config.order_pool = {RecipeId::kGardenSalad, RecipeId::kPanSearedSteak,
                            RecipeId::kFrenchFries};
      config.tiles = {
          {{2, 7}, S::kIngredientCrate, IngredientType::kLettuce},
          {{3, 7}, S::kIngredientCrate, IngredientType::kTomato},
          {{4, 7}, S::kIngredientCrate, IngredientType::kBeef},
          {{5, 7}, S::kIngredientCrate, IngredientType::kBun},
          // 土豆箱与油炸锅插入北排空位，玩家从 y=6 一侧操作。
          {{6, 7}, S::kIngredientCrate, IngredientType::kPotato},
          {{7, 7}, S::kChoppingBoard},
          {{8, 7}, S::kFryer},
          {{9, 7}, S::kStove},
          {{11, 7}, S::kCounter},
          {{13, 7}, S::kPlateDispenser},
          {{14, 5}, S::kServingWindow},
          // 外带打包工位紧邻出餐口南侧，方便外带订单装盒后直接交付。
          {{14, 4}, S::kPackingStation},
          {{14, 2}, S::kTrashBin},
      };
      break;

    case LevelId::kTwinIsland:
      // 关卡 2 · 双岛快餐店：左右各一座 2x2 岛台，中间是通道；
      // 左岛备料与加热，右岛取料与装盘，出餐口在东墙，需要跨区跑动。
      config.name = "Twin Island";
      config.spawn = {6.5f, 2.5f};
      config.spawn_p2 = {9.5f, 2.5f};
      config.time_limit = 150.0f;
      config.target_score = 650;
      config.order_interval = 18.0f;
      config.order_pool = {RecipeId::kGardenSalad, RecipeId::kPanSearedSteak,
                           RecipeId::kClassicBurger, RecipeId::kFrenchFries};
      config.tiles = {
          // 左岛南侧新增土豆箱与油炸锅，玩家从 y=3 一侧操作。
          {{4, 4}, S::kIngredientCrate, IngredientType::kPotato},
          {{5, 4}, S::kFryer},
          {{4, 5}, S::kIngredientCrate, IngredientType::kLettuce},
          {{5, 5}, S::kIngredientCrate, IngredientType::kTomato},
          {{4, 6}, S::kChoppingBoard},
          {{5, 6}, S::kStove},
          {{10, 5}, S::kIngredientCrate, IngredientType::kBeef},
          {{11, 5}, S::kIngredientCrate, IngredientType::kBun},
          {{10, 6}, S::kCounter},
          {{11, 6}, S::kPlateDispenser},
          // 右岛南侧放置外带打包工位，与左岛土豆/油炸锅对称排布。
          {{11, 4}, S::kPackingStation},
          {{14, 5}, S::kServingWindow},
          {{14, 2}, S::kTrashBin},
      };
      break;

    default:
      throw std::invalid_argument("Unknown kitchen level");
  }

  AddPerimeter(config.tiles);
  Validate(config);
  return config;
}

const char* ToString(LevelId level) {
  switch (level) {
    case LevelId::kStreetKitchen:
      return "Street Kitchen";
    case LevelId::kTwinIsland:
      return "Twin Island";
  }
  return "Unknown";
}

}  // namespace restaurant
