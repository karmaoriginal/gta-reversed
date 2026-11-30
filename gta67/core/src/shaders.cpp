#include "gta67/gfx/shaders.h"

#include <string>

namespace gta67 {
namespace gfx {
namespace {
std::string frameBlock() { return std::string(kFrameBlock); }
}  // namespace

std::string meshVertSource() {
  std::string s(kMeshVert);
  s += frameBlock();
  s += "layout(std140) uniform Object { mat4 uModel; mat3 uNormalMat; } object;\n";
  s += R"GLSL(
void main() {
  vec4 wp = object.uModel * vec4(aPos, 1.0);
  vWorldPos = wp.xyz;
  vNormal = object.uNormalMat * aNormal;
  vUV = aUV;
  gl_Position = frame.uViewProj * wp;
}
)GLSL";
  return s;
}

std::string pbrFragSource() {
  std::string lights = R"GLSL(
struct PointLight { vec3 pos; vec3 color; float range; };
layout(std140) uniform Points { PointLight uPoints[4]; int uPointCount; } points;
const float kPi = 3.14159265;
float dGgx(float ndotH, float rough) {
  float a = rough * rough; float a2 = a * a;
  float denom = (ndotH * ndotH * (a2 - 1.0) + 1.0);
  return a2 / (kPi * denom * denom + 1e-7);
}
float gSchlickGgx(float ndot, float k) { return ndot / (ndot * (1.0 - k) + k + 1e-7); }
float gSmith(float ndotV, float ndotL, float rough) {
  float k = (rough + 1.0) * (rough + 1.0) / 8.0;
  return gSchlickGgx(ndotV, k) * gSchlickGgx(ndotL, k);
}
vec3 shade(vec3 albedo, float metallic, float rough, vec3 N, vec3 V, vec3 L, vec3 lcol) {
  vec3 H = normalize(L + V);
  float ndotL = max(dot(N, L), 0.0);
  float ndotV = max(dot(N, V), 0.0);
  float ndotH = max(dot(N, H), 0.0);
  float vdotH = max(dot(V, H), 0.0);
  vec3 f0 = mix(vec3(0.04), albedo, metallic);
  vec3 F = f0 + (1.0 - f0) * pow(1.0 - vdotH, 5.0);
  float D = dGgx(ndotH, rough);
  float G = gSmith(ndotV, ndotL, rough);
  vec3 spec = (D * F * G) / (4.0 * ndotV * ndotL + 1e-5);
  vec3 diff = (1.0 - F) * (1.0 - metallic) * albedo / kPi;
  return (diff + spec) * lcol * ndotL;
}
float fogAmount(vec3 wp, vec3 cam) {
  float dist = distance(wp, cam);
  if (frame.uFogParams.w < 0.5) return 0.0;
  if (frame.uFogParams.w < 1.5) {
    float r = frame.uFogParams.y - frame.uFogParams.x;
    return r > 0.0 ? clamp((dist - frame.uFogParams.x) / r, 0.0, 1.0) : 1.0;
  }
  float x = dist * frame.uFogParams.z;
  return 1.0 - exp(-x * x);
}
)GLSL";
  std::string s(kPbrFrag);
  s += frameBlock();
  s += lights;
  s += R"GLSL(
void main() {
  vec3 albedo = uAlbedo.rgb;
  if (uHasAlbedoTex) albedo *= texture(uAlbedoTex, vUV).rgb;
  vec3 N = normalize(vNormal);
  vec3 V = normalize(frame.uCameraPos - vWorldPos);
  if (dot(N, V) < 0.0) N = -N;
  float metallic = clamp(uPbr.x, 0.0, 1.0);
  float rough = clamp(uPbr.y, 0.05, 1.0);
  vec3 col = albedo * frame.uAmbient;
  col += shade(albedo, metallic, rough, N, V, -frame.uSunDir, frame.uSunColor);
  for (int i = 0; i < 4; ++i) {
    if (i >= points.uPointCount) break;
    vec3 Ld = points.uPoints[i].pos - vWorldPos;
    float d = length(Ld);
    float att = clamp(1.0 - d / max(points.uPoints[i].range, 1e-3), 0.0, 1.0);
    att *= att;
    col += shade(albedo, metallic, rough, N, V, Ld / max(d, 1e-4),
                 points.uPoints[i].color * att);
  }
  col += uEmissive;
  col = mix(col, frame.uFogColor, fogAmount(vWorldPos, frame.uCameraPos));
  oColor = vec4(col, uAlbedo.a);
}
)GLSL";
  return s;
}

std::string skyVertSource() {
  return R"GLSL(
#version 300 es
layout(location = 0) in vec3 aPos;
out vec3 vDir;
void main() {
  vDir = aPos;
  vec4 p = vec4(aPos.xy, 0.99999, 1.0);
  gl_Position = p;
}
)GLSL";
}

std::string skyFragSource() {
  std::string s(kSkyFrag);
  s += frameBlock();
  s += R"GLSL(
in vec3 vDir;
void main() {
  float t = clamp(normalize(vDir).y * 0.5 + 0.5, 0.0, 1.0);
  vec3 col = mix(frame.uSkyBottom, frame.uSkyTop, t);
  float sunAmt = pow(max(dot(normalize(vDir), -frame.uSunDir), 0.0), 600.0);
  col += frame.uSunColor * sunAmt;
  col = mix(col, frame.uFogColor, 1.0 - t);
  oColor = vec4(col, 1.0);
}
)GLSL";
  return s;
}

std::string particleVertSource() {
  std::string s(kParticleVert);
  s += frameBlock();
  s += R"GLSL(
void main() {
  vec4 vp = frame.uView * vec4(aPos, 1.0);
  gl_Position = frame.uViewProj * vec4(aPos, 1.0);
  float dist = max(-vp.z, 0.1);
  gl_PointSize = clamp(aSize.x * uPointScale / dist, 1.0, 256.0);
  vColor = aColor;
  vLife01 = aSize.y;
}
)GLSL";
  return s;
}

std::string particleFragSource() {
  std::string s(kParticleFrag);
  s += frameBlock();
  s += R"GLSL(
void main() {
  vec2 d = gl_PointCoord - vec2(0.5);
  float r2 = dot(d, d) * 4.0;
  if (r2 > 1.0) discard;
  float alpha = vColor.a * (1.0 - r2) * vLife01;
  oColor = vec4(vColor.rgb, alpha);
}
)GLSL";
  return s;
}

std::string unlitVertSource() {
  std::string s(kUnlitVert);
  s += frameBlock();
  s += R"GLSL(
uniform mat4 uModel;
void main() {
  vUV = aUV;
  vColor = aColor;
  gl_Position = frame.uViewProj * uModel * vec4(aPos, 1.0);
}
)GLSL";
  return s;
}

std::string unlitFragSource() {
  std::string s(kUnlitFrag);
  s += "void main() {\n";
  s += "  vec4 c = vColor * uTint;\n";
  s += "  if (uHasTex) c *= texture(uTex, vUV);\n";
  s += "  oColor = c;\n}\n";
  return s;
}

}  // namespace gfx
}  // namespace gta67
