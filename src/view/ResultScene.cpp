#include "view/ResultScene.h"

#include <algorithm>
#include <new>
#include <string>

#include "view/GameScene.h"
#include "view/LevelCatalog.h"
#include "view/LevelSelectScene.h"
#include "view/MenuScene.h"

USING_NS_CC;

ResultScene* ResultScene::createScene(const restaurant::GameResult& result) {
  auto* scene = new (std::nothrow) ResultScene();
  if (scene) {
    scene->result_ = result;
    if (scene->init()) {
      scene->autorelease();
      return scene;
    }
  }

  CC_SAFE_DELETE(scene);
  return nullptr;
}

bool ResultScene::init() {
  if (!Scene::init()) {
    return false;
  }

  const int level_number =
      result_.level == restaurant::LevelId::kTwinIsland ? 2 : 1;
  const auto level = GetLevelPresentation(level_number);
  const bool passed = result_.cleared;
  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();

  auto* background = LayerColor::create(passed ? Color4B(23, 43, 35, 255)
                                                : Color4B(46, 29, 30, 255));
  addChild(background, 0);

  auto* bg_sprite = Sprite::create("backgrounds/result_bg.png");
  if (bg_sprite == nullptr) {
    bg_sprite = Sprite::create("Resources/backgrounds/result_bg.png");
  }
  if (bg_sprite != nullptr) {
    const auto content = bg_sprite->getContentSize();
    const float scale = std::max(visible_size.width / content.width,
                                 visible_size.height / content.height);
    bg_sprite->setScale(scale);
    bg_sprite->setPosition(origin.x + visible_size.width * 0.5f,
                           origin.y + visible_size.height * 0.5f);
    addChild(bg_sprite, 0);

    auto* scrim = LayerColor::create(passed ? Color4B(14, 28, 22, 105)
                                            : Color4B(34, 18, 18, 118));
    addChild(scrim, 0);
  }

  auto* panel_glow = DrawNode::create();
  panel_glow->setPosition(origin);
  const float glow_width = 760.0f;
  const float glow_height = 490.0f;
  const Vec2 glow_center(visible_size.width * 0.5f, visible_size.height * 0.52f);
  panel_glow->drawSolidRect(
      Vec2(glow_center.x - glow_width * 0.5f, glow_center.y - glow_height * 0.5f),
      Vec2(glow_center.x + glow_width * 0.5f, glow_center.y + glow_height * 0.5f),
      Color4F(passed ? 0.09f : 0.15f, passed ? 0.19f : 0.10f,
              passed ? 0.14f : 0.11f, 0.82f));
  panel_glow->drawRect(
      Vec2(glow_center.x - glow_width * 0.5f, glow_center.y - glow_height * 0.5f),
      Vec2(glow_center.x + glow_width * 0.5f, glow_center.y + glow_height * 0.5f),
      Color4F(0.95f, 0.76f, 0.38f, 0.55f));
  addChild(panel_glow, 1);

  auto* eyebrow = Label::createWithSystemFont(
      level.name + "  |  LEVEL " + std::to_string(level_number) +
          (result_.player_count >= 2 ? "  |  2P CO-OP" : ""),
      "Trebuchet MS", 18);
  eyebrow->setPosition(origin.x + visible_size.width * 0.5f,
                       origin.y + visible_size.height * 0.77f);
  eyebrow->setTextColor(Color4B(210, 218, 224, 255));
  addChild(eyebrow, 2);

  auto* title = Label::createWithSystemFont(
      passed ? "TARGET REACHED" : "TARGET MISSED", "Georgia", 50);
  title->setPosition(origin.x + visible_size.width * 0.5f,
                     origin.y + visible_size.height * 0.68f);
  title->setTextColor(passed ? Color4B(127, 222, 154, 255)
                             : Color4B(241, 126, 118, 255));
  title->enableShadow(Color4B(0, 0, 0, 180), Size(0, -3), 2);
  addChild(title, 2);

  auto* score =
      Label::createWithSystemFont(std::to_string(result_.score), "Georgia", 72);
  score->setPosition(origin.x + visible_size.width * 0.5f,
                     origin.y + visible_size.height * 0.53f);
  score->setTextColor(Color4B(255, 218, 121, 255));
  score->enableShadow(Color4B(0, 0, 0, 170), Size(0, -3), 2);
  addChild(score, 2);

  auto* score_caption = Label::createWithSystemFont(
      "FINAL SCORE  /  TARGET " + std::to_string(result_.target_score),
      "Trebuchet MS", 19);
  score_caption->setPosition(origin.x + visible_size.width * 0.5f,
                             origin.y + visible_size.height * 0.44f);
  score_caption->setTextColor(Color4B(214, 222, 230, 255));
  addChild(score_caption, 2);

  auto* combo_badge = DrawNode::create();
  combo_badge->setPosition(origin);
  combo_badge->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 220.0f,
           visible_size.height * 0.355f),
      Vec2(visible_size.width * 0.5f + 220.0f,
           visible_size.height * 0.405f),
      Color4F(0.95f, 0.73f, 0.30f, 0.13f));
  combo_badge->drawRect(
      Vec2(visible_size.width * 0.5f - 220.0f,
           visible_size.height * 0.355f),
      Vec2(visible_size.width * 0.5f + 220.0f,
           visible_size.height * 0.405f),
      Color4F(0.95f, 0.73f, 0.30f, 0.70f));
  addChild(combo_badge, 2);

  const std::string combo_stats =
      "BEST COMBO  x" + std::to_string(result_.max_combo) +
      "          COMBO BONUS  +" + std::to_string(result_.combo_bonus);
  auto* combo_stats_label =
      Label::createWithSystemFont(combo_stats, "Trebuchet MS", 18);
  combo_stats_label->setPosition(origin.x + visible_size.width * 0.5f,
                                 origin.y + visible_size.height * 0.38f);
  combo_stats_label->setTextColor(Color4B(255, 218, 121, 255));
  addChild(combo_stats_label, 3);

  const std::string stats =
      "SERVED  " + std::to_string(result_.completed) +
      "     EXPIRED  " + std::to_string(result_.expired) +
      "     MISTAKES  " + std::to_string(result_.wrong);
  auto* stats_label = Label::createWithSystemFont(stats, "Trebuchet MS", 19);
  stats_label->setPosition(origin.x + visible_size.width * 0.5f,
                           origin.y + visible_size.height * 0.305f);
  stats_label->setTextColor(Color4B(206, 214, 222, 255));
  addChild(stats_label, 2);

  const int score_gap = std::max(0, result_.target_score - result_.score);
  const std::string target_note =
      passed ? "TARGET CLEARED  |  SURPLUS +" +
                   std::to_string(result_.score - result_.target_score)
             : "POINTS TO TARGET  " + std::to_string(score_gap);
  auto* target_note_label =
      Label::createWithSystemFont(target_note, "Trebuchet MS", 15);
  target_note_label->setPosition(origin.x + visible_size.width * 0.5f,
                                 origin.y + visible_size.height * 0.265f);
  target_note_label->setTextColor(passed ? Color4B(127, 222, 154, 255)
                                         : Color4B(241, 126, 118, 255));
  addChild(target_note_label, 2);

  auto* replay_label =
      Label::createWithSystemFont("REPLAY LEVEL", "Trebuchet MS", 24);
  replay_label->setTextColor(Color4B(255, 255, 255, 255));
  replay_label->enableShadow(Color4B(0, 0, 0, 170), Size(0, -2), 1);
  auto* replay = MenuItemLabel::create(
      replay_label, CC_CALLBACK_1(ResultScene::OnReplay, this));
  replay->setPosition(origin.x + visible_size.width * 0.39f,
                      origin.y + visible_size.height * 0.19f);

  MenuItemLabel* next = nullptr;
  if (passed && result_.level == restaurant::LevelId::kStreetKitchen) {
    auto* next_label =
        Label::createWithSystemFont("NEXT LEVEL", "Trebuchet MS", 24);
    next_label->setTextColor(Color4B(255, 218, 121, 255));
    next_label->enableShadow(Color4B(0, 0, 0, 170), Size(0, -2), 1);
    next = MenuItemLabel::create(
        next_label, CC_CALLBACK_1(ResultScene::OnNextLevel, this));
    next->setPosition(origin.x + visible_size.width * 0.50f,
                      origin.y + visible_size.height * 0.19f);
  }

  auto* menu_label =
      Label::createWithSystemFont("MAIN MENU", "Trebuchet MS", 22);
  menu_label->setTextColor(Color4B(216, 222, 228, 255));
  menu_label->enableShadow(Color4B(0, 0, 0, 170), Size(0, -2), 1);
  auto* menu = MenuItemLabel::create(
      menu_label, CC_CALLBACK_1(ResultScene::OnReturnMenu, this));
  menu->setPosition(origin.x + (next ? visible_size.width * 0.61f
                                    : visible_size.width * 0.50f),
                    origin.y + visible_size.height * 0.19f);

  auto* actions = Menu::create(replay, next, menu, nullptr);
  actions->setPosition(Vec2::ZERO);
  addChild(actions, 3);

  auto* hint = Label::createWithSystemFont(
      next ? "R  Replay     Enter  Next level     Esc  Main menu"
           : "R  Replay     Esc  Main menu",
      "Trebuchet MS", 17);
  hint->setPosition(origin.x + visible_size.width * 0.5f,
                    origin.y + visible_size.height * 0.09f);
  hint->setTextColor(Color4B(234, 226, 212, 240));
  hint->enableShadow(Color4B(0, 0, 0, 200), Size(0, -2), 2);
  addChild(hint, 2);

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (key == EventKeyboard::KeyCode::KEY_R) {
      OnReplay(nullptr);
    } else if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
      OnReturnMenu(nullptr);
    } else if ((key == EventKeyboard::KeyCode::KEY_ENTER ||
                key == EventKeyboard::KeyCode::KEY_SPACE) &&
               result_.cleared &&
               result_.level == restaurant::LevelId::kStreetKitchen) {
      OnNextLevel(nullptr);
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
  return true;
}

void ResultScene::OnReplay(Ref*) {
  Director::getInstance()->replaceScene(
      GameScene::createLevelScene(result_.level, result_.player_count));
}

void ResultScene::OnNextLevel(Ref*) {
  Director::getInstance()->replaceScene(GameScene::createLevelScene(
      restaurant::LevelId::kTwinIsland, result_.player_count));
}

void ResultScene::OnReturnMenu(Ref*) {
  Director::getInstance()->replaceScene(MenuScene::createScene([] {
    return static_cast<Scene*>(LevelSelectScene::createScene());
  }));
}
