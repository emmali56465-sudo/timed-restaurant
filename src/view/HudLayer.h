#ifndef TIMED_RESTAURANT_VIEW_HUD_LAYER_H_
#define TIMED_RESTAURANT_VIEW_HUD_LAYER_H_

#include <string>

#include "cocos2d.h"

class HudLayer : public cocos2d::Layer {
 public:
  CREATE_FUNC(HudLayer);
  bool init() override;

  void SetScore(int score);
  void SetHint(const std::string& hint);

 private:
  cocos2d::Label* score_label_ = nullptr;
  cocos2d::Label* hint_label_ = nullptr;
};

#endif  // TIMED_RESTAURANT_VIEW_HUD_LAYER_H_