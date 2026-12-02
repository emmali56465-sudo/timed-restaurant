#pragma once
#include "cocos2d.h"
#include "core/Player.h"
#include <set>

class KitchenScene : public cocos2d::Scene {
 public:
  CREATE_FUNC(KitchenScene);
  bool init() override;
  void update(float dt) override;

 private:
  restaurant::Player player_{{4.5f, 4.5f}};
  std::vector<restaurant::Aabb> solids_;
  std::set<cocos2d::EventKeyboard::KeyCode> held_;
  cocos2d::DrawNode* avatar_ = nullptr;
  cocos2d::Size tileSize_;
};
