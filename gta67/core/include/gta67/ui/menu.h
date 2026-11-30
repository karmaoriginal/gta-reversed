#pragma once

// Menú simple (título/pausa): navegación con flancos + render en el HUD.

#include <string>
#include <vector>

#include "gta67/ui/hud.h"

namespace gta67 {
namespace ui {

class Menu {
 public:
  explicit Menu(std::string title = "");

  void setItems(std::vector<std::string> items);
  // Flancos (true solo el frame que se pulsa). Devuelve índice confirmado o -1.
  int update(bool up, bool down, bool confirm);
  int selected() const { return selected_; }
  const std::string& title() const { return title_; }
  std::size_t count() const { return items_.size(); }

  void render(Hud& hud) const;

 private:
  std::string title_;
  std::vector<std::string> items_;
  int selected_ = 0;
};

}  // namespace ui
}  // namespace gta67
