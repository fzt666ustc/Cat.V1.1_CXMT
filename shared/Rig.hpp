#pragma once
#include <algorithm>
#include <cmath>

namespace kurorig {

constexpr float CanvasWidth = 360.0f;
constexpr float CanvasHeight = 320.0f;
constexpr float SeatX = 184.0f;
constexpr float SeatY = 226.0f;
constexpr float YawPerUnit = 0.5f;
constexpr float PitchPerUnit = 0.36f;
constexpr float MaxHeadYaw = 1.0f;
constexpr float HeadShiftPerYaw = 7.5f;
constexpr float DomeRadiusX = 46.0f;
constexpr float DomeRadiusY = 40.0f;
constexpr float DomeDepth = 29.6f;
constexpr float PlaneDepth = 27.5f;
constexpr float LieSquash = 0.42f;
constexpr float SquashWiden = 0.55f;
constexpr float LieWiden = 0.03f;

struct Vec2 { float x, y; };

inline float headDepth(float x, float y, bool dome, bool whiteSurface = false) {
  if (!dome) return PlaneDepth;
  float radius = std::max(0.0f, 1.0f - x * x / (DomeRadiusX * DomeRadiusX) - y * y / (DomeRadiusY * DomeRadiusY));
  float surface = whiteSurface ? radius * radius * (3.0f - 2.0f * radius) : std::sqrt(radius);
  return DomeDepth * surface;
}

inline Vec2 projectHead3D(float x, float y, float z, float yawRad, float pitchRad) {
  float cy = std::cos(yawRad), sy = std::sin(yawRad);
  float x1 = x * cy + z * sy;
  float z1 = -x * sy + z * cy;
  float cp = std::cos(pitchRad), sp = std::sin(pitchRad);
  float y2 = y * cp + z1 * sp;
  return { x1, y2 };
}

inline Vec2 headPoint(float x, float y, bool skull, bool dome, float headScale,
           float headYaw, float headPitch, float headTilt, float headX, float headY,
           bool whiteSurface = false) {
  Vec2 q = skull ? Vec2{ x, y }
         : projectHead3D(x, y, headDepth(x, y, dome, whiteSurface), headYaw * YawPerUnit, headPitch * PitchPerUnit);
  q.x *= headScale; q.y *= headScale;
  float c = std::cos(headTilt), s = std::sin(headTilt);
  return { headX + q.x * c - q.y * s, headY + q.x * s + q.y * c };
}

inline Vec2 bodyPoint(float x, float y, float bodyWidth, float bodySquash, float lieIntensity, float bodyTilt,
           float seatX, float seatY) {
  float lie = std::clamp(lieIntensity, 0.0f, 1.0f);
  float lieS = lie * lie * (3.0f - 2.0f * lie);
  float sy = bodySquash * (1.0f - lieS * LieSquash);
  float sx = (1.0f + (1.0f - bodySquash) * SquashWiden) * (1.0f + lieS * LieWiden);
  float c = std::cos(bodyTilt), s = std::sin(bodyTilt);
  return { seatX + x * bodyWidth * sx * c - y * sy * s, seatY + x * bodyWidth * sx * s + y * sy * c };
}

} // namespace kurorig
