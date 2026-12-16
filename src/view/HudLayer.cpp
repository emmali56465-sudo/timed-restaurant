#include "view/HudLayer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

USING_NS_CC;

namespace {

Color4F IngredientColor(restaurant::IngredientType type) {
  switch (type) {
    case restaurant::IngredientType::kLettuce:
      return Color4F(0.37f, 0.72f, 0.35f, 1.0f);
    case restaurant::IngredientType::kTomato:
      return Color4F(0.91f, 0.31f, 0.24f, 1.0f);
    case restaurant::IngredientType::kBeef:
      return Color4F(0.69f, 0.31f, 0.24f, 1.0f);
    case restaurant::IngredientType::kBun:
      return Color4F(0.88f, 0.65f, 0.31f, 1.0f);
    case restaurant::IngredientType::kPotato:
      return Color4F(0.80f, 0.66f, 0.40f, 1.0f);
  }
  return Color4F::GRAY;
}

std::string ShortIngredientName(restaurant::IngredientType type) {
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
  return "?";
}

std::string ShortStateName(restaurant::IngredientState state) {
  switch (state) {
    case restaurant::IngredientState::kRaw:
      return "RAW";
    case restaurant::IngredientState::kChopped:
      return "CUT";
    case restaurant::IngredientState::kCooked:
      return "COOK";
    case restaurant::IngredientState::kBurnt:
      return "BURNT";
  }
  return "?";
}

Color4B EventColor(restaurant::EventType type) {
  switch (type) {
    case restaurant::EventType::kOrderCompleted:
      return Color4B(126, 225, 153, 255);
    case restaurant::EventType::kOrderExpired:
      return Color4B(255, 180, 91, 255);
    case restaurant::EventType::kItemBurnt:
    case restaurant::EventType::kFeedbackWarning:
      return Color4B(255, 116, 108, 255);
    case restaurant::EventType::kOrderSpawned:
      return Color4B(122, 190, 244, 255);
    case restaurant::EventType::kLevelFinished:
      return Color4B(255, 218, 121, 255);
  }
  return Color4B::WHITE;
}

}  // namespace

bool HudLayer::init() {
  if (!Layer::init()) {
    return false;
  }

  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  constexpr float kBarHeight = kTopBarHeight;

  auto* bar = LayerColor::create(Color4B(20, 25, 31, 242), visible_size.width,
                                 kBarHeight);
  bar->setAnchorPoint(Vec2::ZERO);
  bar->setPosition(origin.x, origin.y + visible_size.height - kBarHeight);
  addChild(bar, 0);

  auto* divider = DrawNode::create();
  divider->setPosition(origin);
  divider->drawSolidRect(
      Vec2(0.0f, visible_size.height - kBarHeight - 3.0f),
      Vec2(visible_size.width, visible_size.height - kBarHeight),
      Color4F(0.95f, 0.73f, 0.30f, 1.0f));
  addChild(divider, 1);

  score_label_ = Label::createWithSystemFont("SCORE  0", "Helvetica", 25);
  score_label_->setAnchorPoint(Vec2(0.0f, 0.5f));
  score_label_->setPosition(origin.x + 20.0f,
                            origin.y + visible_size.height - 26.0f);
  score_label_->setTextColor(Color4B(255, 211, 105, 255));
  addChild(score_label_, 2);

  level_label_ = Label::createWithSystemFont("CORNER BISTRO", "Helvetica", 17);
  level_label_->setAnchorPoint(Vec2(0.0f, 0.5f));
  level_label_->setPosition(origin.x + 20.0f,
                            origin.y + visible_size.height - 55.0f);
  level_label_->setTextColor(Color4B(229, 233, 238, 255));
  addChild(level_label_, 2);

  target_label_ = Label::createWithSystemFont("TARGET  400", "Helvetica", 15);
  target_label_->setAnchorPoint(Vec2(0.0f, 0.5f));
  target_label_->setPosition(origin.x + 20.0f,
                             origin.y + visible_size.height - 78.0f);
  target_label_->setTextColor(Color4B(160, 171, 182, 255));
  addChild(target_label_, 2);

  timer_label_ = Label::createWithSystemFont("02:00", "Helvetica", 32);
  timer_label_->setPosition(origin.x + visible_size.width * 0.5f,
                            origin.y + visible_size.height - 28.0f);
  timer_label_->setTextColor(Color4B::WHITE);
  addChild(timer_label_, 2);

  auto* timer_caption = Label::createWithSystemFont("LEVEL TIME", "Helvetica", 12);
  timer_caption->setPosition(origin.x + visible_size.width * 0.5f,
                             origin.y + visible_size.height - 53.0f);
  timer_caption->setTextColor(Color4B(154, 164, 174, 255));
  addChild(timer_caption, 2);

  // Keep the combo status in the top bar so it remains visible while the
  // player is moving and does not compete with the order cards below.
  combo_badge_ = Node::create();
  combo_badge_->setPosition(origin.x + visible_size.width - 228.0f,
                            origin.y + visible_size.height - 52.0f);
  auto* combo_background = DrawNode::create();
  combo_background->drawSolidRect(Vec2::ZERO, Vec2(150.0f, 44.0f),
                                  Color4F(0.10f, 0.14f, 0.18f, 0.98f));
  combo_background->drawRect(Vec2::ZERO, Vec2(150.0f, 44.0f),
                             Color4F(0.95f, 0.73f, 0.30f, 0.75f));
  combo_badge_->addChild(combo_background, 0);
  combo_label_ = Label::createWithSystemFont("COMBO READY", "Helvetica", 16);
  combo_label_->setPosition(75.0f, 28.0f);
  combo_label_->setTextColor(Color4B(255, 211, 105, 255));
  combo_badge_->addChild(combo_label_, 1);
  best_combo_label_ = Label::createWithSystemFont("BEST x0", "Helvetica", 11);
  best_combo_label_->setPosition(75.0f, 10.0f);
  best_combo_label_->setTextColor(Color4B(164, 176, 187, 255));
  combo_badge_->addChild(best_combo_label_, 1);
  addChild(combo_badge_, 2);
  SetCombo(0, 0);

  auto* pause_label = Label::createWithSystemFont("II", "Helvetica", 25);
  pause_label->setTextColor(Color4B(245, 245, 245, 255));
  pause_button_ = MenuItemLabel::create(
      pause_label, CC_CALLBACK_1(HudLayer::OnPausePressed, this));
  pause_button_->setPosition(origin.x + visible_size.width - 34.0f,
                             origin.y + visible_size.height - 34.0f);
  auto* top_menu = Menu::create(pause_button_, nullptr);
  top_menu->setPosition(Vec2::ZERO);
  addChild(top_menu, 3);

  hint_label_ = Label::createWithSystemFont(
      "WASD Move | Space Interact | Hold E/K: prep | P/Esc: pause",
      "Helvetica", 16);
  hint_label_->setAnchorPoint(Vec2(0.0f, 0.0f));
  hint_label_->setPosition(origin.x + 18.0f, origin.y + 22.0f);
  hint_label_->setTextColor(Color4B(232, 236, 240, 230));
  addChild(hint_label_, 5);

  order_cards_left_ = origin.x + 258.0f;
  order_cards_bottom_ = origin.y + visible_size.height - 137.0f;
  const float available_width = visible_size.width - 258.0f - 74.0f;
  order_card_width_ = std::min(
      210.0f, (available_width - order_card_gap_ * (kMaxOrderCards - 1)) /
                  kMaxOrderCards);
  BuildOrderCards();

  no_orders_label_ = Label::createWithSystemFont(
      "WAITING FOR THE NEXT ORDER...", "Helvetica", 16);
  no_orders_label_->setPosition(
      origin.x + 258.0f +
          (visible_size.width - 258.0f - 74.0f) * 0.5f,
      order_cards_bottom_ + order_card_height_ * 0.5f);
  no_orders_label_->setTextColor(Color4B(142, 153, 164, 255));
  addChild(no_orders_label_, 3);

  toast_background_ = DrawNode::create();
  toast_background_->setPosition(origin);
  toast_background_->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 340.0f,
           visible_size.height * 0.45f - 25.0f),
      Vec2(visible_size.width * 0.5f + 340.0f,
           visible_size.height * 0.45f + 25.0f),
      Color4F(0.06f, 0.08f, 0.10f, 0.90f));
  toast_background_->setVisible(false);
  addChild(toast_background_, 30);

  toast_label_ = Label::createWithSystemFont("", "Helvetica", 23);
  toast_label_->setPosition(origin.x + visible_size.width * 0.5f,
                            origin.y + visible_size.height * 0.45f);
  toast_label_->setWidth(650.0f);
  toast_label_->setHorizontalAlignment(TextHAlignment::CENTER);
  toast_label_->setVisible(false);
  addChild(toast_label_, 31);

  BuildPauseOverlay();
  return true;
}

void HudLayer::SetScore(int score) {
  if (score_label_) {
    score_label_->setString("SCORE  " + std::to_string(score));
  }
}

void HudLayer::SetCombo(int current_combo, int max_combo) {
  if (!combo_label_ || !best_combo_label_) {
    return;
  }

  const bool changed = displayed_combo_ != current_combo;
  combo_label_->setString(current_combo > 0
                              ? "COMBO x" + std::to_string(current_combo)
                              : "COMBO READY");
  combo_label_->setTextColor(
      current_combo >= 2 ? Color4B(255, 211, 105, 255)
                         : Color4B(197, 211, 221, 255));
  best_combo_label_->setString("BEST x" + std::to_string(max_combo));

  if (changed && current_combo >= 2 && current_combo > displayed_combo_) {
    combo_label_->stopAllActions();
    combo_label_->setScale(1.0f);
    combo_label_->runAction(Sequence::create(
        ScaleTo::create(0.08f, 1.20f), ScaleTo::create(0.16f, 1.0f), nullptr));
    combo_badge_->stopAllActions();
    combo_badge_->setScale(1.0f);
    combo_badge_->runAction(Sequence::create(
        ScaleTo::create(0.08f, 1.04f), ScaleTo::create(0.16f, 1.0f), nullptr));
  }
  displayed_combo_ = current_combo;
}

void HudLayer::SetHint(const std::string& hint) {
  if (hint_label_) {
    hint_label_->setString(hint);
  }
}

void HudLayer::SetLevelHeader(int level_id, const std::string& level_name,
                              int target_score) {
  if (level_label_) {
    level_label_->setString("LEVEL " + std::to_string(level_id) + "  " +
                            level_name);
  }
  if (target_label_) {
    target_label_->setString("TARGET  " + std::to_string(target_score));
  }
}

void HudLayer::SetLevelTimer(float remaining_seconds, float total_seconds) {
  if (!timer_label_) {
    return;
  }

  const int remaining =
      std::max(0, static_cast<int>(std::ceil(remaining_seconds)));
  const int minutes = remaining / 60;
  const int seconds = remaining % 60;
  char buffer[16] = {};
  std::snprintf(buffer, sizeof(buffer), "%02d:%02d", minutes, seconds);
  timer_label_->setString(buffer);

  const float ratio =
      total_seconds > 0.0f
          ? std::clamp(remaining_seconds / total_seconds, 0.0f, 1.0f)
          : 0.0f;
  if (ratio <= 0.20f) {
    timer_label_->setTextColor(Color4B(255, 105, 98, 255));
  } else if (ratio <= 0.40f) {
    timer_label_->setTextColor(Color4B(255, 190, 88, 255));
  } else {
    timer_label_->setTextColor(Color4B::WHITE);
  }
}

void HudLayer::SetOrders(const std::vector<restaurant::Order>& orders,
                         const restaurant::RecipeBook& recipe_book) {
  const int visible_count =
      std::min(static_cast<int>(orders.size()), kMaxOrderCards);
  if (no_orders_label_) {
    no_orders_label_->setVisible(visible_count == 0);
  }

  for (int i = 0; i < kMaxOrderCards; ++i) {
    cards_[i].root->setVisible(i < visible_count);
    if (i < visible_count) {
      UpdateOrderCard(i, recipe_book, orders[i]);
    }
  }
}

void HudLayer::BindEventBus(restaurant::GameEventBus& event_bus) {
  event_bus.Subscribe(
      [this](const restaurant::GameEvent& event) { HandleGameEvent(event); });
}

void HudLayer::ShowPauseOverlay(bool visible) {
  if (!pause_overlay_) {
    return;
  }
  pause_overlay_->setVisible(visible);
  if (visible) {
    pause_overlay_->setLocalZOrder(100);
  }
}

bool HudLayer::IsPauseOverlayVisible() const {
  return pause_overlay_ && pause_overlay_->isVisible();
}

void HudLayer::SetPauseRequestHandler(std::function<void()> handler) {
  on_pause_ = std::move(handler);
}

void HudLayer::SetResumeRequestHandler(std::function<void()> handler) {
  on_resume_ = std::move(handler);
}

void HudLayer::SetRestartRequestHandler(std::function<void()> handler) {
  on_restart_ = std::move(handler);
}

void HudLayer::SetLevelSelectRequestHandler(std::function<void()> handler) {
  on_level_select_ = std::move(handler);
}

void HudLayer::SetLevelFinishedHandler(std::function<void()> handler) {
  on_level_finished_ = std::move(handler);
}

void HudLayer::BuildOrderCards() {
  for (int i = 0; i < kMaxOrderCards; ++i) {
    auto& card = cards_[i];
    card.root = Node::create();
    card.root->setContentSize(Size(order_card_width_, order_card_height_));
    card.root->setPosition(Vec2(order_cards_left_ +
                                    i * (order_card_width_ + order_card_gap_),
                                order_cards_bottom_));
    card.root->setVisible(false);
    addChild(card.root, 4);

    auto* background = DrawNode::create();
    background->drawSolidRect(
        Vec2::ZERO, Vec2(order_card_width_, order_card_height_),
        Color4F(0.13f, 0.17f, 0.21f, 0.98f));
    card.root->addChild(background, 0);

    card.accent_strip = DrawNode::create();
    card.root->addChild(card.accent_strip, 1);

    card.title = Label::createWithSystemFont("DISH", "Helvetica", 15);
    card.title->setAnchorPoint(Vec2(0.0f, 1.0f));
    card.title->setPosition(9.0f, order_card_height_ - 12.0f);
    card.title->setWidth(order_card_width_ - 58.0f);
    card.title->setHorizontalAlignment(TextHAlignment::LEFT);
    card.title->setOverflow(Label::Overflow::SHRINK);
    card.title->setTextColor(Color4B(247, 248, 249, 255));
    card.root->addChild(card.title, 2);

    card.time = Label::createWithSystemFont("65s", "Helvetica", 14);
    card.time->setAnchorPoint(Vec2(1.0f, 1.0f));
    card.time->setPosition(order_card_width_ - 9.0f,
                           order_card_height_ - 12.0f);
    card.time->setTextColor(Color4B(255, 211, 105, 255));
    card.root->addChild(card.time, 2);

    card.ingredient_icons = DrawNode::create();
    card.ingredient_icons->setPosition(10.0f, 45.0f);
    card.root->addChild(card.ingredient_icons, 2);

    card.ingredient_names =
        Label::createWithSystemFont("", "Helvetica", 12);
    card.ingredient_names->setAnchorPoint(Vec2(0.0f, 0.5f));
    card.ingredient_names->setPosition(12.0f, 29.0f);
    card.ingredient_names->setTextColor(Color4B(190, 200, 209, 255));
    card.root->addChild(card.ingredient_names, 2);

    card.prep = Label::createWithSystemFont("", "Helvetica", 10);
    card.prep->setAnchorPoint(Vec2(0.0f, 0.5f));
    card.prep->setPosition(12.0f, 15.0f);
    card.prep->setWidth(order_card_width_ - 24.0f);
    card.prep->setHorizontalAlignment(TextHAlignment::LEFT);
    card.prep->setTextColor(Color4B(150, 161, 172, 255));
    card.root->addChild(card.prep, 2);

    card.progress_bar = DrawNode::create();
    card.progress_bar->setPosition(10.0f, 5.0f);
    card.root->addChild(card.progress_bar, 2);
  }
}

void HudLayer::UpdateOrderCard(int index,
                               const restaurant::RecipeBook& recipe_book,
                               const restaurant::Order& order) {
  auto& card = cards_[index];
  const auto* recipe = recipe_book.FindById(order.recipe_id);
  const std::string recipe_name =
      recipe ? recipe->name : restaurant::ToString(order.recipe_id);
  if (card.accent_strip) {
    card.accent_strip->clear();
    const Color4F border_color =
        order.is_takeout ? Color4F(0.24f, 0.84f, 0.94f, 0.95f)
                         : Color4F(0.36f, 0.41f, 0.46f, 1.0f);
    const Color4F strip_color =
        order.is_takeout ? Color4F(0.24f, 0.84f, 0.94f, 1.0f)
                         : Color4F(0.96f, 0.73f, 0.30f, 1.0f);
    card.accent_strip->drawRect(
        Vec2::ZERO, Vec2(order_card_width_, order_card_height_), border_color);
    card.accent_strip->drawSolidRect(
        Vec2(0.0f, order_card_height_ - 4.0f),
        Vec2(order_card_width_, order_card_height_), strip_color);
  }
  card.title->setString("#" + std::to_string(order.order_id) +
                        (order.is_takeout ? " [TO-GO] " : "  ") + recipe_name);
  card.title->setTextColor(order.is_takeout ? Color4B(148, 244, 255, 255)
                                            : Color4B(247, 248, 249, 255));

  const float seconds = std::max(0.0f, order.remaining_time);
  card.time->setString(std::to_string(static_cast<int>(std::ceil(seconds))) + "s");
  const float ratio = order.GetTimeRatio();
  if (ratio <= 0.20f) {
    card.time->setTextColor(Color4B(255, 100, 94, 255));
  } else if (ratio <= 0.40f) {
    card.time->setTextColor(Color4B(255, 183, 78, 255));
  } else {
    card.time->setTextColor(Color4B(255, 218, 121, 255));
  }

  card.ingredient_icons->clear();
  std::string ingredient_names;
  if (recipe) {
    const auto& specs = recipe->required_ingredients;
    for (std::size_t i = 0; i < specs.size(); ++i) {
      const float x = static_cast<float>(i) * 21.0f + 6.0f;
      card.ingredient_icons->drawSolidCircle(
          Vec2(x, 0.0f), 6.0f, 0.0f, 16, IngredientColor(specs[i].type));
      if (specs[i].state == restaurant::IngredientState::kChopped) {
        card.ingredient_icons->drawLine(Vec2(x - 3.0f, 3.0f),
                                        Vec2(x + 3.0f, -3.0f),
                                        Color4F(1.0f, 1.0f, 1.0f, 0.9f));
      } else if (specs[i].state == restaurant::IngredientState::kCooked) {
        card.ingredient_icons->drawCircle(
            Vec2(x, 0.0f), 3.0f, 0.0f, 8, false,
            Color4F(1.0f, 0.9f, 0.55f, 1.0f));
      }
      if (!ingredient_names.empty()) {
        ingredient_names += "  ";
      }
      ingredient_names += ShortIngredientName(specs[i].type) + " " +
                          ShortStateName(specs[i].state);
    }
    const float icon_width = static_cast<float>(specs.size() * 21 + 8);
    card.ingredient_names->setPosition(icon_width + 2.0f, 45.0f);
  }
  card.ingredient_names->setString(ingredient_names);
  const std::string base_prep =
      recipe ? recipe->prep_summary : "Unavailable recipe";
  card.prep->setString(order.is_takeout ? base_prep + " -> PACK +30"
                                        : base_prep);
  card.prep->setTextColor(order.is_takeout ? Color4B(126, 224, 240, 255)
                                           : Color4B(150, 161, 172, 255));

  const float bar_width = order_card_width_ - 20.0f;
  card.progress_bar->clear();
  card.progress_bar->drawSolidRect(Vec2::ZERO, Vec2(bar_width, 4.0f),
                                   Color4F(0.22f, 0.25f, 0.28f, 1.0f));
  Color4F fill(0.35f, 0.77f, 0.42f, 1.0f);
  if (ratio <= 0.20f) {
    fill = Color4F(0.94f, 0.30f, 0.25f, 1.0f);
  } else if (ratio <= 0.40f) {
    fill = Color4F(0.96f, 0.67f, 0.24f, 1.0f);
  }
  card.progress_bar->drawSolidRect(
      Vec2::ZERO, Vec2(bar_width * std::clamp(ratio, 0.0f, 1.0f), 4.0f),
      fill);
}

void HudLayer::ShowToast(const std::string& message, const Color4B& color,
                         float duration) {
  if (!toast_label_ || !toast_background_) {
    return;
  }

  toast_label_->stopAllActions();
  toast_background_->stopAllActions();
  toast_label_->setString(message);
  toast_label_->setTextColor(color);
  toast_label_->setOpacity(255);
  toast_background_->setOpacity(255);
  toast_label_->setVisible(true);
  toast_background_->setVisible(true);

  auto make_fade_action = [duration]() {
    return Sequence::create(
        DelayTime::create(std::max(0.15f, duration)), FadeOut::create(0.30f),
        Hide::create(), nullptr);
  };
  toast_label_->runAction(make_fade_action());
  toast_background_->runAction(make_fade_action());
}

void HudLayer::BuildPauseOverlay() {
  const auto visible_size = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();

  pause_overlay_ =
      LayerColor::create(Color4B(7, 10, 13, 210), visible_size.width,
                         visible_size.height);
  pause_overlay_->setAnchorPoint(Vec2::ZERO);
  pause_overlay_->setPosition(origin);
  pause_overlay_->setVisible(false);
  addChild(pause_overlay_, 100);

  auto* panel = LayerColor::create(Color4B(27, 34, 41, 255), 430.0f, 360.0f);
  panel->setAnchorPoint(Vec2::ZERO);
  panel->setPosition(visible_size.width * 0.5f - 215.0f,
                     visible_size.height * 0.5f - 180.0f);
  pause_overlay_->addChild(panel, 1);

  auto* panel_accent = DrawNode::create();
  panel_accent->setPosition(origin);
  panel_accent->drawRect(
      Vec2(visible_size.width * 0.5f - 215.0f,
           visible_size.height * 0.5f - 180.0f),
      Vec2(visible_size.width * 0.5f + 215.0f,
           visible_size.height * 0.5f + 180.0f),
      Color4F(0.95f, 0.73f, 0.30f, 0.65f));
  panel_accent->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 215.0f,
           visible_size.height * 0.5f + 175.0f),
      Vec2(visible_size.width * 0.5f + 215.0f,
           visible_size.height * 0.5f + 180.0f),
      Color4F(0.95f, 0.73f, 0.30f, 1.0f));
  pause_overlay_->addChild(panel_accent, 1);

  auto* eyebrow = Label::createWithSystemFont("KITCHEN ON HOLD", "Helvetica", 13);
  eyebrow->setPosition(visible_size.width * 0.5f, visible_size.height * 0.655f);
  eyebrow->setTextColor(Color4B(152, 166, 178, 255));
  pause_overlay_->addChild(eyebrow, 2);

  auto* title = Label::createWithSystemFont("PAUSED", "Helvetica", 40);
  title->setPosition(visible_size.width * 0.5f, visible_size.height * 0.61f);
  title->setTextColor(Color4B(255, 218, 121, 255));
  pause_overlay_->addChild(title, 2);

  auto* caption = Label::createWithSystemFont(
      "Level, orders, and station timers are frozen.", "Helvetica", 16);
  caption->setPosition(visible_size.width * 0.5f, visible_size.height * 0.56f);
  caption->setTextColor(Color4B(180, 192, 202, 255));
  pause_overlay_->addChild(caption, 2);

  auto* button_backing = DrawNode::create();
  button_backing->setPosition(origin);
  button_backing->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 155.0f,
           visible_size.height * 0.425f),
      Vec2(visible_size.width * 0.5f + 155.0f,
           visible_size.height * 0.475f),
      Color4F(0.95f, 0.73f, 0.30f, 0.95f));
  button_backing->drawSolidRect(
      Vec2(visible_size.width * 0.5f - 150.0f,
           visible_size.height * 0.43f),
      Vec2(visible_size.width * 0.5f + 150.0f,
           visible_size.height * 0.47f),
      Color4F(0.12f, 0.16f, 0.20f, 1.0f));
  for (float y : {visible_size.height * 0.325f,
                  visible_size.height * 0.235f}) {
    button_backing->drawSolidRect(
        Vec2(visible_size.width * 0.5f - 155.0f, y - 22.0f),
        Vec2(visible_size.width * 0.5f + 155.0f, y + 22.0f),
        Color4F(0.18f, 0.23f, 0.28f, 1.0f));
    button_backing->drawRect(
        Vec2(visible_size.width * 0.5f - 155.0f, y - 22.0f),
        Vec2(visible_size.width * 0.5f + 155.0f, y + 22.0f),
        Color4F(0.40f, 0.47f, 0.53f, 0.80f));
  }
  pause_overlay_->addChild(button_backing, 2);

  auto* continue_label = Label::createWithSystemFont("CONTINUE", "Helvetica", 26);
  continue_label->setTextColor(Color4B(255, 255, 255, 255));
  continue_button_ = MenuItemLabel::create(
      continue_label, CC_CALLBACK_1(HudLayer::OnContinuePressed, this));
  continue_button_->setPosition(visible_size.width * 0.5f,
                                visible_size.height * 0.45f);

  auto* restart_label =
      Label::createWithSystemFont("RESTART LEVEL", "Helvetica", 23);
  restart_label->setTextColor(Color4B(205, 214, 222, 255));
  restart_button_ = MenuItemLabel::create(
      restart_label, CC_CALLBACK_1(HudLayer::OnRestartPressed, this));
  restart_button_->setPosition(visible_size.width * 0.5f,
                               visible_size.height * 0.325f);

  auto* select_label = Label::createWithSystemFont(
      "RETURN TO LEVEL SELECT", "Helvetica", 21);
  select_label->setTextColor(Color4B(205, 214, 222, 255));
  level_select_button_ = MenuItemLabel::create(
      select_label, CC_CALLBACK_1(HudLayer::OnLevelSelectPressed, this));
  level_select_button_->setPosition(visible_size.width * 0.5f,
                                    visible_size.height * 0.235f);

  auto* menu = Menu::create(continue_button_, restart_button_,
                            level_select_button_, nullptr);
  menu->setPosition(Vec2::ZERO);
  pause_overlay_->addChild(menu, 3);

  auto* keyboard_hint =
      Label::createWithSystemFont("P / Esc to resume", "Helvetica", 15);
  keyboard_hint->setPosition(visible_size.width * 0.5f,
                             visible_size.height * 0.18f);
  keyboard_hint->setTextColor(Color4B(125, 137, 148, 255));
  pause_overlay_->addChild(keyboard_hint, 2);

  auto* touch_listener = EventListenerTouchOneByOne::create();
  touch_listener->setSwallowTouches(true);
  touch_listener->onTouchBegan = [this](Touch*, Event*) {
    return pause_overlay_ && pause_overlay_->isVisible();
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(touch_listener,
                                                           pause_overlay_);
}

void HudLayer::HandleGameEvent(const restaurant::GameEvent& event) {
  if (event.type == restaurant::EventType::kOrderSpawned) {
    return;
  }

  ShowToast(event.message, EventColor(event.type),
            event.type == restaurant::EventType::kLevelFinished ? 1.0f : 1.35f);

  if (event.type == restaurant::EventType::kLevelFinished &&
      on_level_finished_) {
    on_level_finished_();
  }
}

void HudLayer::OnPausePressed(Ref*) {
  if (on_pause_) {
    on_pause_();
  }
}

void HudLayer::OnContinuePressed(Ref*) {
  if (on_resume_) {
    on_resume_();
  }
}

void HudLayer::OnRestartPressed(Ref*) {
  if (on_restart_) {
    on_restart_();
  }
}

void HudLayer::OnLevelSelectPressed(Ref*) {
  if (on_level_select_) {
    on_level_select_();
  }
}
