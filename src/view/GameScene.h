#pragma once

#include <memory>
#include <set>
#include <vector>

#include "cocos2d.h"
#include "core/GameWorld.h"
#include "view/HudLayer.h"

// 游戏主场景：以 GameWorld 为唯一规则与时序来源。
// GameScene 只负责渲染世界状态、转发输入，以及衔接选关/暂停/结算流程。
class GameScene : public cocos2d::Scene {
 public:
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
  void SetPaused(bool paused);
  void TogglePause();
  void RestartLevel();
  void ReturnToLevelSelect();
  void FinishLevel();

  std::unique_ptr<restaurant::GameWorld> world_;
  restaurant::LevelId level_ = restaurant::LevelId::kStreetKitchen;

  HudLayer* hud_ = nullptr;
  cocos2d::DrawNode* static_layer_ = nullptr;
  cocos2d::DrawNode* dynamic_layer_ = nullptr;
  cocos2d::DrawNode* highlight_ = nullptr;
  cocos2d::DrawNode* avatar_ = nullptr;
  std::vector<cocos2d::Label*> item_labels_;

  std::set<cocos2d::EventKeyboard::KeyCode> held_;
  cocos2d::Size tile_size_;
  // 厨房网格在屏幕上的位置与尺寸：格子保持正方形，整体水平居中。
  cocos2d::Vec2 grid_origin_;
  float grid_width_ = 0.0f;
  float play_height_ = 0.0f;
  float blink_ = 0.0f;
  bool finish_requested_ = false;
  bool result_shown_ = false;
};
