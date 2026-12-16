#include "view/AppDelegate.h"

#include "view/GameScene.h"
#include "view/LevelSelectScene.h"
#include "view/MenuScene.h"

USING_NS_CC;

namespace {
const cocos2d::Size kDesignResolutionSize(1280, 720);
}  // namespace

void AppDelegate::initGLContextAttrs() {
  GLContextAttrs gl_context_attrs = {8, 8, 8, 8, 24, 8, 0};
  GLView::setGLContextAttrs(gl_context_attrs);
}

bool AppDelegate::applicationDidFinishLaunching() {
  auto* director = Director::getInstance();
  auto* glview = director->getOpenGLView();
  if (!glview) {
    glview = GLViewImpl::createWithRect(
        "Timed Restaurant",
        cocos2d::Rect(0, 0, kDesignResolutionSize.width,
                      kDesignResolutionSize.height),
        1.0f, true);
    director->setOpenGLView(glview);
  }

  director->setDisplayStats(false);
  director->setAnimationInterval(1.0f / 60.0f);
  glview->setDesignResolutionSize(kDesignResolutionSize.width,
                                  kDesignResolutionSize.height,
                                  ResolutionPolicy::SHOW_ALL);

  auto* scene = MenuScene::createScene(
      [] { return static_cast<Scene*>(LevelSelectScene::createScene()); });
  director->runWithScene(scene);
  return true;
}

void AppDelegate::applicationDidEnterBackground() {
  Director::getInstance()->stopAnimation();
}

void AppDelegate::applicationWillEnterForeground() {
  Director::getInstance()->startAnimation();
}
