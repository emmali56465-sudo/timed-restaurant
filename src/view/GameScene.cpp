#include "view/GameScene.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>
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
    case StationType::kFryer:
      return "FRYER";
    case StationType::kPackingStation:
      return "PACK";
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
    case StationType::kFryer:
      return Color4F(0.72f, 0.52f, 0.22f, 0.95f);
    case StationType::kPackingStation:
      return Color4F(0.24f, 0.66f, 0.76f, 0.95f);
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

// ---- 像素素材路径（Resources/sprites/） ----

const char* StationSpritePath(StationType type) {
  switch (type) {
    case StationType::kIngredientCrate: return "sprites/station_crate.png";
    case StationType::kChoppingBoard: return "sprites/station_board.png";
    case StationType::kStove: return "sprites/station_stove.png";
    case StationType::kFryer: return "sprites/station_fryer.png";
    case StationType::kPackingStation: return "sprites/station_pack.png";
    case StationType::kCounter: return "sprites/station_counter.png";
    case StationType::kPlateDispenser: return "sprites/station_plate.png";
    case StationType::kServingWindow: return "sprites/station_serve.png";
    case StationType::kTrashBin: return "sprites/station_trash.png";
    default: return nullptr;
  }
}

const char* DishSpritePath(restaurant::RecipeId id) {
  switch (id) {
    case restaurant::RecipeId::kGardenSalad: return "sprites/dish_salad.png";
    case restaurant::RecipeId::kPanSearedSteak: return "sprites/dish_steak.png";
    case restaurant::RecipeId::kClassicBurger: return "sprites/dish_burger.png";
    case restaurant::RecipeId::kFrenchFries: return "sprites/dish_fries.png";
  }
  return nullptr;
}

// 按食材类型 + 加工状态选图；餐盘默认用空盘，装好菜后由调用方替换成菜品图。
std::string ItemSpritePath(const restaurant::Item* item) {
  if (item == nullptr) {
    return "";
  }
  if (item->GetCategory() == ItemCategory::kPlate) {
    return "sprites/item_plate.png";
  }

  const auto* ingredient = static_cast<const restaurant::Ingredient*>(item);
  switch (ingredient->GetType()) {
    case restaurant::IngredientType::kLettuce:
      return ingredient->GetState() == IngredientState::kChopped
                 ? "sprites/item_lettuce_chopped.png"
                 : "sprites/item_lettuce_raw.png";
    case restaurant::IngredientType::kTomato:
      return ingredient->GetState() == IngredientState::kChopped
                 ? "sprites/item_tomato_chopped.png"
                 : "sprites/item_tomato_raw.png";
    case restaurant::IngredientType::kBeef:
      switch (ingredient->GetState()) {
        case IngredientState::kRaw: return "sprites/item_beef_raw.png";
        case IngredientState::kChopped: return "sprites/item_beef_chopped.png";
        case IngredientState::kCooked: return "sprites/item_beef_cooked.png";
        case IngredientState::kBurnt: return "sprites/item_beef_burnt.png";
      }
      return "sprites/item_beef_raw.png";
    case restaurant::IngredientType::kBun:
      return "sprites/item_bun.png";
    case restaurant::IngredientType::kPotato:
      switch (ingredient->GetState()) {
        case IngredientState::kRaw: return "sprites/item_potato_raw.png";
        case IngredientState::kChopped: return "sprites/item_potato_chopped.png";
        case IngredientState::kCooked: return "sprites/item_potato_cooked.png";
        case IngredientState::kBurnt: return "sprites/item_potato_burnt.png";
      }
      return "sprites/item_potato_raw.png";
  }
  return "";
}

const char* CrateIngredientSpritePath(restaurant::IngredientType type) {
  switch (type) {
    case restaurant::IngredientType::kLettuce:
      return "sprites/item_lettuce_raw.png";
    case restaurant::IngredientType::kTomato:
      return "sprites/item_tomato_raw.png";
    case restaurant::IngredientType::kBeef:
      return "sprites/item_beef_raw.png";
    case restaurant::IngredientType::kBun:
      return "sprites/item_bun.png";
    case restaurant::IngredientType::kPotato:
      return "sprites/item_potato_raw.png";
  }
  return "";
}

const char* CrateShortLabel(restaurant::IngredientType type) {
  switch (type) {
    case restaurant::IngredientType::kLettuce:
      return "LET";
    case restaurant::IngredientType::kTomato:
      return "TOM";
    case restaurant::IngredientType::kBeef:
      return "BEEF";
    case restaurant::IngredientType::kBun:
      return "BUN";
    case restaurant::IngredientType::kPotato:
      return "POT";
  }
  return "CRATE";
}

struct ItemVisual {
  std::string base_path;
  std::string overlay_path;
};

// 统一解析物品视觉（工位与厨师头顶共用）：
// - 外带已打包餐盘 -> 外带餐盒底图 + 顶层菜品/食材缩略图，一眼区分堂食与外带
// - 完整成品菜盘 -> 直接显示菜品图（沙拉/牛排/汉堡/薯条）
// - 半成品菜盘（如仅装了切生菜）-> 餐盘底图 + 顶层食材图，一眼看出盘里有东西
ItemVisual ResolveItemVisual(const restaurant::Item* item,
                             const restaurant::RecipeBook& book) {
  if (item == nullptr) {
    return {"", ""};
  }
  if (item->GetCategory() == ItemCategory::kPlate) {
    const auto* plate = static_cast<const restaurant::Plate*>(item);
    if (plate->IsEmpty()) {
      return {"sprites/item_plate.png", ""};
    }
    if (plate->IsPacked()) {
      std::string inner_path;
      if (auto recipe = book.Match(*plate)) {
        if (const char* dish = DishSpritePath(*recipe)) {
          inner_path = dish;
        }
      } else {
        inner_path = ItemSpritePath(&plate->GetIngredients().back());
      }
      return {"sprites/item_takeout_box.png", inner_path};
    }
    if (auto recipe = book.Match(*plate)) {
      if (const char* dish = DishSpritePath(*recipe)) {
        return {dish, ""};
      }
    }
    const auto& ingredients = plate->GetIngredients();
    return {"sprites/item_plate.png", ItemSpritePath(&ingredients.back())};
  }
  return {ItemSpritePath(item), ""};
}

cocos2d::Texture2D* GetTexture(const std::string& path) {
  static std::map<std::string, cocos2d::Texture2D*> cache;
  auto it = cache.find(path);
  if (it != cache.end()) {
    return it->second;
  }
  auto* texture = Director::getInstance()->getTextureCache()->addImage(path);
  cache[path] = texture;
  return texture;
}

void ApplyTexture(cocos2d::Sprite* sprite, const std::string& path) {
  if (sprite == nullptr) {
    return;
  }
  if (path.empty()) {
    sprite->setVisible(false);
    return;
  }
  auto* texture = GetTexture(path);
  if (texture == nullptr) {
    sprite->setVisible(false);
    return;
  }
  sprite->setTexture(texture);
  sprite->setTextureRect(cocos2d::Rect(0, 0, texture->getContentSize().width,
                                       texture->getContentSize().height));
  sprite->setVisible(true);
}

}  // namespace

Scene* GameScene::createScene() {
  return createLevelScene(LevelId::kStreetKitchen, 1);
}

Scene* GameScene::createLevelScene(LevelId level, int player_count) {
  auto* scene = new (std::nothrow) GameScene();
  if (scene != nullptr && scene->initWithLevel(level, player_count)) {
    scene->autorelease();
    return scene;
  }

  CC_SAFE_DELETE(scene);
  return nullptr;
}

bool GameScene::initWithLevel(LevelId level, int player_count) {
  level_ = level;
  player_count_ = player_count >= 2 ? 2 : 1;
  return init();
}

bool GameScene::init() {
  if (!Scene::init()) {
    return false;
  }

  world_ = std::make_unique<restaurant::GameWorld>(level_, player_count_);

  const auto size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  // 厨房区域占满 HUD 顶栏以下的全部高度；格子取正方形并整体水平居中，
  // 这样地板贴图不会被横向拉伸（16:9 的原图刚好铺满）。
  play_height_ = size.height - HudLayer::GetTopBarHeight();
  const float side = play_height_ / restaurant::KitchenMap::kRows;
  grid_width_ = side * restaurant::KitchenMap::kColumns;
  tile_size_ = Size(side, side);
  grid_origin_ = Vec2(origin.x + (size.width - grid_width_) * 0.5f, origin.y);

  // 网格水平居中后两侧会留白，用与 HUD 顶栏一致的深色铺底，避免露出纯黑边。
  auto* backdrop = LayerColor::create(Color4B(27, 34, 41, 255), size.width, size.height);
  backdrop->setPosition(origin);
  addChild(backdrop, -1);

  BuildFloor();
  BuildStations();

  dynamic_layer_ = DrawNode::create();
  dynamic_layer_->setPosition(grid_origin_);
  addChild(dynamic_layer_, 2);

  BuildPlayers();

  hud_ = HudLayer::create();
  addChild(hud_, 5);

  const int level_number = LevelNumber(level_);
  const auto presentation = GetLevelPresentation(level_number);
  const std::string header_name =
      player_count_ == 2 ? (presentation.name + " [2P]") : presentation.name;
  hud_->SetLevelHeader(level_number, header_name, world_->GetTargetScore());
  hud_->SetLevelTimer(world_->GetRemainingTime(), world_->GetTimeLimit());
  hud_->SetHint(
      player_count_ == 2
          ? "P1: WASD+Space/F+E | P2: Arrows+Enter/J+K | P/Esc: pause"
          : "WASD Move | Space/J Interact | Hold E/K: prep | P/Esc: pause");
  hud_->BindEventBus(world_->GetEvents());
  hud_->SetPauseRequestHandler([this] { SetPaused(true); });
  hud_->SetResumeRequestHandler([this] { SetPaused(false); });
  hud_->SetRestartRequestHandler([this] { RestartLevel(); });
  hud_->SetLevelSelectRequestHandler([this] { ReturnToLevelSelect(); });
  hud_->SetLevelFinishedHandler([this] { finish_requested_ = true; });

  // 订阅世界事件：成功出餐飘字、非法操作红框、烧焦提示等。
  world_->GetEvents().Subscribe(
      [this](const restaurant::GameEvent& event) { HandleWorldEvent(event); });

  update(0);
  scheduleUpdate();

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (result_shown_ || !world_) {
      return;
    }

    using Key = EventKeyboard::KeyCode;
    // 单次触发按键不放入 held_ 集合，彻底避免失焦漏掉释放事件后按键卡死。
    if (key == Key::KEY_ESCAPE || key == Key::KEY_P) {
      TogglePause();
      return;
    }
    if (world_->GetState() != restaurant::GameState::kPlaying) {
      return;
    }

    if (player_count_ == 1) {
      if (key == Key::KEY_SPACE || key == Key::KEY_J) {
        world_->Interact(0);
        UpdateHud();
        return;
      }
    } else {
      if (key == Key::KEY_SPACE || key == Key::KEY_F) {
        world_->Interact(0);
        UpdateHud();
        return;
      }
      if (key == Key::KEY_ENTER || key == Key::KEY_KP_ENTER ||
          key == Key::KEY_J || key == Key::KEY_SLASH) {
        world_->Interact(1);
        UpdateHud();
        return;
      }
    }
    if (key == Key::KEY_1) {
      result_shown_ = true;
      Director::getInstance()->replaceScene(
          GameScene::createLevelScene(LevelId::kStreetKitchen, player_count_));
      return;
    }
    if (key == Key::KEY_2) {
      result_shown_ = true;
      Director::getInstance()->replaceScene(
          GameScene::createLevelScene(LevelId::kTwinIsland, player_count_));
      return;
    }

    held_.insert(key);
  };
  keyboard->onKeyReleased = [this](EventKeyboard::KeyCode key, Event*) {
    held_.erase(key);
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);

  return true;
}

void GameScene::BuildPlayers() {
  player_visuals_.clear();
  const int count = world_->GetPlayerCount();
  for (int i = 0; i < count; ++i) {
    PlayerVisual visual;
    const Color4F hl_color =
        i == 0 ? Color4F::YELLOW : Color4F(0.25f, 0.90f, 1.0f, 1.0f);
    visual.highlight = DrawNode::create();
    visual.highlight->drawRect(
        Vec2(2 + i * 2, 2 + i * 2),
        Vec2(tile_size_.width - 2 - i * 2, tile_size_.height - 2 - i * 2),
        hl_color);
    visual.highlight->setVisible(false);
    static_layer_->addChild(visual.highlight, 10 + i);

    visual.avatar = Sprite::create("sprites/chef.png");
    if (visual.avatar != nullptr) {
      const auto content = visual.avatar->getContentSize();
      visual.avatar->setScale(tile_size_.width * 0.82f / content.width);
      if (i == 1) {
        visual.avatar->setColor(Color3B(255, 195, 150));
      }
      static_layer_->addChild(visual.avatar, 11 + i);
    }

    if (count >= 2) {
      visual.badge = Label::createWithSystemFont(i == 0 ? "P1" : "P2",
                                                 "Helvetica", 12);
      visual.badge->setTextColor(i == 0 ? Color4B(255, 232, 110, 255)
                                        : Color4B(115, 238, 255, 255));
      visual.badge->enableOutline(Color4B(10, 14, 18, 230), 1);
      static_layer_->addChild(visual.badge, 15);
    }

    visual.held = Sprite::create("sprites/item_plate.png");
    if (visual.held != nullptr) {
      const auto content = visual.held->getContentSize();
      visual.held->setScale(tile_size_.width * 0.44f / content.width);
      visual.held->setVisible(false);
      static_layer_->addChild(visual.held, 13 + i);
    }

    visual.held_content = Sprite::create("sprites/item_plate.png");
    if (visual.held_content != nullptr) {
      const auto content = visual.held_content->getContentSize();
      visual.held_content->setScale(tile_size_.width * 0.30f / content.width);
      visual.held_content->setVisible(false);
      static_layer_->addChild(visual.held_content, 14 + i);
    }

    player_visuals_.push_back(visual);
  }
}

void GameScene::BuildFloor() {
  const char* file = (level_ == LevelId::kTwinIsland)
                         ? "kitchen_floor_twin.png"
                         : "kitchen_floor.png";
  auto* sprite = Sprite::create(file);
  if (sprite == nullptr) {
    sprite = Sprite::create(std::string("Resources/") + file);
  }
  if (sprite != nullptr) {
    const auto content = sprite->getContentSize();
    sprite->setScaleX(grid_width_ / content.width);
    sprite->setScaleY(play_height_ / content.height);
    sprite->setPosition(grid_origin_.x + grid_width_ * 0.5f,
                        grid_origin_.y + play_height_ * 0.5f);
    addChild(sprite, 0);
  }

  static_layer_ = DrawNode::create();
  static_layer_->setPosition(grid_origin_);
  addChild(static_layer_, 1);

  if (sprite == nullptr) {
    static_layer_->drawSolidRect(Vec2::ZERO, Vec2(grid_width_, play_height_),
                                 Color4F(0.85f, 0.82f, 0.76f, 1));
  }

  const Color4F grid(0, 0, 0, 0.07f);
  const float w = tile_size_.width;
  const float h = tile_size_.height;
  for (int col = 0; col <= restaurant::KitchenMap::kColumns; ++col) {
    static_layer_->drawSolidRect(Vec2(col * w, 0),
                                 Vec2(col * w + 1, play_height_), grid);
  }
  for (int row = 0; row <= restaurant::KitchenMap::kRows; ++row) {
    static_layer_->drawSolidRect(Vec2(0, row * h),
                                 Vec2(grid_width_, row * h + 1), grid);
  }
}

void GameScene::BuildStations() {
  const float w = tile_size_.width;
  const float h = tile_size_.height;
  station_sprites_.clear();
  item_sprites_.clear();
  item_overlay_sprites_.clear();
  item_paths_.clear();
  item_overlay_paths_.clear();
  prev_chopping_.clear();
  prev_packing_.clear();

  for (const auto& station : world_->GetStations()) {
    const auto pos = station->GetPos();
    const Vec2 corner(pos.x * w, pos.y * h);
    const Vec2 center = corner + Vec2(w * 0.5f, h * 0.5f);

    // 工位图标
    auto* sprite = Sprite::create(StationSpritePath(station->GetType()));
    if (sprite != nullptr) {
      const auto content = sprite->getContentSize();
      sprite->setScale(w / content.width, h / content.height);
      sprite->setPosition(center);
      static_layer_->addChild(sprite, 0);
    } else {
      static_layer_->drawSolidRect(corner + Vec2(2, 2),
                                   corner + Vec2(w - 2, h - 2),
                                   StationColor(station->GetType()));
    }
    station_sprites_.push_back(sprite);

    // 取料箱中心叠加对应食材缩略图，避免 4 个箱子长得完全一样
    const char* tag_text = StationLabel(station->GetType());
    if (station->GetType() == StationType::kIngredientCrate) {
      const auto* crate =
          static_cast<const restaurant::IngredientCrate*>(station.get());
      tag_text = CrateShortLabel(crate->GetIngredientType());
      if (auto* emblem =
              Sprite::create(CrateIngredientSpritePath(crate->GetIngredientType()))) {
        const auto content = emblem->getContentSize();
        emblem->setScale(w * 0.42f / content.width);
        emblem->setPosition(center + Vec2(0, h * 0.08f));
        emblem->setOpacity(220);
        static_layer_->addChild(emblem, 1);
      }
    }

    // 底部简洁工位名称标签，便于快速识别切菜板 / 灶台 / 台面 / 食材箱
    if (tag_text != nullptr && tag_text[0] != '\0') {
      auto* tag = Label::createWithSystemFont(tag_text, "Helvetica", 11);
      tag->setPosition(Vec2(center.x, corner.y + h * 0.14f));
      tag->setTextColor(Color4B(255, 255, 255, 235));
      tag->enableOutline(Color4B(15, 18, 22, 220), 1);
      static_layer_->addChild(tag, 2);
    }

    // 占用物图标（初始隐藏）+ 半成品盘内叠加层
    auto* item_sprite = Sprite::create("sprites/item_plate.png");
    if (item_sprite != nullptr) {
      const auto content = item_sprite->getContentSize();
      item_base_scale_ = w * 0.58f / content.width;
      item_sprite->setScale(item_base_scale_);
      item_sprite->setPosition(center + Vec2(0, h * 0.06f));
      item_sprite->setVisible(false);
      static_layer_->addChild(item_sprite, 3);
    }
    item_sprites_.push_back(item_sprite);
    item_paths_.emplace_back();

    auto* overlay_sprite = Sprite::create("sprites/item_plate.png");
    if (overlay_sprite != nullptr) {
      const auto content = overlay_sprite->getContentSize();
      overlay_sprite->setScale(w * 0.36f / content.width);
      overlay_sprite->setPosition(center + Vec2(0, h * 0.08f));
      overlay_sprite->setVisible(false);
      static_layer_->addChild(overlay_sprite, 4);
    }
    item_overlay_sprites_.push_back(overlay_sprite);
    item_overlay_paths_.emplace_back();
    prev_chopping_.push_back(false);
    prev_packing_.push_back(false);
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

    // 占用物：完整菜品显示成品图，半成品餐盘叠加盘内食材图
    const auto visual =
        ResolveItemVisual(station->GetItem(), world_->GetRecipeBook());
    if (i < item_sprites_.size() && item_paths_[i] != visual.base_path) {
      ApplyTexture(item_sprites_[i], visual.base_path);
      item_paths_[i] = visual.base_path;
    }
    if (i < item_overlay_sprites_.size() &&
        item_overlay_paths_[i] != visual.overlay_path) {
      ApplyTexture(item_overlay_sprites_[i], visual.overlay_path);
      item_overlay_paths_[i] = visual.overlay_path;
    }

    // 检测切菜刚完成的瞬间，弹出 CHOPPED! 明确提示
    const bool is_chopping_now =
        station->GetType() == StationType::kChoppingBoard &&
        station->GetProgress().has_value();
    if (i < prev_chopping_.size()) {
      if (prev_chopping_[i] && !is_chopping_now && station->IsOccupied() &&
          station->GetItem()->GetCategory() == ItemCategory::kIngredient &&
          static_cast<const restaurant::Ingredient*>(station->GetItem())
                  ->GetState() == IngredientState::kChopped) {
        SpawnFloatingText("CHOPPED!", center, Color4B(140, 245, 155, 255), 16);
      }
      prev_chopping_[i] = is_chopping_now;
    }

    // 检测打包刚完成的瞬间，弹出青色 PACKED! 明确提示
    const bool is_packing_now =
        station->GetType() == StationType::kPackingStation &&
        station->GetProgress().has_value();
    if (i < prev_packing_.size()) {
      if (prev_packing_[i] && !is_packing_now && station->IsOccupied() &&
          station->GetItem()->GetCategory() == ItemCategory::kPlate &&
          static_cast<const restaurant::Plate*>(station->GetItem())->IsPacked()) {
        SpawnFloatingText("PACKED!", center, Color4B(126, 240, 255, 255), 16);
      }
      prev_packing_[i] = is_packing_now;
    }

    if (i < item_sprites_.size() && item_sprites_[i] != nullptr &&
        item_sprites_[i]->isVisible()) {
      // 加工中轻微脉动，让切配/加热/打包有「正在处理」的直观感受。
      const float pulse = station->GetProgress().has_value()
                              ? 1.0f + 0.07f * std::sin(blink_ * 12.0f)
                              : 1.0f;
      item_sprites_[i]->setScale(item_base_scale_ * pulse);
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
          station->IsBurningWarning()
              ? Color4F(0.95f, 0.35f, 0.20f, 1)
              : (station->GetType() == StationType::kPackingStation
                     ? Color4F(0.24f, 0.84f, 0.94f, 1)
                     : Color4F(0.40f, 0.85f, 0.45f, 1));
      dynamic_layer_->drawSolidRect(
          Vec2(x0, y0), Vec2(x0 + bar_w * (*progress), y0 + bar_h), fill);
    }

    if (station->IsBurningWarning() && blink_on) {
      dynamic_layer_->drawRect(corner + Vec2(1, 1),
                               corner + Vec2(w - 1, h - 1),
                               Color4F(1, 0.2f, 0.15f, 1));
    }
  }
}

cocos2d::Vec2 GameScene::StationCenter(restaurant::GridPos pos) const {
  return Vec2((pos.x + 0.5f) * tile_size_.width,
              (pos.y + 0.5f) * tile_size_.height);
}

void GameScene::SpawnFloatingText(const std::string& text, const Vec2& pos,
                                  const Color4B& color, int font_size) {
  if (static_layer_ == nullptr) {
    return;
  }
  auto* label = Label::createWithSystemFont(text, "Arial", font_size);
  label->setTextColor(color);
  label->setPosition(pos + Vec2(0, tile_size_.height * 0.35f));
  static_layer_->addChild(label, 20);
  label->runAction(Sequence::create(
      Spawn::create(MoveBy::create(0.75f, Vec2(0, tile_size_.height * 0.65f)),
                    FadeOut::create(0.75f), nullptr),
      RemoveSelf::create(), nullptr));
}

void GameScene::SpawnWarningPulse(restaurant::GridPos pos) {
  if (static_layer_ == nullptr) {
    return;
  }
  const float w = tile_size_.width;
  const float h = tile_size_.height;
  auto* ring = DrawNode::create();
  ring->drawRect(Vec2(2, 2), Vec2(w - 2, h - 2),
                 Color4F(1.0f, 0.30f, 0.25f, 1.0f));
  ring->drawRect(Vec2(5, 5), Vec2(w - 5, h - 5),
                 Color4F(1.0f, 0.55f, 0.35f, 0.75f));
  ring->setPosition(Vec2(pos.x * w, pos.y * h));
  static_layer_->addChild(ring, 18);
  ring->runAction(Sequence::create(
      Repeat::create(Sequence::create(FadeOut::create(0.10f),
                                      FadeIn::create(0.10f), nullptr), 2),
      FadeOut::create(0.12f), RemoveSelf::create(), nullptr));
}

void GameScene::HandleWorldEvent(const restaurant::GameEvent& event) {
  switch (event.type) {
    case restaurant::EventType::kOrderCompleted: {
      // 出餐口上方飘出本次得分；连击时追加 "COMBO xN"。
      const int combo = world_->GetCurrentCombo();
      std::string text = "+" + std::to_string(event.int_value);
      Color4B color(126, 240, 148, 255);
      int font_size = 26;
      if (combo >= 2) {
        text += "   COMBO x" + std::to_string(combo);
        // 连击越高字越大、颜色越偏金黄，强化正反馈。
        color = combo >= 3 ? Color4B(255, 214, 92, 255) : Color4B(176, 244, 150, 255);
        font_size = combo >= 3 ? 30 : 28;
      }
      for (const auto& station : world_->GetStations()) {
        if (station->GetType() == StationType::kServingWindow) {
          SpawnFloatingText(text, StationCenter(station->GetPos()), color,
                            font_size);
          break;
        }
      }
      break;
    }
    case restaurant::EventType::kFeedbackWarning:
      // 非法操作：在出错的工位上闪两下红框。
      SpawnWarningPulse(event.position);
      break;
    case restaurant::EventType::kItemBurnt:
      SpawnFloatingText("BURNT!", StationCenter(event.position),
                        Color4B(255, 128, 96, 255), 18);
      break;
    default:
      break;
  }
}

void GameScene::UpdateHud() {
  if (hud_ == nullptr || !world_) {
    return;
  }

  hud_->SetScore(world_->GetScore());
  hud_->SetCombo(world_->GetCurrentCombo(), world_->GetMaxCombo());
  hud_->SetLevelTimer(world_->GetRemainingTime(), world_->GetTimeLimit());

  if (const auto* orders = world_->GetOrderManager()) {
    hud_->SetOrders(orders->GetActiveOrders(), world_->GetRecipeBook());
  }

  char buffer[256];
  const int seconds = static_cast<int>(std::ceil(world_->GetRemainingTime()));
  if (player_count_ >= 2) {
    std::snprintf(
        buffer, sizeof(buffer),
        "2P | %ds | P1:%s (WASD+Space+E) | P2:%s (Arrows+Enter/J+K) | P pause",
        seconds, world_->HeldName(0).c_str(), world_->HeldName(1).c_str());
  } else {
    std::snprintf(
        buffer, sizeof(buffer),
        "%s | Time %ds | Held: %s | Space/J interact | Hold E/K prep | P pause | 1/2 level",
        restaurant::ToString(level_), seconds, world_->HeldName(0).c_str());
  }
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
      GameScene::createLevelScene(level_, player_count_));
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

  Director::getInstance()->replaceScene(
      ResultScene::createScene(world_->GetResult()));
}

void GameScene::update(float dt) {
  if (!world_) {
    return;
  }
  blink_ += dt;

  if (world_->GetState() == restaurant::GameState::kPlaying) {
    using Key = EventKeyboard::KeyCode;
    auto is_down = [this](Key key) { return held_.count(key) > 0; };

    if (player_count_ == 1) {
      const float x = (is_down(Key::KEY_D) || is_down(Key::KEY_RIGHT_ARROW)) -
                      (is_down(Key::KEY_A) || is_down(Key::KEY_LEFT_ARROW));
      const float y = (is_down(Key::KEY_W) || is_down(Key::KEY_UP_ARROW)) -
                      (is_down(Key::KEY_S) || is_down(Key::KEY_DOWN_ARROW));
      world_->Update({x, y}, dt);
      if (is_down(Key::KEY_E) || is_down(Key::KEY_K)) {
        world_->Chop(dt, 0);
      }
    } else {
      const float p1_x = static_cast<float>(is_down(Key::KEY_D)) -
                         static_cast<float>(is_down(Key::KEY_A));
      const float p1_y = static_cast<float>(is_down(Key::KEY_W)) -
                         static_cast<float>(is_down(Key::KEY_S));
      const float p2_x = static_cast<float>(is_down(Key::KEY_RIGHT_ARROW)) -
                         static_cast<float>(is_down(Key::KEY_LEFT_ARROW));
      const float p2_y = static_cast<float>(is_down(Key::KEY_UP_ARROW)) -
                         static_cast<float>(is_down(Key::KEY_DOWN_ARROW));
      world_->MovePlayer(0, {p1_x, p1_y}, dt);
      world_->MovePlayer(1, {p2_x, p2_y}, dt);
      world_->Tick(dt);

      if (is_down(Key::KEY_E)) {
        world_->Chop(dt, 0);
      }
      if (is_down(Key::KEY_K) || is_down(Key::KEY_RIGHT_SHIFT)) {
        world_->Chop(dt, 1);
      }
    }
  }

  RefreshDynamicLayer();

  for (std::size_t i = 0; i < player_visuals_.size(); ++i) {
    auto& visual = player_visuals_[i];
    const auto* target = world_->FacingStation(i);
    if (visual.highlight != nullptr) {
      visual.highlight->setVisible(target != nullptr);
      if (target != nullptr) {
        visual.highlight->setPosition(target->pos.x * tile_size_.width,
                                      target->pos.y * tile_size_.height);
      }
    }

    const auto pos = world_->GetPlayer(i).GetPosition();
    const Vec2 screen_pos(pos.x * tile_size_.width, pos.y * tile_size_.height);
    if (visual.avatar != nullptr) {
      visual.avatar->setPosition(screen_pos);
    }
    if (visual.badge != nullptr) {
      visual.badge->setPosition(screen_pos - Vec2(0, tile_size_.height * 0.36f));
    }

    const auto held_visual =
        ResolveItemVisual(world_->GetHeldItem(i), world_->GetRecipeBook());
    if (held_visual.base_path != visual.held_path) {
      ApplyTexture(visual.held, held_visual.base_path);
      visual.held_path = held_visual.base_path;
    }
    if (held_visual.overlay_path != visual.held_content_path) {
      ApplyTexture(visual.held_content, held_visual.overlay_path);
      visual.held_content_path = held_visual.overlay_path;
    }
    const Vec2 held_pos = screen_pos + Vec2(0, tile_size_.height * 0.45f);
    if (visual.held != nullptr) {
      visual.held->setPosition(held_pos);
    }
    if (visual.held_content != nullptr) {
      visual.held_content->setPosition(held_pos +
                                       Vec2(0, tile_size_.height * 0.03f));
    }
  }

  hud_->ShowPauseOverlay(world_->GetState() ==
                         restaurant::GameState::kPaused);
  UpdateHud();

  if (finish_requested_ ||
      world_->GetState() == restaurant::GameState::kFinished) {
    FinishLevel();
  }
}
