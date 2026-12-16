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
  static cocos2d::Scene* createLevelScene(restaurant::LevelId level,
                                          int player_count = 1);

  bool initWithLevel(restaurant::LevelId level, int player_count = 1);
  bool init() override;
  void update(float dt) override;

 private:
  struct PlayerVisual {
    cocos2d::DrawNode* highlight = nullptr;
    cocos2d::Sprite* avatar = nullptr;
    cocos2d::Label* badge = nullptr;
    cocos2d::Sprite* held = nullptr;
    cocos2d::Sprite* held_content = nullptr;
    std::string held_path;
    std::string held_content_path;
  };

  void BuildFloor();
  void BuildStations();
  void BuildPlayers();
  void RefreshDynamicLayer();
  void UpdateHud();
  void SetPaused(bool paused);
  void TogglePause();
  void RestartLevel();
  void ReturnToLevelSelect();
  void FinishLevel();

  // ---- B-2 交互动效与状态反馈 ----
  void HandleWorldEvent(const restaurant::GameEvent& event);
  void SpawnFloatingText(const std::string& text, const cocos2d::Vec2& pos,
                         const cocos2d::Color4B& color, int font_size);
  void SpawnWarningPulse(restaurant::GridPos pos);
  cocos2d::Vec2 StationCenter(restaurant::GridPos pos) const;

  std::unique_ptr<restaurant::GameWorld> world_;
  restaurant::LevelId level_ = restaurant::LevelId::kStreetKitchen;
  int player_count_ = 1;

  HudLayer* hud_ = nullptr;
  cocos2d::DrawNode* static_layer_ = nullptr;
  cocos2d::DrawNode* dynamic_layer_ = nullptr;
  std::vector<PlayerVisual> player_visuals_;
  std::vector<cocos2d::Sprite*> station_sprites_;
  std::vector<cocos2d::Sprite*> item_sprites_;
  std::vector<cocos2d::Sprite*> item_overlay_sprites_;
  std::vector<std::string> item_paths_;
  std::vector<std::string> item_overlay_paths_;
  std::vector<bool> prev_chopping_;
  std::vector<bool> prev_packing_;
  float item_base_scale_ = 1.0f;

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
