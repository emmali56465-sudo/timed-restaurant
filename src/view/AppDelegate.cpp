#include "view/AppDelegate.h"

#include "view/GameScene.h"
#include "view/LevelSelectScene.h"
#include "view/MenuScene.h"

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
#include <imm.h>
#include <windows.h>
#pragma comment(lib, "imm32.lib")
#endif

USING_NS_CC;

namespace {
const cocos2d::Size kDesignResolutionSize(1280, 720);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
// 关闭游戏窗口的输入法关联。
// 否则中文输入法处于激活状态时，WASD / E / K 会被当成拼音输入并被输入法吞掉，
// 表现为「方向键能走、WASD 和切菜键没反应」。与 macOS 的 MacImeFix 对应。
void DisableImeForGameWindow() {
  if (HWND hwnd = ::FindWindowW(nullptr, L"Timed Restaurant")) {
    ::ImmAssociateContext(hwnd, nullptr);
  }
}
#endif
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

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
  DisableImeForGameWindow();
#endif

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
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
  // 切回窗口时系统可能重新关联输入法，这里再关一次。
  DisableImeForGameWindow();
#endif
}
