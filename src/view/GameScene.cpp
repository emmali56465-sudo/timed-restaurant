#include "view/GameScene.h"

#include <algorithm>
#include <new>

#include "view/LevelCatalog.h"
#include "view/LevelSelectScene.h"
#include "view/ResultScene.h"

USING_NS_CC;

GameScene* GameScene::createScene(int level_id) {
  auto* scene = new (std::nothrow) GameScene();
  if (scene) {
    scene->level_id_ = level_id;
    if (scene->init()) {
      scene->autorelease();
      return scene;
    }
  }

  CC_SAFE_DELETE(scene);
  return nullptr;
}

bool GameScene::init() {
  if (!Scene::init()) {
    return false;
  }

  const auto level = GetLevelPresentation(level_id_);
  level_duration_ = level.duration_seconds;
  level_remaining_ = level_duration_;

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
  hud_->SetLevelHeader(level_id_, level.name, level.target_score);
  hud_->SetLevelTimer(level_remaining_, level_duration_);
  hud_->SetHint(
      "WASD Move | Space Interact | Hold E/K: prep | P/Esc: pause");
  hud_->BindEventBus(world_.GetEventBus());
  hud_->SetPauseRequestHandler([this] { SetPaused(true); });
  hud_->SetResumeRequestHandler([this] { SetPaused(false); });
  hud_->SetRestartRequestHandler([this] { RestartLevel(); });
  hud_->SetLevelSelectRequestHandler([this] { ReturnToLevelSelect(); });
  hud_->SetLevelFinishedHandler([this] { FinishLevel(); });
  update(0);
  scheduleUpdate();

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (key == EventKeyboard::KeyCode::KEY_ESCAPE ||
        key == EventKeyboard::KeyCode::KEY_P) {
      TogglePause();
      return;
    }
    if (paused_ || result_shown_) {
      return;
    }
    if (held_.insert(key).second && key == EventKeyboard::KeyCode::KEY_SPACE) {
      world_.Interact();
      hud_->SetScore(world_.GetScore());
      hud_->SetHint("Holding: " + world_.HeldName() +
                    " | Space: interact | Hold E/K: prep | P/Esc: pause");
    }
  };
  keyboard->onKeyReleased = [this](EventKeyboard::KeyCode key, Event*) {
    held_.erase(key);
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
  return true;
}

void GameScene::update(float dt) {
  if (paused_ || result_shown_) {
    return;
  }

  level_remaining_ = std::max(0.0f, level_remaining_ - dt);
  hud_->SetLevelTimer(level_remaining_, level_duration_);

  using Key = EventKeyboard::KeyCode;
  auto pressed = [this](Key a, Key b) { return held_.count(a) || held_.count(b); };
  const float x = pressed(Key::KEY_D, Key::KEY_RIGHT_ARROW) - pressed(Key::KEY_A, Key::KEY_LEFT_ARROW);
  const float y = pressed(Key::KEY_W, Key::KEY_UP_ARROW) - pressed(Key::KEY_S, Key::KEY_DOWN_ARROW);
  world_.Update({x, y}, dt);
  if (pressed(Key::KEY_E, Key::KEY_K)) world_.Chop(dt);
  hud_->SetScore(world_.GetScore());
  const auto target = world_.FacingStation();
  highlight_->setVisible(target != nullptr);
  if (target) highlight_->setPosition(target->pos.x * tileSize_.width, target->pos.y * tileSize_.height);
  const auto pos = world_.GetPlayer().GetPosition();
  avatar_->setPosition(pos.x * tileSize_.width, pos.y * tileSize_.height);

  if (level_remaining_ <= 0.0f) {
    FinishLevel();
  }
}

void GameScene::SetPaused(bool paused) {
  if (result_shown_) {
    return;
  }

  paused_ = paused;
  if (paused_) {
    held_.clear();
  }
  hud_->ShowPauseOverlay(paused_);
}

void GameScene::TogglePause() {
  SetPaused(!paused_);
}

void GameScene::RestartLevel() {
  if (result_shown_) {
    return;
  }
  result_shown_ = true;
  Director::getInstance()->replaceScene(GameScene::createScene(level_id_));
}

void GameScene::ReturnToLevelSelect() {
  if (result_shown_) {
    return;
  }
  result_shown_ = true;
  Director::getInstance()->replaceScene(LevelSelectScene::createScene());
}

void GameScene::FinishLevel() {
  if (result_shown_) {
    return;
  }
  result_shown_ = true;
  paused_ = true;
  held_.clear();

  const auto level = GetLevelPresentation(level_id_);
  GameResult result;
  result.level_id = level_id_;
  result.score = world_.GetScore();
  result.target_score = level.target_score;
  // GameWorld will fill these three counters once the order engine integration
  // lands; keeping them explicit makes the hand-off stable for member B.
  result.completed_orders = 0;
  result.expired_orders = 0;
  result.wrong_serves = 0;
  Director::getInstance()->replaceScene(ResultScene::createScene(result));
}
