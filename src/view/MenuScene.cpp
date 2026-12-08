#include "view/MenuScene.h"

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

  auto* bg = LayerColor::create(Color4B(34, 40, 49, 255));
  addChild(bg, 0);

  auto* title = Label::createWithSystemFont("Timed Restaurant", "Helvetica", 56);
  title->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height * 0.68f));
  title->setTextColor(Color4B(255, 211, 105, 255));
  addChild(title, 1);

  auto* start_label = Label::createWithSystemFont("SELECT LEVEL", "Helvetica", 30);
  start_label->setTextColor(Color4B(255, 255, 255, 255));
  auto* start_button =
      MenuItemLabel::create(start_label, CC_CALLBACK_1(MenuScene::OnStartGame, this));
  start_button->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height * 0.42f));

  auto* exit_label = Label::createWithSystemFont("QUIT", "Helvetica", 28);
  exit_label->setTextColor(Color4B(190, 190, 190, 255));
  auto* exit_button = MenuItemLabel::create(exit_label, CC_CALLBACK_1(MenuScene::OnExitGame, this));
  exit_button->setPosition(
      Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height * 0.28f));

  auto* menu = Menu::create(start_button, exit_button, nullptr);
  menu->setPosition(Vec2::ZERO);
  addChild(menu, 2);

  auto* keyboard_listener = EventListenerKeyboard::create();
  keyboard_listener->onKeyPressed = [this](EventKeyboard::KeyCode key_code, Event*) {
    if (key_code == EventKeyboard::KeyCode::KEY_ESCAPE) {
      OnExitGame(nullptr);
    }
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard_listener, this);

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
                                    "Helvetica", 20);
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
