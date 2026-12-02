#ifndef TIMED_RESTAURANT_VIEW_APP_DELEGATE_H_
#define TIMED_RESTAURANT_VIEW_APP_DELEGATE_H_

#include "cocos2d.h"

class AppDelegate : private cocos2d::Application {
 public:
  AppDelegate() = default;
  ~AppDelegate() override = default;

  void initGLContextAttrs() override;
  bool applicationDidFinishLaunching() override;
  void applicationDidEnterBackground() override;
  void applicationWillEnterForeground() override;
};

#endif  // TIMED_RESTAURANT_VIEW_APP_DELEGATE_H_
