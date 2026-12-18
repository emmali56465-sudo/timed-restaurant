#include "view/LevelSelectScene.h"

#include <algorithm>
#include <new>

#include "core/LevelConfig.h"
#include "view/GameScene.h"
#include "view/LevelCatalog.h"

USING_NS_CC;

LevelSelectScene* LevelSelectScene::createScene() {
  auto* scene = new (std::nothrow) LevelSelectScene();
  if (scene && scene->init()) {
    scene->autorelease();
    return scene;
  }

  CC_SAFE_DELETE(scene);
  return nullptr;
}

bool LevelSelectScene::init() {
  if (!Scene::init()) {
    return false;
  }

  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  const float center_x = origin.x + visible_size.width * 0.5f;

  auto* background = LayerColor::create(Color4B(16, 21, 27, 255));
  addChild(background, 0);

  auto* bg_sprite = Sprite::create("backgrounds/level_select_bg.png");
  if (bg_sprite == nullptr) {
    bg_sprite = Sprite::create("Resources/backgrounds/level_select_bg.png");
  }
  if (bg_sprite != nullptr) {
    const auto content = bg_sprite->getContentSize();
    const float scale = std::max(visible_size.width / content.width,
                                 visible_size.height / content.height);
    bg_sprite->setScale(scale);
    bg_sprite->setPosition(center_x, origin.y + visible_size.height * 0.5f);
    addChild(bg_sprite, 0);

    auto* scrim = LayerColor::create(Color4B(14, 18, 22, 102));
    addChild(scrim, 0);
  }

  // 布局参考线（去掉顶部/底部粗黑条，让背景手绘元素完整通透展示）
  const float header_bottom = visible_size.height - 116.0f;
  const float footer_height = 60.0f;

  // 标题与副标题（Georgia 衬线标题 + 投影，直接清晰浮于背景之上）
  auto* title =
      Label::createWithSystemFont("CHOOSE YOUR KITCHEN", "Georgia", 42);
  title->setPosition(center_x, origin.y + visible_size.height - 44.0f);
  title->setTextColor(Color4B(255, 216, 118, 255));
  title->enableShadow(Color4B(0, 0, 0, 210), Size(0, -3), 3);
  addChild(title, 2);

  auto* subtitle = Label::createWithSystemFont(
      "Each level has its own layout, target, and order mix.", "Trebuchet MS",
      18);
  subtitle->setPosition(center_x, origin.y + visible_size.height - 90.0f);
  subtitle->setTextColor(Color4B(236, 232, 222, 245));
  subtitle->enableShadow(Color4B(0, 0, 0, 190), Size(0, -2), 2);
  addChild(subtitle, 2);

  // 1P / 2P 模式切换横幅（y = 518 .. 588，高度 70px，两行文字上下错开 30px）
  const float strip_half_w = 370.0f;
  const float strip_bottom = origin.y + header_bottom - 86.0f;
  const float strip_top = origin.y + header_bottom - 16.0f;
  auto* mode_strip = DrawNode::create();
  mode_strip->drawSolidRect(Vec2(center_x - strip_half_w, strip_bottom),
                            Vec2(center_x + strip_half_w, strip_top),
                            Color4F(0.14f, 0.20f, 0.27f, 0.86f));
  mode_strip->drawRect(Vec2(center_x - strip_half_w, strip_bottom),
                       Vec2(center_x + strip_half_w, strip_top),
                       Color4F(0.42f, 0.78f, 0.94f, 0.78f));
  addChild(mode_strip, 2);

  mode_toggle_label_ = Label::createWithSystemFont("MODE", "Trebuchet MS", 18);
  mode_toggle_btn_ = MenuItemLabel::create(
      mode_toggle_label_,
      CC_CALLBACK_1(LevelSelectScene::OnTogglePlayerMode, this));
  mode_toggle_btn_->setAnchorPoint(Vec2(0.5f, 0.5f));
  mode_toggle_btn_->setPosition(center_x, strip_top - 23.0f);
  auto* mode_menu = Menu::create(mode_toggle_btn_, nullptr);
  mode_menu->setPosition(Vec2::ZERO);
  addChild(mode_menu, 4);

  controls_preview_label_ = Label::createWithSystemFont("", "Trebuchet MS", 14);
  controls_preview_label_->setPosition(center_x, strip_bottom + 18.0f);
  controls_preview_label_->setTextColor(Color4B(206, 220, 232, 255));
  addChild(controls_preview_label_, 3);
  RefreshModeBanner();

  // 两张关卡卡片（y = 92 .. 492，高度 400px，卡片内部每一行均留足间距）
  const auto level_one = GetLevelPresentation(1);
  const auto level_two = GetLevelPresentation(2);
  const auto level_one_config =
      restaurant::LoadLevel(restaurant::LevelId::kStreetKitchen);
  const auto level_two_config =
      restaurant::LoadLevel(restaurant::LevelId::kTwinIsland);
  const float card_width = 460.0f;
  const float card_bottom = origin.y + footer_height + 32.0f;
  const float card_top = strip_bottom - 26.0f;
  const float left_x = center_x - 260.0f;
  const float right_x = center_x + 260.0f;

  auto add_card = [&](const LevelPresentation& level,
                      const restaurant::LevelConfig& config, float card_cx,
                      const Color4B& accent) {
    const Color4F accent_f4(accent.r / 255.0f, accent.g / 255.0f,
                            accent.b / 255.0f, accent.a / 255.0f);
    auto* card = DrawNode::create();
    const Vec2 lower(card_cx - card_width * 0.5f, card_bottom);
    const Vec2 upper(card_cx + card_width * 0.5f, card_top);
    card->drawSolidRect(lower, upper, Color4F(0.11f, 0.15f, 0.20f, 0.88f));
    card->drawRect(lower, upper, accent_f4);
    card->drawSolidRect(Vec2(lower.x, upper.y - 7.0f),
                        Vec2(upper.x, upper.y), accent_f4);
    card->drawSolidCircle(Vec2(upper.x - 42.0f, upper.y - 42.0f), 22.0f, 0, 24,
                          Color4F(accent.r / 255.0f, accent.g / 255.0f,
                                  accent.b / 255.0f, 0.18f));
    card->drawCircle(Vec2(upper.x - 42.0f, upper.y - 42.0f), 22.0f, 0, 24,
                     false, accent_f4);
    addChild(card, 2);

    auto* number = Label::createWithSystemFont(
        level.id < 10 ? "0" + std::to_string(level.id)
                      : std::to_string(level.id),
        "Georgia", 19);
    number->setPosition(upper.x - 42.0f, upper.y - 42.0f);
    number->setTextColor(accent);
    addChild(number, 3);

    auto* level_tag = Label::createWithSystemFont(
        "LEVEL " + std::to_string(level.id), "Trebuchet MS", 16);
    level_tag->setAnchorPoint(Vec2(0.0f, 1.0f));
    level_tag->setPosition(lower.x + 26.0f, upper.y - 24.0f);
    level_tag->setTextColor(accent);
    addChild(level_tag, 3);

    auto* name = Label::createWithSystemFont(level.name, "Georgia", 28);
    name->setAnchorPoint(Vec2(0.0f, 1.0f));
    name->setPosition(lower.x + 26.0f, upper.y - 54.0f);
    name->setTextColor(Color4B(252, 250, 246, 255));
    addChild(name, 3);

    auto* description =
        Label::createWithSystemFont(level.subtitle, "Trebuchet MS", 17);
    description->setAnchorPoint(Vec2(0.0f, 1.0f));
    description->setPosition(lower.x + 26.0f, upper.y - 98.0f);
    description->setDimensions(card_width - 52.0f, 70.0f);
    description->setVerticalAlignment(TextVAlignment::TOP);
    description->setTextColor(Color4B(198, 208, 218, 255));
    addChild(description, 3);

    auto* order_mix = Label::createWithSystemFont(
        "MENU:  " + level.order_summary, "Trebuchet MS", 16);
    order_mix->setAnchorPoint(Vec2(0.0f, 1.0f));
    order_mix->setPosition(lower.x + 26.0f, lower.y + 168.0f);
    order_mix->setDimensions(card_width - 52.0f, 44.0f);
    order_mix->setVerticalAlignment(TextVAlignment::TOP);
    order_mix->setTextColor(Color4B(242, 210, 134, 255));
    addChild(order_mix, 3);

    auto* goal = Label::createWithSystemFont(
        "TARGET " + std::to_string(config.target_score) + "   |   TIME " +
            std::to_string(static_cast<int>(config.time_limit)) + "s",
        "Trebuchet MS", 17);
    goal->setAnchorPoint(Vec2(0.0f, 1.0f));
    goal->setPosition(lower.x + 26.0f, lower.y + 112.0f);
    goal->setTextColor(Color4B(222, 228, 234, 255));
    addChild(goal, 3);

    // 进入关卡按钮居中对齐，与上方 TARGET 行保持充裕间距
    const float btn_left = lower.x + 26.0f;
    const float btn_right = lower.x + 248.0f;
    const float btn_bottom = lower.y + 24.0f;
    const float btn_top = lower.y + 70.0f;
    auto* enter_panel = DrawNode::create();
    enter_panel->drawSolidRect(Vec2(btn_left, btn_bottom),
                               Vec2(btn_right, btn_top), accent_f4);
    enter_panel->drawSolidRect(Vec2(btn_left + 3.0f, btn_bottom + 3.0f),
                               Vec2(btn_right - 3.0f, btn_top - 3.0f),
                               Color4F(0.10f, 0.14f, 0.18f, 1.0f));
    addChild(enter_panel, 3);

    auto* enter_label =
        Label::createWithSystemFont("PLAY KITCHEN  >", "Trebuchet MS", 19);
    enter_label->setTextColor(Color4B(255, 255, 255, 255));
    auto* enter = MenuItemLabel::create(
        enter_label,
        level.id == 1 ? CC_CALLBACK_1(LevelSelectScene::OnSelectLevelOne, this)
                      : CC_CALLBACK_1(LevelSelectScene::OnSelectLevelTwo, this));
    enter->setAnchorPoint(Vec2(0.5f, 0.5f));
    enter->setPosition((btn_left + btn_right) * 0.5f,
                       (btn_bottom + btn_top) * 0.5f);
    auto* menu = Menu::create(enter, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu, 4);
  };

  add_card(level_one, level_one_config, left_x, Color4B(105, 196, 136, 255));
  add_card(level_two, level_two_config, right_x, Color4B(235, 139, 91, 255));

  // 底部返回按钮与快捷键提示（加投影确保无黑条时依然清晰）
  auto* back_label =
      Label::createWithSystemFont("< BACK TO MENU", "Trebuchet MS", 19);
  back_label->setTextColor(Color4B(245, 240, 232, 255));
  back_label->enableShadow(Color4B(0, 0, 0, 210), Size(0, -2), 2);
  auto* back = MenuItemLabel::create(
      back_label, CC_CALLBACK_1(LevelSelectScene::OnBack, this));
  back->setPosition(origin.x + 125.0f, origin.y + footer_height * 0.5f);
  auto* bottom_menu = Menu::create(back, nullptr);
  bottom_menu->setPosition(Vec2::ZERO);
  addChild(bottom_menu, 3);

  auto* bottom_hint = Label::createWithSystemFont(
      "M / Tab: Switch 1P / 2P     |     1 / 2: Quick Start     |     Esc: Back",
      "Trebuchet MS", 15);
  bottom_hint->setPosition(center_x + 70.0f, origin.y + footer_height * 0.5f);
  bottom_hint->setTextColor(Color4B(238, 232, 220, 240));
  bottom_hint->enableShadow(Color4B(0, 0, 0, 210), Size(0, -2), 2);
  addChild(bottom_hint, 2);

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
      OnBack(nullptr);
    } else if (key == EventKeyboard::KeyCode::KEY_M ||
               key == EventKeyboard::KeyCode::KEY_TAB) {
      OnTogglePlayerMode(nullptr);
    } else if (key == EventKeyboard::KeyCode::KEY_1) {
      OnSelectLevelOne(nullptr);
    } else if (key == EventKeyboard::KeyCode::KEY_2) {
      OnSelectLevelTwo(nullptr);
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);

  return true;
}

void LevelSelectScene::OnSelectLevelOne(Ref*) {
  Director::getInstance()->replaceScene(GameScene::createLevelScene(
      restaurant::LevelId::kStreetKitchen, player_count_));
}

void LevelSelectScene::OnSelectLevelTwo(Ref*) {
  Director::getInstance()->replaceScene(GameScene::createLevelScene(
      restaurant::LevelId::kTwinIsland, player_count_));
}

void LevelSelectScene::OnTogglePlayerMode(Ref*) {
  player_count_ = (player_count_ == 1) ? 2 : 1;
  RefreshModeBanner();
}

void LevelSelectScene::RefreshModeBanner() {
  if (mode_toggle_label_ != nullptr) {
    if (player_count_ == 2) {
      mode_toggle_label_->setString(
          "MODE: 2P LOCAL CO-OP   [ Click or Press M to switch ]");
      mode_toggle_label_->setTextColor(Color4B(120, 235, 255, 255));
    } else {
      mode_toggle_label_->setString(
          "MODE: 1P SOLO   [ Click or Press M for 2P Co-op ]");
      mode_toggle_label_->setTextColor(Color4B(255, 224, 130, 255));
    }
    if (mode_toggle_btn_ != nullptr) {
      mode_toggle_btn_->setContentSize(mode_toggle_label_->getContentSize());
    }
  }
  if (controls_preview_label_ != nullptr) {
    if (player_count_ == 2) {
      controls_preview_label_->setString(
          "P1: WASD + Space/F + Hold E     |     P2: Arrows + Enter/J + Hold K");
    } else {
      controls_preview_label_->setString(
          "Move: WASD / Arrows     |     Interact: Space / J     |     Chop: Hold E / K");
    }
  }
}

void LevelSelectScene::OnBack(Ref*) {
  Director::getInstance()->popScene();
}
