#pragma once

// Shaders GLSL ES 3.00 embebidos (source-of-truth; los backends los compilan).
// Convenciones comunes:
// - Uniform blocks `Frame` (binding 0) y `Object` (binding 1):
//     Frame: viewProj, view, cameraPos, sunDir, sunColor(+intensity),
//            ambient, fogColor(+pow), fogParams(start,end,density,mode),
//            skyTop, skyBottom.
// - Atributos: aPos(0) aNormal(1) aUV(2) aColor(3).
// - Cook-Torrance GGX + Schlick + Smith en PBR (misma formulación que
//   material.h en CPU).

#include <string_view>

namespace gta67 {
namespace gfx {

constexpr std::string_view kFrameBlock = R"GLSL(
layout(std140) uniform Frame {
  mat4 uViewProj;
  mat4 uView;
  vec3 uCameraPos;
  vec3 uSunDir;
  vec3 uSunColor;
  vec3 uAmbient;
  vec3 uFogColor;
  vec4 uFogParams;   // start, end, density, mode(0/1/2)
  vec3 uSkyTop;
  vec3 uSkyBottom;
} frame;
)GLSL";

constexpr std::string_view kPbrVert = R"GLSL(
#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(std140) uniform Object { mat4 uModel; mat3 uNormalMat; } object;
)GLSL";

constexpr std::string_view kMeshVert = R"GLSL(
#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vUV;
)GLSL";

constexpr std::string_view kPbrFrag = R"GLSL(
#version 300 es
precision highp float;
in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUV;
out vec4 oColor;
uniform vec4 uAlbedo;
uniform vec3 uEmissive;
uniform vec3 uPbr;        // metallic, roughness, pointCount
uniform sampler2D uAlbedoTex;
uniform bool uHasAlbedoTex;
)GLSL";

constexpr std::string_view kSkyFrag = R"GLSL(
#version 300 es
precision highp float;
out vec4 oColor;
)GLSL";

constexpr std::string_view kParticleVert = R"GLSL(
#version 300 es
// Instanciado por punto: aPos(0)=centro, aColor(3)=RGBA8, aUV unused salvo size.x
layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aSize;   // x=size world, y=life01
layout(location = 3) in vec4 aColor;  // normalizado
out vec4 vColor;
out float vLife01;
uniform float uPointScale;  // = viewportH / (2*tan(fov/2))
)GLSL";

constexpr std::string_view kParticleFrag = R"GLSL(
#version 300 es
precision mediump float;
in vec4 vColor;
in float vLife01;
out vec4 oColor;
)GLSL";

constexpr std::string_view kUnlitVert = R"GLSL(
#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;
out vec2 vUV;
out vec4 vColor;
)GLSL";

constexpr std::string_view kUnlitFrag = R"GLSL(
#version 300 es
precision mediump float;
in vec2 vUV;
in vec4 vColor;
out vec4 oColor;
uniform sampler2D uTex;
uniform bool uHasTex;
uniform vec4 uTint;
)GLSL";

// Fuentes completas (se componen concatenando bloques + main).
std::string meshVertSource();
std::string pbrFragSource();
std::string skyVertSource();
std::string skyFragSource();
std::string particleVertSource();
std::string particleFragSource();
std::string unlitVertSource();
std::string unlitFragSource();

}  // namespace gfx
}  // namespace gta67
