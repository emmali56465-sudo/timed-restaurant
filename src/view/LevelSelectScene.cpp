#include "view/LevelSelectScene.h"

#include <new>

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

  auto* background = LayerColor::create(Color4B(25, 31, 38, 255));
  addChild(background, 0);

  auto* decoration = DrawNode::create();
  decoration->setPosition(origin);
  decoration->drawSolidRect(Vec2(0, visible_size.height * 0.82f),
                            Vec2(visible_size.width, visible_size.height),
                            Color4F(0.12f, 0.16f, 0.20f, 1.0f));
  decoration->drawSolidRect(Vec2(0, 0),
                            Vec2(visible_size.width, visible_size.height * 0.08f),
                            Color4F(0.12f, 0.16f, 0.20f, 1.0f));
  addChild(decoration, 1);

  auto* title = Label::createWithSystemFont("CHOOSE YOUR KITCHEN", "Helvetica", 46);
  title->setPosition(origin.x + visible_size.width * 0.5f,
                     origin.y + visible_size.height * 0.88f);
  title->setTextColor(Color4B(255, 211, 105, 255));
  addChild(title, 2);

  auto* subtitle =
      Label::createWithSystemFont("Each level has its own layout, target, and order mix.",
                                  "Helvetica", 19);
  subtitle->setPosition(origin.x + visible_size.width * 0.5f,
                        origin.y + visible_size.height * 0.80f);
  subtitle->setTextColor(Color4B(196, 205, 214, 255));
  addChild(subtitle, 2);

  const auto level_one = GetLevelPresentation(1);
  const auto level_two = GetLevelPresentation(2);
  const float card_width = 430.0f;
  const float card_height = 300.0f;
  const float card_y = origin.y + visible_size.height * 0.30f;
  const float left_x = origin.x + visible_size.width * 0.27f;
  const float right_x = origin.x + visible_size.width * 0.73f;

  auto add_card = [&](const LevelPresentation& level, float center_x,
                      const Color4B& accent) {
    const Color4F accent_f4(accent.r / 255.0f, accent.g / 255.0f,
                            accent.b / 255.0f, accent.a / 255.0f);
    auto* card = DrawNode::create();
    const Vec2 lower(center_x - card_width * 0.5f, card_y);
    const Vec2 upper(center_x + card_width * 0.5f, card_y + card_height);
    card->drawSolidRect(lower, upper, Color4F(0.16f, 0.21f, 0.26f, 1.0f));
    card->drawRect(lower, upper, accent_f4);
    card->drawSolidRect(Vec2(lower.x, upper.y - 7.0f),
                        Vec2(upper.x, upper.y), accent_f4);
    addChild(card, 2);

    auto* level_tag =
        Label::createWithSystemFont("LEVEL " + std::to_string(level.id),
                                    "Helvetica", 18);
    level_tag->setAnchorPoint(Vec2(0.0f, 1.0f));
    level_tag->setPosition(lower.x + 26.0f, upper.y - 28.0f);
    level_tag->setTextColor(accent);
    addChild(level_tag, 3);

    auto* name = Label::createWithSystemFont(level.name, "Helvetica", 30);
    name->setAnchorPoint(Vec2(0.0f, 1.0f));
    name->setPosition(lower.x + 26.0f, upper.y - 62.0f);
    name->setTextColor(Color4B(250, 250, 250, 255));
    addChild(name, 3);

    auto* description =
        Label::createWithSystemFont(level.subtitle, "Helvetica", 18);
    description->setAnchorPoint(Vec2(0.0f, 1.0f));
    description->setPosition(lower.x + 26.0f, upper.y - 108.0f);
    description->setDimensions(card_width - 52.0f, 48.0f);
    description->setVerticalAlignment(TextVAlignment::TOP);
    description->setTextColor(Color4B(188, 198, 208, 255));
    addChild(description, 3);

    auto* order_mix =
        Label::createWithSystemFont("MENU  " + level.order_summary,
                                    "Helvetica", 17);
    order_mix->setAnchorPoint(Vec2(0.0f, 1.0f));
    order_mix->setPosition(lower.x + 26.0f, lower.y + 92.0f);
    order_mix->setTextColor(Color4B(236, 205, 130, 255));
    addChild(order_mix, 3);

    auto* goal = Label::createWithSystemFont(
        "TARGET " + std::to_string(level.target_score) + "   |   TIME " +
            std::to_string(static_cast<int>(level.duration_seconds)) + "s",
        "Helvetica", 18);
    goal->setAnchorPoint(Vec2(0.0f, 1.0f));
    goal->setPosition(lower.x + 26.0f, lower.y + 62.0f);
    goal->setTextColor(Color4B(215, 222, 230, 255));
    addChild(goal, 3);

    auto* enter_label = Label::createWithSystemFont("ENTER KITCHEN  >", "Helvetica", 21);
    enter_label->setTextColor(Color4B(255, 255, 255, 255));
    auto* enter = MenuItemLabel::create(
        enter_label, level.id == 1
                         ? CC_CALLBACK_1(LevelSelectScene::OnSelectLevelOne, this)
                         : CC_CALLBACK_1(LevelSelectScene::OnSelectLevelTwo, this));
    enter->setAnchorPoint(Vec2(0.0f, 0.0f));
    enter->setPosition(lower.x + 24.0f, lower.y + 18.0f);
    auto* menu = Menu::create(enter, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu, 4);
  };

  add_card(level_one, left_x, Color4B(105, 196, 136, 255));
  add_card(level_two, right_x, Color4B(235, 139, 91, 255));

  auto* back_label = Label::createWithSystemFont("< BACK TO MENU", "Helvetica", 20);
  back_label->setTextColor(Color4B(190, 198, 207, 255));
  auto* back = MenuItemLabel::create(
      back_label, CC_CALLBACK_1(LevelSelectScene::OnBack, this));
  back->setPosition(origin.x + 120.0f, origin.y + 32.0f);
  auto* bottom_menu = Menu::create(back, nullptr);
  bottom_menu->setPosition(Vec2::ZERO);
  addChild(bottom_menu, 3);

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
      OnBack(nullptr);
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
  Director::getInstance()->replaceScene(
      GameScene::createLevelScene(restaurant::LevelId::kStreetKitchen));
}

void LevelSelectScene::OnSelectLevelTwo(Ref*) {
  Director::getInstance()->replaceScene(
      GameScene::createLevelScene(restaurant::LevelId::kTwinIsland));
}

void LevelSelectScene::OnBack(Ref*) {
  Director::getInstance()->popScene();
}
