#pragma once

#include "core/LevelConfig.h"

namespace restaurant {

// 一局结束时的结算数据快照。
// 设计说明：
// - 纯数据、零依赖，core 与 view 都可直接使用；
// - 由 GameWorld::GetResult() 从 OrderManager 的统计与关卡配置汇总而来，
//   ResultScene 只需要读这个结构，不必自己翻订单管理器。
struct GameResult {
  LevelId level = LevelId::kStreetKitchen;  // 结算对应关卡
  int player_count = 1;   // 1 = 单人模式，2 = 同屏双人协作
  int score = 0;          // 最终得分
  int target_score = 0;   // 本关达标分数
  int completed = 0;      // 成功交付的订单数
  int expired = 0;        // 超时未交付的订单数
  int wrong = 0;          // 错单 / 烧焦 / 无法识别的交付次数
  int max_combo = 0;      // 本局最高连续正确交付数
  int combo_bonus = 0;    // Combo 带来的额外加分
  int remaining_seconds = 0;  // 关卡结束时剩余秒数
  bool cleared = false;   // 是否达到目标分
  bool finished = false;  // 关卡是否已结束（倒计时归零）
};

}  // namespace restaurant
