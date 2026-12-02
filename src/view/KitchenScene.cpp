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

  tileSize_ = Size(width, height);
  solids_ = {{{-1, -1}, {0, rows + 1}}, {{columns, -1}, {columns + 1, rows + 1}},
             {{0, -1}, {columns, 0}}, {{0, rows}, {columns, rows + 1}},
             {{8, 3}, {9, 5}}};
  const auto& counter = solids_.back();
  floor->drawSolidRect(Vec2(counter.min.x * width, counter.min.y * height),
                       Vec2(counter.max.x * width, counter.max.y * height),
                       Color4F(0.38f, 0.44f, 0.39f, 1));
  avatar_ = DrawNode::create();
  floor->addChild(avatar_);
  const auto bounds = player_.GetBounds();
  const auto half = (bounds.max - bounds.min) * 0.5f;
  avatar_->drawSolidRect(Vec2(-half.x * width, -half.y * height),
                         Vec2(half.x * width, half.y * height),
                         Color4F(0.18f, 0.42f, 0.66f, 1));
  update(0);
  scheduleUpdate();

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    held_.insert(key);
  };
  keyboard->onKeyReleased = [this](EventKeyboard::KeyCode key, Event*) {
    held_.erase(key);
    if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
      Director::getInstance()->popScene();
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
  return true;
}

void KitchenScene::update(float dt) {
  using Key = EventKeyboard::KeyCode;
  auto pressed = [this](Key a, Key b) { return held_.count(a) || held_.count(b); };
  const float x = pressed(Key::KEY_D, Key::KEY_RIGHT_ARROW) - pressed(Key::KEY_A, Key::KEY_LEFT_ARROW);
  const float y = pressed(Key::KEY_W, Key::KEY_UP_ARROW) - pressed(Key::KEY_S, Key::KEY_DOWN_ARROW);
  player_.Move({x, y}, dt, solids_);
  const auto pos = player_.GetPosition();
  avatar_->setPosition(pos.x * tileSize_.width, pos.y * tileSize_.height);
}
