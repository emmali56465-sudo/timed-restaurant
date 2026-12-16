#pragma once

#include "cocos2d.h"

class LevelSelectScene : public cocos2d::Scene {
 public:
  static LevelSelectScene* createScene();
  bool init() override;

 private:
  void OnSelectLevelOne(cocos2d::Ref* sender);
  void OnSelectLevelTwo(cocos2d::Ref* sender);
  void OnTogglePlayerMode(cocos2d::Ref* sender);
  void OnBack(cocos2d::Ref* sender);
  void RefreshModeBanner();

  int player_count_ = 1;
  cocos2d::MenuItemLabel* mode_toggle_btn_ = nullptr;
  cocos2d::Label* mode_toggle_label_ = nullptr;
  cocos2d::Label* controls_preview_label_ = nullptr;
};
