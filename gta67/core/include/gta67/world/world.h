#pragma once

// Mundo: rejilla de sectores con ciudad procedural determinista + ventana de
// carga sobre StreamingManager. El sector (0,0) incluye un "hito" (landmark)
// cuya malla se carga de verdad por el pipeline async (cube.g67m).
//
// Determinista: mismo mundo en host y Android para la misma semilla.

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "gta67/gfx/material.h"
#include "gta67/gfx/renderer.h"
#include "gta67/math/vec.h"
#include "gta67/phys/collide.h"
#include "gta67/res/formats.h"
#include "gta67/res/resources.h"
#include "gta67/res/streaming.h"
#include "gta67/world/sector.h"

namespace gta67 {
namespace world {

struct StaticObject {
  math::Mat4f transform;  // escala + traslación sobre la caja unidad
  float boundRadius = 1.0f;
  bool ground = false;  // losa de suelo (LOD: siempre se dibuja)
  // Índice a la paleta del mundo (ver World::Palette): 0 suelo, 1 acera,
  // 2..9 fachadas, 10 línea vial. Solo visual (sin colisión salvo suelo).
  std::uint8_t tag = 0;
  bool detail = false;  // se omite a lo lejos (líneas viales)
};

// Paleta de materiales del mundo (una por tag). Los colores se eligen una vez
// por partida; cada objeto sigue siendo 1 draw con su propio material.
struct WorldPalette {
  gfx::Material ground;    // tag 0: asfalto
  gfx::Material sidewalk;  // tag 1: acera
  gfx::Material facade[8];  // tags 2..9: fachadas variadas
  gfx::Material roadLine;  // tag 10: línea central
};

class World {
 public:
  World(res::ResourceManager* res, res::StreamingManager* sm, std::uint64_t seed = 0x67);
  World(const World&) = delete;
  World& operator=(const World&) = delete;

  void setLoadRadius(int r);  // Chebyshev, 1 => 3x3 sectores
  int loadRadius() const { return loadRadius_; }

  // Asegura la ventana alrededor de la cámara y libera lo lejano.
  void update(const math::Vec3f& cameraPos);
  // Dibuja sectores cargados (requiere renderer dentro de frame).
  // LOD: los edificios más allá de renderDistance no se dibujan (0 = infinito).
  void render(gfx::Renderer& renderer, const gfx::Material& mat,
              const math::Vec3f& cameraPos);
  const WorldPalette& palette() const { return palette_; }
  void setRenderDistance(float d) { renderDist_ = d < 0 ? 0 : d; }
  float renderDistance() const { return renderDist_; }
  std::size_t lastLodSkipped() const { return lodSkipped_; }

  std::size_t sectorCount() const { return sectors_.size(); }
  bool hasSector(SectorCoord c) const { return sectors_.count(c) != 0; }
  std::size_t objectCount() const;
  bool landmarkReady() const;
  // Colisionadores AABB (suelos + edificios) cerca de `center`.
  void gatherColliders(const math::Vec3f& center, float radius,
                       std::vector<phys::Aabb>& out) const;

 private:
  struct Sector {
    SectorCoord coord;
    std::vector<StaticObject> objects;
    res::StreamHandle landmark = res::kInvalidStream;
  };
  Sector buildSector(SectorCoord c);
  void releaseSector(Sector& s);

  res::ResourceManager* res_ = nullptr;
  res::StreamingManager* sm_ = nullptr;
  std::uint64_t seed_ = 0x67;
  int loadRadius_ = 1;
  float renderDist_ = 600.0f;
  std::size_t lodSkipped_ = 0;
  res::MeshData unitBox_;
  WorldPalette palette_;
  std::unordered_map<SectorCoord, Sector, SectorCoordHash> sectors_;
};

}  // namespace world
}  // namespace gta67
