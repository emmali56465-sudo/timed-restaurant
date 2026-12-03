#ifndef TIMED_RESTAURANT_VIEW_MENU_SCENE_H_
#define TIMED_RESTAURANT_VIEW_MENU_SCENE_H_

#include <functional>
#include "cocos2d.h"

class MenuScene : public cocos2d::Scene {
 public:
  
  using SceneFactory=std::function<cocos2d::Scene*()>;

  static MenuScene* createScene(SceneFactory start_game_factory = {});
  bool init() override;

 private:
  void OnStartGame(cocos2d::Ref* sender);
  void OnExitGame(cocos2d::Ref* sender);

  SceneFactory start_game_factory_;
};

#endif  // TIMED_RESTAURANT_VIEW_MENU_SCENE_H_
