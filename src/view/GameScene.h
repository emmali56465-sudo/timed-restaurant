#pragma once
#include "cocos2d.h"
#include "core/GameWorld.h"
#include <set>
#include "view/HudLayer.h"

class GameScene : public cocos2d::Scene {
 public:
  static GameScene* createScene(int level_id = 1);
  bool init() override;
  void update(float dt) override;

 private:
  void SetPaused(bool paused);
  void TogglePause();
  void RestartLevel();
  void ReturnToLevelSelect();
  void FinishLevel();

  restaurant::GameWorld world_;
  HudLayer* hud_ = nullptr;
  cocos2d::DrawNode* highlight_ = nullptr;
  std::set<cocos2d::EventKeyboard::KeyCode> held_;
  cocos2d::DrawNode* avatar_ = nullptr;
  cocos2d::Size tileSize_;
  int level_id_ = 1;
  bool paused_ = false;
  bool result_shown_ = false;
  float level_duration_ = 120.0f;
  float level_remaining_ = 120.0f;
};
