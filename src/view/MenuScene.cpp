#include "view/MenuScene.h"
#include "view/KitchenScene.h"

USING_NS_CC;

Scene* MenuScene::createScene() { return MenuScene::create(); }

bool MenuScene::init() {
  if (!Scene::init()) {
    return false;
  }

  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();

  auto* bg = LayerColor::create(Color4B(34, 40, 49, 255));
  this->addChild(bg, 0);

  auto* title = Label::createWithSystemFont("Timed Restaurant", "Helvetica", 56);
  title->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f,
           origin.y + visible_size.height * 0.62f));
  title->setTextColor(Color4B(255, 211, 105, 255));
  this->addChild(title, 1);

  auto* subtitle = Label::createWithSystemFont(
      "Enter: kitchen    Esc: exit", "Helvetica", 24);
  subtitle->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f,
           origin.y + visible_size.height * 0.45f));
  subtitle->setTextColor(Color4B(238, 238, 238, 255));
  this->addChild(subtitle, 1);

  auto* keyboard_listener = EventListenerKeyboard::create();
  keyboard_listener->onKeyReleased = [](EventKeyboard::KeyCode key_code, Event*) {
    if (key_code == EventKeyboard::KeyCode::KEY_ENTER) {
      Director::getInstance()->pushScene(KitchenScene::create());
    } else if (key_code == EventKeyboard::KeyCode::KEY_ESCAPE) {
      Director::getInstance()->end();
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard_listener,
                                                           this);

  return true;
}
