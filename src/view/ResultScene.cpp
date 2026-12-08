#include "view/ResultScene.h"

#include <new>
#include <string>

#include "view/GameScene.h"
#include "view/LevelCatalog.h"
#include "view/LevelSelectScene.h"
#include "view/MenuScene.h"

USING_NS_CC;

ResultScene* ResultScene::createScene(const GameResult& result) {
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

  const auto level = GetLevelPresentation(result_.level_id);
  const bool passed = result_.score >= result_.target_score;
  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();

  auto* background = LayerColor::create(passed ? Color4B(23, 43, 35, 255)
                                                : Color4B(46, 29, 30, 255));
  addChild(background, 0);

  auto* panel_glow = DrawNode::create();
  panel_glow->setPosition(origin);
  const float glow_width = 760.0f;
  const float glow_height = 470.0f;
  const Vec2 glow_center(visible_size.width * 0.5f, visible_size.height * 0.52f);
  panel_glow->drawSolidRect(
      Vec2(glow_center.x - glow_width * 0.5f, glow_center.y - glow_height * 0.5f),
      Vec2(glow_center.x + glow_width * 0.5f, glow_center.y + glow_height * 0.5f),
      Color4F(passed ? 0.10f : 0.16f, passed ? 0.22f : 0.11f,
              passed ? 0.15f : 0.12f, 1.0f));
  addChild(panel_glow, 1);

  auto* eyebrow = Label::createWithSystemFont(
      level.name + "  |  LEVEL " + std::to_string(result_.level_id),
      "Helvetica", 18);
  eyebrow->setPosition(origin.x + visible_size.width * 0.5f,
                       origin.y + visible_size.height * 0.76f);
  eyebrow->setTextColor(Color4B(198, 207, 214, 255));
  addChild(eyebrow, 2);

  auto* title = Label::createWithSystemFont(
      passed ? "TARGET REACHED" : "TARGET MISSED", "Helvetica", 52);
  title->setPosition(origin.x + visible_size.width * 0.5f,
                     origin.y + visible_size.height * 0.67f);
  title->setTextColor(passed ? Color4B(127, 222, 154, 255)
                             : Color4B(241, 126, 118, 255));
  addChild(title, 2);

  auto* score =
      Label::createWithSystemFont(std::to_string(result_.score), "Helvetica", 72);
  score->setPosition(origin.x + visible_size.width * 0.5f,
                     origin.y + visible_size.height * 0.50f);
  score->setTextColor(Color4B(255, 218, 121, 255));
  addChild(score, 2);

  auto* score_caption = Label::createWithSystemFont(
      "FINAL SCORE  /  TARGET " + std::to_string(result_.target_score),
      "Helvetica", 20);
  score_caption->setPosition(origin.x + visible_size.width * 0.5f,
                             origin.y + visible_size.height * 0.41f);
  score_caption->setTextColor(Color4B(203, 212, 220, 255));
  addChild(score_caption, 2);

  const std::string stats =
      "Completed  " + std::to_string(result_.completed_orders) +
      "     Expired  " + std::to_string(result_.expired_orders) +
      "     Wrong/Burnt  " + std::to_string(result_.wrong_serves);
  auto* stats_label = Label::createWithSystemFont(stats, "Helvetica", 19);
  stats_label->setPosition(origin.x + visible_size.width * 0.5f,
                           origin.y + visible_size.height * 0.34f);
  stats_label->setTextColor(Color4B(190, 199, 207, 255));
  addChild(stats_label, 2);

  auto* replay_label = Label::createWithSystemFont("REPLAY LEVEL", "Helvetica", 24);
  replay_label->setTextColor(Color4B(255, 255, 255, 255));
  auto* replay = MenuItemLabel::create(
      replay_label, CC_CALLBACK_1(ResultScene::OnReplay, this));
  replay->setPosition(origin.x + visible_size.width * 0.39f,
                      origin.y + visible_size.height * 0.23f);

  MenuItemLabel* next = nullptr;
  if (passed && result_.level_id < 2) {
    auto* next_label = Label::createWithSystemFont("NEXT LEVEL", "Helvetica", 24);
    next_label->setTextColor(Color4B(255, 218, 121, 255));
    next = MenuItemLabel::create(
        next_label, CC_CALLBACK_1(ResultScene::OnNextLevel, this));
    next->setPosition(origin.x + visible_size.width * 0.50f,
                      origin.y + visible_size.height * 0.23f);
  }

  auto* menu_label = Label::createWithSystemFont("MAIN MENU", "Helvetica", 22);
  menu_label->setTextColor(Color4B(196, 205, 213, 255));
  auto* menu = MenuItemLabel::create(
      menu_label, CC_CALLBACK_1(ResultScene::OnReturnMenu, this));
  menu->setPosition(origin.x + (next ? visible_size.width * 0.61f
                                    : visible_size.width * 0.50f),
                    origin.y + visible_size.height * 0.23f);

  auto* actions = Menu::create(replay, next, menu, nullptr);
  actions->setPosition(Vec2::ZERO);
  addChild(actions, 3);

  auto* hint = Label::createWithSystemFont(
      next ? "R  Replay     Enter  Next level     Esc  Main menu"
           : "R  Replay     Esc  Main menu",
      "Helvetica", 17);
  hint->setPosition(origin.x + visible_size.width * 0.5f,
                    origin.y + visible_size.height * 0.13f);
  hint->setTextColor(Color4B(150, 161, 171, 255));
  addChild(hint, 2);

  auto* keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
    if (key == EventKeyboard::KeyCode::KEY_R) {
      OnReplay(nullptr);
    } else if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
      OnReturnMenu(nullptr);
    } else if ((key == EventKeyboard::KeyCode::KEY_ENTER ||
                key == EventKeyboard::KeyCode::KEY_SPACE) &&
               result_.score >= result_.target_score && result_.level_id < 2) {
      OnNextLevel(nullptr);
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
  return true;
}

void ResultScene::OnReplay(Ref*) {
  const auto level = result_.level_id == 2
                         ? restaurant::LevelId::kTwinIsland
                         : restaurant::LevelId::kStreetKitchen;
  Director::getInstance()->replaceScene(GameScene::createLevelScene(level));
}

void ResultScene::OnNextLevel(Ref*) {
  Director::getInstance()->replaceScene(
      GameScene::createLevelScene(restaurant::LevelId::kTwinIsland));
}

void ResultScene::OnReturnMenu(Ref*) {
  Director::getInstance()->replaceScene(MenuScene::createScene([] {
    return static_cast<Scene*>(LevelSelectScene::createScene());
  }));
}
