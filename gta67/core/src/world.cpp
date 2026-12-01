#include "gta67/world/world.h"

#include <cmath>

#include "gta67/world/prims.h"

namespace gta67 {
namespace world {
namespace {

// PRNG determinista (splitmix64) — idéntico en todas las plataformas.
class Rng {
 public:
  explicit Rng(std::uint64_t s) : s_(s) {}
  std::uint64_t next() {
    std::uint64_t z = (s_ += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  }
  float range(float lo, float hi) {
    return lo + (hi - lo) * ((next() >> 11) * (1.0f / 9007199254740992.0f));
  }

 private:
  std::uint64_t s_;
};

std::uint64_t mixSeed(std::uint64_t seed, SectorCoord c) {
  std::uint64_t z = seed + static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.x)) * 0x9E3779B1ull +
                    static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.z)) * 0x85EBCA77ull;
  z ^= z >> 29;
  z *= 0xC2B2AE3D27D4EB4Full;
  z ^= z >> 32;
  return z;
}

}  // namespace

World::World(res::ResourceManager* res, res::StreamingManager* sm, std::uint64_t seed)
    : res_(res), sm_(sm), seed_(seed), unitBox_(makeBoxMesh(1.0f, 1.0f, 1.0f)) {
  (void)res_;
  auto paint = [](gfx::Material& m, float r, float g, float b, float rough = 0.9f) {
    m.albedo = {r, g, b, 1.0f};
    m.roughness = rough;
  };
  paint(palette_.ground, 0.23f, 0.23f, 0.26f);    // asfalto
  paint(palette_.sidewalk, 0.55f, 0.55f, 0.58f);  // acera
  paint(palette_.roadLine, 0.85f, 0.78f, 0.45f);  // línea central
  const float fac[8][3] = {
      {0.62f, 0.33f, 0.26f},  // ladrillo
      {0.72f, 0.62f, 0.46f},  // arena
      {0.60f, 0.60f, 0.63f},  // hormigón
      {0.40f, 0.48f, 0.58f},  // pizarra azul
      {0.50f, 0.52f, 0.36f},  // oliva
      {0.68f, 0.43f, 0.30f},  // terracota
      {0.78f, 0.74f, 0.66f},  // crema
      {0.36f, 0.36f, 0.41f},  // carbón
  };
  for (int i = 0; i < 8; ++i) paint(palette_.facade[i], fac[i][0], fac[i][1], fac[i][2]);
}

void World::setLoadRadius(int r) {
  if (r < 0) r = 0;
  if (r > 4) r = 4;
  loadRadius_ = r;
}

World::Sector World::buildSector(SectorCoord c) {
  Sector s;
  s.coord = c;
  const math::Vec3f org = sectorOrigin(c);
  Rng rng(mixSeed(seed_, c));

  // Suelo del sector: losa fina con la cara superior en y=0.
  {
    StaticObject g;
    g.ground = true;
    g.tag = 0;  // asfalto
    const math::Mat4f t = math::Mat4f::translation({org.x, -1.0f, org.z});
    const math::Mat4f sc = math::Mat4f::scaling({kSectorSize, 1.0f, kSectorSize});
    g.transform = t * sc;
    g.boundRadius = std::sqrt(kSectorSize * kSectorSize * 0.5f + 1.0f);
    s.objects.push_back(g);
  }

  // Líneas centrales de calle (tercios de sector: bandas libres de ~8 m).
  // 4 tiras finas por sector; las de un eje van 4 cm más altas para no pelear
  // en Z en los cruces. Solo visual (detail: se omiten a lo lejos).
  {
    constexpr float kSt0 = kSectorSize / 3.0f, kSt1 = 2.0f * kSectorSize / 3.0f;
    constexpr float kMid = kSectorSize * 0.5f;
    const float off[2] = {kSt0, kSt1};
    for (int k = 0; k < 2; ++k) {
      StaticObject lx;
      lx.tag = 10;
      lx.detail = true;
      lx.transform = math::Mat4f::translation({org.x + off[k], 0.0f, org.z + kMid}) *
                     math::Mat4f::scaling({0.3f, 0.04f, kSectorSize});
      lx.boundRadius = kSectorSize * 0.5f + 1.0f;
      s.objects.push_back(lx);
      StaticObject lz;
      lz.tag = 10;
      lz.detail = true;
      lz.transform = math::Mat4f::translation({org.x + kMid, 0.04f, org.z + off[k]}) *
                     math::Mat4f::scaling({kSectorSize, 0.04f, 0.3f});
      lz.boundRadius = kSectorSize * 0.5f + 1.0f;
      s.objects.push_back(lz);
    }
  }

  // Manzanas 3x3 con calles: edificios procedurales (algunas parcelas vacías).
  constexpr float kLots = 3.0f;
  const float lot = kSectorSize / kLots;
  for (int ix = 0; ix < 3; ++ix) {
    for (int iz = 0; iz < 3; ++iz) {
      if (rng.next() % 4 == 0) continue;  // ~25% parcelas vacías (plazas)
      const float w = rng.range(10.0f, lot * 0.62f);
      const float d = rng.range(10.0f, lot * 0.62f);
      const float h = rng.range(6.0f, 42.0f);
      const float px = org.x + (ix + 0.5f) * lot + rng.range(-4.0f, 4.0f);
      const float pz = org.z + (iz + 0.5f) * lot + rng.range(-4.0f, 4.0f);
      StaticObject o;
      o.transform = math::Mat4f::translation({px, 0.0f, pz}) *
                    math::Mat4f::scaling({w, h, d});
      o.boundRadius = std::sqrt((w * 0.5f) * (w * 0.5f) + h * h + (d * 0.5f) * (d * 0.5f));
      // Fachada por hash de parcela (sin consumir el RNG: la geometría no cambia).
      const int hi = (ix * 3 + iz + c.x * 7 + c.z * 13) & 7;  // 0..7 (C++20)
      o.tag = static_cast<std::uint8_t>(2 + hi);
      s.objects.push_back(o);
      // Acera: losa clara bajo el edificio (12 cm; solo visual, sin colisión).
      StaticObject pad;
      pad.tag = 1;
      pad.transform = math::Mat4f::translation({px, 0.0f, pz}) *
                      math::Mat4f::scaling({w + 4.0f, 0.12f, d + 4.0f});
      pad.boundRadius = std::sqrt((w + 4.0f) * (w + 4.0f) * 0.5f + 1.0f);
      s.objects.push_back(pad);
    }
  }

  // Hito del sector (0,0): malla real vía streaming asíncrono.
  if (c.x == 0 && c.z == 0 && sm_) {
    s.landmark = sm_->requestMesh("cube.g67m");
  }
  return s;
}

void World::releaseSector(Sector& s) {
  if (s.landmark != res::kInvalidStream && sm_) {
    sm_->release(s.landmark);
    s.landmark = res::kInvalidStream;
  }
}

void World::update(const math::Vec3f& cameraPos) {
  if (sm_) sm_->update();
  const SectorCoord center = sectorOf(cameraPos);
  // Crea los que faltan.
  for (int dx = -loadRadius_; dx <= loadRadius_; ++dx) {
    for (int dz = -loadRadius_; dz <= loadRadius_; ++dz) {
      SectorCoord c{center.x + dx, center.z + dz};
      if (!hasSector(c)) sectors_.emplace(c, buildSector(c));
    }
  }
  // Libera los que salieron de la ventana.
  for (auto it = sectors_.begin(); it != sectors_.end();) {
    if (sectorChebyshev(it->first, center) > loadRadius_) {
      releaseSector(it->second);
      it = sectors_.erase(it);
    } else {
      ++it;
    }
  }
}

void World::render(gfx::Renderer& renderer, const gfx::Material& mat,
                    const math::Vec3f& cameraPos) {
  lodSkipped_ = 0;
  for (const auto& kv : sectors_) {
    const Sector& s = kv.second;
    for (const auto& o : s.objects) {
      const float dx = o.transform.m[3] - cameraPos.x;
      const float dz = o.transform.m[11] - cameraPos.z;
      const float d = std::sqrt(dx * dx + dz * dz);
      if (!o.ground && renderDist_ > 0 && d > renderDist_ + o.boundRadius) {
        ++lodSkipped_;
        continue;
      }
      if (o.detail && d > 180.0f + o.boundRadius) {  // líneas viales cercanas
        ++lodSkipped_;
        continue;
      }
      const gfx::Material* m = &mat;
      if (o.tag == 0)
        m = &palette_.ground;
      else if (o.tag == 1)
        m = &palette_.sidewalk;
      else if (o.tag >= 2 && o.tag <= 9)
        m = &palette_.facade[o.tag - 2];
      else if (o.tag == 10)
        m = &palette_.roadLine;
      renderer.drawMesh(unitBox_, *m, o.transform, o.boundRadius);
    }
    if (s.landmark != res::kInvalidStream && sm_) {
      if (auto r = sm_->get(s.landmark)) {
        const math::Mat4f m = math::Mat4f::translation({64.0f, 0.0f, 64.0f}) *
                              math::Mat4f::scaling({20.0f, 20.0f, 20.0f});
        renderer.drawMesh(r->mesh, mat, m, 40.0f);
      }
    }
  }
}

std::size_t World::objectCount() const {
  std::size_t n = 0;
  for (const auto& kv : sectors_) n += kv.second.objects.size();
  return n;
}

void World::gatherColliders(const math::Vec3f& center, float radius,
                               std::vector<phys::Aabb>& out) const {
  for (const auto& kv : sectors_) {
    for (const auto& o : kv.second.objects) {
      if (o.tag == 1 || o.tag == 10) continue;  // aceras/líneas: visual, sin colisión
      // Transformada = traslación * escala (sin rotación): diagonal = tamaño.
      const float px = o.transform.m[3], py = o.transform.m[7], pz = o.transform.m[11];
      const float w = o.transform.m[0], h = o.transform.m[5], d = o.transform.m[10];
      const float dx = px - center.x, dz = pz - center.z;
      const float reach = radius + (w > d ? w : d) * 0.5f;
      if (dx * dx + dz * dz > reach * reach) continue;
      phys::Aabb b;
      b.mn = {px - w * 0.5f, py, pz - d * 0.5f};
      b.mx = {px + w * 0.5f, py + h, pz + d * 0.5f};
      out.push_back(b);
    }
  }
}

bool World::landmarkReady() const {
  for (const auto& kv : sectors_) {
    const Sector& s = kv.second;
    if (s.landmark != res::kInvalidStream && sm_ &&
        sm_->state(s.landmark) == res::StreamState::Ready)
      return true;
  }
  return false;
}

}  // namespace world
}  // namespace gta67
