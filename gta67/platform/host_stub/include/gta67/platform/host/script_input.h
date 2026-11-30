#pragma once

// Entrada por guion: secuencia de PadStates para tests deterministas.

#include <cstddef>
#include <vector>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class ScriptInput : public hal::IInput {
 public:
  void push(const hal::PadState& p1, const hal::PadState& p2 = {},
            const hal::SystemKeys& s = {});
  void poll(hal::PadState& pad1, hal::PadState& pad2, hal::SystemKeys& sys) override;
  std::size_t remaining() const;

 private:
  struct Frame {
    hal::PadState p1, p2;
    hal::SystemKeys sys;
  };
  std::vector<Frame> frames_;
  std::size_t idx_ = 0;
};

}  // namespace platform
}  // namespace gta67
