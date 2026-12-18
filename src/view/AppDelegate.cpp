#include "view/AppDelegate.h"

#include "view/MenuScene.h"

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
#include <imm.h>
#include <windows.h>
#pragma comment(lib, "imm32.lib")
#endif

USING_NS_CC;

namespace {
const cocos2d::Size kDesignResolutionSize(1280, 720);

void ToggleFullscreen() {
  auto* glview =
      dynamic_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
  if (glview == nullptr) {
    return;
  }

  if (glview->isFullscreen()) {
    glview->setWindowed(static_cast<int>(kDesignResolutionSize.width),
                        static_cast<int>(kDesignResolutionSize.height));
  } else {
    glview->setFullscreen();
  }
}

void InstallFullscreenShortcut() {
  static EventListenerKeyboard* listener = nullptr;
  if (listener != nullptr) {
    return;
  }

  listener = EventListenerKeyboard::create();
  listener->onKeyPressed = [](EventKeyboard::KeyCode key, Event* event) {
    bool toggle = key == EventKeyboard::KeyCode::KEY_F11;

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
    const bool enter = key == EventKeyboard::KeyCode::KEY_ENTER ||
                       key == EventKeyboard::KeyCode::KEY_KP_ENTER;
    const bool alt_down = (::GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
    toggle = toggle || (enter && alt_down);
#endif

    if (toggle) {
      ToggleFullscreen();
      if (event != nullptr) {
        event->stopPropagation();
      }
    }
  };
  Director::getInstance()
      ->getEventDispatcher()
      ->addEventListenerWithFixedPriority(listener, -1);
}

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
  InstallFullscreenShortcut();

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
  DisableImeForGameWindow();
#endif

  auto* scene = MenuScene::createScene();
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
