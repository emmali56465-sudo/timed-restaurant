#pragma once

#include "cocos2d.h"

struct GameResult {
  int level_id = 1;
  int score = 0;
  int target_score = 400;
  int completed_orders = 0;
  int expired_orders = 0;
  int wrong_serves = 0;
};

class ResultScene : public cocos2d::Scene {
 public:
  static ResultScene* createScene(const GameResult& result);
  bool init() override;

 private:
  void OnReplay(cocos2d::Ref* sender);
  void OnNextLevel(cocos2d::Ref* sender);
  void OnReturnMenu(cocos2d::Ref* sender);

  GameResult result_;
};
