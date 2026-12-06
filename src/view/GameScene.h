#pragma once
#include "cocos2d.h"
#include "core/GameWorld.h"
#include <set>
#include "view/HudLayer.h"

class GameScene : public cocos2d::Scene {
 public:
  CREATE_FUNC(GameScene);
  static cocos2d::Scene* createScene() { return create(); }
  bool init() override;
  void update(float dt) override;

 private:
  restaurant::GameWorld world_;
  HudLayer* hud_ = nullptr;
  cocos2d::DrawNode* highlight_ = nullptr;
  std::set<cocos2d::EventKeyboard::KeyCode> held_;
  cocos2d::DrawNode* avatar_ = nullptr;
  cocos2d::Size tileSize_;
};
