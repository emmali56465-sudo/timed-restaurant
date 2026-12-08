#pragma once

#include "cocos2d.h"
#include "core/GameResult.h"

class ResultScene : public cocos2d::Scene {
 public:
  static ResultScene* createScene(const restaurant::GameResult& result);
  bool init() override;

 private:
  void OnReplay(cocos2d::Ref* sender);
  void OnNextLevel(cocos2d::Ref* sender);
  void OnReturnMenu(cocos2d::Ref* sender);

  restaurant::GameResult result_;
};
