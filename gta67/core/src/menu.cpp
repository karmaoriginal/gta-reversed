#include "gta67/ui/menu.h"

namespace gta67 {
namespace ui {

Menu::Menu(std::string title) : title_(std::move(title)) {}

void Menu::setItems(std::vector<std::string> items) {
  items_ = std::move(items);
  selected_ = 0;
}

int Menu::update(bool up, bool down, bool confirm) {
  if (items_.empty()) return -1;
  if (up) {
    selected_ = (selected_ + static_cast<int>(items_.size()) - 1) % items_.size();
  }
  if (down) {
    selected_ = (selected_ + 1) % items_.size();
  }
  if (confirm) return selected_;
  return -1;
}

void Menu::render(Hud& hud) const {
  const int cx = static_cast<int>(hud.canvasW()) / 2;
  hud.text(cx - static_cast<int>(title_.size()) * 6, 60, title_, 0xFFFFFFFFu, 2);
  for (std::size_t i = 0; i < items_.size(); ++i) {
    const int y = 110 + static_cast<int>(i) * 24;
    const std::string line = (static_cast<int>(i) == selected_ ? "> " : "  ") + items_[i];
    hud.text(cx - static_cast<int>(line.size()) * 6, y, line,
             static_cast<int>(i) == selected_ ? 0xFFFF33FFu : 0xFFFFFFFFu, 2);
  }
}

}  // namespace ui
}  // namespace gta67
