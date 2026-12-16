#include "view/MenuScene.h"

#include <algorithm>
#include <new>
#include <utility>

USING_NS_CC;

MenuScene* MenuScene::createScene(SceneFactory start_game_factory) {
  auto* scene = new (std::nothrow) MenuScene();
  if (scene && scene->init()) {
    scene->start_game_factory_ = std::move(start_game_factory);
    scene->autorelease();
    return scene;
  }

  CC_SAFE_DELETE(scene);
  return nullptr;
}

bool MenuScene::init() {
  if (!Scene::init()) {
    return false;
  }

  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();

  auto* bg = LayerColor::create(Color4B(16, 21, 27, 255));
  addChild(bg, 0);

  auto* bg_sprite = Sprite::create("backgrounds/menu_bg.png");
  if (bg_sprite == nullptr) {
    bg_sprite = Sprite::create("Resources/backgrounds/menu_bg.png");
  }
  if (bg_sprite != nullptr) {
    const auto content = bg_sprite->getContentSize();
    const float scale = std::max(visible_size.width / content.width,
                                 visible_size.height / content.height);
    bg_sprite->setScale(scale);
    bg_sprite->setPosition(origin.x + visible_size.width * 0.5f,
                           origin.y + visible_size.height * 0.5f);
    addChild(bg_sprite, 0);

    auto* scrim = LayerColor::create(Color4B(14, 18, 22, 90));
    addChild(scrim, 0);
  }

  const float panel_width = std::min(780.0f, visible_size.width - 160.0f);
  const float panel_height = 420.0f;
  auto* panel = DrawNode::create();
  panel->setPosition(origin);
  const Vec2 panel_min(visible_size.width * 0.5f - panel_width * 0.5f,
                       visible_size.height * 0.54f - panel_height * 0.5f);
  const Vec2 panel_max(visible_size.width * 0.5f + panel_width * 0.5f,
                       visible_size.height * 0.54f + panel_height * 0.5f);
  panel->drawSolidRect(panel_min, panel_max,
                       Color4F(0.09f, 0.12f, 0.16f, 0.78f));
  panel->drawRect(panel_min, panel_max,
                  Color4F(0.95f, 0.73f, 0.30f, 0.68f));
  panel->drawSolidRect(Vec2(panel_min.x, panel_max.y - 5.0f),
                       Vec2(panel_max.x, panel_max.y),
                       Color4F(0.95f, 0.73f, 0.30f, 1.0f));
  addChild(panel, 1);

  auto* eyebrow = Label::createWithSystemFont(
      "C++17  /  COCOS2D-X 4.0  /  TWO KITCHENS", "Trebuchet MS", 15);
  eyebrow->setPosition(origin.x + visible_size.width * 0.5f,
                       origin.y + visible_size.height * 0.70f);
  eyebrow->setTextColor(Color4B(176, 190, 202, 255));
  addChild(eyebrow, 2);

  auto* title = Label::createWithSystemFont("TIMED RESTAURANT", "Georgia", 56);
  title->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height * 0.61f));
  title->setTextColor(Color4B(255, 214, 112, 255));
  title->enableShadow(Color4B(0, 0, 0, 185), Size(0, -3), 3);
  addChild(title, 2);

  auto* subtitle = Label::createWithSystemFont(
      "Prep, cook, plate, and serve before the clock runs out.",
      "Trebuchet MS", 20);
  subtitle->setPosition(origin.x + visible_size.width * 0.5f,
                        origin.y + visible_size.height * 0.53f);
  subtitle->setTextColor(Color4B(218, 224, 230, 255));
  addChild(subtitle, 2);

  auto* feature_strip = DrawNode::create();
  feature_strip->setPosition(origin);
  feature_strip->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 295.0f,
           visible_size.height * 0.445f),
      Vec2(visible_size.width * 0.5f + 295.0f,
           visible_size.height * 0.485f),
      Color4F(0.20f, 0.27f, 0.33f, 0.72f));
  addChild(feature_strip, 2);
  auto* features = Label::createWithSystemFont(
      "2 KITCHENS   |   4 RECIPES   |   TAKEOUT & COMBO   |   1P / 2P CO-OP",
      "Trebuchet MS", 15);
  features->setPosition(origin.x + visible_size.width * 0.5f,
                        origin.y + visible_size.height * 0.465f);
  features->setTextColor(Color4B(230, 235, 240, 255));
  addChild(features, 3);

  auto* button_panel = DrawNode::create();
  button_panel->setPosition(origin);
  button_panel->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 170.0f,
           visible_size.height * 0.345f),
      Vec2(visible_size.width * 0.5f + 170.0f,
           visible_size.height * 0.405f),
      Color4F(0.95f, 0.73f, 0.30f, 1.0f));
  button_panel->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 164.0f,
           visible_size.height * 0.351f),
      Vec2(visible_size.width * 0.5f + 164.0f,
           visible_size.height * 0.399f),
      Color4F(0.12f, 0.16f, 0.20f, 1.0f));
  addChild(button_panel, 2);

  auto* start_label = Label::createWithSystemFont("SELECT LEVEL", "Trebuchet MS", 28);
  start_label->setTextColor(Color4B(255, 214, 112, 255));
  auto* start_button =
      MenuItemLabel::create(start_label, CC_CALLBACK_1(MenuScene::OnStartGame, this));
  start_button->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height * 0.375f));

  auto* exit_label = Label::createWithSystemFont("QUIT GAME", "Trebuchet MS", 19);
  exit_label->setTextColor(Color4B(190, 200, 210, 255));
  auto* exit_button = MenuItemLabel::create(exit_label, CC_CALLBACK_1(MenuScene::OnExitGame, this));
  exit_button->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height * 0.285f));

  auto* menu = Menu::create(start_button, exit_button, nullptr);
  menu->setPosition(Vec2::ZERO);
  addChild(menu, 2);

  auto* keyboard_listener = EventListenerKeyboard::create();
  keyboard_listener->onKeyPressed = [this](EventKeyboard::KeyCode key_code, Event*) {
    if (key_code == EventKeyboard::KeyCode::KEY_ESCAPE) {
      OnExitGame(nullptr);
    } else if (key_code == EventKeyboard::KeyCode::KEY_ENTER ||
               key_code == EventKeyboard::KeyCode::KEY_SPACE) {
      OnStartGame(nullptr);
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard_listener, this);

  auto* footer = Label::createWithSystemFont(
      "WASD / ARROWS TO MOVE     |     SPACE TO INTERACT     |     P / ESC TO PAUSE",
      "Trebuchet MS", 15);
  footer->setPosition(origin.x + visible_size.width * 0.5f,
                      origin.y + visible_size.height * 0.055f);
  footer->setTextColor(Color4B(236, 228, 214, 240));
  footer->enableShadow(Color4B(0, 0, 0, 200), Size(0, -2), 2);
  addChild(footer, 2);

  return true;
}

void MenuScene::OnStartGame(Ref*) {
  if (!start_game_factory_) {
    if (auto* old = getChildByName("menu-warning")) {
      old->removeFromParent();
    }

    const auto visible_size = Director::getInstance()->getVisibleSize();
    const auto origin = Director::getInstance()->getVisibleOrigin();
    auto* warning =
        Label::createWithSystemFont("Level selection is not connected yet.",
                                    "Trebuchet MS", 20);
    warning->setName("menu-warning");
    warning->setTextColor(Color4B(255, 100, 100, 255));
    warning->setPosition(
        Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height * 0.18f));
    addChild(warning, 3);
    return;
  }

  auto* next_scene = start_game_factory_();
  if (next_scene) {
    Director::getInstance()->pushScene(next_scene);
  }
}

void MenuScene::OnExitGame(Ref*) { Director::getInstance()->end(); }
