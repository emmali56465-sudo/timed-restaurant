#include "view/HudLayer.h"

USING_NS_CC;

bool HudLayer::init() {
  if (!Layer::init()) {
    return false;
  }

  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  constexpr float kBarHeight = 64.0f;

  auto* bar = LayerColor::create(Color4B(24, 28, 34, 235), visible_size.width, kBarHeight);
  bar->setAnchorPoint(Vec2::ZERO);
  bar->setPosition(origin.x, origin.y + visible_size.height - kBarHeight);
  addChild(bar, 0);

  score_label_ = Label::createWithSystemFont("Score: 0", "Helvetica", 26);
  score_label_->setAnchorPoint(Vec2(0.0f, 0.5f));
  score_label_->setPosition(origin.x + 24.0f, origin.y + visible_size.height - kBarHeight * 0.5f);
  score_label_->setTextColor(Color4B(255, 211, 105, 255));
  addChild(score_label_, 1);

  hint_label_ = Label::createWithSystemFont("WASD Move | Space Interact", "Helvetica", 20);
  hint_label_->setAnchorPoint(Vec2(1.0f, 0.5f));
  hint_label_->setPosition(origin.x + visible_size.width - 24.0f,
                           origin.y + visible_size.height - kBarHeight * 0.5f);
  hint_label_->setTextColor(Color4B(235, 235, 235, 255));
  addChild(hint_label_, 1);

  return true;
}

void HudLayer::SetScore(int score) {
  if (score_label_) {
    score_label_->setString("Score: " + std::to_string(score));
  }
}

void HudLayer::SetHint(const std::string& hint) {
  if (hint_label_) {
    hint_label_->setString(hint);
  }
}