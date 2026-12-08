#pragma once

#include <memory>
#include <set>
#include <vector>

#include "cocos2d.h"
#include "core/GameWorld.h"
#include "view/HudLayer.h"

// 游戏主场景（成员 B 负责）。
// 职责：把 GameWorld 的状态画出来，并把键盘输入转成世界操作。
// 所有规则判定都在 core 层，这里只做表现。
class GameScene : public cocos2d::Scene {
 public:
  // 无参版本供 MenuScene 的场景工厂直接使用（默认关卡 1）；
  // 关卡选择由 createLevelScene(level) 提供，供 LevelSelectScene 调用。
  static cocos2d::Scene* createScene();
  static cocos2d::Scene* createLevelScene(restaurant::LevelId level);

  bool initWithLevel(restaurant::LevelId level);
  bool init() override;
  void update(float dt) override;

 private:
  void BuildFloor();
  void BuildStations();
  void RefreshDynamicLayer();
  void UpdateHud();
  void TogglePause();

  std::unique_ptr<restaurant::GameWorld> world_;
  restaurant::LevelId level_ = restaurant::LevelId::kStreetKitchen;

  HudLayer* hud_ = nullptr;
  cocos2d::DrawNode* static_layer_ = nullptr;
  cocos2d::DrawNode* dynamic_layer_ = nullptr;
  cocos2d::DrawNode* highlight_ = nullptr;
  cocos2d::DrawNode* avatar_ = nullptr;
  cocos2d::Label* pause_label_ = nullptr;
  std::vector<cocos2d::Label*> item_labels_;

  std::set<cocos2d::EventKeyboard::KeyCode> held_;
  cocos2d::Size tile_size_;
  float blink_ = 0.0f;
};
