#pragma once

#include "cocos2d.h"

class MenuScene : public cocos2d::Scene {
 public:
  static MenuScene* createScene();
  bool init() override;

 private:
  void OnStartGame(cocos2d::Ref* sender);
  void OnExitGame(cocos2d::Ref* sender);
};
