#pragma once

#include "cocos2d.h"

class LevelSelectScene : public cocos2d::Scene {
 public:
  static LevelSelectScene* createScene();
  bool init() override;

 private:
  void OnSelectLevelOne(cocos2d::Ref* sender);
  void OnSelectLevelTwo(cocos2d::Ref* sender);
  void OnBack(cocos2d::Ref* sender);
};
