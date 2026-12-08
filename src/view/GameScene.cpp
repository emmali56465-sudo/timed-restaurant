#include "view/GameScene.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <new>
#include <string>

#include "view/LevelCatalog.h"
#include "view/LevelSelectScene.h"
#include "view/ResultScene.h"

USING_NS_CC;

namespace {

using restaurant::IngredientState;
using restaurant::ItemCategory;
using restaurant::LevelId;
using restaurant::StationType;

int LevelNumber(LevelId level) {
  return level == LevelId::kTwinIsland ? 2 : 1;
}

const char* StationLabel(StationType type) {
  switch (type) {
    case StationType::kIngredientCrate:
      return "CRATE";
    case StationType::kChoppingBoard:
      return "BOARD";
    case StationType::kStove:
      return "STOVE";
    case StationType::kCounter:
      return "COUNTER";
    case StationType::kPlateDispenser:
      return "PLATE";
    case StationType::kServingWindow:
      return "SERVE";
    case StationType::kTrashBin:
      return "TRASH";
    default:
      return "";
  }
}

Color4F StationColor(StationType type) {
  switch (type) {
    case StationType::kIngredientCrate:
      return Color4F(0.30f, 0.58f, 0.36f, 0.95f);
    case StationType::kChoppingBoard:
      return Color4F(0.64f, 0.44f, 0.27f, 0.95f);
    case StationType::kStove:
      return Color4F(0.78f, 0.36f, 0.24f, 0.95f);
    case StationType::kCounter:
      return Color4F(0.55f, 0.59f, 0.64f, 0.95f);
    case StationType::kPlateDispenser:
      return Color4F(0.42f, 0.62f, 0.80f, 0.95f);
    case StationType::kServingWindow:
      return Color4F(0.80f, 0.32f, 0.32f, 0.95f);
    case StationType::kTrashBin:
      return Color4F(0.36f, 0.36f, 0.39f, 0.95f);
    default:
      return Color4F(0.4f, 0.4f, 0.4f, 0.95f);
  }
}

std::string ItemText(const restaurant::Item* item) {
  if (item == nullptr) {
    return "";
  }
  if (item->GetCategory() == ItemCategory::kPlate) {
    const auto* plate = static_cast<const restaurant::Plate*>(item);
    if (plate->IsEmpty()) {
      return "PLATE";
    }
    return "PLATE" + std::to_string(plate->GetSpecs().size());
  }

  const auto* ingredient = static_cast<const restaurant::Ingredient*>(item);
  std::string text = restaurant::ToString(ingredient->GetType());
  text = text.substr(0, 3);
  for (auto& ch : text) {
    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
  }

  char state = 'R';
  switch (ingredient->GetState()) {
    case IngredientState::kRaw:
      state = 'R';
      break;
    case IngredientState::kChopped:
      state = 'C';
      break;
    case IngredientState::kCooked:
      state = 'K';
      break;
    case IngredientState::kBurnt:
      state = 'B';
      break;
  }
  return text + "-" + state;
}

}  // namespace

Scene* GameScene::createScene() {
  return createLevelScene(LevelId::kStreetKitchen);
}

Scene* GameScene::createLevelScene(LevelId level) {
  auto* scene = new (std::nothrow) GameScene();
  if (scene != nullptr && scene->initWithLevel(level)) {
    scene->autorelease();
    return scene;
  }

  CC_SAFE_DELETE(scene);
  return nullptr;
}

bool GameScene::initWithLevel(LevelId level) {
  level_ = level;
  return init();
}

bool GameScene::init() {
  if (!Scene::init()) {
    return false;
  }

  world_ = std::make_unique<restaurant::GameWorld>(level_);

  const auto size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  tile_size_ = Size(size.width / restaurant::KitchenMap::kColumns,
                    size.height / restaurant::KitchenMap::kRows);

  BuildFloor();
  BuildStations();

  dynamic_layer_ = DrawNode::create();
  dynamic_layer_->setPosition(origin);
  addChild(dynamic_layer_, 2);

  highlight_ = DrawNode::create();
  highlight_->drawRect(Vec2(2, 2),
                       Vec2(tile_size_.width - 2, tile_size_.height - 2),
                       Color4F::YELLOW);
  highlight_->setVisible(false);
  static_layer_->addChild(highlight_, 10);

  avatar_ = DrawNode::create();
  const auto bounds = world_->GetPlayer().GetBounds();
  const auto half = (bounds.max - bounds.min) * 0.5f;
  avatar_->drawSolidCircle(Vec2::ZERO, half.x * tile_size_.width, 0, 20,
                           Color4F(0.18f, 0.42f, 0.66f, 1));
  static_layer_->addChild(avatar_, 11);

  hud_ = HudLayer::create();
  addChild(hud_, 5);

  const int level_number = LevelNumber(level_);
  const auto presentation = GetLevelPresentation(level_number);
  hud_->SetLevelHeader(level_number, presentation.name,
                       world_->GetTargetScore());
  hud_->SetLevelTimer(world_->GetRemainingTime(), world_->GetTimeLimit());
  hud_->SetHint(
      "WASD Move | Space Interact | Hold E/K: prep | P/Esc: pause");
  hud_->BindEventBus(world_->GetEvents());
  hud_->SetPauseRequestHandler([this] { SetPaused(true); });
  hud_->SetResumeRequestHandler([this] { SetPaused(false); });
  hud_->SetRestartRequestHandler([this] { RestartLevel(); });
  hud_->SetLevelSelectRequestHandler([this] { ReturnToLevelSelect(); });
  hud_->SetLevelFinishedHandler([this] { finish_requested_ = true; });

  update(0);
  scheduleUpdate();

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (!held_.insert(key).second || result_shown_ || !world_) {
      return;
    }

    using Key = EventKeyboard::KeyCode;
    if (key == Key::KEY_ESCAPE || key == Key::KEY_P) {
      TogglePause();
      return;
    }
    if (world_->GetState() != restaurant::GameState::kPlaying) {
      return;
    }

    if (key == Key::KEY_SPACE) {
      world_->Interact();
      UpdateHud();
    } else if (key == Key::KEY_1) {
      result_shown_ = true;
      Director::getInstance()->replaceScene(
          GameScene::createLevelScene(LevelId::kStreetKitchen));
    } else if (key == Key::KEY_2) {
      result_shown_ = true;
      Director::getInstance()->replaceScene(
          GameScene::createLevelScene(LevelId::kTwinIsland));
    }
  };
  keyboard->onKeyReleased = [this](EventKeyboard::KeyCode key, Event*) {
    held_.erase(key);
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);

  return true;
}

void GameScene::BuildFloor() {
  const auto size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();

  const char* file = (level_ == LevelId::kTwinIsland)
                         ? "kitchen_floor_twin.png"
                         : "kitchen_floor.png";
  auto* sprite = Sprite::create(file);
  if (sprite == nullptr) {
    sprite = Sprite::create(std::string("Resources/") + file);
  }
  if (sprite != nullptr) {
    const auto content = sprite->getContentSize();
    sprite->setScaleX(size.width / content.width);
    sprite->setScaleY(size.height / content.height);
    sprite->setPosition(origin.x + size.width * 0.5f,
                        origin.y + size.height * 0.5f);
    addChild(sprite, 0);
  }

  static_layer_ = DrawNode::create();
  static_layer_->setPosition(origin);
  addChild(static_layer_, 1);

  if (sprite == nullptr) {
    static_layer_->drawSolidRect(Vec2::ZERO, Vec2(size.width, size.height),
                                 Color4F(0.85f, 0.82f, 0.76f, 1));
  }

  const Color4F grid(0, 0, 0, 0.07f);
  const float w = tile_size_.width;
  const float h = tile_size_.height;
  for (int col = 0; col <= restaurant::KitchenMap::kColumns; ++col) {
    static_layer_->drawSolidRect(Vec2(col * w, 0),
                                 Vec2(col * w + 1, size.height), grid);
  }
  for (int row = 0; row <= restaurant::KitchenMap::kRows; ++row) {
    static_layer_->drawSolidRect(Vec2(0, row * h),
                                 Vec2(size.width, row * h + 1), grid);
  }
}

void GameScene::BuildStations() {
  const float w = tile_size_.width;
  const float h = tile_size_.height;
  item_labels_.clear();

  for (const auto& station : world_->GetStations()) {
    const auto pos = station->GetPos();
    const Vec2 corner(pos.x * w, pos.y * h);
    static_layer_->drawSolidRect(corner + Vec2(2, 2),
                                 corner + Vec2(w - 2, h - 2),
                                 StationColor(station->GetType()));

    auto* label = Label::createWithSystemFont(StationLabel(station->GetType()),
                                               "Arial", 11);
    label->setPosition(corner + Vec2(w * 0.5f, h * 0.16f));
    label->setTextColor(Color4B(255, 255, 255, 215));
    static_layer_->addChild(label, 1);

    auto* item_label = Label::createWithSystemFont("", "Arial", 12);
    item_label->setPosition(corner + Vec2(w * 0.5f, h * 0.55f));
    item_label->setTextColor(Color4B(28, 28, 28, 255));
    static_layer_->addChild(item_label, 2);
    item_labels_.push_back(item_label);
  }
}

void GameScene::RefreshDynamicLayer() {
  if (!dynamic_layer_ || !world_) {
    return;
  }

  dynamic_layer_->clear();

  const float w = tile_size_.width;
  const float h = tile_size_.height;
  const bool blink_on = std::fmod(blink_, 0.7f) < 0.35f;

  const auto& stations = world_->GetStations();
  for (std::size_t i = 0; i < stations.size(); ++i) {
    const auto& station = stations[i];
    const auto pos = station->GetPos();
    const Vec2 corner(pos.x * w, pos.y * h);
    const Vec2 center = corner + Vec2(w * 0.5f, h * 0.5f);

    if (station->GetItem() != nullptr) {
      dynamic_layer_->drawSolidCircle(center, w * 0.20f, 0, 18,
                                      Color4F(0.97f, 0.95f, 0.88f, 1));
    }

    if (auto progress = station->GetProgress()) {
      const float bar_w = w * 0.72f;
      const float bar_h = h * 0.08f;
      const float x0 = corner.x + (w - bar_w) * 0.5f;
      const float y0 = corner.y + h * 0.06f;
      dynamic_layer_->drawSolidRect(
          Vec2(x0, y0), Vec2(x0 + bar_w, y0 + bar_h),
          Color4F(0, 0, 0, 0.45f));
      const Color4F fill =
          station->IsBurningWarning() ? Color4F(0.95f, 0.35f, 0.20f, 1)
                                      : Color4F(0.40f, 0.85f, 0.45f, 1);
      dynamic_layer_->drawSolidRect(
          Vec2(x0, y0), Vec2(x0 + bar_w * (*progress), y0 + bar_h), fill);
    }

    if (station->IsBurningWarning() && blink_on) {
      dynamic_layer_->drawRect(corner + Vec2(1, 1),
                               corner + Vec2(w - 1, h - 1),
                               Color4F(1, 0.2f, 0.15f, 1));
    }

    if (i < item_labels_.size()) {
      item_labels_[i]->setString(ItemText(station->GetItem()));
    }
  }
}

void GameScene::UpdateHud() {
  if (hud_ == nullptr || !world_) {
    return;
  }

  hud_->SetScore(world_->GetScore());
  hud_->SetLevelTimer(world_->GetRemainingTime(), world_->GetTimeLimit());

  if (const auto* orders = world_->GetOrderManager()) {
    hud_->SetOrders(world_->GetRecipeBook(), orders->GetActiveOrders());
  }

  char buffer[256];
  const int seconds = static_cast<int>(std::ceil(world_->GetRemainingTime()));
  std::snprintf(
      buffer, sizeof(buffer),
      "%s | Time %d s | Held: %s | Space pick/place | Hold E/K prep | P pause | 1/2 level",
      restaurant::ToString(level_), seconds, world_->HeldName().c_str());
  hud_->SetHint(buffer);
}

void GameScene::SetPaused(bool paused) {
  if (!world_ || result_shown_) {
    return;
  }

  if (paused) {
    world_->Pause();
    held_.clear();
  } else {
    world_->Resume();
  }
  hud_->ShowPauseOverlay(world_->GetState() == restaurant::GameState::kPaused);
}

void GameScene::TogglePause() {
  if (!world_ || result_shown_) {
    return;
  }
  if (world_->GetState() == restaurant::GameState::kPlaying) {
    SetPaused(true);
  } else if (world_->GetState() == restaurant::GameState::kPaused) {
    SetPaused(false);
  }
}

void GameScene::RestartLevel() {
  if (result_shown_) {
    return;
  }
  result_shown_ = true;
  Director::getInstance()->replaceScene(
      GameScene::createLevelScene(level_));
}

void GameScene::ReturnToLevelSelect() {
  if (result_shown_) {
    return;
  }
  result_shown_ = true;
  Director::getInstance()->replaceScene(LevelSelectScene::createScene());
}

void GameScene::FinishLevel() {
  if (!world_ || result_shown_) {
    return;
  }

  result_shown_ = true;
  if (world_->GetState() == restaurant::GameState::kPlaying) {
    world_->Pause();
  }
  held_.clear();

  GameResult result;
  result.level_id = LevelNumber(level_);
  result.score = world_->GetScore();
  result.target_score = world_->GetTargetScore();

  if (const auto* orders = world_->GetOrderManager()) {
    result.completed_orders = orders->GetCompletedCount();
    result.expired_orders = orders->GetExpiredCount();
    result.wrong_serves = orders->GetWrongServeCount();
  }

  Director::getInstance()->replaceScene(ResultScene::createScene(result));
}

void GameScene::update(float dt) {
  if (!world_) {
    return;
  }
  blink_ += dt;

  if (world_->GetState() == restaurant::GameState::kPlaying) {
    using Key = EventKeyboard::KeyCode;
    auto pressed = [this](Key a, Key b) {
      return held_.count(a) || held_.count(b);
    };
    const float x = pressed(Key::KEY_D, Key::KEY_RIGHT_ARROW) -
                    pressed(Key::KEY_A, Key::KEY_LEFT_ARROW);
    const float y = pressed(Key::KEY_W, Key::KEY_UP_ARROW) -
                    pressed(Key::KEY_S, Key::KEY_DOWN_ARROW);
    world_->Update({x, y}, dt);
    if (pressed(Key::KEY_E, Key::KEY_K)) {
      world_->Chop(dt);
    }
  }

  RefreshDynamicLayer();

  const auto target = world_->FacingStation();
  highlight_->setVisible(target != nullptr);
  if (target != nullptr) {
    highlight_->setPosition(target->pos.x * tile_size_.width,
                            target->pos.y * tile_size_.height);
  }

  const auto pos = world_->GetPlayer().GetPosition();
  avatar_->setPosition(pos.x * tile_size_.width, pos.y * tile_size_.height);

  hud_->ShowPauseOverlay(world_->GetState() ==
                         restaurant::GameState::kPaused);
  UpdateHud();

  if (finish_requested_ ||
      world_->GetState() == restaurant::GameState::kFinished) {
    FinishLevel();
  }
}
