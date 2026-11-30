#include "gta67/platform/host/script_input.h"

namespace gta67 {
namespace platform {

void ScriptInput::push(const hal::PadState& p1, const hal::PadState& p2, const hal::SystemKeys& s) {
  frames_.push_back(Frame{p1, p2, s});
}

void ScriptInput::poll(hal::PadState& pad1, hal::PadState& pad2, hal::SystemKeys& sys) {
  if (frames_.empty()) {
    pad1 = hal::PadState{};
    pad2 = hal::PadState{};
    sys = hal::SystemKeys{};
    return;
  }
  const Frame& f = frames_[idx_];
  pad1 = f.p1;
  pad2 = f.p2;
  sys = f.sys;
  if (idx_ + 1 < frames_.size()) ++idx_;  // retiene el último
}

std::size_t ScriptInput::remaining() const {
  return frames_.empty() ? 0 : frames_.size() - idx_;
}

}  // namespace platform
}  // namespace gta67
