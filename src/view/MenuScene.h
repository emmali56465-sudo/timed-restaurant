#ifndef TIMED_RESTAURANT_VIEW_MENU_SCENE_H_
#define TIMED_RESTAURANT_VIEW_MENU_SCENE_H_

#include "cocos2d.h"

class MenuScene : public cocos2d::Scene {
 public:
  static cocos2d::Scene* createScene();
  bool init() override;

  CREATE_FUNC(MenuScene);
};

#endif  // TIMED_RESTAURANT_VIEW_MENU_SCENE_H_
