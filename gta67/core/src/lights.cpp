#include "gta67/gfx/lights.h"

#include <cmath>

namespace gta67 {
namespace gfx {

bool LightManager::addPoint(const PointLight& l) {
  if (points_.size() >= kMaxPointLights) return false;
  points_.push_back(l);
  return true;
}

bool LightManager::addSpot(const SpotLight& l) {
  if (spots_.size() >= kMaxSpotLights) return false;
  spots_.push_back(l);
  return true;
}

void LightManager::clear() {
  points_.clear();
  spots_.clear();
}

void DayNightCycle::set(float hour, float hoursPerSecond) {
  state_.hour = hour;
  speed_ = hoursPerSecond;
  recompute();
}

void DayNightCycle::update(float dtSec) {
  if (speed_ == 0.0f) return;
  state_.hour += speed_ * dtSec;
  while (state_.hour >= 24.0f) state_.hour -= 24.0f;
  while (state_.hour < 0.0f) state_.hour += 24.0f;
  recompute();
}

void DayNightCycle::recompute() {
  const float h = state_.hour;
  // Elevación solar simplificada: pico al mediodía, bajo el horizonte de noche.
  const float t = (h - 6.0f) / 12.0f;  // 0 amanecer .. 1 atardecer
  const float elev = std::sin(t * math::kPi);  // >0 de día
  const float dayF = math::clampf(elev * 3.0f, 0.0f, 1.0f);
  const float duskF = math::clampf(1.0f - std::fabs(elev) * 4.0f, 0.0f, 1.0f) *
                      (elev > -0.05f ? 1.0f : 0.0f);
  state_.nightFactor = 1.0f - dayF;

  const float azim = math::degToRad(90.0f + t * 180.0f);
  const float ce = std::cos(std::asin(math::clampf(elev, -1.0f, 1.0f)));
  math::Vec3f sunDir{ce * std::cos(azim), elev, ce * std::sin(azim)};
  sunDir = math::normalized(sunDir);
  state_.sun.direction = {-sunDir.x, -sunDir.y, -sunDir.z};
  state_.sun.intensity = dayF * 1.2f + duskF * 0.3f;
  // Cálido al amanecer/atardecer, blanco al mediodía.
  state_.sun.color = math::lerp(math::Vec3f{1.0f, 0.45f, 0.2f}, math::Vec3f{1, 1, 1}, dayF);
  state_.ambient = math::lerp(math::Vec3f{0.05f, 0.06f, 0.12f}, math::Vec3f{0.25f, 0.27f, 0.32f},
                              dayF);
  state_.skyTop = math::lerp(math::Vec3f{0.02f, 0.03f, 0.08f}, math::Vec3f{0.25f, 0.45f, 0.9f},
                             dayF);
  state_.skyBottom = math::lerp(math::Vec3f{0.05f, 0.05f, 0.1f},
                                math::lerp(math::Vec3f{1.0f, 0.6f, 0.35f},
                                           math::Vec3f{0.7f, 0.8f, 0.9f}, dayF),
                                math::clampf(dayF + duskF, 0.0f, 1.0f));
}

}  // namespace gfx
}  // namespace gta67
