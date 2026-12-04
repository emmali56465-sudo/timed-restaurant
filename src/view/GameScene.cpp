#include "view/GameScene.h"

USING_NS_CC;

bool GameScene::init() {
  if (!Scene::init()) {
    return false;
  }

  constexpr int columns = restaurant::KitchenMap::kColumns;
  constexpr int rows = restaurant::KitchenMap::kRows;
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
  using restaurant::StationType;
  for (const auto& tile : world_.GetMap().Tiles()) {
    Color4F color(0.33f, 0.30f, 0.27f, 1);
    switch (tile.type) {
      case StationType::kIngredientCrate: color = Color4F(0.32f, 0.60f, 0.34f, 1); break;
      case StationType::kChoppingBoard: color = Color4F(0.67f, 0.41f, 0.24f, 1); break;
      case StationType::kPlateDispenser: color = Color4F(0.50f, 0.67f, 0.78f, 1); break;
      case StationType::kServingWindow: color = Color4F(0.77f, 0.39f, 0.34f, 1); break;
      default: break;
    }
    Vec2 corner(tile.pos.x * width, tile.pos.y * height);
    floor->drawSolidRect(corner, corner + Vec2(width, height), color);
  }
  highlight_ = DrawNode::create();
  highlight_->drawRect(Vec2(2, 2), Vec2(width - 2, height - 2), Color4F::YELLOW);
  floor->addChild(highlight_);
  avatar_ = DrawNode::create();
  floor->addChild(avatar_);
  const auto bounds = world_.GetPlayer().GetBounds();
  const auto half = (bounds.max - bounds.min) * 0.5f;
  avatar_->drawSolidRect(Vec2(-half.x * width, -half.y * height),
                         Vec2(half.x * width, half.y * height),
                         Color4F(0.18f, 0.42f, 0.66f, 1));
  hud_ = HudLayer::create();
  addChild(hud_, 2);
  hud_->SetHint("Order: chopped lettuce | Space: interact | Hold E: chop | Esc: menu");
  update(0);
  scheduleUpdate();

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (held_.insert(key).second && key == EventKeyboard::KeyCode::KEY_SPACE) {
      world_.Interact();
      hud_->SetScore(world_.GetScore());
      hud_->SetHint("Order: chopped lettuce | Holding: " + world_.HeldName() + " | Hold E: chop");
    }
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

void GameScene::update(float dt) {
  using Key = EventKeyboard::KeyCode;
  auto pressed = [this](Key a, Key b) { return held_.count(a) || held_.count(b); };
  const float x = pressed(Key::KEY_D, Key::KEY_RIGHT_ARROW) - pressed(Key::KEY_A, Key::KEY_LEFT_ARROW);
  const float y = pressed(Key::KEY_W, Key::KEY_UP_ARROW) - pressed(Key::KEY_S, Key::KEY_DOWN_ARROW);
  world_.Update({x, y}, dt);
  if (pressed(Key::KEY_E, Key::KEY_K)) world_.Chop(dt);
  const auto target = world_.FacingStation();
  highlight_->setVisible(target != nullptr);
  if (target) highlight_->setPosition(target->pos.x * tileSize_.width, target->pos.y * tileSize_.height);
  const auto pos = world_.GetPlayer().GetPosition();
  avatar_->setPosition(pos.x * tileSize_.width, pos.y * tileSize_.height);
}
