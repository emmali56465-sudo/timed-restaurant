#include "view/KitchenScene.h"

USING_NS_CC;

bool KitchenScene::init() {
  if (!Scene::init()) {
    return false;
  }

  constexpr int columns = 16;
  constexpr int rows = 9;
  constexpr float inset = 1.0f;
  const Color4F cream(0.98f, 0.91f, 0.76f, 1.0f);
  const Color4F peach(0.96f, 0.82f, 0.67f, 1.0f);
  const auto size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  const float width = size.width / columns;
  const float height = size.height / rows;

  auto* floor = DrawNode::create();
  floor->setPosition(origin);
  addChild(floor);
  floor->drawSolidRect(Vec2::ZERO, Vec2(size.width, size.height),
                       Color4F(0.77f, 0.69f, 0.57f, 1.0f));
  // Leave a narrow strip of the base color visible between neighboring tiles.
  for (int row = 0; row < rows; ++row) {
    for (int col = 0; col < columns; ++col) {
      const Vec2 lower(col * width + inset, row * height + inset);
      const Vec2 upper((col + 1) * width - inset, (row + 1) * height - inset);
      floor->drawSolidRect(lower, upper, (row + col) % 2 == 0 ? cream : peach);
    }
  }

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyReleased = [](EventKeyboard::KeyCode key, Event*) {
    if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
      Director::getInstance()->popScene();
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
  return true;
}
