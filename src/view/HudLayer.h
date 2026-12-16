#pragma once

#include <functional>
#include <string>
#include <vector>

#include "cocos2d.h"
#include "core/Order.h"
#include "core/Recipe.h"
#include "core/Types.h"

class HudLayer : public cocos2d::Layer {
 public:
  CREATE_FUNC(HudLayer);
  bool init() override;

  static constexpr float kTopBarHeight = 146.0f;
  static float GetTopBarHeight() { return kTopBarHeight; }

  void SetScore(int score);
  void SetCombo(int current_combo, int max_combo);
  void SetHint(const std::string& hint);
  void SetLevelHeader(int level_id, const std::string& level_name,
                      int target_score);
  void SetLevelTimer(float remaining_seconds, float total_seconds);

  // The order engine owns the data; the HUD only renders the current snapshot.
  void SetOrders(const std::vector<restaurant::Order>& orders,
                 const restaurant::RecipeBook& recipe_book);

  // event_bus must outlive this layer. A fresh GameScene/HUD pair is created on
  // restart, so listeners never need to be migrated between level runs.
  void BindEventBus(restaurant::GameEventBus& event_bus);

  void ShowPauseOverlay(bool visible);
  bool IsPauseOverlayVisible() const;

  void SetPauseRequestHandler(std::function<void()> handler);
  void SetResumeRequestHandler(std::function<void()> handler);
  void SetRestartRequestHandler(std::function<void()> handler);
  void SetLevelSelectRequestHandler(std::function<void()> handler);
  void SetLevelFinishedHandler(std::function<void()> handler);

 private:
  static constexpr int kMaxOrderCards = 4;

  struct OrderCard {
    cocos2d::Node* root = nullptr;
    cocos2d::DrawNode* accent_strip = nullptr;
    cocos2d::DrawNode* ingredient_icons = nullptr;
    cocos2d::DrawNode* progress_bar = nullptr;
    cocos2d::Label* title = nullptr;
    cocos2d::Label* ingredient_names = nullptr;
    cocos2d::Label* prep = nullptr;
    cocos2d::Label* time = nullptr;
  };

  void BuildOrderCards();
  void UpdateOrderCard(int index, const restaurant::RecipeBook& recipe_book,
                       const restaurant::Order& order);
  void ShowToast(const std::string& message, const cocos2d::Color4B& color,
                 float duration = 1.35f);
  void BuildPauseOverlay();
  void HandleGameEvent(const restaurant::GameEvent& event);
  void OnPausePressed(cocos2d::Ref* sender);
  void OnContinuePressed(cocos2d::Ref* sender);
  void OnRestartPressed(cocos2d::Ref* sender);
  void OnLevelSelectPressed(cocos2d::Ref* sender);

  cocos2d::Label* score_label_ = nullptr;
  cocos2d::Node* combo_badge_ = nullptr;
  cocos2d::Label* combo_label_ = nullptr;
  cocos2d::Label* best_combo_label_ = nullptr;
  cocos2d::Label* hint_label_ = nullptr;
  cocos2d::Label* level_label_ = nullptr;
  cocos2d::Label* target_label_ = nullptr;
  cocos2d::Label* timer_label_ = nullptr;
  cocos2d::Label* no_orders_label_ = nullptr;
  cocos2d::Label* toast_label_ = nullptr;
  cocos2d::DrawNode* toast_background_ = nullptr;
  cocos2d::LayerColor* pause_overlay_ = nullptr;
  cocos2d::MenuItemLabel* pause_button_ = nullptr;
  cocos2d::MenuItemLabel* continue_button_ = nullptr;
  cocos2d::MenuItemLabel* restart_button_ = nullptr;
  cocos2d::MenuItemLabel* level_select_button_ = nullptr;
  OrderCard cards_[kMaxOrderCards];

  float order_card_width_ = 196.0f;
  float order_card_height_ = 84.0f;
  float order_card_gap_ = 8.0f;
  float order_cards_left_ = 0.0f;
  float order_cards_bottom_ = 0.0f;
  int displayed_combo_ = -1;

  std::function<void()> on_pause_;
  std::function<void()> on_resume_;
  std::function<void()> on_restart_;
  std::function<void()> on_level_select_;
  std::function<void()> on_level_finished_;
};
