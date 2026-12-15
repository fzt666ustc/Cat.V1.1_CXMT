#pragma once
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <memory>
#include <string>
#include "CatPhysics.hpp"
#include "SecretRig.hpp"
#include "DeskGraphics.hpp"
#include "SecretArt.hpp"
#include "TabbyCoat.hpp"
#include "PhotoHead.hpp"
#include "SangouGreetings.hpp"
#include "DeskCountdown.hpp"
#include "../../shared/CoatPatterns.hpp"
#include "../../shared/SkinSpec.hpp"
#include "../../shared/Rig.hpp"
#include "../../shared/KeyboardSkinSpec.hpp"
#include "../../shared/BeagleAtlas.hpp"
#include "../../shared/PartTextureWarp.hpp"

enum class CatHitZone {
  None,
  Head,
  Body
};

inline const SkinSpec& builtInSkin(CatCoatTheme coat) {
  static const std::vector<SkinSpec> skins = [] {
    auto c8 = [](int r, int g, int b, int a = 255) { return SkinColor::rgba(r / 255.0, g / 255.0, b / 255.0, a / 255.0); };
    const SkinColor black = c8(22, 22, 24);
    const SkinColor milk = c8(0xF2, 0xEE, 0xE4);
    auto tailRings = [&](int r, int g, int b) {
      std::vector<SkinMark> rings;
      for (float x : {50.0f, 78.0f}) {
        SkinMark m;
        m.space = SkinSpace::Tail; m.stroke = true; m.width = 3.5f; m.color = c8(r, g, b, 128);
        m.points = {{x, 8.0f}, {x, -8.0f}};
        rings.push_back(m);
      }
      return rings;
    };
    std::vector<SkinSpec> v(6);
    SkinSpec& k = v[0];
    k.id = "builtin:0"; k.name = "经典小黑猫"; k.builtIn = true;
    k.palette.body = k.palette.legs = k.palette.paws = k.palette.earOuter = k.palette.tail = black;
    k.palette.whiskers = c8(224, 230, 235, 174); k.palette.crease = c8(209, 235, 227, 194);

    SkinSpec& s = v[1];
    s.id = "builtin:1"; s.name = "挖煤暹罗猫"; s.builtIn = true; s.shape.build = SkinBuild::Sleek;
    const SkinColor point = c8(53, 38, 31);
    s.palette.body = c8(246, 239, 228);
    s.palette.bodyShade = c8(234, 219, 200);
    s.palette.points = s.palette.paws = s.palette.earOuter = s.palette.tail = s.palette.legs = point;
    s.palette.pointsMid = c8(106, 80, 65);
    s.palette.earInner = c8(93, 70, 58);
    s.palette.outline = c8(173, 150, 128, 107);
    s.palette.crease = c8(141, 120, 103, 138);
    s.palette.whiskers = c8(122, 99, 83, 158);
    s.palette.nose = c8(36, 23, 20, 242);
    s.palette.mouth = c8(199, 168, 143, 140);

    SkinSpec& h = v[2];
    h.id = "builtin:2"; h.name = "美短（银虎斑加白）"; h.builtIn = true;
    h.palette.body = h.palette.earOuter = h.palette.tail = c8(0xC2, 0xC5, 0xC1);
    h.palette.belly = h.palette.paws = h.palette.legs = milk;
    h.palette.stripes = c8(0x55, 0x59, 0x5A);
    h.palette.whiskers = c8(0x8D, 0x81, 0x70, 174); h.palette.crease = c8(0x8B, 0x81, 0x71, 153);
    h.headSurface = SkinHeadSurface::Plane; h.shape.pawStagger = 0;
    h.marks = skinMarksFromCoat(shorthairMarks());
    for (auto& m : tailRings(0x55, 0x59, 0x5A)) h.marks.push_back(m);

    SkinSpec& o = v[3];
    o.id = "builtin:3"; o.name = "橘白猫"; o.builtIn = true;
    o.palette.body = milk;
    o.palette.earOuter = o.palette.tail = c8(0xD8, 0xAA, 0x73);
    o.palette.belly = o.palette.paws = o.palette.legs = milk;
    o.palette.stripes = c8(0xA5, 0x75, 0x43);
    o.palette.whiskers = c8(0x8D, 0x81, 0x70, 174); o.palette.crease = c8(0x8B, 0x81, 0x71, 153);
    o.headSurface = SkinHeadSurface::Dome; o.shape.pawStagger = 0;
    o.marks = skinMarksFromCoat(orangeWhiteMarks());
    for (auto& m : tailRings(0xA5, 0x75, 0x43)) o.marks.push_back(m);

    SkinSpec& d = v[4];
    d.id = "builtin:4"; d.name = "呆猫"; d.builtIn = true;
    d.palette.body = c8(0x4E, 0x57, 0x92);
    d.palette.legs = c8(0xE3, 0xC9, 0x9F);
    d.palette.paws = c8(0xFF, 0xF1, 0xCD);
    d.palette.earOuter = c8(0x55, 0x5F, 0x9B);
    d.palette.tail = c8(0x28, 0x31, 0x57);
    d.palette.whiskers = c8(0x8D, 0x81, 0x70, 174); d.palette.crease = c8(0x7C, 0x86, 0xBC, 155);

    SkinSpec& t = v[5];
    t.id = "builtin:5"; t.name = "狸花猫"; t.builtIn = true;
    t.palette.body = c8(202, 180, 149);
    t.palette.legs = c8(174, 152, 123);
    t.palette.paws = c8(239, 231, 213);
    t.palette.earOuter = c8(103, 86, 66);
    t.palette.tail = c8(163, 143, 117);
    t.palette.whiskers = c8(104, 85, 65, 174); t.palette.crease = c8(104, 85, 65, 255);

    for (SkinSpec& b : v) b.idleLegsTinted = false;
    return v;
  }();
  int i = std::clamp((int)coat, 0, static_cast<int>(CatCoatTheme::Tabby));
  return skins[(size_t)i];
}

#if defined(__GNUC__) || defined(__clang__)
#define CAT_NOINLINE __attribute__((noinline))
#elif defined(_MSC_VER)
#define CAT_NOINLINE __declspec(noinline)
#else
#define CAT_NOINLINE
#endif

class CatRenderer {
public:
  CAT_NOINLINE static void fillEllipseC(Gdiplus::Graphics& g, Gdiplus::Color c, float x, float y, float w, float h) {
    Gdiplus::SolidBrush b(c); g.FillEllipse(&b, x, y, w, h);
  }
  CAT_NOINLINE static void fillRectC(Gdiplus::Graphics& g, Gdiplus::Color c, float x, float y, float w, float h) {
    Gdiplus::SolidBrush b(c); g.FillRectangle(&b, x, y, w, h);
  }
  CAT_NOINLINE static void fillPathC(Gdiplus::Graphics& g, Gdiplus::Color c, const Gdiplus::GraphicsPath& p) {
    Gdiplus::SolidBrush b(c); g.FillPath(&b, &p);
  }
  CAT_NOINLINE static void drawEllipseC(Gdiplus::Graphics& g, Gdiplus::Color c, float pw, float x, float y, float w, float h) {
    Gdiplus::Pen pen(c, pw); g.DrawEllipse(&pen, x, y, w, h);
  }
  CAT_NOINLINE static void drawPathC(Gdiplus::Graphics& g, Gdiplus::Color c, float pw, const Gdiplus::GraphicsPath& p) {
    Gdiplus::Pen pen(c, pw); g.DrawPath(&pen, &p);
  }
  CAT_NOINLINE static void drawRoundPathC(Gdiplus::Graphics& g, Gdiplus::Color c, float pw, const Gdiplus::GraphicsPath& p) {
    Gdiplus::Pen pen(c, pw);
    pen.SetStartCap(Gdiplus::LineCapRound); pen.SetEndCap(Gdiplus::LineCapRound); pen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&pen, &p);
  }
  CAT_NOINLINE static void drawLineC(Gdiplus::Graphics& g, Gdiplus::Color c, float pw, float x1, float y1, float x2, float y2) {
    Gdiplus::Pen pen(c, pw); g.DrawLine(&pen, x1, y1, x2, y2);
  }
  CAT_NOINLINE static void drawRoundLineC(Gdiplus::Graphics& g, Gdiplus::Color c, float pw, float x1, float y1, float x2, float y2) {
    Gdiplus::Pen pen(c, pw);
    pen.SetStartCap(Gdiplus::LineCapRound); pen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&pen, x1, y1, x2, y2);
  }
  static constexpr float RadToDeg = 57.2957795f;

  struct GdiplusCachePool {
    std::unordered_map<uint64_t, std::unique_ptr<Gdiplus::Bitmap>> scratchBitmaps;
    std::unordered_map<std::string, std::unique_ptr<Gdiplus::Bitmap>> bakedCoatTextures;
    std::unordered_map<std::string, std::unique_ptr<Gdiplus::Bitmap>> partHeadDomeCache;
    std::vector<std::string> partHeadDomeOrder;
  };

  static inline GdiplusCachePool& cachePool() {
    static GdiplusCachePool pool;
    return pool;
  }

  static inline void cleanupGdiplusCaches() {
    auto& pool = cachePool();
    pool.scratchBitmaps.clear();
    pool.bakedCoatTextures.clear();
    pool.partHeadDomeCache.clear();
    pool.partHeadDomeOrder.clear();
  }

  static Gdiplus::Bitmap* cachedScratchBitmap(int w, int h) {
    auto& bmps = cachePool().scratchBitmaps;
    uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(w)) << 32) |
           static_cast<uint32_t>(h);
    auto it = bmps.find(key);
    if (it != bmps.end()) return it->second.get();
    if (bmps.size() >= 16) bmps.clear();
    auto b = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppPARGB);
    if (b->GetLastStatus() != Gdiplus::Ok) return nullptr;
    Gdiplus::Bitmap* ptr = b.get();
    bmps.emplace(key, std::move(b));
    return ptr;
  }

  static uint64_t skinArtHash(const SkinSpec& skin) {
    uint64_t h = 14695981039346656037ULL;
    auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ULL; };
    mix(skin.marks.size());
    mix(skin.regions.size());
    for (const auto& m : skin.marks) {
      mix((uint64_t)m.space);
      mix((uint64_t)m.points.size());
      mix((uint64_t)std::lround(m.width * 100.0f));
    }
    for (const auto& r : skin.regions) {
      mix((uint64_t)r.space);
      mix((uint64_t)r.flat.size());
    }
    return h;
  }

  template <typename DrawFn>
  static void drawWithBakedTexture(Gdiplus::Graphics& g, const SkinSpec& skin, const char* partName,
                  float pixelScale, float logicalW, float logicalH, DrawFn&& bakeFn) {
    float clampedScale = std::clamp(pixelScale, 1.0f, 3.0f);
    int bw = std::max(1, (int)std::ceil(logicalW * clampedScale));
    int bh = std::max(1, (int)std::ceil(logicalH * clampedScale));
    std::string key = skin.id + "|" + partName + "|" +
             std::to_string((int)std::lround(clampedScale * 100.0f)) + "|" +
             std::to_string(skinArtHash(skin));
    auto& cache = cachePool().bakedCoatTextures;
    auto it = cache.find(key);
    if (it == cache.end()) {
      if (cache.size() >= 48) cache.clear();
      auto bmp = std::make_unique<Gdiplus::Bitmap>(bw, bh, PixelFormat32bppPARGB);
      if (bmp->GetLastStatus() == Gdiplus::Ok) {
        Gdiplus::Graphics bg(bmp.get());
        bg.Clear(Gdiplus::Color(0, 0, 0, 0));
        bg.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        bg.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        bg.ScaleTransform((float)bw / logicalW, (float)bh / logicalH);
        bakeFn(bg);
        it = cache.emplace(std::move(key), std::move(bmp)).first;
      }
    }
    if (it != cache.end() && it->second) {
      g.DrawImage(it->second.get(), Gdiplus::RectF(0.0f, 0.0f, logicalW, logicalH),
            0.0f, 0.0f, (Gdiplus::REAL)bw, (Gdiplus::REAL)bh, Gdiplus::UnitPixel);
    } else {
      bakeFn(g);
    }
  }

  static Pt headPosition(const CatPhysics& source, const SkinSpec& skin) {
    std::optional<CatPhysics> posed;
    const auto& physics = secretrig::frame(source,posed);
    return secretrig::active(physics.secret) ? restingHeadPosition(physics,skin,restBlend(physics))
                                             : baseHeadPosition(physics,skin);
  }

  static Pt baseHeadPosition(const CatPhysics& physics, const SkinSpec& skin) {
    float breath = physics.breathingOffset();
    float scruff = std::clamp(physics.scruffDrag.value, 0.0f, 1.0f);
    return {
      CatPhysics::SeatAnchor.x + physics.bodyShiftX.value + physics.bodyTilt.value * 36.0f + physics.headYaw.value * kurorig::HeadShiftPerYaw,
      126.0f + buildOf(skin).headLift + physics.headOffsetY.value + physics.headPitch.value * 4.8f + breath * 1.1f - scruff * 22.0f
    };
  }

  static CatHitZone hitTest(Pt p, const CatPhysics& source, const SkinSpec& skin) {
    std::optional<CatPhysics> posed;
    const auto& physics = secretrig::frame(source,posed);
    if (skin.renderStyle == SkinRenderStyle::Douni || skin.renderStyle == SkinRenderStyle::Beagle) {
      float loaf = std::clamp(physics.douniLoafBlend.value, 0.0f, 1.0f);
      float loafS = loaf * loaf * (3.0f - 2.0f * loaf);
      float scruff = std::clamp(physics.scruffDrag.value, 0.0f, 1.0f);
      if (scruff > 0.25f) {
        float d = std::hypot((p.x - 178.0f) / 118.0f, (p.y - 165.0f) / 96.0f);
        return d <= 1.0f ? CatHitZone::Body : CatHitZone::None;
      }
      float hx = 248.0f + (162.0f - 248.0f) * loafS;
      float hy = 124.0f + (188.0f - 124.0f) * loafS;
      float hrx = 76.0f + (92.0f - 76.0f) * loafS;
      float hdx = (p.x - hx) / hrx;
      float hdy = (p.y - hy) / 56.0f;
      if (hdx * hdx + hdy * hdy <= 1.0f) return CatHitZone::Head;
      if ((loaf > 0.03f || physics.petHeadIntensity > 0.05f) && loaf < 0.90f) {
        float v2dx = (p.x - 248.0f) / 76.0f;
        float v2dy = (p.y - 124.0f) / 56.0f;
        if (v2dx * v2dx + v2dy * v2dy <= 1.0f) return CatHitZone::Head;
      }
      if (loafS > 0.55f) {
        float bdx = (p.x - 196.0f) / 118.0f;
        float bdy = (p.y - 196.0f) / 68.0f;
        return (bdx * bdx + bdy * bdy <= 1.0f) ? CatHitZone::Body : CatHitZone::None;
      }
      if (p.x >= 24.0f && p.x <= 336.0f && p.y >= 120.0f && p.y <= 278.0f) return CatHitZone::Body;
      return CatHitZone::None;
    }

    const SkinShape& shape = skin.shape;
    float cx = CatPhysics::SeatAnchor.x + physics.bodyShiftX.value;
    const Pt headCenter = secretrig::active(physics.secret) ? restingHeadPosition(physics,skin,restBlend(physics))
                                                           : baseHeadPosition(physics,skin);

    bool dazed = isDazed(skin);
    float hdx = (p.x - headCenter.x) / ((dazed ? 47.0f : 44.0f) * shape.headScale * shape.cheekFullness);
    float hdy = (p.y - headCenter.y - (dazed ? 3.0f : 0.0f)) / ((dazed ? 40.0f : 38.0f) * shape.headScale);
    if (hdx * hdx + hdy * hdy <= 1.0f) return CatHitZone::Head;

    float bdx = (p.x - cx) / (58.0f * shape.bodyWidth);
    float bdy = (p.y - 196.0f) / 56.0f;
    if (bdx * bdx + bdy * bdy <= 1.0f) return CatHitZone::Body;

    if (p.x >= 58.0f && p.x <= 294.0f && p.y >= 232.0f && p.y <= 296.0f) return CatHitZone::Body;
    return CatHitZone::None;
  }

  // The visible cat has priority over a tank or cup behind it. Test the
  // SAME transformed tail spline, including a sleeping, curling or typing tip.
  static bool deskCovered(Pt p, const CatPhysics& source, const SkinSpec& skin) {
    if (hitTest(p,source,skin)!=CatHitZone::None) return true;
    std::optional<CatPhysics> copy;
    const auto& f=secretrig::frame(source,copy);
    const auto c=tailCurve(CatPhysics::SeatAnchor.x+f.bodyShiftX.value,
        CatPhysics::SeatAnchor.y-std::clamp(f.scruffDrag.value,0.f,1.f)*22+restBlend(f)*10,f,skin);
    float r=buildOf(skin).tailWidth*skin.shape.tailThickness*.5f+1.2f;
    for(int i=0;i<=44;i++){
      auto v=c.at({100.f*i/44.f,0});
      if(std::hypot(p.x-v.X,p.y-v.Y)<=r)return true;
    }
    for(const auto& d:skin.decorations)if(d.anchor==SkinAnchorPoint::TailTip){
      float a=d.rotation*.01745329252f,x=p.x-c.tip.X-d.offsetX,y=p.y-c.tip.Y-d.offsetY;
      if(std::abs(x*std::cos(a)+y*std::sin(a))<d.pixelWidth*d.scale*.25f&&
         std::abs(y*std::cos(a)-x*std::sin(a))<d.pixelHeight*d.scale*.25f)return true;
    }
    if(secretrig::active(f.secret)){
      for(bool left:{true,false})if(secretrig::weight(f.secret,left)>.5f){
        auto t=left?f.secret.targetL:f.secret.targetR;
        if(std::hypot(t.x-p.x,t.y-p.y)<13)return true;
      }
    }
    return false;
  }

  static Pt peekCanvasPoint(Pt p) {
    const float inverseRadians = -PeekRotation / RadToDeg;
    const float x = (p.x - (PeekWidth - PeekHeadInset)) / PeekScale;
    const float y = (p.y - PeekHeadY) / PeekScale;
    const float c = std::cos(inverseRadians);
    const float s = std::sin(inverseRadians);
    return {PeekHeadAnchor.x + x * c - y * s, PeekHeadAnchor.y + x * s + y * c};
  }

  static CatHitZone peekHitTest(Pt viewPoint, const CatPhysics& physics, const SkinSpec& skin) {
    if (viewPoint.x < 0.0f || viewPoint.x >= PeekWidth ||
      viewPoint.y < 0.0f || viewPoint.y >= PeekHeight) return CatHitZone::None;

    const Pt pawPoint = {viewPoint.x - PeekWidth, viewPoint.y - PeekHeadY};
    for (const auto& paw : peekForepaws(physics)) {
      if (ellipseContains(pawPoint, paw.center, paw.radii(skin))) return CatHitZone::Body;
    }

    Pt head, body, headRadii, bodyRadii;
    const float offset = physics.bodyShiftX.value;
    switch (skin.renderStyle) {
    case SkinRenderStyle::Douni:
      head = {180.0f + offset, 185.0f};
      headRadii = {78.0f, 43.0f};
      body = {201.5f + offset, 216.0f};
      bodyRadii = {122.5f, 17.0f};
      break;
    case SkinRenderStyle::Beagle:
      head = {180.0f + offset, 188.5f};
      headRadii = {54.0f, 40.5f};
      body = {214.0f + offset, 208.0f};
      bodyRadii = {79.0f, 26.0f};
      break;
    default:
      head = restingHeadPosition(physics, skin, restBlend(physics));
      headRadii = {44.0f * skin.shape.headScale * skin.shape.cheekFullness, 38.0f * skin.shape.headScale};
      body = {CatPhysics::SeatAnchor.x + offset, 230.0f};
      bodyRadii = {58.0f * skin.shape.bodyWidth, 18.0f};
      break;
    }
    const Pt p = peekCanvasPoint(viewPoint);
    if (ellipseContains(p, head, headRadii)) return CatHitZone::Head;
    return ellipseContains(p, body, bodyRadii) ? CatHitZone::Body : CatHitZone::None;
  }

  static void drawPeek(Gdiplus::Graphics& g, const CatPhysics& physics, const CatSettings& settings,
            const SkinSpec& skin, const KeyboardSkinSpec& kbSkin) {
    using namespace Gdiplus;
    const auto clipState = g.Save();
    g.SetClip(RectF(0.0f, 0.0f, PeekWidth, PeekHeight), CombineModeIntersect);
    g.SetSmoothingMode(SmoothingModeHighQuality);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    const auto poseState = g.Save();
    g.TranslateTransform(PeekWidth - PeekHeadInset, PeekHeadY);
    g.RotateTransform(PeekRotation);
    g.ScaleTransform(PeekScale, PeekScale);
    g.TranslateTransform(-PeekHeadAnchor.x, -PeekHeadAnchor.y);
    draw(g, physics, settings, skin, kbSkin, true);
    g.Restore(poseState);
    drawPeekPaws(g, physics, skin);
    g.Restore(clipState);
  }

  static Pt canvasPointToCatSpace(Pt p, bool flipped, float rotationDeg) {
    Pt pt = p;
    if (std::fabs(rotationDeg) > 0.01f) {
      constexpr float cx = CatPhysics::CanvasWidth * 0.5f;
      constexpr float cy = CatPhysics::CanvasHeight * 0.5f;
      float rad = rotationDeg * (3.14159265f / 180.0f);
      float fit = std::max(0.5f, 1.0f - std::fabs(std::sin(rad)) * 0.14f);
      float dx = (pt.x - cx) / fit;
      float dy = (pt.y - cy) / fit;
      float c = std::cos(-rad);
      float s = std::sin(-rad);
      pt = { cx + dx * c - dy * s, cy + dx * s + dy * c };
    }
    if (flipped) {
      pt.x = CatPhysics::CanvasWidth - pt.x;
    }
    return pt;
  }

  static Pt scruffPinchCanvasPoint(const SkinSpec& skin, bool flipped, float rotationDeg) {
    Pt pt = { 180.0f, 58.0f };
    if (skin.renderStyle != SkinRenderStyle::Beagle) {
      float hs = skin.shape.headScale;
      const auto& bd = buildOf(skin);
      pt.y = 82.0f + (hs - 1.0f) * 6.0f + bd.crownBaseY * hs - 6.2f * hs;
    }
    if (flipped) {
      pt.x = CatPhysics::CanvasWidth - pt.x;
    }
    if (std::fabs(rotationDeg) > 0.01f) {
      constexpr float cx = CatPhysics::CanvasWidth * 0.5f;
      constexpr float cy = CatPhysics::CanvasHeight * 0.5f;
      float rad = rotationDeg * (3.14159265f / 180.0f);
      float fit = std::max(0.5f, 1.0f - std::fabs(std::sin(rad)) * 0.14f);
      float dx = (pt.x - cx) * fit;
      float dy = (pt.y - cy) * fit;
      float c = std::cos(rad);
      float s = std::sin(rad);
      pt = { cx + dx * c - dy * s, cy + dx * s + dy * c };
    }
    return pt;
  }

  static int hitTestEditOverlay(Pt p) {
    if (std::hypot(p.x - 180.0f, p.y - 12.0f) <= 15.0f) return 20;
    constexpr Pt corners[4] = { {10.0f, 26.0f}, {350.0f, 26.0f}, {10.0f, 310.0f}, {350.0f, 310.0f} };
    for (int i = 0; i < 4; ++i) {
      if (std::hypot(p.x - corners[i].x, p.y - corners[i].y) <= 18.0f) return i;
    }
    if (p.x >= 6.0f && p.x <= 354.0f && p.y >= 22.0f && p.y <= 314.0f) return 12;
    return -1;
  }

  static void draw(Gdiplus::Graphics& g, const CatPhysics& physics, const CatSettings& settings, const SkinSpec& skin) {
    draw(g, physics, settings, skin, KeyboardSkinSpec::builtInTheme((int)settings.keyboardTheme));
  }

  static bool& seatedOnlyPass() { static bool v = false; return v; }

  static void draw(Gdiplus::Graphics& g, const CatPhysics& source, const CatSettings& settings, const SkinSpec& skin,
          const KeyboardSkinSpec& kbSkin, bool peek = false, catdesk::Scene* desk = nullptr) {
    using namespace Gdiplus;
    if (peek || seatedOnlyPass()) desk=nullptr;
    std::optional<CatPhysics> posed;
    const auto& physics = secretrig::frame(source,posed,peek || seatedOnlyPass() ||
        (source.secret.id==catdesk::CarePose ? !desk || !desk->director.running() : (source.secret.id!=SecretPose::notePose && !settings.secretMoments)) ||
        source.scruffDrag.value > .005f || skin.palette.body.a <= .05 ||
        isDazed(skin) || skin.renderStyle == SkinRenderStyle::Douni || skin.renderStyle == SkinRenderStyle::Beagle);
    const auto& pose = physics.secret;
    whiteOutlineEnabled() = settings.whiteOutline;
    Matrix baseMatrix;
    g.GetTransform(&baseMatrix);
    g.SetSmoothingMode(SmoothingModeHighQuality);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.SetCompositingQuality(CompositingQualityHighQuality);
    bool isIntScale = std::fabs(settings.scale - std::round(settings.scale)) < 0.01f;
    g.SetInterpolationMode(isIntScale ? InterpolationModeBilinear : InterpolationModeHighQualityBicubic);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    GraphicsState flipState = g.Save();
    const bool flipped = !peek && settings.flipHorizontal;
    if (!peek && std::fabs(settings.rotationDeg) > 0.01f) {
      constexpr float cx = CatPhysics::CanvasWidth * 0.5f;
      constexpr float cy = CatPhysics::CanvasHeight * 0.5f;
      float rad = settings.rotationDeg * (3.14159265f / 180.0f);
      float fit = 1.0f - std::fabs(std::sin(rad)) * 0.14f;
      g.TranslateTransform(cx, cy);
      g.RotateTransform(settings.rotationDeg);
      g.ScaleTransform(fit, fit);
      g.TranslateTransform(-cx, -cy);
    }
    if (flipped) {
      g.TranslateTransform(CatPhysics::CanvasWidth, 0.0f);
      g.ScaleTransform(-1.0f, 1.0f);
    }

    if (desk) desk->draw(g,false,pose.id==catdesk::CarePose);
    float breath = physics.breathingOffset();
    float seatX = CatPhysics::SeatAnchor.x + physics.bodyShiftX.value;
    float scruff = std::clamp(physics.scruffDrag.value, 0.0f, 1.0f);
    float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    float dizzy = std::clamp(physics.dizzyIntensity.value, 0.0f, 1.0f);
    float lieS = restBlend(physics);
    float dizzyFallRaw = std::clamp((dizzy - 0.50f) / 0.50f, 0.0f, 1.0f);
    float dizzyFall = dizzyFallRaw * dizzyFallRaw * (3.0f - 2.0f * dizzyFallRaw);
    float preWobble = std::clamp((dizzy - 0.12f) / 0.38f, 0.0f, 1.0f) * (1.0f - dizzyFall);

    if (skin.renderStyle == SkinRenderStyle::Beagle) {
      if (peek) {
        const auto poseState = g.Save();
        g.TranslateTransform(20.0f, 8.0f);
        drawBeagleScene(g, physics, skin, kbSkin, settings, true);
        g.Restore(poseState);
        drawSparkles(g, physics, settings.eyeTheme, false);
      } else {
        drawDeskDecorations(g, physics, skin, flipped);
        drawBeagleScene(g, physics, skin, kbSkin, settings);
        drawSparkles(g, physics, settings.eyeTheme, flipped);
        if (!physics.floatingKeycaps.empty()) drawFloatingKeycaps(g, physics, flipped);
      }
      g.Restore(flipState);
      if (!peek && settings.isEditMode) {
        drawEditOverlay(g, settings.scale, settings.rotationDeg, flipped);
      }
      return;
    }

    if (skin.renderStyle == SkinRenderStyle::Douni) {
      if (peek) {
        g.TranslateTransform(180.0f + physics.bodyShiftX.value, 186.0f);
        g.ScaleTransform(0.27f, 0.27f);
        g.TranslateTransform(-380.0f, -472.0f);
        drawDouniV1LoafInSpace(g, physics, skin, settings.eyeTheme, true, false, true);
      } else {
        drawDeskDecorations(g, physics, skin, flipped);
        drawDouniScene(g, physics, skin, kbSkin, settings.eyeTheme, settings.keyboardMarquee, flipped);
        if (!physics.floatingKeycaps.empty()) drawFloatingKeycaps(g, physics, flipped);
      }
      g.Restore(flipState);
      if (!peek && settings.isEditMode) {
        drawEditOverlay(g, settings.scale, settings.rotationDeg, flipped);
      }
      return;
    }

    if (!peek && scruff > 0.005f) {
      drawDeskDecorations(g, physics, skin, flipped);
      drawNativeScruffDragCat(g, physics, skin, settings.eyeTheme, kbSkin, settings.keyboardTheme,
                  settings.showKeyLegends, settings.keyboardMarquee, settings.overrideSkinIris, scruff,
                  settings.flipHorizontal);
      if (!physics.floatingKeycaps.empty()) {
        drawFloatingKeycaps(g, physics, settings.flipHorizontal);
      }
      g.Restore(flipState);
      if (settings.isEditMode) {
        drawEditOverlay(g, settings.scale, settings.rotationDeg, settings.flipHorizontal);
      }
      return;
    }

    float seatY = CatPhysics::SeatAnchor.y - scruff * 22.0f + lieS * 10.0f;
    float fallAngle = -dizzyFall * 1.46f + std::sin(physics.time * 9.5f) * 0.16f * preWobble;
    float fallShiftX = dizzyFall * 56.0f;
    float fallShiftY = dizzyFall * 20.0f;
    const Pt headCenter = restingHeadPosition(physics, skin, lieS);
    // Pour onto the soil below the cat and its tail. The can itself stays
    // with the lifted paw, using the same solved wrist in both passes.
    if (desk && pose.id==catdesk::CarePose && desk->director.m.act==catdesk::Water)
      drawFrontPaws(g,seatX,seatY,breath,physics,skin,false,true,desk,true);
    auto art = [&](bool behindPaws) {
      if (!secretrig::active(pose)) return;
      if (pose.id==catdesk::CarePose) {
        if (desk && behindPaws) desk->draw(g,true,true);
        else if (desk) desk->foreground(g,{headCenter.x,headCenter.y});
        return;
      }
      const auto saved = g.Save();
      const bool dark = skin.palette.body.luminance() < .37;
      if (behindPaws) drawSecretArt(g,pose,true,dark);
      else drawSecretArt(g,pose,false,dark,physics,skin,headCenter);
      g.Restore(saved);
    };

    if (!peek) {
      drawMouse(g, physics, kbSkin);
      drawKeyboard(g, physics, kbSkin, settings.eyeTheme, settings.showKeyLegends, settings.keyboardMarquee, flipped);
      if (!seatedOnlyPass()) drawDeskDecorations(g, physics, skin, flipped);
    }

    GraphicsState fallState = g.Save();
    if (dizzy > 0.01f) {
      g.TranslateTransform(seatX + fallShiftX, seatY + fallShiftY);
      g.RotateTransform(fallAngle * RadToDeg);
      g.TranslateTransform(-seatX, -seatY);
    }

    if (isDazed(skin)) drawDazedSword(g, seatX, seatY, physics);
    const bool tailInFront = physics.tailTyping.value > 0.05f || lieS >= 0.45f;
    float tailSplitT = 0.0f;
    if (skin.hasPartTexture("tail") && tailInFront) {
      const TailCurve tail = tailCurve(seatX, seatY, physics, skin);
      tailSplitT = partwarp::findTailFrontSplitT(
        {tail.root.X, tail.root.Y}, {tail.c1.X, tail.c1.Y},
        {tail.c2.X, tail.c2.Y}, {tail.tip.X, tail.tip.Y},
        seatX, skin.shape.bodyWidth, lie
      );
    }
    if (whiteOutlineEnabled()) {
      drawTail(g, seatX, seatY, physics, skin, true);
      drawEarsLayer(g, headCenter, physics, skin, true);
      drawUnifiedSilhouette(g, seatX, seatY, headCenter, breath, physics, skin, true);
      if (physics.hindFootActive.value > 0.03f) {
        drawHindFoot(g, seatX, seatY, physics, skin, true);
      }
      drawFrontPaws(g, seatX, seatY, breath, physics, skin, true);
      drawDreamPaws(g,seatX,seatY,physics,skin,true);
    }
    if (!tailInFront || tailSplitT > 0.0f) {
      drawTail(g, seatX, seatY, physics, skin, false, 0.0f, tailInFront ? tailSplitT : 1.0f);
      if (!tailInFront && !skin.decorations.empty()) {
        drawDecorations(g, seatX, seatY, headCenter, physics, skin, nullptr, nullptr, anchorBit(SkinAnchorPoint::TailTip));
      }
    }

    drawEarsLayer(g, headCenter, physics, skin);

    if (skin.hasPhotoHead)
      drawDecorations(g, seatX, seatY, headCenter, physics, skin, nullptr, nullptr, anchorBit(SkinAnchorPoint::Face), flipped, true);
    drawUnifiedSilhouette(g, seatX, seatY, headCenter, breath, physics, skin);

    if (physics.hindFootActive.value > 0.03f) {
      drawHindFoot(g, seatX, seatY, physics, skin);
    }

    drawFrontPaws(g, seatX, seatY, breath, physics, skin);

    if (!skin.decorations.empty()) {
      drawDecorations(g, seatX, seatY, headCenter, physics, skin, nullptr, nullptr, anchorBit(SkinAnchorPoint::Neck), flipped);
    }

    drawHeadFeatures(g, headCenter, physics, settings.eyeTheme, skin, 0.0f, 0.0f, settings.overrideSkinIris);

    if (!skin.decorations.empty()) {
      drawDecorations(g, seatX, seatY, headCenter, physics, skin, nullptr, nullptr,
              anchorBit(SkinAnchorPoint::Face) | anchorBit(SkinAnchorPoint::HeadTop), flipped);
    }

    // Unraised paws are already behind the neck. Lifted paws cover the
    // actual face/portrait, with props split into back and front passes.
    art(true);
    if (secretrig::weight(pose,true) > .001f || secretrig::weight(pose,false) > .001f)
      drawFrontPaws(g,seatX,seatY,breath,physics,skin,false,true,desk);

    if (physics.musicIntensity > 0.01f) {
      drawMeetingHeadphones(g, headCenter, physics, settings.eyeTheme, skin);
    }

    if (tailInFront) {
      drawTail(g, seatX, seatY, physics, skin, false, tailSplitT, 1.0f);
      drawDreamPaws(g,seatX,seatY,physics,skin);
      if (!skin.decorations.empty()) {
        drawDecorations(g, seatX, seatY, headCenter, physics, skin, nullptr, nullptr, anchorBit(SkinAnchorPoint::TailTip), flipped);
      }
    }

    g.Restore(fallState);
    art(false);

    if (dizzy > 0.10f) {
      float relX = headCenter.x - seatX;
      float relY = headCenter.y - seatY;
      float worldHeadX = seatX + fallShiftX + relX * std::cos(fallAngle) - relY * std::sin(fallAngle);
      float worldHeadY = seatY + fallShiftY + relX * std::sin(fallAngle) + relY * std::cos(fallAngle);
      float dAlpha = std::min(1.0f, (dizzy - 0.10f) / 0.22f);
      float starLift = 42.0f + dizzyFall * 10.0f;
      GraphicsState ss = g.Save();
      g.TranslateTransform(worldHeadX, worldHeadY - starLift);
      SolidBrush sb(Color((BYTE)(245 * dAlpha), 255, 220, 56));
      for (int i = 0; i < 3; ++i) {
        float ang = physics.dizzyPhase * 0.85f + (float)i * (6.283185f / 3.0f);
        float sx = std::cos(ang) * 26.0f;
        float sy = std::sin(ang) * 6.5f;
        float r = 4.4f * (0.75f + 0.25f * std::sin(ang));
        PointF pts[8];
        float rot = physics.dizzyPhase + (float)i;
        for (int k = 0; k < 8; ++k) {
          float rad = (k % 2 == 0) ? r : r * 0.42f;
          float a = rot + (float)k * 0.785398f;
          pts[k] = PointF(sx + std::cos(a) * rad, sy + std::sin(a) * rad);
        }
        g.FillPolygon(&sb, pts, 8);
      }
      g.Restore(ss);
    }

    if (!peek && !physics.floatingKeycaps.empty() && !seatedOnlyPass()) {
      drawFloatingKeycaps(g, physics, flipped);
    }

    drawSparkles(g, physics, settings.eyeTheme, flipped);

    g.Restore(flipState);

    if (!peek && settings.isEditMode) {
      drawEditOverlay(g, settings.scale, settings.rotationDeg, flipped);
    }
  }

  static void drawEditOverlay(Gdiplus::Graphics& g, float scale, float rotationDeg, bool flipHorizontal) {
    using namespace Gdiplus;
    GraphicsPath boxPath;
    addRoundedRect(boxPath, 10.0f, 26.0f, 340.0f, 284.0f, 12.0f);

    Pen dashPen(Color(235, 51, 158, 255), 1.6f);
    REAL dashes[2] = { 4.5f, 3.0f };
    dashPen.SetDashPattern(dashes, 2);
    g.DrawPath(&dashPen, &boxPath);

    Pen stemPen(Color(235, 51, 158, 255), 1.6f);
    stemPen.SetStartCap(LineCapRound); stemPen.SetEndCap(LineCapRound);
    g.DrawLine(&stemPen, 180.0f, 26.0f, 180.0f, 20.0f);

    constexpr Pt corners[4] = { {10.0f, 26.0f}, {350.0f, 26.0f}, {10.0f, 310.0f}, {350.0f, 310.0f} };
    SolidBrush whiteBrush(Color(255, 255, 255, 255));
    Pen handlePen(Color(255, 36, 133, 245), 2.0f);
    for (const auto& c : corners) {
      g.FillEllipse(&whiteBrush, c.x - 6.0f, c.y - 6.0f, 12.0f, 12.0f);
      g.DrawEllipse(&handlePen, c.x - 6.0f, c.y - 6.0f, 12.0f, 12.0f);
    }

    constexpr float rx = 180.0f, ry = 12.0f, rr = 8.5f;
    g.FillEllipse(&whiteBrush, rx - rr, ry - rr, rr * 2.0f, rr * 2.0f);
    g.DrawEllipse(&handlePen, rx - rr, ry - rr, rr * 2.0f, rr * 2.0f);
    Pen arcPen(Color(255, 36, 133, 245), 1.45f);
    arcPen.SetStartCap(LineCapRound); arcPen.SetEndCap(LineCapRound);
    g.DrawArc(&arcPen, rx - 4.2f, ry - 4.2f, 8.4f, 8.4f, -35.0f, 275.0f);
    PointF arrowPts[3] = {
      PointF(rx + 2.0f, ry - 5.2f),
      PointF(rx + 4.4f, ry - 2.3f),
      PointF(rx + 1.0f, ry - 1.9f)
    };
    g.DrawLines(&arcPen, arrowPts, 3);

    wchar_t buf[48] = {};
    int degInt = (int)std::lround(rotationDeg);
    if (degInt == -180) degInt = 180;
    if (degInt != 0 && flipHorizontal) {
      swprintf_s(buf, L"%.0f%% \u00B7 %d\u00B0 \u00B7 \u21C4", scale * 100.0f, degInt);
    } else if (degInt != 0) {
      swprintf_s(buf, L"%.0f%% \u00B7 %d\u00B0", scale * 100.0f, degInt);
    } else if (flipHorizontal) {
      swprintf_s(buf, L"%.0f%% \u00B7 \u21C4", scale * 100.0f);
    } else {
      swprintf_s(buf, L"%.0f%%", scale * 100.0f);
    }
    FontFamily ff(L"Segoe UI");
    Font spFont(&ff, 9.5f, FontStyleBold, UnitPixel);
    StringFormat sf;
    sf.SetAlignment(StringAlignmentCenter);
    sf.SetLineAlignment(StringAlignmentCenter);
    RectF meas;
    g.MeasureString(buf, -1, &spFont, PointF(0, 0), &meas);
    float pillW = std::max(44.0f, meas.Width + 14.0f);
    float pillX = 180.0f - pillW * 0.5f;
    GraphicsPath sp;
    addRoundedRect(sp, pillX, 290.0f, pillW, 16.0f, 6.0f);
    fillPathC(g, Color(210, 30, 33, 41), sp);
    g.DrawString(buf, -1, &spFont, RectF(pillX, 290.0f, pillW, 16.0f), &sf, &whiteBrush);
  }

private:
  static constexpr float PeekWidth = 130.0f;
  static constexpr float PeekHeight = 139.0f;
  static constexpr float PeekRotation = -75.0f;
  static constexpr float PeekScale = 0.92f;
  static constexpr float PeekHeadInset = 12.0f;
  static constexpr float PeekHeadY = PeekHeight - 61.0f;
  static constexpr Pt PeekHeadAnchor = {180.0f, 186.0f};

  static bool ellipseContains(Pt p, Pt center, Pt radii) {
    const float x = (p.x - center.x) / radii.x;
    const float y = (p.y - center.y) / radii.y;
    return x * x + y * y <= 1.0f;
  }

  static float restBlend(const CatPhysics& physics) {
    const float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    return lie * lie * (3.0f - 2.0f * lie);
  }

  static Pt restingHeadPosition(const CatPhysics& physics, const SkinSpec& skin, float rest) {
    const bool classic = isClassicBlack(skin) || isSiamese(skin) || isShorthair(skin) || isOrangeWhite(skin);
    const float sharedSleepHead = classic ? (standardBuild().headLift - buildOf(skin).headLift) * rest : 0.0f;
    const Pt head = baseHeadPosition(physics, skin);
    return {head.x - rest * 4.0f, head.y + rest * 60.0f + sharedSleepHead};
  }

  struct PeekForepaw {
    Pt center;
    float shoulderOffset;
    bool nearSide;

    float width() const { return nearSide ? 18.0f : 16.0f; }

    Pt radii(const SkinSpec& skin) const {
      if (skin.renderStyle == SkinRenderStyle::Beagle) return {12.2f, 8.8f};
      const float radius = width() * 0.58f;
      return isDazed(skin) ? Pt{radius * 1.28f, radius * 1.31f}
                : Pt{radius, radius * 0.85f};
    }
  };

  static std::array<PeekForepaw, 2> peekForepaws(const CatPhysics& physics) {
    const float nuzzle = physics.breathingOffset() * 0.18f;
    return {{{{-3.2f, -27.0f + nuzzle}, -11.0f, false},
        {{-4.0f, 33.0f - nuzzle}, 9.0f, true}}};
  }

  static void drawPeekPaws(Gdiplus::Graphics& g, const CatPhysics& physics, const SkinSpec& skin) {
    using namespace Gdiplus;
    const auto state = g.Save();
    g.TranslateTransform(PeekWidth, PeekHeadY);
    g.SetClip(RectF(-24.0f, -46.0f, 24.0f, 100.0f), CombineModeIntersect);
    const auto& crease = skin.palette.outline.set ? skin.palette.outline : skin.palette.crease;
    const auto creaseColor = [&](float alpha) {
      return Color(byteOf(alpha), byteOf(crease.r), byteOf(crease.g), byteOf(crease.b));
    };
    for (const auto& paw : peekForepaws(physics)) {
      const Pt center = paw.center;
      if (skin.renderStyle == SkinRenderStyle::Beagle) {
        drawBeagleSprite(g, getBeagleAtlasBitmap(), beagle_atlas::SP_SLEEP_FRONT_PAW,
                center.x, center.y, 0.42f, paw.nearSide ? -0.22f : 0.24f);
        continue;
      }
      const Pt shoulder = {15.0f, center.y + paw.shoulderOffset};
      const Pt elbow = {4.0f, center.y + paw.shoulderOffset * 0.25f};
      if (whiteOutlineEnabled()) {
        drawLimb(g, shoulder, elbow, center, paw.width() - 3.0f, paw.width(), paw.nearSide,
            0.65f, skin, true, true);
      }
      drawLimb(g, shoulder, elbow, center, paw.width() - 3.0f, paw.width(), paw.nearSide,
          0.65f, skin, true);

      const Pt radii = paw.radii(skin);
      drawEllipseC(g, creaseColor(std::min(0.70, crease.a * 0.85)), 1.05f, center.x - radii.x, center.y - radii.y, radii.x * 2.0f, radii.y * 2.0f);
      Pen toes(creaseColor(std::min(0.48, crease.a * 0.58)), 0.9f);
      setRound(toes);
      for (const float delta : {-2.9f, 2.9f}) {
        const float y = center.y + delta;
        GraphicsPath line;
        addQuadBezier(line, {center.x + 5.0f, y}, {center.x + 2.8f, y - 0.6f},
               {center.x + 0.8f, y + 0.9f});
        g.DrawPath(&toes, &line);
      }
    }
    g.Restore(state);
  }

  static bool& whiteOutlineEnabled() {
    static thread_local bool enabled = true;
    return enabled;
  }
  static Gdiplus::Color catBlack(BYTE a = 255)      { return Gdiplus::Color(a, 22, 22, 24); }
  static constexpr float BlackOutlineW = 1.8f;
  static Gdiplus::Color blackOutline(BYTE a = 245)  { return Gdiplus::Color(a, 255, 255, 255); }
  static Gdiplus::Color rgb(unsigned int hex, BYTE a = 255) { return Gdiplus::Color(a, (hex >> 16) & 255, (hex >> 8) & 255, hex & 255); }

  static bool isBuiltInCoat(const SkinSpec& skin, const char* builtinId) { return skin.builtIn && skin.id == builtinId; }
  static bool isClassicBlack(const SkinSpec& skin) { return isBuiltInCoat(skin, "builtin:0"); }
  static bool isSiamese(const SkinSpec& skin)      { return isBuiltInCoat(skin, "builtin:1"); }
  static bool isShorthair(const SkinSpec& skin)    { return isBuiltInCoat(skin, "builtin:2"); }
  static bool isOrangeWhite(const SkinSpec& skin)  { return isBuiltInCoat(skin, "builtin:3"); }
  static bool isDazed(const SkinSpec& skin)        { return skin.renderStyle == SkinRenderStyle::Dazed || isBuiltInCoat(skin, "builtin:4"); }
  static bool isTabby(const SkinSpec& skin)        { return isBuiltInCoat(skin, "builtin:5"); }
  static bool isPatternedBuiltIn(const SkinSpec& skin) { return isShorthair(skin) || isOrangeWhite(skin); }
  static bool isClassicBlackRim(const SkinSpec& skin) {
    return skin.id == "builtin:0" || (!skin.colorpoint() && !skin.palette.outline.set && !skin.idleLegsTinted && skin.marks.empty() && skin.regions.empty() && skin.palette.body.luminance() < 0.12);
  }
  static bool isMilkMark(const SkinMark& mark) {
    return std::fabs(mark.color.r - 242.0 / 255.0) < 0.01 &&
       std::fabs(mark.color.g - 238.0 / 255.0) < 0.01 &&
       std::fabs(mark.color.b - 228.0 / 255.0) < 0.01;
  }
  static bool shouldSkipJawHeadClip(const SkinMark& mark) {
    if (mark.clipToBib) return true;
    if (mark.space != SkinSpace::Head || mark.stroke || !isMilkMark(mark)) return false;
    for (const auto& pt : mark.points) {
      if (std::fabs(pt.x) > 46.0f) return true;
    }
    return false;
  }

  struct Build {
    float headLift;
    float cheekHalfW, crownCtrlW, crownBaseY, cheekY, cheekCtrlTopY, neckPinchX, neckCtrlY;
    float hipHalfW, waistCtrlW, waistCtrlY, botOuterW, botInnerW, botHalfW;
    float earFold, earLen, earInX, earInY, earOutX, earOutY, earTipX, earTipY, earTipSpread;
    float tailWidth;
    float hindLeftX, hindW, hindRightX, hindLeftY, hindLeftH, hindStaggerY, hindStaggerH;
    float idleTopDY, idleTopX, idleBotX, shoulderX, limbStartW, limbEndW;
    bool sleekEyes;
  };
  static const Build& standardBuild() {
    static const Build standard = { 0.0f,
      42.5f, 26.0f, -30.0f, 5.0f, -14.0f, 2.5f, 24.0f,
      49.0f, 51.5f, -48.0f, 47.0f, 36.0f, 24.0f,
      0.06f, 32.0f, 9.0f, -16.0f, 35.0f, -5.0f, 24.5f, -20.0f, 3.8f,
      11.0f,
      -35.0f, 17.0f, 18.0f, 3.0f, 11.0f, 4.5f, 12.5f,
      30.0f, 18.0f, 16.0f, 20.0f, 19.0f, 13.5f,
      false };
    return standard;
  }
  static const Build& buildOf(const SkinSpec& skin) {
    static const Build sleek = { -3.0f,
      42.5f, 25.0f, -29.5f, 6.5f, -13.0f, 6.5f, 27.5f,
      44.5f, 41.0f, -50.0f, 42.0f, 32.0f, 22.0f,
      0.14f, 29.5f, 10.0f, -16.5f, 35.5f, -4.5f, 25.0f, -18.5f, 4.2f,
      9.5f,
      -31.0f, 15.5f, 15.5f, 3.5f, 12.0f, 4.5f, 12.5f,
      31.0f, 16.5f, 15.0f, 18.5f, 17.0f, 12.5f,
      true };
    return skin.shape.build == SkinBuild::Sleek ? sleek : standardBuild();
  }

  static float around(float v, float c, float k) { return k == 1.0f ? v : c + (v - c) * k; }

  static BYTE byteOf(double v) { return (BYTE)std::lround(std::clamp(v, 0.0, 1.0) * 255.0); }
  static Gdiplus::Color col(const SkinColor& c) { return Gdiplus::Color(byteOf(c.a), byteOf(c.r), byteOf(c.g), byteOf(c.b)); }
  static Gdiplus::Color withAlpha(const SkinColor& c, BYTE a) { return Gdiplus::Color(a, byteOf(c.r), byteOf(c.g), byteOf(c.b)); }
  static Gdiplus::Color colMul(const SkinColor& c, float alphaMul) {
    return withAlpha(c, byteOf(c.a * std::clamp((double)alphaMul, 0.0, 1.0)));
  }
  static Gdiplus::Color creaseWith(const SkinColor& c, BYTE a) { return colMul(c, (float)a / 255.0f); }

  static Gdiplus::PointF headPoint(SkinPoint p, bool skull, const SkinSpec& skin, Pt head, const CatPhysics& physics, bool whiteSurface = false) {
    kurorig::Vec2 q = kurorig::headPoint(p.x, p.y, skull, skin.headSurface == SkinHeadSurface::Dome, skin.shape.headScale,
                      physics.headYaw.value, physics.headPitch.value, physics.headTilt.value,
                      head.x, head.y, whiteSurface);
    return {q.x, q.y};
  }
  static Gdiplus::PointF bodyPoint(SkinPoint p, const SkinSpec& skin, float seatX, float seatY, const CatPhysics& physics) {
    kurorig::Vec2 q = kurorig::bodyPoint(p.x, p.y, skin.shape.bodyWidth, physics.bodySquash.value, physics.lieIntensity.value,
                      physics.bodyTilt.value, seatX, seatY);
    return {q.x, q.y};
  }
  static Gdiplus::PointF coatMarkPoint(CoatPoint p, bool headSurface, bool skull, CatCoatTheme coat, float seatX, float seatY, Pt head, const CatPhysics& physics, bool whiteSurface = false) {
    kurorig::Vec2 q = headSurface
      ? kurorig::headPoint(p.x, p.y, skull, coat == CatCoatTheme::OrangeWhite, 1.0f, physics.headYaw.value, physics.headPitch.value,
                physics.headTilt.value, head.x, head.y, whiteSurface)
      : kurorig::bodyPoint(p.x, p.y, 1.0f, physics.bodySquash.value, physics.lieIntensity.value, physics.bodyTilt.value, seatX, seatY);
    return {q.x, q.y};
  }
  static void drawCoatMarks(Gdiplus::Graphics& g, float seatX, float seatY, Pt head, const CatPhysics& physics, CatCoatTheme coat) {
    using namespace Gdiplus;
    const auto& marks = coat == CatCoatTheme::Shorthair ? shorthairMarks() : orangeWhiteMarks();
    const CoatMark* bib = nullptr;
    for (const auto& mark : marks) if (mark.head && !mark.skull && mark.rgb == 0xF2EEE4) {
      for (const auto& p : mark.points) if (std::abs(p.x) > 46) { bib = &mark; break; }
      if (bib) break;
    }
    float overlap = std::min(1.0f, std::abs(physics.headYaw.value) * std::max(0.0f, physics.headPitch.value));
    float coverage = overlap * overlap * (3.0f - 2.0f * overlap);
    for (const auto& mark : marks) {
      if (mark.clipToBib && coverage == 0) continue;
      GraphicsState saved = g.Save();
      if (mark.clipToBib && bib) {
        std::vector<PointF> clipPoints;
        for (const auto& p : bib->points) clipPoints.push_back(coatMarkPoint(p, true, false, coat, seatX, seatY, head, physics, true));
        GraphicsPath clip; clip.AddPolygon(clipPoints.data(), (INT)clipPoints.size()); g.SetClip(&clip, CombineModeIntersect);
      }
      std::vector<PointF> points;
      for (auto p : mark.points) {
        if (mark.clipToBib) {
          float rim = std::min(1.0f, std::max(0.0f, (p.y - 20.0f) / 6.0f));
          p.x *= 1.0f - 0.5f * rim * (1.0f - coverage);
          if (p.y > 20.0f) p.y = 20.0f + (p.y - 20.0f) * (0.75f + 0.25f * coverage);
        }
        points.push_back(coatMarkPoint(p, mark.head, mark.skull, coat, seatX, seatY, head, physics, mark.rgb == 0xF2EEE4));
      }
      GraphicsPath path(FillModeWinding);
      Color color = rgb(mark.rgb, (BYTE)(mark.alpha * 255));
      if (mark.width == 0) {
        if (points.size() >= 3) { path.AddPolygon(points.data(), (INT)points.size()); SolidBrush brush(color); g.FillPath(&brush, &path); }
        else if (points.size() == 2) { Pen pen(color, 1.0f); g.DrawLine(&pen, points[0], points[1]); }
        else if (points.size() == 1) { SolidBrush brush(color); g.FillEllipse(&brush, points[0].X - 0.5f, points[0].Y - 0.5f, 1.0f, 1.0f); }
      } else {
        if (points.size() == 1) {
          SolidBrush brush(color);
          float r = mark.width * 0.5f;
          g.FillEllipse(&brush, points[0].X - r, points[0].Y - r, mark.width, mark.width);
        } else {
          path.AddLines(points.data(), (INT)points.size());
          drawRoundPathC(g, color, mark.width, path);
        }
      }
      g.Restore(saved);
    }
  }
  template <class Map>
  static std::vector<Gdiplus::PointF> mapPoints(const std::vector<SkinPoint>& pts, Map map) {
    std::vector<Gdiplus::PointF> out;
    out.reserve(pts.size());
    for (const SkinPoint& p : pts) out.push_back(map(p));
    return out;
  }
  static const std::vector<BYTE>& airbrushStampPixels(const SkinColor& color) {
    static std::unordered_map<uint32_t, std::vector<BYTE>> cache;
    uint32_t key = ((uint32_t)byteOf(color.a) << 24)
          | ((uint32_t)byteOf(color.r) << 16)
          | ((uint32_t)byteOf(color.g) << 8)
          | (uint32_t)byteOf(color.b);
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    if (cache.size() >= 256) cache.clear();

    constexpr int S = 64;
    constexpr float center = 31.5f;
    constexpr float rad = 29.5f;
    std::vector<BYTE> buf((size_t)(S * S * 4), 0);
    double baseA = std::clamp(color.a, 0.0, 1.0);
    double cr = std::clamp(color.r, 0.0, 1.0);
    double cg = std::clamp(color.g, 0.0, 1.0);
    double cb = std::clamp(color.b, 0.0, 1.0);
    for (int py = 0; py < S; ++py) {
      for (int px = 0; px < S; ++px) {
        float d = std::hypot((float)px - center, (float)py - center) / rad;
        double falloff = 0.0;
        if (d <= 0.45f) falloff = 0.34 + (0.16 - 0.34) * (d / 0.45);
        else if (d < 1.0f) falloff = 0.16 * (1.0 - (d - 0.45) / 0.55);
        double pa = std::clamp(baseA * falloff, 0.0, 1.0);
        BYTE A = (BYTE)std::lround(pa * 255.0);
        BYTE R = std::min(A, (BYTE)std::lround(cr * pa * 255.0));
        BYTE G = std::min(A, (BYTE)std::lround(cg * pa * 255.0));
        BYTE B = std::min(A, (BYTE)std::lround(cb * pa * 255.0));
        size_t idx = (size_t)(py * S + px) * 4;
        buf[idx + 0] = B;
        buf[idx + 1] = G;
        buf[idx + 2] = R;
        buf[idx + 3] = A;
      }
    }
    return cache.emplace(key, std::move(buf)).first->second;
  }
  template <class Map>
  static void drawMark(Gdiplus::Graphics& g, const SkinMark& mark, Map map, bool roundCaps = true) {
    using namespace Gdiplus;
    if (mark.points.empty()) return;
    std::vector<PointF> points = mapPoints(mark.points, map);
    Color color = col(mark.color);
    if (!mark.stroke) {
      if (points.size() == 1) {
        fillEllipseC(g, color, points[0].X - 1.0f, points[0].Y - 1.0f, 2.0f, 2.0f);
        return;
      }
      if (points.size() == 2) {
        Pen pen(color, 1.0f);
        pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound);
        g.DrawLine(&pen, points[0], points[1]);
        return;
      }
      GraphicsPath path(FillModeWinding);
      path.AddPolygon(points.data(), (INT)points.size());
      fillPathC(g, color, path);
      return;
    }

    auto isSingleDot = [&]() -> bool {
      if (points.size() <= 1) return true;
      for (size_t i = 1; i < points.size(); ++i) {
        if (std::hypot(points[i].X - points[0].X, points[i].Y - points[0].Y) >= 0.001f) return false;
      }
      return true;
    };

    float baseW = mark.width > 0.0f ? mark.width : 2.0f;
    if (mark.brush == SkinBrush::Airbrush) {
      float radius = std::max(2.2f, baseW * 1.15f);
      float stepDist = std::max(1.4f, radius * 0.34f);
      float drawR = radius * (32.0f / 29.5f);
      const auto& px = airbrushStampPixels(mark.color);
      Bitmap stampBmp(64, 64, 64 * 4, PixelFormat32bppPARGB, const_cast<BYTE*>(px.data()));
      GraphicsState st = g.Save();
      g.SetInterpolationMode(InterpolationModeBilinear);
      g.SetPixelOffsetMode(PixelOffsetModeHalf);
      auto stamp = [&](float x, float y) {
        g.DrawImage(&stampBmp, RectF(x - drawR, y - drawR, drawR * 2.0f, drawR * 2.0f),
              0.0f, 0.0f, 64.0f, 64.0f, UnitPixel);
      };
      if (points.size() == 1) {
        stamp(points[0].X, points[0].Y);
      } else {
        float carry = 0.0f;
        stamp(points[0].X, points[0].Y);
        for (size_t i = 1; i < points.size(); ++i) {
          const PointF& a = points[i - 1], &b = points[i];
          float seg = std::hypot(b.X - a.X, b.Y - a.Y);
          if (seg < 0.001f) continue;
          float d = stepDist - carry;
          while (d <= seg) {
            float t = d / seg;
            stamp(a.X + (b.X - a.X) * t, a.Y + (b.Y - a.Y) * t);
            d += stepDist;
          }
          carry = seg - (d - stepDist);
        }
      }
      g.Restore(st);
      return;
    }

    if (mark.brush == SkinBrush::Soft || mark.brush == SkinBrush::Smudge) {
      float soft = std::max(0.0f, std::min(1.0f, mark.softness));
      struct Pass { float mul; float a; };
      Pass passes[4];
      if (mark.brush == SkinBrush::Smudge) {
        passes[0] = {1.0f + soft * 1.25f, 0.12f};
        passes[1] = {1.0f + soft * 0.72f, 0.18f};
        passes[2] = {1.0f + soft * 0.25f, 0.28f};
        passes[3] = {0.68f, 0.42f};
      } else {
        passes[0] = {1.0f + soft * 1.15f, 0.14f};
        passes[1] = {1.0f + soft * 0.65f, 0.24f};
        passes[2] = {1.0f + soft * 0.22f, 0.38f};
        passes[3] = {0.72f, 0.62f};
      }
      if (isSingleDot()) {
        for (const Pass& p : passes) {
          SkinColor sc = mark.color;
          sc.a *= p.a;
          float r = std::max(0.3f, baseW * p.mul * 0.5f);
          fillEllipseC(g, col(sc), points[0].X - r, points[0].Y - r, r * 2.0f, r * 2.0f);
        }
        return;
      }
      GraphicsPath path;
      path.AddLines(points.data(), (INT)points.size());
      for (const Pass& p : passes) {
        SkinColor sc = mark.color;
        sc.a *= p.a;
        Pen pen(col(sc), std::max(0.6f, baseW * p.mul));
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        pen.SetLineJoin(LineJoinRound);
        g.DrawPath(&pen, &path);
      }
      return;
    }

    if (isSingleDot()) {
      if (roundCaps) {
        float r = baseW * 0.5f;
        fillEllipseC(g, color, points[0].X - r, points[0].Y - r, baseW, baseW);
      }
      return;
    }

    if (!roundCaps) {
      Pen pen(color, baseW);
      if (points.size() == 2) g.DrawLine(&pen, points[0].X, points[0].Y, points[1].X, points[1].Y);
      else { pen.SetLineJoin(LineJoinRound); g.DrawLines(&pen, points.data(), (INT)points.size()); }
    }
    else {
      GraphicsPath path;
      path.AddLines(points.data(), (INT)points.size());
      Pen pen(color, baseW);
      pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound); pen.SetLineJoin(LineJoinRound);
      g.DrawPath(&pen, &path);
    }
  }
  template <class Map>
  static void drawRegion(Gdiplus::Graphics& g, const SkinRegion& region, Map map) {
    using namespace Gdiplus;
    std::vector<PointF> points = mapPoints(region.flat, map);
    SolidBrush brush(col(region.fill));
    g.FillPolygon(&brush, points.data(), (INT)points.size(), FillModeWinding);
  }
  static void jawSide(Gdiplus::GraphicsPath& path, bool headSide, const SkinSpec& skin, Pt head, const CatPhysics& physics) {
    std::vector<Gdiplus::PointF> pts = mapPoints(skinJawSide(headSide, skin.shape.cheekFullness),
      [&](SkinPoint p) { return headPoint(p, false, skin, head, physics); });
    path.AddPolygon(pts.data(), (INT)pts.size());
  }

  static void clipTemplateSkull(Gdiplus::Graphics& g, const SkinSpec& skin, Pt head, const CatPhysics& physics, bool outline = false) {
    if (!skin.hasPhotoHead || (!outline && skin.palette.body.a == 0)) return;
    Gdiplus::GraphicsPath body;
    if (skin.hasPhotoCoat()) {
      // Same quadratic jaw mask as the workshop, converted to a cubic.
      // The actual neck width and silhouette are left untouched.
      auto p = [&](float x, float y){ return headPoint({x,y}, true, skin, head, physics); };
      body.AddLine(p(-400,400),p(400,400));
      body.AddLine(p(400,42),p(60,42));
      body.AddBezier(p(60,42),p(20,14.f/3),p(-20,14.f/3),p(-60,42));
      body.AddLine(p(-60,42),p(-400,42));
      body.CloseFigure();
    } else jawSide(body, false, skin, head, physics);
    g.SetClip(&body, Gdiplus::CombineModeIntersect);
  }

  static bool drawBoundCoat(Gdiplus::Graphics& g, const SkinPartTexture& tex,
                            float seatX, float seatY, const std::array<float,32>& rig) {
    using namespace Gdiplus;
    struct CoatFrame {
      uint64_t tag = 0;
      std::array<float,32> pose{};
      int bounds[4]{};
      std::vector<uint8_t> pixels;
    };
    static CoatFrame frame;
    if (!tex.cacheTag || tex.premulRGBA.size() != size_t(tex.pixelWidth)*tex.pixelHeight*4) return false;
    if (frame.tag != tex.cacheTag || frame.pose != rig) {
      frame.tag = 0;
      if (!cat_coat_bounds(rig.data(),frame.bounds)) return false;
      frame.pixels.resize(size_t(frame.bounds[2])*frame.bounds[3]*4);
      if (!cat_photo_coat(tex.premulRGBA.data(),tex.pixelWidth,tex.pixelHeight,rig.data(),
                          frame.pixels.data(),int(frame.pixels.size()))) return false;
      for (size_t i=0; i<frame.pixels.size(); i+=4) std::swap(frame.pixels[i],frame.pixels[i+2]);
      frame.tag = tex.cacheTag;
      frame.pose = rig;
    }
    int w=frame.bounds[2], h=frame.bounds[3];
    Bitmap bitmap(w,h,w*4,PixelFormat32bppPARGB,frame.pixels.data());
    return bitmap.GetLastStatus()==Ok &&
        g.DrawImage(&bitmap,RectF(seatX+frame.bounds[0],seatY+frame.bounds[1],w*.5f,h*.5f),
                    0.f,0.f,float(w),float(h),UnitPixel)==Ok;
  }

  static Gdiplus::Color eyePrimary(EyeColorTheme t, BYTE a = 255) {
    switch (t) {
      case EyeColorTheme::NeonChartreuse: return Gdiplus::Color(a, 201, 242, 64);
      case EyeColorTheme::SiameseBlue:    return Gdiplus::Color(a, 176, 218, 242);
      case EyeColorTheme::WarmAmber:      return Gdiplus::Color(a, 250, 194, 56);
      case EyeColorTheme::IceCyan:        return Gdiplus::Color(a, 115, 235, 245);
      case EyeColorTheme::ReferenceHazel: return Gdiplus::Color(a, 218, 178, 87);
      case EyeColorTheme::OliveGold:      return Gdiplus::Color(a, 191, 179, 102);
      case EyeColorTheme::SoftAmber: return Gdiplus::Color(a, 217, 173, 85);
    }
    return Gdiplus::Color(a, 201, 242, 64);
  }

  static Gdiplus::Color eyeGlow(EyeColorTheme t) {
    switch (t) {
      case EyeColorTheme::NeonChartreuse: return Gdiplus::Color(217, 196, 242, 61);
      case EyeColorTheme::SiameseBlue:    return Gdiplus::Color(204, 173, 217, 242);
      case EyeColorTheme::WarmAmber:      return Gdiplus::Color(217, 250, 189, 51);
      case EyeColorTheme::IceCyan:        return Gdiplus::Color(217, 107, 230, 250);
      case EyeColorTheme::ReferenceHazel: return Gdiplus::Color(217, 218, 178, 87);
      case EyeColorTheme::OliveGold:      return Gdiplus::Color(217, 191, 179, 102);
      case EyeColorTheme::SoftAmber:      return Gdiplus::Color(217, 217, 173, 85);
    }
    return Gdiplus::Color(217, 196, 242, 61);
  }

  static Gdiplus::Color blendColor(Gdiplus::Color a, Gdiplus::Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    auto lerp = [t](BYTE x, BYTE y) -> BYTE { return (BYTE)std::clamp((int)(x + (y - x) * t + 0.5f), 0, 255); };
    return Gdiplus::Color(lerp(a.GetA(), b.GetA()), lerp(a.GetR(), b.GetR()), lerp(a.GetG(), b.GetG()), lerp(a.GetB(), b.GetB()));
  }

  static Gdiplus::Color hsvColor(float h, float s, float v, BYTE a = 255) {
    h = h - std::floor(h);
    float c = v * s;
    float x = c * (1.0f - std::fabs(std::fmod(h * 6.0f, 2.0f) - 1.0f));
    float m = v - c;
    float r = 0.0f, g = 0.0f, b = 0.0f;
    switch ((int)(h * 6.0f) % 6) {
      case 0: r = c; g = x; break;
      case 1: r = x; g = c; break;
      case 2: g = c; b = x; break;
      case 3: g = x; b = c; break;
      case 4: r = x; b = c; break;
      default: r = c; b = x; break;
    }
    return Gdiplus::Color(a, (BYTE)((r + m) * 255.0f), (BYTE)((g + m) * 255.0f), (BYTE)((b + m) * 255.0f));
  }

  static float marqueeWave(KeyboardMarqueeMode mode, float phase, float t) {
    if (mode == KeyboardMarqueeMode::Ripple) {
      const float fromCenter = std::fabs(t - 0.5f) * 2.0f;
      return std::exp(-std::fabs(phase - fromCenter) / 0.10f);
    }
    float distance = phase - t;
    if (mode == KeyboardMarqueeMode::Loop) distance = std::fmod(distance, 1.0f);
    if (distance < 0.0f) distance += 1.0f;
    return std::exp(-distance / 0.125f);
  }

  static void drawKeyboardMarquee(Gdiplus::Graphics& g, const Gdiplus::GraphicsPath& deck,
                  KeyboardMarqueeMode mode, float phase, Pt start, Pt end,
                  Gdiplus::Color color, float bandAlpha, float headRadius) {
    using namespace Gdiplus;
    GraphicsState state = g.Save();
    g.SetClip(&deck, CombineModeIntersect);
    constexpr int samples = 24;
    Color colors[samples];
    REAL positions[samples];
    for (int i = 0; i < samples; ++i) {
      const float t = static_cast<float>(i) / (samples - 1);
      positions[i] = t;
      colors[i] = Color(static_cast<BYTE>(marqueeWave(mode, phase, t) * bandAlpha),
               color.GetR(), color.GetG(), color.GetB());
    }
    fillClampedLinearGradient(g, &deck, nullptr, PointF(start.x, start.y), PointF(end.x, end.y), colors, positions, samples);

    const auto drawHead = [&](float t) {
      const Pt head{start.x + (end.x - start.x) * t, start.y + (end.y - start.y) * t};
      drawRadialGlow(g, head, headRadius, Color(150, 240, 252, 255));
    };
    if (mode == KeyboardMarqueeMode::Ripple) {
      drawHead(0.5f - phase * 0.5f);
      drawHead(0.5f + phase * 0.5f);
    } else {
      drawHead(phase);
      if (mode == KeyboardMarqueeMode::Loop && phase > 0.85f) drawHead(phase - 1.0f);
    }
    g.Restore(state);
  }

  static void addRoundedRect(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = std::min(r * 2.0f, std::min(w, h));
    if (d <= 0.5f) {
      p.AddRectangle(Gdiplus::RectF(x, y, w, h));
      return;
    }
    p.AddArc(x, y, d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    p.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
  }

  static void addQuadPoly(Gdiplus::GraphicsPath& p, Pt tl, Pt tr, Pt br, Pt bl) {
    Gdiplus::PointF pts[4] = { {tl.x, tl.y}, {tr.x, tr.y}, {br.x, br.y}, {bl.x, bl.y} };
    p.AddPolygon(pts, 4);
  }

  static void addQuadBezier(Gdiplus::GraphicsPath& p, Pt p0, Pt ctrl, Pt p2) {
    Gdiplus::PointF c1(p0.x + (2.0f / 3.0f) * (ctrl.x - p0.x), p0.y + (2.0f / 3.0f) * (ctrl.y - p0.y));
    Gdiplus::PointF c2(p2.x + (2.0f / 3.0f) * (ctrl.x - p2.x), p2.y + (2.0f / 3.0f) * (ctrl.y - p2.y));
    p.AddBezier(Gdiplus::PointF(p0.x, p0.y), c1, c2, Gdiplus::PointF(p2.x, p2.y));
  }

  static Pt projectHead3D(float x, float y, float z, float yawRad, float pitchRad) {
    kurorig::Vec2 q = kurorig::projectHead3D(x, y, z, yawRad, pitchRad);
    return { q.x, q.y };
  }

  static Pt quadPoint(Pt p0, Pt p1, Pt p2, float t) {
    float mt = 1.0f - t;
    return { mt * mt * p0.x + 2.0f * mt * t * p1.x + t * t * p2.x,
        mt * mt * p0.y + 2.0f * mt * t * p1.y + t * t * p2.y };
  }

  static Pt quadTangent(Pt p0, Pt p1, Pt p2, float t) {
    float mt = 1.0f - t;
    return { 2.0f * mt * (p1.x - p0.x) + 2.0f * t * (p2.x - p1.x),
        2.0f * mt * (p1.y - p0.y) + 2.0f * t * (p2.y - p1.y) };
  }

  static void drawMouse(Gdiplus::Graphics& g, const CatPhysics& physics, const KeyboardSkinSpec& kbSkin) {
    using namespace Gdiplus;
    Pt center = { CatPhysics::MouseBaseCenter.x + physics.mouseOffset.point().x,
           CatPhysics::MouseBaseCenter.y + physics.mouseOffset.point().y };
    float pressShift = std::max({physics.mousePressLeft.value, physics.mousePressRight.value, physics.mousePressMiddle.value}) * 1.6f;

    GraphicsState st = g.Save();
    g.TranslateTransform(center.x, center.y + pressShift);
    g.RotateTransform(0.22f * RadToDeg);

    fillEllipseC(g, Color(60, 0, 0, 0), -13.5f, -9.5f, 27.0f, 31.0f);

    Color bodyCol = col(kbSkin.mouseBody);
    Color borderCol = col(kbSkin.mouseBorder);
    Color wheelCol = col(kbSkin.wheel);

    fillEllipseC(g, bodyCol, -13.5f, -16.5f, 27.0f, 33.0f);

    if (physics.mousePressLeft.value > 0.05f || physics.mousePressRight.value > 0.05f) {
      GraphicsPath clipPath;
      clipPath.AddEllipse(-13.5f, -16.5f, 27.0f, 33.0f);
      GraphicsState cs = g.Save();
      g.SetClip(&clipPath);
      if (physics.mousePressLeft.value > 0.05f) {
        fillRectC(g, Color((BYTE)(96 * physics.mousePressLeft.value), 201, 242, 64), 0.0f, 0.0f, 14.0f, 17.0f);
      }
      if (physics.mousePressRight.value > 0.05f) {
        fillRectC(g, Color((BYTE)(96 * physics.mousePressRight.value), 201, 242, 64), -14.0f, 0.0f, 14.0f, 17.0f);
      }
      g.Restore(cs);
    }

    drawLineC(g, Color(82, borderCol.GetR(), borderCol.GetG(), borderCol.GetB()), 1.05f, 0.0f, 16.0f, 0.0f, 1.5f);

    float wheelPress = std::clamp(physics.mousePressMiddle.value, 0.0f, 1.0f);
    Color wheelFill = (wheelPress > 0.02f) ? blendColor(wheelCol, Color(255, 255, 255, 255), 0.6f * wheelPress) : wheelCol;
    GraphicsPath wheelPath;
    addRoundedRect(wheelPath, -1.9f, 2.5f + wheelPress, 3.8f, 8.5f - wheelPress, 1.9f);
    fillPathC(g, wheelFill, wheelPath);

    drawEllipseC(g, borderCol, 1.7f, -13.5f, -16.5f, 27.0f, 33.0f);
    g.Restore(st);
  }

  static std::wstring keycapLegend(PhysicalKey k) {
    switch (k) {
      case PhysicalKey::Escape: return L"ESC";
      case PhysicalKey::Tab: return L"\u21E5";
      case PhysicalKey::CapsLock: return L"\u21EA";
      case PhysicalKey::LeftShift:
      case PhysicalKey::RightShift: return L"\u21E7";
      case PhysicalKey::LeftControl:
      case PhysicalKey::RightControl: return L"Ctrl";
      case PhysicalKey::LeftOption:
      case PhysicalKey::RightOption: return L"Alt";
      case PhysicalKey::LeftCommand:
      case PhysicalKey::RightCommand: return L"Win";
      case PhysicalKey::Backspace: return L"\u232B";
      case PhysicalKey::Enter: return L"\u21B5";
      case PhysicalKey::Space: return L"";
      default: return keyBadgeLabel(k);
    }
  }

  static void drawKeyboard(Gdiplus::Graphics& g, const CatPhysics& physics, const KeyboardSkinSpec& kbSkin, EyeColorTheme eyeTheme, bool showLegends, bool marquee, bool flipped = false) {
    using namespace Gdiplus;
    Pt tl = KeyboardLayout::screenQuadPoint(-0.012f, -0.04f);
    Pt tr = KeyboardLayout::screenQuadPoint(1.012f, -0.04f);
    Pt bl = KeyboardLayout::screenQuadPoint(-0.016f, 1.04f);
    Pt br = KeyboardLayout::screenQuadPoint(1.016f, 1.04f);
    constexpr float depth = 4.5f;

    {
      GraphicsPath sp;
      addQuadPoly(sp, {tl.x, tl.y + depth + 2}, {tr.x, tr.y + depth + 2},
              {br.x, br.y + depth + 3}, {bl.x, bl.y + depth + 3});
      fillPathC(g, Color(56, 0, 0, 0), sp);
    }

    Color baseCol = col(kbSkin.base);
    Color deckCol = col(kbSkin.deck);
    Color keyCol = col(kbSkin.key);
    Color borderCol = col(kbSkin.keyBorder);
    Color accentCol = col(kbSkin.accent);

    {
      GraphicsPath lp;
      addQuadPoly(lp, {tl.x, tl.y + depth}, {tr.x, tr.y + depth}, {br.x, br.y + depth}, {bl.x, bl.y + depth});
      SolidBrush bb(baseCol);
      Pen bp(baseCol, 2.5f); bp.SetLineJoin(LineJoinRound);
      g.FillPath(&bb, &lp);
      g.DrawPath(&bp, &lp);
    }
    GraphicsPath deckPath;
    addQuadPoly(deckPath, tl, tr, br, bl);
    {
      SolidBrush db(deckCol);
      Pen dp(deckCol, 2.0f); dp.SetLineJoin(LineJoinRound);
      g.FillPath(&db, &deckPath);
      g.DrawPath(&dp, &deckPath);
    }

    Color glowCol = eyePrimary(eyeTheme, 215);
    const float mqHead = physics.marqueePhase;
    const auto mqMode = physics.effectiveMarqueeMode;
    Color mqCol = hsvColor(mqHead + 0.52f, 0.55f, 1.0f);
    const float bandDx = br.x - tl.x, bandDy = br.y - tl.y;
    const float bandLen2 = bandDx * bandDx + bandDy * bandDy;
    if (marquee) drawKeyboardMarquee(g, deckPath, mqMode, mqHead, tl, br, mqCol, 200.0f, 44.0f);

    constexpr float padU = 0.0028f;
    constexpr float padV = 0.014f;
    Pen keyBorderPen(borderCol, 0.65f);
    FontFamily kbFF(L"Segoe UI");
    StringFormat kbSF;
    kbSF.SetAlignment(StringAlignmentCenter);
    kbSF.SetLineAlignment(StringAlignmentCenter);

    for (const auto& cap : KeyboardLayout::keycaps()) {
      float glow = 0.0f;
      auto it = physics.keyGlow.find(cap.key);
      if (it != physics.keyGlow.end()) glow = it->second;

      float su0 = (1.0f - (cap.xUnits + cap.widthUnits)) + padU;
      float su1 = (1.0f - cap.xUnits) - padU;
      float sv0 = (1.0f - (cap.row + 1) / 5.0f) + padV;
      float sv1 = (1.0f - cap.row / 5.0f) - padV;

      float dy = glow * 1.9f;
      Pt kTL = KeyboardLayout::screenQuadPoint(su0, sv0); kTL.y += dy;
      Pt kTR = KeyboardLayout::screenQuadPoint(su1, sv0); kTR.y += dy;
      Pt kBR = KeyboardLayout::screenQuadPoint(su1, sv1); kBR.y += dy;
      Pt kBL = KeyboardLayout::screenQuadPoint(su0, sv1); kBL.y += dy;

      float kcx = (kTL.x + kTR.x + kBR.x + kBL.x) * 0.25f;
      float kcy = (kTL.y + kTR.y + kBR.y + kBL.y) * 0.25f;
      float kt = std::clamp(((kcx - tl.x) * bandDx + (kcy - tl.y) * bandDy) / bandLen2, 0.0f, 1.0f);
      float mq = marquee ? marqueeWave(mqMode, mqHead, kt) : 0.0f;

      GraphicsPath kp;
      addQuadPoly(kp, kTL, kTR, kBR, kBL);
      Color fill = cap.isAmberAccent ? accentCol : keyCol;
      if (mq > 0.015f) {
        Color lit = blendColor(mqCol, Color(255, 255, 255, 255), mq * mq * 0.5f);
        fill = blendColor(fill, lit, std::clamp(mq * 0.88f, 0.0f, 0.9f));
      }
      if (glow > 0.02f) fill = blendColor(fill, glowCol, glow * 0.55f);

      fillPathC(g, fill, kp);
      if (mq > 0.10f) {
        Pen litPen(Color((BYTE)std::clamp(mq * 215.0f, 0.0f, 215.0f),
                mqCol.GetR(), mqCol.GetG(), mqCol.GetB()), 1.0f);
        g.DrawPath(&litPen, &kp);
      } else {
        g.DrawPath(&keyBorderPen, &kp);
      }

      if (mq > 0.45f) {
        float bloom = (mq - 0.45f) / 0.55f;
        float br2 = 15.0f;
        GraphicsPath bp;
        bp.AddEllipse(kcx - br2, kcy - br2 * 0.7f, br2 * 2.0f, br2 * 1.4f);
        PathGradientBrush pb(&bp);
        pb.SetCenterPoint(PointF(kcx, kcy));
        pb.SetCenterColor(Color((BYTE)std::clamp(bloom * 135.0f, 0.0f, 135.0f),
                    mqCol.GetR(), mqCol.GetG(), mqCol.GetB()));
        Color bSurr[1] = { Color(0, mqCol.GetR(), mqCol.GetG(), mqCol.GetB()) };
        INT bCnt = 1;
        pb.SetSurroundColors(bSurr, &bCnt);
        g.FillPath(&pb, &bp);
      }

      if (showLegends) {
        bool isSpace = (cap.key == PhysicalKey::Space);
        std::wstring legend = isSpace ? std::wstring(L"space") : keycapLegend(cap.key);
        if (!legend.empty()) {
          float cx = (kTL.x + kTR.x + kBR.x + kBL.x) * 0.25f;
          float cy = (kTL.y + kTR.y + kBR.y + kBL.y) * 0.25f;
          if (isSpace) {
            Pt sp = KeyboardLayout::screenQuadPoint(su0 + (su1 - su0) * 0.82f, (sv0 + sv1) * 0.5f);
            cx = sp.x;
            cy = sp.y + dy;
          }
          Color txtCol;
          if (cap.isAmberAccent) {
            txtCol = kbSkin.accent.luminance() >= 0.45
              ? Color(209, 36, 36, 41)
              : Color(230, 245, 245, 250);
          } else if (kbSkin.darkText) {
            txtCol = Color(199, 36, 36, 41);
          } else {
            txtCol = Color(209, 224, 230, 235);
          }
          SolidBrush tb(txtCol);
          float fSz = legend.size() <= 1 ? 5.2f : 3.9f;
          Font kf(&kbFF, fSz, FontStyleBold, UnitPixel);
          GraphicsState ks = g.Save();
          g.TranslateTransform(cx, cy);
          g.RotateTransform(KeyboardLayout::levelKeyboard() ? 180.0f : (180.0f + 3.0f));
          if (flipped) g.ScaleTransform(-1.0f, 1.0f);
          if (cap.key == PhysicalKey::Enter) {
            Pen ep(txtCol, 1.05f);
            ep.SetStartCap(LineCapRound); ep.SetEndCap(LineCapRound); ep.SetLineJoin(LineJoinRound);
            PointF shaft[3] = { PointF(3.2f, -2.0f), PointF(3.2f, 1.2f), PointF(-3.0f, 1.2f) };
            g.DrawLines(&ep, shaft, 3);
            PointF head[3] = { PointF(-1.1f, -0.5f), PointF(-3.2f, 1.2f), PointF(-1.1f, 2.9f) };
            g.DrawLines(&ep, head, 3);
          } else {
            StringFormat noclipSF(&kbSF);
            noclipSF.SetFormatFlags(noclipSF.GetFormatFlags() | StringFormatFlagsNoClip);
            g.DrawString(legend.c_str(), -1, &kf, RectF(-16.0f, -8.0f, 32.0f, 16.0f), &noclipSF, &tb);
          }
          g.Restore(ks);
        }
      }
    }

    for (const auto& kv : physics.keyGlow) {
      if (kv.second <= 0.05f) continue;
      Pt c = KeyboardLayout::canvasPointForKey(kv.first);
      float r = 17.0f + kv.second * 6.0f;
      GraphicsPath gp;
      gp.AddEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);
      PathGradientBrush pgb(&gp);
      pgb.SetCenterColor(Color((BYTE)(92 * kv.second), glowCol.GetR(), glowCol.GetG(), glowCol.GetB()));
      Color surr[1] = { Color(0, glowCol.GetR(), glowCol.GetG(), glowCol.GetB()) };
      INT cnt = 1;
      pgb.SetSurroundColors(surr, &cnt);
      g.FillPath(&pgb, &gp);
    }
  }

  struct TailCurve {
    Gdiplus::PointF root, c1, c2, tip;
    float thickness;
    Gdiplus::PointF at(SkinPoint p) const {
      float t = std::clamp(p.x / 100.0f, 0.0f, 1.0f);
      float u=1-t;
      float x=u*u*u*root.X+3*u*u*t*c1.X+3*u*t*t*c2.X+t*t*t*tip.X;
      float y=u*u*u*root.Y+3*u*u*t*c1.Y+3*u*t*t*c2.Y+t*t*t*tip.Y;
      float dx=3*u*u*(c1.X-root.X)+6*u*t*(c2.X-c1.X)+3*t*t*(tip.X-c2.X);
      float dy=3*u*u*(c1.Y-root.Y)+6*u*t*(c2.Y-c1.Y)+3*t*t*(tip.Y-c2.Y);
      float len=std::max(0.001f,std::hypot(dx,dy)),n=p.y*thickness;
      return Gdiplus::PointF(x+-dy/len*n,y+dx/len*n);
    }
  };
  static TailCurve tailCurve(float seatX, float seatY, const CatPhysics& physics, const SkinSpec& skin) {
    using namespace Gdiplus;
    float p = physics.tailPhase;
    float hunt = std::clamp(physics.huntIntensity.value, 0.0f, 1.0f);
    float agility = std::clamp(physics.tailAgility.value, 0.0f, 1.0f);
    float wag1 = std::sin(p) * (8.0f + hunt * 5.5f + agility * 4.0f);
    float wag2 = std::cos(p * 1.3f) * (6.0f + hunt * 4.5f + agility * 3.5f);
    float huntDrop = hunt * 14.0f;
    float bw = skin.shape.bodyWidth, tl = skin.shape.tailLength;
    float shift = bw == 1.0f ? 0.0f : 34.0f * bw - 34.0f; // tail root stays on the (wider/narrower) hip

    float reach = std::clamp(physics.tailTyping.value, 0.0f, 1.0f);
    float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    float lieS = lie * lie * (3.0f - 2.0f * lie);
    float flickScale = (1.0f - reach) * (1.0f - lieS);
    Pt flick = physics.tailFlick.point();
    float fx = flick.x * flickScale;
    float fy = flick.y * flickScale;
    float curl = physics.tailCurl.value * flickScale;

    float tailDY = skin.shape.tailRootY;
    TailCurve c;
    c.root = PointF(seatX + 34.0f + shift, seatY - 6.0f + tailDY);
    c.c1 = PointF(seatX + 64.0f + shift + fx * 0.25f, seatY + 2.0f + tailDY + wag1 * 0.35f + huntDrop * 0.4f + fy * 0.22f + curl * 0.35f);
    c.c2 = PointF(seatX + 66.0f + wag2 * 0.4f + shift + fx * 0.65f - curl * 0.45f, seatY - 26.0f + tailDY + wag1 * 0.7f + huntDrop + fy * 0.60f - curl * 0.55f);
    c.tip = PointF(seatX + 91.0f + wag2 * 0.5f + shift + fx, seatY - 30.0f + tailDY + wag1 * 0.85f + huntDrop + fy);
    for (PointF* q : {&c.c1, &c.c2, &c.tip}) { q->X = around(q->X, c.root.X, tl); q->Y = around(q->Y, c.root.Y, tl); }

    Pt target = physics.tailTip.point();
    c.c1.X += 12.0f * reach;
    c.c1.Y -= 18.0f * reach;
    c.c2.X += (target.x + 24.0f - c.c2.X) * reach;
    c.c2.Y += (target.y - 30.0f - c.c2.Y) * reach;
    c.tip.X += (target.x - c.tip.X) * reach;
    c.tip.Y += (target.y - c.tip.Y) * reach;

    float sleepWag = std::sin(p * 0.6f) * 2.0f;
    c.root.X += (seatX + 40.0f + shift - c.root.X) * lieS;
    c.root.Y += (seatY - 2.0f - c.root.Y) * lieS;
    c.c1.X += (seatX + 54.0f + shift - c.c1.X) * lieS;
    c.c1.Y += (seatY + 13.0f - c.c1.Y) * lieS;
    c.c2.X += (seatX + 14.0f - c.c2.X) * lieS;
    c.c2.Y += (seatY + 17.0f - c.c2.Y) * lieS;
    c.tip.X += (seatX - 28.0f - c.tip.X) * lieS;
    c.tip.Y += (seatY + 8.0f + sleepWag - c.tip.Y) * lieS;

    const auto& pose = physics.secret;
    if (secretrig::active(pose)) {
      const float dx = pose.tailX*pose.gain, dy = pose.tailY*pose.gain;
      if (pose.curlTail > 0) {
        const float f = pose.curlTail*pose.gain;
        c.tip.X += (seatX+72+shift*.45f-c.tip.X)*f;
        c.tip.Y += (seatY-43-c.tip.Y)*f;
        c.c1.X += 13*f; c.c1.Y -= 4*f;
        c.c2.X += 36*f; c.c2.Y -= 9*f;
      } else {
        c.c2.X += .31f*dx; c.c2.Y += .24f*dy;
      }
      c.tip.X += dx; c.tip.Y += dy;
    }
    c.thickness = skin.shape.tailThickness;
    return c;
  }

  static void drawTail(Gdiplus::Graphics& g, float seatX, float seatY, const CatPhysics& physics, const SkinSpec& skin, bool outlineOnly = false, float tStart = 0.0f, float tEnd = 1.0f) {
    using namespace Gdiplus;
    TailCurve c = tailCurve(seatX, seatY, physics, skin);
    float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    float lieS = lie * lie * (3.0f - 2.0f * lie);
    bool isClassic = isClassicBlack(skin) || isSiamese(skin) || isShorthair(skin) || isOrangeWhite(skin);
    float sharedSleep = isClassic ? lieS : 0.0f;
    float tailBaseW = lerpF(buildOf(skin).tailWidth, standardBuild().tailWidth, sharedSleep);
    float width = isDazed(skin) ? 13.0f : (tailBaseW * skin.shape.tailThickness);

    if (outlineOnly) {
      Pen outPen(blackOutline(), width + BlackOutlineW * 2.0f);
      outPen.SetStartCap(LineCapRound); outPen.SetEndCap(LineCapRound); outPen.SetLineJoin(LineJoinRound);
      g.DrawBezier(&outPen, c.root, c.c1, c.c2, c.tip);
      return;
    }

    PointF sRoot = c.root, sC1 = c.c1, sC2 = c.c2, sTip = c.tip;
    if (tStart > 0.001f || tEnd < 0.999f) {
      auto seg = partwarp::subCubicBezier(
        { c.root.X, c.root.Y }, { c.c1.X, c.c1.Y },
        { c.c2.X, c.c2.Y }, { c.tip.X, c.tip.Y },
        tStart, tEnd
      );
      sRoot = PointF(seg.p0.x, seg.p0.y);
      sC1   = PointF(seg.p1.x, seg.p1.y);
      sC2   = PointF(seg.p2.x, seg.p2.y);
      sTip  = PointF(seg.p3.x, seg.p3.y);
    }

    Pen tailPen(col(skin.palette.tail), width);
    tailPen.SetStartCap(LineCapRound);
    tailPen.SetEndCap(LineCapRound);
    tailPen.SetLineJoin(LineJoinRound);
    if (isTabby(skin)) {
      tabby::drawTail(g, tailPen, sRoot, sC1, sC2, sTip);
      return;
    }
    if (auto tg = skin.partGradients.find("tail"); tg != skin.partGradients.end()) {
      GraphicsPath tailFill;
      tailFill.AddBezier(sRoot, sC1, sC2, sTip);
      tailFill.Widen(&tailPen);
      fillPartGradient(g, &tailFill, c.root, c.tip, tg->second);
    } else {
      g.DrawBezier(&tailPen, sRoot, sC1, sC2, sTip);
    }

    if (lieS > 0.35f) {
      float rAlpha = std::min(1.0f, (lieS - 0.35f) / 0.45f) * 0.72f;
      Color rc = col(skin.palette.crease);
      Pen rimPen(Color((BYTE)(rc.GetA() * rAlpha), rc.GetR(), rc.GetG(), rc.GetB()), 1.45f);
      rimPen.SetStartCap(LineCapRound); rimPen.SetEndCap(LineCapRound);
      g.DrawBezier(&rimPen,
        PointF(c.root.X - 4.0f, c.root.Y - 3.0f),
        PointF(c.c1.X - 6.0f, c.c1.Y - 5.5f),
        PointF(c.c2.X, c.c2.Y - 5.5f),
        PointF(c.tip.X + 2.0f, c.tip.Y - 4.5f));
    }
    const SkinPartTexture* tailTex = skin.partTexture("tail");
    if (skin.hasPartArt(SkinSpace::Tail) || skin.palette.tailTip.set || tailTex != nullptr) {
      GraphicsState state = g.Save();
      GraphicsPath outline; outline.AddBezier(sRoot, sC1, sC2, sTip); outline.Widen(&tailPen);
      g.SetClip(&outline, CombineModeIntersect);
      auto map = [&](SkinPoint p) { return c.at(p); };
      for (const SkinRegion& r : skin.regions) if (r.space == SkinSpace::Tail) drawRegion(g, r, map);
      if (!tailTex && skin.palette.tailTip.set && tEnd >= 0.78f) {
        const float t = 0.78f, u = 1 - t;
        PointF a(u*c.root.X+t*c.c1.X, u*c.root.Y+t*c.c1.Y), b(u*c.c1.X+t*c.c2.X, u*c.c1.Y+t*c.c2.Y), q(u*c.c2.X+t*c.tip.X, u*c.c2.Y+t*c.tip.Y);
        PointF d(u*a.X+t*b.X, u*a.Y+t*b.Y), e(u*b.X+t*q.X, u*b.Y+t*q.Y);
        PointF s(u*d.X+t*e.X, u*d.Y+t*e.Y);
        Pen tipPen(col(skin.palette.tailTip), width + 2.0f);
        tipPen.SetStartCap(LineCapRound); tipPen.SetEndCap(LineCapRound);
        g.DrawBezier(&tipPen, s, e, q, c.tip);
      }
      for (const SkinMark& m : skin.marks) if (m.space == SkinSpace::Tail) drawMark(g, m, map, false);
      if (tailTex) {
        drawTailPartTexture(g, *tailTex, c, tStart, tEnd, skin.shape.tailThickness);
      }
      g.Restore(state);
    }
  }

  static void drawEarsLayer(Gdiplus::Graphics& g, Pt center, const CatPhysics& physics, const SkinSpec& skin, bool outlineOnly = false) {
    if (skin.hasPhotoHead) return;
    using namespace Gdiplus;
    GraphicsState st = g.Save();
    g.TranslateTransform(center.x, center.y);
    g.RotateTransform(physics.headTilt.value * RadToDeg);
    if (skin.shape.headScale != 1.0f) g.ScaleTransform(skin.shape.headScale, skin.shape.headScale);

    float yawRad = physics.headYaw.value * kurorig::YawPerUnit;
    float pitchRad = physics.headPitch.value * kurorig::PitchPerUnit;
    float fold = physics.earFold.value;
    float twitch = physics.earTwitch.value * 0.045f;

    const auto& pose = physics.secret;
    const float gain = secretrig::active(pose) ? pose.gain : 0;
    drawEar3D(g, true, yawRad, pitchRad, fold, twitch+gain*pose.earL, skin, outlineOnly);
    drawEar3D(g, false, yawRad, pitchRad, fold, -twitch+gain*pose.earR, skin, outlineOnly);
    g.Restore(st);
  }

  static void drawEar3D(Gdiplus::Graphics& g, bool isLeft, float yawRad, float pitchRad, float fold, float twitch, const SkinSpec& skin, bool outlineOnly = false) {
    using namespace Gdiplus;
    const Build& bd = buildOf(skin);
    float sign = isLeft ? -1.0f : 1.0f;
    if (isDazed(skin)) {
      if (!outlineOnly) drawDazedEar(g, sign, yawRad, pitchRad, fold, twitch);
      return;
    }
    float foldAngle = sign * (bd.earFold + fold * 0.34f) + twitch;
    float earLen = bd.earLen;
    float tipDx = std::sin(foldAngle) * earLen;
    float tipDy = -std::cos(foldAngle) * earLen;

    float earShiftX = (bd.earInX + bd.earOutX) * 0.5f * (skin.shape.earSpacing - 1.0f);
    Pt innerBase = projectHead3D(sign * (bd.earInX + earShiftX), bd.earInY, 0.0f, yawRad, pitchRad);
    Pt outerBase = projectHead3D(sign * (bd.earOutX + earShiftX), bd.earOutY, -2.0f, yawRad, pitchRad);
    Pt tip3D     = projectHead3D(sign * (bd.earTipX + earShiftX) + tipDx, bd.earTipY + tipDy, -3.0f, yawRad, pitchRad);
    float es = skin.shape.earSize;
    if (es != 1.0f) { // grow / shrink around the middle of the ear base
      Pt m = { (innerBase.x + outerBase.x) * 0.5f, (innerBase.y + outerBase.y) * 0.5f };
      innerBase = { around(innerBase.x, m.x, es), around(innerBase.y, m.y, es) };
      outerBase = { around(outerBase.x, m.x, es), around(outerBase.y, m.y, es) };
      tip3D = { around(tip3D.x, m.x, es), around(tip3D.y, m.y, es) };
    }
    float ebw = skin.shape.earBaseWidth;
    if (ebw != 1.0f) {
      Pt m = { (innerBase.x + outerBase.x) * 0.5f, (innerBase.y + outerBase.y) * 0.5f };
      innerBase = { around(innerBase.x, m.x, ebw), around(innerBase.y, m.y, ebw) };
      outerBase = { around(outerBase.x, m.x, ebw), around(outerBase.y, m.y, ebw) };
    }

    float ep = skin.shape.earPointiness;
    float tipSpread = bd.earTipSpread / ep;
    Pt tipL = { tip3D.x - sign * tipSpread, tip3D.y + 2.8f };
    Pt tipR = { tip3D.x + sign * tipSpread, tip3D.y + 3.2f };

    GraphicsPath ear;
    addQuadBezier(ear, innerBase, { (innerBase.x + tipL.x) * 0.5f - sign * 1.5f, (innerBase.y + tipL.y) * 0.5f - 2.0f }, tipL);
    addQuadBezier(ear, tipL, { tip3D.x, tip3D.y - 2.2f * ep }, tipR);
    addQuadBezier(ear, tipR, { (outerBase.x + tipR.x) * 0.5f + sign * 2.5f, (outerBase.y + tipR.y) * 0.5f - 2.0f }, outerBase);
    ear.CloseFigure();

    if (isTabby(skin)) {
      if (outlineOnly) return;
      LinearGradientBrush fur(PointF(tip3D.x, tip3D.y - 2), PointF(outerBase.x, outerBase.y + 2),
                  tabby::dark(), tabby::oat());
      fur.SetWrapMode(WrapModeTileFlipXY);
      g.FillPath(&fur, &ear);
      auto earPoint = [&](float width, float height) {
        float x = innerBase.x + (outerBase.x - innerBase.x) * width;
        float y = innerBase.y + (outerBase.y - innerBase.y) * width;
        return PointF(x + (tip3D.x - x) * height, y + (tip3D.y - y) * height);
      };
      SolidBrush lining(Color(185, 151, 128));
      tabby::shape(g, earPoint, lining, {.29f, .1f},
            {{.2f, .37f, .38f, .67f, .48f, .75f},
             {.60f, .63f, .77f, .26f, .76f, .1f},
             {.68f, .16f, .44f, .18f, .29f, .1f}});
      return;
    }
    if (outlineOnly) {
      Pen outPen(blackOutline(), BlackOutlineW * 2.0f);
      outPen.SetLineJoin(LineJoinRound); outPen.SetStartCap(LineCapRound); outPen.SetEndCap(LineCapRound);
      g.DrawPath(&outPen, &ear);
      return;
    }
    SkinSpace space = isLeft ? SkinSpace::LeftEar : SkinSpace::RightEar;
    const char* earKey = isLeft ? "leftEar" : "rightEar";
    const SkinPartTexture* earTex = skin.partTexture(earKey);
    if (auto eg = skin.partGradients.find(earKey); eg != skin.partGradients.end()) {
      Pt earMid = { (innerBase.x + outerBase.x) * 0.5f, (innerBase.y + outerBase.y) * 0.5f };
      fillPartGradient(g, &ear, PointF(earMid.x, earMid.y), PointF(tip3D.x, tip3D.y), eg->second);
    } else {
      fillPathC(g, col(skin.palette.earOuter), ear);
    }

    if (!earTex && skin.palette.earInner.set) {
      Pt inI  = { innerBase.x + (tip3D.x - innerBase.x) * 0.24f + sign * 3.0f, innerBase.y + (tip3D.y - innerBase.y) * 0.16f };
      Pt outI = { outerBase.x + (tip3D.x - outerBase.x) * 0.20f - sign * 3.8f, outerBase.y + (tip3D.y - outerBase.y) * 0.18f };
      Pt tipI = { (innerBase.x + outerBase.x) * 0.16f + tip3D.x * 0.68f, (innerBase.y + outerBase.y) * 0.14f + tip3D.y * 0.72f + 2.5f };
      GraphicsPath inner;
      addQuadBezier(inner, inI, { (inI.x + tipI.x) * 0.5f - sign * 0.8f, (inI.y + tipI.y) * 0.5f }, tipI);
      addQuadBezier(inner, tipI, { (outI.x + tipI.x) * 0.5f + sign * 1.2f, (outI.y + tipI.y) * 0.5f }, outI);
      inner.CloseFigure();
      fillPathC(g, col(skin.palette.earInner), inner);
    }

    if (skin.hasPartArt(space)) {
      Pt m = { (innerBase.x + outerBase.x) * 0.5f, (innerBase.y + outerBase.y) * 0.5f };
      auto map = [&](SkinPoint p) {
        float u = p.x / 100.0f, v = -p.y / 100.0f;
        return PointF(m.x + u * (outerBase.x - innerBase.x) + v * (tip3D.x - m.x), m.y + u * (outerBase.y - innerBase.y) + v * (tip3D.y - m.y));
      };
      GraphicsState cs = g.Save();
      g.SetClip(&ear, CombineModeIntersect);
      for (const SkinRegion& r : skin.regions) if (r.space == space) drawRegion(g, r, map);
      for (const SkinMark& mk : skin.marks) if (mk.space == space) drawMark(g, mk, map);
      g.Restore(cs);
    }
    if (earTex) {
      if (Bitmap* earBmp = partTextureBitmap(*earTex)) {
        Pt m = { (innerBase.x + outerBase.x) * 0.5f, (innerBase.y + outerBase.y) * 0.5f };
        auto earPt = [&](float px, float py) -> PointF {
          float u = px / 100.0f, v = -py / 100.0f;
          return PointF(m.x + u * (outerBase.x - innerBase.x) + v * (tip3D.x - m.x),
                 m.y + u * (outerBase.y - innerBase.y) + v * (tip3D.y - m.y));
        };
        PointF destPts[3] = {
          earPt(partwarp::EAR_UV.x0, partwarp::EAR_UV.y0),
          earPt(partwarp::EAR_UV.x1, partwarp::EAR_UV.y0),
          earPt(partwarp::EAR_UV.x0, partwarp::EAR_UV.y1)
        };
        GraphicsState cs = g.Save();
        g.SetClip(&ear, CombineModeIntersect);
        g.DrawImage(earBmp, destPts, 3);
        g.Restore(cs);
      }
    }
  }

  static void drawDazedEar(Gdiplus::Graphics& g, float sign, float yawRad, float pitchRad, float fold, float twitch) {
    using namespace Gdiplus;
    float foldAngle = sign * fold * 0.34f + twitch;
    float tipDx = std::sin(foldAngle) * 37.0f;
    float tipDy = (1.0f - std::cos(foldAngle)) * 37.0f;
    auto project = [&](float x, float y, float tipWeight) {
      Pt point = projectHead3D(sign * x + tipDx * tipWeight, y + tipDy * tipWeight, -3.0f * tipWeight, yawRad, pitchRad);
      return PointF(point.x, point.y);
    };

    PointF innerBase = project(5.0f, -25.0f, 0.0f);
    PointF tip = project(40.0f, -63.0f, 1.0f);
    PointF outerBase = project(42.5f, -5.0f, 0.0f);
    GraphicsPath ear;
    ear.AddBezier(innerBase, project(13.0f, -46.0f, 0.30f), project(31.0f, -62.0f, 0.90f), tip);
    ear.AddBezier(tip, project(54.0f, -66.0f, 0.95f), project(57.0f, -34.0f, 0.40f), outerBase);
    ear.CloseFigure();

    LinearGradientBrush fabric(tip, outerBase, rgb(0x777FBD), rgb(0x4D5892));
    fabric.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&fabric, &ear);
  }

  static void drawUnifiedSilhouette(Gdiplus::Graphics& g, float seatX, float seatY, Pt headCenter, float breath, const CatPhysics& physics, const SkinSpec& skin, bool outlineOnly = false) {
    using namespace Gdiplus;
    if (isDazed(skin)) {
      if (!outlineOnly) drawDazedSilhouette(g, seatX, seatY, headCenter, physics);
      return;
    }
    const Build& bd = buildOf(skin);
    const SkinPalette& pal = skin.palette;
    float yaw = physics.headYaw.value;
    float pitch = physics.headPitch.value;
    float hTilt = physics.headTilt.value;
    float bTilt = physics.bodyTilt.value;
    float hs = skin.shape.headScale, bw = skin.shape.bodyWidth;

    float cH = std::cos(hTilt), sH = std::sin(hTilt);
    auto H = [&](float lx, float ly) -> PointF {
      lx *= hs; ly *= hs;
      return PointF(headCenter.x + lx * cH - ly * sH, headCenter.y + lx * sH + ly * cH);
    };

    float cB = std::cos(bTilt), sB = std::sin(bTilt);
    float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    float lieS = lie * lie * (3.0f - 2.0f * lie);
    float sy = physics.bodySquash.value * (1.0f - lieS * 0.42f);
    float sx = (1.0f + (1.0f - physics.bodySquash.value) * 0.55f) * (1.0f + lieS * 0.03f);
    auto B = [&](float lx, float ly) -> PointF {
      float rx = lx * bw * sx, ry = ly * sy;
      return PointF(seatX + rx * cB - ry * sB, seatY + rx * sB + ry * cB);
    };

    float cheekShift = yaw * 3.0f;
    float crownDrop = pitch * 2.0f;
    bool isClassic = isClassicBlack(skin) || isSiamese(skin) || isShorthair(skin) || isOrangeWhite(skin);
    float sharedSleep = isClassic ? lieS : 0.0f;
    const Build& sbd = standardBuild();
    float cheekHalfW = lerpF(bd.cheekHalfW, sbd.cheekHalfW, sharedSleep) * skin.shape.cheekFullness;
    float crownCtrlW = lerpF(bd.crownCtrlW, sbd.crownCtrlW, sharedSleep);
    float crownBaseY = lerpF(bd.crownBaseY, sbd.crownBaseY, sharedSleep);
    float cheekY = lerpF(bd.cheekY, sbd.cheekY, sharedSleep);
    float cheekCtrlTopY = lerpF(bd.cheekCtrlTopY, sbd.cheekCtrlTopY, sharedSleep);
    float neckPinchX = lerpF(bd.neckPinchX, sbd.neckPinchX, sharedSleep);
    float neckCtrlY = lerpF(bd.neckCtrlY, sbd.neckCtrlY, sharedSleep);
    float hipHalfW = lerpF(bd.hipHalfW, sbd.hipHalfW, sharedSleep);
    float waistCtrlW = lerpF(bd.waistCtrlW, sbd.waistCtrlW, sharedSleep);
    float waistCtrlY = lerpF(bd.waistCtrlY, sbd.waistCtrlY, sharedSleep);
    float botOuterW = lerpF(bd.botOuterW, sbd.botOuterW, sharedSleep);
    float botInnerW = lerpF(bd.botInnerW, sbd.botInnerW, sharedSleep);
    float botHalfW = lerpF(bd.botHalfW, sbd.botHalfW, sharedSleep);
    float leftCheekX = -cheekHalfW + cheekShift * 0.4f;
    float rightCheekX = cheekHalfW + cheekShift * 0.4f;

    PointF crown  = H(cheekShift * 0.2f, crownBaseY + crownDrop);
    PointF rCheek = H(rightCheekX, cheekY);
    PointF rHip   = B(hipHalfW, -14.0f);
    PointF rBot   = B(botHalfW, 12.0f);
    PointF lBot   = B(-botHalfW, 12.0f);
    PointF lHip   = B(-hipHalfW, -14.0f);
    PointF lCheek = H(leftCheekX, cheekY);

    float nw = skin.shape.neckWidth;
    float neckCenter = cheekShift * 0.4f;
    float rNeckX = neckCenter + (rightCheekX - neckPinchX - neckCenter) * nw;
    float lNeckX = neckCenter + (leftCheekX + neckPinchX - neckCenter) * nw;
    float neckWaistW = waistCtrlW * (1.0f + (nw - 1.0f) * 0.32f);

    GraphicsPath path;
    path.AddBezier(crown, H(crownCtrlW + cheekShift * 0.3f, crownBaseY + crownDrop), H(rightCheekX + 1.5f, cheekCtrlTopY), rCheek);
    path.AddBezier(rCheek, H(rNeckX, neckCtrlY), B(neckWaistW, waistCtrlY + breath * 0.5f), rHip);
    path.AddBezier(rHip, B(botOuterW, 5.0f), B(botInnerW, 12.0f), rBot);
    path.AddLine(rBot, lBot);
    path.AddBezier(lBot, B(-botInnerW, 12.0f), B(-botOuterW, 5.0f), lHip);
    path.AddBezier(lHip, B(-neckWaistW, waistCtrlY + breath * 0.5f), H(lNeckX, neckCtrlY), lCheek);
    path.AddBezier(lCheek, H(leftCheekX - 1.5f, cheekCtrlTopY), H(-crownCtrlW + cheekShift * 0.3f, crownBaseY + crownDrop), crown);
    path.CloseFigure();

    float stagger = skin.shape.pawStagger;
    float hindW = bd.hindW;
    float leftHindX = bw == 1.0f ? bd.hindLeftX : (bd.hindLeftX + hindW * 0.5f) * bw - hindW * 0.5f;
    float rightHindX = bw == 1.0f ? bd.hindRightX : (bd.hindRightX + hindW * 0.5f) * bw - hindW * 0.5f;
    float leftHindY = bd.hindLeftY;
    float leftHindH = bd.hindLeftH;
    float rightHindY = bd.hindLeftY + (bd.hindStaggerY - bd.hindLeftY) * stagger;
    float rightHindH = bd.hindLeftH + (bd.hindStaggerH - bd.hindLeftH) * stagger;
    bool rightTucked = physics.hindFootActive.value < 0.35f;

    if (outlineOnly) {
      Pen outPen(blackOutline(), BlackOutlineW * 2.0f);
      outPen.SetLineJoin(LineJoinRound); outPen.SetStartCap(LineCapRound); outPen.SetEndCap(LineCapRound);
      auto outlineState = g.Save();
      clipTemplateSkull(g, skin, headCenter, physics, true);
      g.DrawPath(&outPen, &path);
      g.Restore(outlineState);
      GraphicsState ps = g.Save();
      g.TranslateTransform(seatX, seatY);
      g.RotateTransform(bTilt * RadToDeg);
      g.ScaleTransform(sx, sy);
      g.DrawEllipse(&outPen, leftHindX, leftHindY, hindW, leftHindH);
      if (rightTucked) {
        g.DrawEllipse(&outPen, rightHindX, rightHindY, hindW, rightHindH);
      }
      g.Restore(ps);
      return;
    }

    auto torsoState = g.Save();
    clipTemplateSkull(g, skin, headCenter, physics);
    if (isTabby(skin)) {
      auto face = [&](float x, float y) {
        float depth = std::clamp(29.f - .012f * x * x - .22f * std::abs(y + 2.f), 3.f, 28.f);
        Pt projected = projectHead3D(x, y, depth, yaw * .50f, pitch * .36f);
        return H(projected.x, projected.y);
      };
      GraphicsPath tabbyJawBody;
      jawSide(tabbyJawBody, false, skin, headCenter, physics);
      tabby::drawBody(g, path, tabbyJawBody, face, B, physics);
    } else if (isPatternedBuiltIn(skin)) {
      SolidBrush b(col(pal.body));
      g.FillPath(&b, &path);
      if (isOrangeWhite(skin)) {
        GraphicsPath join;
        join.AddBezier(lCheek, H(leftCheekX - 1.5f, cheekCtrlTopY), H(-crownCtrlW + cheekShift * 0.3f, crownBaseY + crownDrop), crown);
        join.AddBezier(crown, H(crownCtrlW + cheekShift * 0.3f, crownBaseY + crownDrop), H(rightCheekX + 1.5f, cheekCtrlTopY), rCheek);
        drawRoundPathC(g, col(pal.earOuter), 1.0f, join);
      }
      GraphicsState cs = g.Save();
      g.SetClip(&path, CombineModeIntersect);
      drawCoatMarks(g, seatX, seatY, headCenter, physics, isShorthair(skin) ? CatCoatTheme::Shorthair : CatCoatTheme::OrangeWhite);
      g.Restore(cs);
    } else {
      bool hasRegions = false, hasMarks = false;
      for (const SkinRegion& r : skin.regions) hasRegions |= r.space == SkinSpace::Head || r.space == SkinSpace::Skull || r.space == SkinSpace::Body;
      for (const SkinMark& m : skin.marks) hasMarks |= m.space == SkinSpace::Head || m.space == SkinSpace::Skull || m.space == SkinSpace::Body;
      auto headMap = [&](SkinPoint p) { return headPoint(p, false, skin, headCenter, physics); };
      auto skullMap = [&](SkinPoint p) { return headPoint(p, true, skin, headCenter, physics); };
      auto bodyMap = [&](SkinPoint p) { return bodyPoint(p, skin, seatX, seatY, physics); };

      const bool hasHeadBody = pal.headBody.set && !pal.headBody.sameAs(pal.body);
      if (!pal.bodyShade.set) {
        fillPathC(g, col(pal.body), path);
      }
      if (pal.bodyShade.set || hasHeadBody || skin.partGradients.count("body") || skin.partGradients.count("head") || skin.colorpoint() || hasRegions || hasMarks || skin.hasPartTexture("body") || skin.hasPartTexture("head")) {
        GraphicsState cs = g.Save();
        g.SetClip(&path, CombineModeIntersect);

        if (pal.bodyShade.set) {
          Color bodyCols[2] = { col(pal.body), col(pal.bodyShade) };
          REAL bodyPos[2] = { 0.15f, 1.0f };
          fillClampedLinearGradient(g, &path, nullptr, PointF(seatX, headCenter.y - 34.0f), PointF(seatX, seatY + 18.0f), bodyCols, bodyPos, 2);
        }

        if (auto bg = skin.partGradients.find("body"); bg != skin.partGradients.end()) {
          GraphicsState bsState = g.Save();
          GraphicsPath bodySide;
          jawSide(bodySide, false, skin, headCenter, physics);
          g.SetClip(&bodySide, CombineModeIntersect);
          fillPartGradient(g, &path, PointF(seatX, seatY - 78.0f), PointF(seatX, seatY + 16.0f), bg->second);
          g.Restore(bsState);
        }

        if (hasHeadBody) {
          GraphicsState hsState = g.Save();
          GraphicsPath headSide;
          jawSide(headSide, true, skin, headCenter, physics);
          g.SetClip(&headSide, CombineModeIntersect);
          fillPathC(g, col(pal.headBody), path);
          g.Restore(hsState);
        }

        if (auto hg = skin.partGradients.find("head"); hg != skin.partGradients.end()) {
          GraphicsState hgState = g.Save();
          GraphicsPath headSide;
          jawSide(headSide, true, skin, headCenter, physics);
          g.SetClip(&headSide, CombineModeIntersect);
          fillPartGradient(g, &path, PointF(headCenter.x, headCenter.y - 44.0f), PointF(headCenter.x, headCenter.y + 40.0f), hg->second);
          g.Restore(hgState);
        }

        if (!skin.hasPhotoHead && skin.colorpoint()) {
          const SkinColor& point = pal.points;
          const SkinColor& mid = pal.pointsMid;
          float yawRad = yaw * 0.50f;
          float pitchRad = pitch * 0.36f;
          Pt maskC = projectHead3D(0.0f, 3.0f, 27.0f, yawRad, pitchRad);
          float maskSX = std::max(0.76f, std::cos(yawRad * 0.7f)) * 1.24f;
          float maskSY = std::max(0.82f, std::cos(pitchRad * 0.7f)) * 0.88f;

          GraphicsState ms = g.Save();
          g.TranslateTransform(headCenter.x, headCenter.y);
          g.RotateTransform(hTilt * RadToDeg);
          if (hs != 1.0f) g.ScaleTransform(hs, hs);
          g.TranslateTransform(maskC.x, maskC.y);
          g.ScaleTransform(maskSX, maskSY);

          GraphicsPath maskEllipse;
          maskEllipse.AddEllipse(-31.5f, -31.5f, 63.0f, 63.0f);
          PathGradientBrush maskBrush(&maskEllipse);
          Color cols[4] = { withAlpha(mid, 0), withAlpha(mid, 158), withAlpha(point, 235), withAlpha(point, 255) };
          REAL pos[4] = { 0.0f, 0.26f, 0.58f, 1.0f };
          maskBrush.SetInterpolationColors(cols, pos, 4);
          g.FillPath(&maskBrush, &maskEllipse);
          g.Restore(ms);

          Pt muzC = projectHead3D(0.0f, 7.5f, 28.0f, yawRad, pitchRad);
          GraphicsState ms2 = g.Save();
          g.TranslateTransform(headCenter.x, headCenter.y);
          g.RotateTransform(hTilt * RadToDeg);
          if (hs != 1.0f) g.ScaleTransform(hs, hs);
          g.TranslateTransform(muzC.x, muzC.y);
          g.ScaleTransform(std::max(0.76f, std::cos(yawRad * 0.7f)) * 1.04f, std::max(0.82f, std::cos(pitchRad * 0.7f)) * 0.76f);
          GraphicsPath muzEllipse;
          muzEllipse.AddEllipse(-19.5f, -19.5f, 39.0f, 39.0f);
          PathGradientBrush muzBrush(&muzEllipse);
          Color mCols[3] = { withAlpha(point, 0), withAlpha(point, 216), withAlpha(point, 255) };
          REAL mPos[3] = { 0.0f, 0.50f, 1.0f };
          muzBrush.SetInterpolationColors(mCols, mPos, 3);
          g.FillPath(&muzBrush, &muzEllipse);
          g.Restore(ms2);
        }

        bool hasHeavyBrush = false;
        bool hasSpecialHeadClip = false;
        bool hasBodyArt = false;
        bool hasHeadArt = false;
        for (const SkinRegion& r : skin.regions) {
          if (r.space == SkinSpace::Body) hasBodyArt = true;
          else if (r.space == SkinSpace::Head || r.space == SkinSpace::Skull) hasHeadArt = true;
        }
        for (const SkinMark& m : skin.marks) {
          if (m.space == SkinSpace::Body) {
            hasBodyArt = true;
            if (m.stroke && m.brush != SkinBrush::Round) hasHeavyBrush = true;
          } else if (m.space == SkinSpace::Head || m.space == SkinSpace::Skull) {
            hasHeadArt = true;
            if (m.stroke && m.brush != SkinBrush::Round) hasHeavyBrush = true;
            if (shouldSkipJawHeadClip(m)) hasSpecialHeadClip = true;
          }
        }
        const bool useBakedCustomArt = !isPatternedBuiltIn(skin) && (hasHeavyBrush || (skin.regions.size() + skin.marks.size() >= 8));

        auto getCurrentBakeScale = [&]() -> float {
          Matrix mtx;
          g.GetTransform(&mtx);
          REAL elems[6]{};
          mtx.GetElements(elems);
          return std::clamp(std::hypot(elems[0], elems[1]), 1.0f, 3.0f);
        };

        if (hasBodyArt) {
          GraphicsState bs = g.Save();
          GraphicsPath bodySide;
          jawSide(bodySide, false, skin, headCenter, physics);
          if (!skin.hasFittedPhotoEyes()) g.SetClip(&bodySide, CombineModeIntersect);

          if (useBakedCustomArt && !skin.id.empty()) {
            float bakeScale = getCurrentBakeScale();
            constexpr float logicSize = 280.0f;
            constexpr float halfSize = 140.0f;
            int pxSize = std::max(1, (int)std::ceil(logicSize * bakeScale));
            std::string bKey = skin.id + "|bodyBake|" + std::to_string((int)std::lround(bw * 100.0f)) +
                     "|" + std::to_string((int)std::lround(bakeScale * 100.0f)) +
                     "|" + std::to_string(skinArtHash(skin));
            auto& cache = cachePool().bakedCoatTextures;
            auto it = cache.find(bKey);
            if (it == cache.end()) {
              if (cache.size() >= 48) cache.clear();
              auto bmp = std::make_unique<Bitmap>(pxSize, pxSize, PixelFormat32bppPARGB);
              if (bmp->GetLastStatus() == Ok) {
                Graphics bg(bmp.get());
                bg.Clear(Color(0, 0, 0, 0));
                bg.SetSmoothingMode(SmoothingModeHighQuality);
                bg.SetPixelOffsetMode(PixelOffsetModeHighQuality);
                float ratio = (float)pxSize / logicSize;
                bg.ScaleTransform(ratio, ratio);
                auto localBodyMap = [&](SkinPoint p) -> PointF {
                  return PointF(halfSize + p.x * bw, halfSize + p.y);
                };
                for (const SkinRegion& r : skin.regions) {
                  if (r.space == SkinSpace::Body) drawRegion(bg, r, localBodyMap);
                }
                for (const SkinMark& m : skin.marks) {
                  if (m.space == SkinSpace::Body) drawMark(bg, m, localBodyMap);
                }
                it = cache.emplace(std::move(bKey), std::move(bmp)).first;
              }
            }
            if (it != cache.end() && it->second) {
              GraphicsState xformSt = g.Save();
              g.TranslateTransform(seatX, seatY);
              g.RotateTransform(bTilt * RadToDeg);
              g.ScaleTransform(sx, sy);
              g.DrawImage(it->second.get(), RectF(-halfSize, -halfSize, logicSize, logicSize),
                    0.0f, 0.0f, (REAL)pxSize, (REAL)pxSize, UnitPixel);
              g.Restore(xformSt);
            } else {
              for (const SkinRegion& r : skin.regions) if (r.space == SkinSpace::Body) drawRegion(g, r, bodyMap);
              for (const SkinMark& m : skin.marks) if (m.space == SkinSpace::Body) drawMark(g, m, bodyMap);
            }
          } else {
            for (const SkinRegion& r : skin.regions) {
              if (r.space == SkinSpace::Body) drawRegion(g, r, bodyMap);
            }
            for (const SkinMark& m : skin.marks) {
              if (m.space == SkinSpace::Body) drawMark(g, m, bodyMap);
            }
          }
          g.Restore(bs);
        }

        if (hasHeadArt) {
          GraphicsPath headSide;
          jawSide(headSide, true, skin, headCenter, physics);

          if (useBakedCustomArt && !hasSpecialHeadClip && !skin.id.empty()) {
            float bakeScale = getCurrentBakeScale();
            int qYaw = (int)std::lround(yaw * 16.0f);
            int qPitch = (int)std::lround(pitch * 16.0f);
            constexpr float logicSize = 240.0f;
            constexpr float halfSize = 120.0f;
            int pxSize = std::max(1, (int)std::ceil(logicSize * bakeScale));
            std::string hKey = skin.id + "|headBake|" +
                     std::to_string(skin.headSurface == SkinHeadSurface::Dome ? 1 : 0) + "|" +
                     std::to_string(qYaw) + "|" + std::to_string(qPitch) + "|" +
                     std::to_string((int)std::lround(bakeScale * 100.0f)) + "|" +
                     std::to_string(skinArtHash(skin));
            auto& cache = cachePool().bakedCoatTextures;
            auto it = cache.find(hKey);
            if (it == cache.end()) {
              if (cache.size() >= 48) cache.clear();
              auto bmp = std::make_unique<Bitmap>(pxSize, pxSize, PixelFormat32bppPARGB);
              if (bmp->GetLastStatus() == Ok) {
                Graphics bg(bmp.get());
                bg.Clear(Color(0, 0, 0, 0));
                bg.SetSmoothingMode(SmoothingModeHighQuality);
                bg.SetPixelOffsetMode(PixelOffsetModeHighQuality);
                float ratio = (float)pxSize / logicSize;
                bg.ScaleTransform(ratio, ratio);
                float qYawF = qYaw / 16.0f;
                float qPitchF = qPitch / 16.0f;
                bool isDome = skin.headSurface == SkinHeadSurface::Dome;
                auto localHeadMap = [&](SkinPoint p) -> PointF {
                  kurorig::Vec2 q = kurorig::headPoint(p.x, p.y, false, isDome, 1.0f, qYawF, qPitchF, 0.0f, halfSize, halfSize, false);
                  return PointF(q.x, q.y);
                };
                auto localSkullMap = [&](SkinPoint p) -> PointF {
                  kurorig::Vec2 q = kurorig::headPoint(p.x, p.y, true, isDome, 1.0f, qYawF, qPitchF, 0.0f, halfSize, halfSize, false);
                  return PointF(q.x, q.y);
                };
                for (const SkinRegion& r : skin.regions) {
                  if (r.space == SkinSpace::Skull) drawRegion(bg, r, localSkullMap);
                  else if (r.space == SkinSpace::Head) drawRegion(bg, r, localHeadMap);
                }
                for (const SkinMark& m : skin.marks) {
                  if (m.space == SkinSpace::Skull) drawMark(bg, m, localSkullMap);
                  else if (m.space == SkinSpace::Head) drawMark(bg, m, localHeadMap);
                }
                it = cache.emplace(std::move(hKey), std::move(bmp)).first;
              }
            }
            if (it != cache.end() && it->second) {
              GraphicsState hsSt = g.Save();
              g.SetClip(&headSide, CombineModeIntersect);
              g.TranslateTransform(headCenter.x, headCenter.y);
              g.RotateTransform(hTilt * RadToDeg);
              if (hs != 1.0f) g.ScaleTransform(hs, hs);
              g.DrawImage(it->second.get(), RectF(-halfSize, -halfSize, logicSize, logicSize),
                    0.0f, 0.0f, (REAL)pxSize, (REAL)pxSize, UnitPixel);
              g.Restore(hsSt);
            } else {
              GraphicsState hsSt = g.Save();
              g.SetClip(&headSide, CombineModeIntersect);
              for (const SkinRegion& r : skin.regions) {
                if (r.space == SkinSpace::Skull) drawRegion(g, r, skullMap);
                else if (r.space == SkinSpace::Head) drawRegion(g, r, headMap);
              }
              for (const SkinMark& m : skin.marks) {
                if (m.space == SkinSpace::Skull) drawMark(g, m, skullMap);
                else if (m.space == SkinSpace::Head) drawMark(g, m, headMap);
              }
              g.Restore(hsSt);
            }
          } else {
            GraphicsState hsSt = g.Save();
            g.SetClip(&headSide, CombineModeIntersect);
            for (const SkinRegion& r : skin.regions) {
              if (r.space == SkinSpace::Skull) drawRegion(g, r, skullMap);
              else if (r.space == SkinSpace::Head) drawRegion(g, r, headMap);
            }
            for (const SkinMark& m : skin.marks) {
              if (m.space != SkinSpace::Skull && m.space != SkinSpace::Head) continue;
              if (shouldSkipJawHeadClip(m)) {
                GraphicsState fullSt = g.Save();
                g.ResetClip();
                g.SetClip(&path, CombineModeReplace);
                if (m.space == SkinSpace::Skull) drawMark(g, m, skullMap);
                else drawMark(g, m, headMap);
                g.Restore(fullSt);
              } else {
                if (m.space == SkinSpace::Skull) drawMark(g, m, skullMap);
                else drawMark(g, m, headMap);
              }
            }
            g.Restore(hsSt);
          }
        }
        if (const SkinPartTexture* bodyTex = skin.partTexture("body")) {
          if (Bitmap* bodyBmp = partTextureBitmap(*bodyTex)) {
            GraphicsState bs = g.Save();
            GraphicsPath bodySide;
            jawSide(bodySide, false, skin, headCenter, physics);
            if (!skin.hasFittedPhotoEyes()) g.SetClip(&bodySide, CombineModeIntersect);
            bool bound = false;
            if (skin.hasPhotoCoat()) {
              // Five stations on the existing silhouette, paired with resting UVs.
              std::array<float,32> rig{};
              size_t i = 0;
              auto station = [&](PointF l, PointF r, float x, float y) {
                rig[i++]=l.X-seatX; rig[i++]=l.Y-seatY;
                rig[i++]=r.X-seatX; rig[i++]=r.Y-seatY;
                rig[i++]=x; rig[i++]=y;
              };
              const float home = 126.f + bd.headLift - CatPhysics::SeatAnchor.y;
              station(lCheek,rCheek,cheekHalfW*hs/bw,home+cheekY*hs);
              station(H(lNeckX,neckCtrlY),H(rNeckX,neckCtrlY),(cheekHalfW-neckPinchX)*nw*hs/bw,home+neckCtrlY*hs);
              station(B(-neckWaistW,waistCtrlY+breath*.5f),B(neckWaistW,waistCtrlY+breath*.5f),neckWaistW,waistCtrlY);
              station(lHip,rHip,hipHalfW,-14.f);
              station(B(-hipHalfW,18),B(hipHalfW,18),hipHalfW,18.f);
              rig[30]=breath; rig[31]=yaw;
              bound=drawBoundCoat(g,*bodyTex,seatX,seatY,rig);
            }
            if (!bound) {
              g.TranslateTransform(seatX, seatY);
              g.RotateTransform(bTilt * RadToDeg);
              g.ScaleTransform(bw * sx, sy);
              g.DrawImage(bodyBmp, RectF(partwarp::BODY_UV.x0, partwarp::BODY_UV.y0,
                           partwarp::BODY_UV.x1 - partwarp::BODY_UV.x0,
                           partwarp::BODY_UV.y1 - partwarp::BODY_UV.y0));
            }
            g.Restore(bs);
          }
        }
        if (const SkinPartTexture* headTex = skin.partTexture("head")) {
          bool isDome = skin.headSurface == SkinHeadSurface::Dome;
          if (Bitmap* headBmp = warpedHeadDomeBitmap(*headTex, isDome,
                               yaw * kurorig::YawPerUnit,
                               pitch * kurorig::PitchPerUnit)) {
            GraphicsState hsSt = g.Save();
            GraphicsPath headSide;
            jawSide(headSide, true, skin, headCenter, physics);
            g.SetClip(&headSide, CombineModeIntersect);
            g.TranslateTransform(headCenter.x, headCenter.y);
            g.RotateTransform(hTilt * RadToDeg);
            if (hs != 1.0f) g.ScaleTransform(hs, hs);
            g.DrawImage(headBmp, RectF(partwarp::HEAD_WARP_X0, partwarp::HEAD_WARP_Y0,
                         partwarp::HEAD_WARP_X1 - partwarp::HEAD_WARP_X0,
                         partwarp::HEAD_WARP_Y1 - partwarp::HEAD_WARP_Y0));
            g.Restore(hsSt);
          }
        }
        g.Restore(cs);
      }
      if (pal.outline.set) {
        auto outlineState = g.Save();
        clipTemplateSkull(g, skin, headCenter, physics, true);
        drawPathC(g, col(pal.outline), 1.0f, path);
        g.Restore(outlineState);
      }
    }

    g.Restore(torsoState);
    GraphicsState ps = g.Save();
    g.TranslateTransform(seatX, seatY);
    g.RotateTransform(bTilt * RadToDeg);
    g.ScaleTransform(sx, sy);

    SolidBrush pawBrush(col(pal.hindPaw.set ? pal.hindPaw : pal.paws));
    g.FillEllipse(&pawBrush, leftHindX, leftHindY, hindW, leftHindH);
    if (rightTucked) {
      g.FillEllipse(&pawBrush, rightHindX, rightHindY, hindW, rightHindH);
    }

    const SkinPartTexture* leftHP = skin.partTexture("leftHindPaw");
    const SkinPartTexture* rightHP = skin.partTexture("rightHindPaw");
    auto drawSittingHindPawTex = [&](const SkinPartTexture* tex, float hx, float hy, float hh) {
      if (!tex) return;
      Bitmap* bmp = partTextureBitmap(*tex);
      if (!bmp) return;
      GraphicsPath ep;
      ep.AddEllipse(hx, hy, hindW, hh);
      GraphicsState hcs = g.Save();
      g.SetClip(&ep, CombineModeIntersect);
      float cx = hx + hindW * 0.5f, cy = hy + hh * 0.5f;
      float rx = hindW * 0.5f, ry = hh * 0.5f;
      g.DrawImage(bmp, RectF(cx + partwarp::HIND_PAW_UV.x0 * rx,
                 cy + partwarp::HIND_PAW_UV.y0 * ry,
                 (partwarp::HIND_PAW_UV.x1 - partwarp::HIND_PAW_UV.x0) * rx,
                 (partwarp::HIND_PAW_UV.y1 - partwarp::HIND_PAW_UV.y0) * ry));
      g.Restore(hcs);
    };
    drawSittingHindPawTex(leftHP, leftHindX, leftHindY, leftHindH);
    if (rightTucked) drawSittingHindPawTex(rightHP, rightHindX, rightHindY, rightHindH);

    Pen rimPen(skin.colorpoint()
      ? colMul(pal.body, 0.55f * (1.0f - sharedSleep))
      : colMul(pal.crease, 0.58f * (1.0f - sharedSleep)), 1.3f);
    rimPen.SetStartCap(LineCapRound); rimPen.SetEndCap(LineCapRound);
    g.DrawArc(&rimPen, leftHindX + hindW * 0.5f - 7.5f, leftHindY + leftHindH * 0.5f - 7.5f, 15.0f, 15.0f, 15.0f, 150.0f);
    if (rightTucked) {
      g.DrawArc(&rimPen, rightHindX + hindW * 0.5f - 7.5f, rightHindY + rightHindH * 0.5f - 7.5f, 15.0f, 15.0f, 15.0f, 150.0f);
    }
    if (pal.pawPads.set) {
      SolidBrush pad(col(pal.pawPads));
      for (int side = 0; side < (rightTucked ? 2 : 1); ++side) {
        if ((side == 0 && leftHP) || (side == 1 && rightHP)) continue;
        float cx = (side ? rightHindX : leftHindX) + hindW * 0.5f;
        float cy = side ? rightHindY + rightHindH * 0.5f : leftHindY + leftHindH * 0.5f;
        g.FillEllipse(&pad, cx - 2.7f, cy + 1.6f - 1.9f, 5.4f, 3.8f);
        for (float tx : {-3.4f, 0.0f, 3.4f}) {
          float ty = cy - 1.7f - (tx == 0.0f ? 0.8f : 0.0f);
          g.FillEllipse(&pad, cx + tx - 1.25f, ty - 1.1f, 2.5f, 2.2f);
        }
      }
    }
    g.Restore(ps);
  }

  static void drawDazedPaw(Gdiplus::Graphics& g, Gdiplus::RectF bounds) {
    using namespace Gdiplus;
    LinearGradientBrush fur(bounds, rgb(0xFFF1CD), rgb(0xCCAC7F), LinearGradientModeVertical);
    fur.SetWrapMode(WrapModeTileFlipXY);
    g.FillEllipse(&fur, bounds);
    Pen edge(rgb(0x7E634A, 170), 0.9f);
    g.DrawEllipse(&edge, bounds);
  }

  static void drawDazedSword(Gdiplus::Graphics& g, float seatX, float seatY, const CatPhysics& physics) {
    using namespace Gdiplus;
    GraphicsState state = g.Save();
    g.TranslateTransform(seatX, seatY + (1.0f - physics.bodySquash.value) * 36.0f);
    g.RotateTransform(physics.bodyTilt.value * RadToDeg);

    GraphicsPath blade;
    blade.AddBezier(38.0f, -96.0f, 7.0f, -61.0f, -31.0f, -33.0f, -65.0f, -38.0f);
    blade.AddBezier(-65.0f, -38.0f, -62.0f, -24.0f, -51.0f, -21.0f, -37.0f, -25.0f);
    blade.AddBezier(-37.0f, -25.0f, -5.0f, -33.0f, 27.0f, -60.0f, 50.0f, -84.0f);
    blade.CloseFigure();
    LinearGradientBrush steel(PointF(-46.0f, -51.0f), PointF(-29.0f, -22.0f), rgb(0x8395B0), rgb(0xDDE7F2));
    steel.SetWrapMode(WrapModeTileFlipXY);
    Pen outline(rgb(0x232638), 3.6f);
    outline.SetLineJoin(LineJoinRound);
    g.FillPath(&steel, &blade);
    g.DrawPath(&outline, &blade);
    Pen bevel(rgb(0xF3F7FB), 2.1f);
    bevel.SetStartCap(LineCapRound);
    g.DrawBezier(&bevel, -59.0f, -33.5f, -34.0f, -24.0f, 12.0f, -53.0f, 43.0f, -87.0f);

    g.TranslateTransform(44.0f, -90.0f);
    g.RotateTransform(44.0f);
    GraphicsPath grip;
    addRoundedRect(grip, -7.5f, -32.0f, 15.0f, 32.0f, 3.6f);
    fillPathC(g, rgb(0x58617D), grip);
    GraphicsPath bindings;
    SolidBrush tape(rgb(0xB5BED0));
    for (float y : {-27.0f, -19.0f, -11.0f}) {
      addQuadPoly(bindings, {-7.5f, y - 2.0f}, {7.5f, y + 1.0f}, {7.5f, y + 4.3f}, {-7.5f, y + 1.3f});
    }
    g.FillPath(&tape, &bindings);
    g.DrawPath(&outline, &grip);

    GraphicsPath guard;
    addRoundedRect(guard, -13.5f, -3.8f, 27.0f, 7.6f, 2.5f);
    fillPathC(g, rgb(0xE2C58B), guard);
    g.DrawPath(&outline, &guard);
    g.Restore(state);
  }

  static void drawDazedSilhouette(Gdiplus::Graphics& g, float seatX, float seatY, Pt head, const CatPhysics& physics) {
    using namespace Gdiplus;
    float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    float lieS = lie * lie * (3.0f - 2.0f * lie);
    float squash = physics.bodySquash.value;
    float sy = squash * (1.0f - lieS * 0.42f);
    float sx = (1.0f + (1.0f - squash) * 0.55f) * (1.0f + lieS * 0.03f);
    float bTilt = physics.bodyTilt.value;
    float cB = std::cos(bTilt), sB = std::sin(bTilt);
    auto B = [&](float lx, float ly) -> PointF {
      float rx = lx * sx, ry = ly * sy;
      return PointF(seatX + rx * cB - ry * sB, seatY + rx * sB + ry * cB);
    };
    float hTilt = physics.headTilt.value;
    float cH = std::cos(hTilt), sH = std::sin(hTilt);
    auto H = [&](float lx, float ly) -> PointF {
      return PointF(head.x + lx * cH - ly * sH, head.y + lx * sH + ly * cH);
    };

    GraphicsState body = g.Save();
    g.TranslateTransform(seatX, seatY);
    g.RotateTransform(bTilt * RadToDeg);
    g.ScaleTransform(sx, sy);

    drawDazedPaw(g, RectF(-34.0f, -2.0f, 19.0f, 18.0f));
    if (physics.hindFootActive.value < 0.35f) {
      drawDazedPaw(g, RectF(15.0f, -2.0f, 19.0f, 18.0f));
    }

    GraphicsPath belly;
    belly.AddBezier(-42.0f, -19.0f, -46.0f, -5.0f, -41.0f, 11.5f, 0.0f, 11.5f);
    belly.AddBezier(0.0f, 11.5f, 41.0f, 11.5f, 46.0f, -5.0f, 42.0f, -19.0f);
    belly.CloseFigure();
    LinearGradientBrush bellyFur(PointF(0.0f, -16.0f), PointF(0.0f, 12.0f), rgb(0xF4DFB8), rgb(0xC8A77A));
    bellyFur.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&bellyFur, &belly);
    g.Restore(body);

    PointF collarL = H(-22.0f, 22.0f);
    PointF collarR = H(22.0f, 22.0f);
    PointF hemL = B(-44.0f, -17.0f);
    PointF hemR = B(44.0f, -17.0f);
    PointF c1L(collarL.X * 0.55f + hemL.X * 0.45f - 5.0f, collarL.Y * 0.72f + hemL.Y * 0.28f);
    PointF c2L = B(-44.0f, -35.0f);
    PointF bC1 = B(-37.0f, -2.0f);
    PointF bC2 = B(37.0f, -2.0f);
    PointF c1R = B(44.0f, -35.0f);
    PointF c2R(collarR.X * 0.55f + hemR.X * 0.45f + 5.0f, collarR.Y * 0.72f + hemR.Y * 0.28f);

    GraphicsPath tunic;
    tunic.AddBezier(collarL, c1L, c2L, hemL);
    tunic.AddBezier(hemL, bC1, bC2, hemR);
    tunic.AddBezier(hemR, c1R, c2R, collarR);
    tunic.CloseFigure();
    PointF gradStart(head.x - 16.0f, collarL.Y);
    PointF gradEnd = B(12.0f, -5.0f);
    if (std::fabs(gradStart.X - gradEnd.X) < 1.0f && std::fabs(gradStart.Y - gradEnd.Y) < 1.0f) {
      gradEnd.Y += 10.0f;
    }
    LinearGradientBrush cloth(gradStart, gradEnd, rgb(0x555F9B), rgb(0x252E58));
    cloth.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&cloth, &tunic);
    Pen hem(rgb(0x7C86BC, 155), 1.1f);
    PointF hL = B(-39.0f, -15.0f), hC1 = B(-28.0f, -6.0f), hC2 = B(28.0f, -6.0f), hR = B(39.0f, -15.0f);
    g.DrawBezier(&hem, hL, hC1, hC2, hR);

    GraphicsState hoodState = g.Save();
    g.TranslateTransform(head.x, head.y);
    g.RotateTransform(hTilt * RadToDeg);

    GraphicsPath hood;
    hood.AddBezier(0.0f, -33.0f, 28.0f, -35.0f, 48.0f, -16.0f, 48.0f, 9.0f);
    hood.AddBezier(48.0f, 9.0f, 48.0f, 32.0f, 25.0f, 41.0f, 0.0f, 41.0f);
    hood.AddBezier(0.0f, 41.0f, -25.0f, 41.0f, -48.0f, 32.0f, -48.0f, 9.0f);
    hood.AddBezier(-48.0f, 9.0f, -48.0f, -16.0f, -28.0f, -35.0f, 0.0f, -33.0f);
    hood.CloseFigure();
    LinearGradientBrush fabric(PointF(-16.0f, -35.0f), PointF(15.0f, 42.0f), rgb(0x6871B4), rgb(0x2F386D));
    fabric.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&fabric, &hood);
    g.Restore(hoodState);
  }

  static void drawHindFoot(Gdiplus::Graphics& g, float seatX, float seatY, const CatPhysics& physics, const SkinSpec& skin, bool outlineOnly = false) {
    float hlRX = skin.shape.hindLegRootX;
    float hlRY = skin.shape.hindLegRootY;
    float hlW = skin.shape.hindLegWidth;
    float hlReach = skin.shape.hindLegReach;
    Pt hip = { seatX + 26.0f * skin.shape.bodyWidth + hlRX, seatY + 2.0f + hlRY };
    Pt rawT = physics.hindFoot.point();
    Pt target = {
      hip.x + (rawT.x - hip.x) * hlReach,
      hip.y + (rawT.y - hip.y) * hlReach
    };
    Pt mid = { (hip.x + target.x) * 0.5f + 10.0f * hlReach, (hip.y + target.y) * 0.5f - 8.0f * hlReach };
    drawLimb(g, hip, mid, target, 15.0f * hlW, 12.0f * hlW, true, 0.85f * physics.hindFootActive.value, skin, false, outlineOnly);
  }

  static void drawMeetingHeadphones(Gdiplus::Graphics& g, Pt center, const CatPhysics& physics,
                   EyeColorTheme eyeTheme, const SkinSpec& skin, Pt fittedScale = {}) {
    using namespace Gdiplus;
    const float t = std::clamp(physics.musicIntensity, 0.0f, 1.0f);
    const float pop = t * t * (3.0f - 2.0f * t);
    if (pop < 0.01f) return;

    const bool fitted = fittedScale.x > 0.0f && fittedScale.y > 0.0f;
    const float headScale = skin.shape.headScale;
    const Pt scale = fitted ? fittedScale : Pt{headScale, headScale};
    const auto st = g.Save();
    g.TranslateTransform(center.x, center.y - (1.0f - pop) * 14.0f * scale.y);
    if (!fitted) g.RotateTransform(physics.headTilt.value * RadToDeg);
    g.ScaleTransform(scale.x, scale.y);

    float cf = fitted ? 1.0f : skin.shape.cheekFullness;
    float yawShift = physics.headYaw.value * 2.5f;
    float earX = 43.0f * cf;
    float earY = 2.0f;
    float crownY = -36.5f;
    float beatPulse = 0.72f + 0.28f * std::fabs(std::sin(physics.musicPhase));
    Color eyeC = eyePrimary(eyeTheme);
    auto mkCol = [&](BYTE r, BYTE gr, BYTE b, float a) {
      return Color((BYTE)std::clamp((int)std::lround(a * pop * 255.0f), 0, 255), r, gr, b);
    };

    GraphicsPath band;
    band.AddBezier(
      PointF(-earX + yawShift * 0.4f, earY - 4.0f),
      PointF(-earX * 0.94f + yawShift * 0.2f, crownY - 7.5f),
      PointF( earX * 0.94f + yawShift * 0.2f, crownY - 7.5f),
      PointF( earX + yawShift * 0.4f, earY - 4.0f));
    Pen bandPen(mkCol(41, 44, 54, 0.98f), 6.2f);
    bandPen.SetStartCap(LineCapRound); bandPen.SetEndCap(LineCapRound);
    g.DrawPath(&bandPen, &band);

    Pen hiPen(mkCol(255, 255, 255, 0.22f), 1.6f);
    hiPen.SetStartCap(LineCapRound); hiPen.SetEndCap(LineCapRound);
    g.DrawPath(&hiPen, &band);

    for (float side : { -1.0f, 1.0f }) {
      GraphicsState cs = g.Save();
      g.TranslateTransform(side * earX + yawShift * 0.55f, earY);
      g.RotateTransform(side * -5.7f);
      fillEllipseC(g, mkCol(26, 28, 36, 0.96f), -side * 1.5f - 5.2f, -12.0f, 10.4f, 24.0f);
      fillEllipseC(g, mkCol(54, 59, 72, 0.99f), side * 2.0f - 6.6f, -13.2f, 13.2f, 26.4f);
      drawEllipseC(g, mkCol(eyeC.GetR(), eyeC.GetG(), eyeC.GetB(), 0.88f * beatPulse), 1.7f, side * 2.4f - 4.0f, -8.2f, 8.0f, 16.4f);
      g.Restore(cs);
    }

    const float wavePhase = physics.musicPhase / 6.2831853f;
    for (const float side : {-1.0f, 1.0f}) {
      for (int ring = 0; ring < 2; ++ring) {
        const float offset = ring * 0.5f + (side > 0.0f ? 0.22f : 0.0f);
        float progress = std::fmod(wavePhase + offset, 1.0f);
        if (progress < 0.0f) progress += 1.0f;
        const float alpha = std::sin(progress * 3.14159265f) * 0.96f;
        if (alpha <= 0.03f) continue;
        const float x = side * (earX + 10.5f + progress * 15.0f) + yawShift * 0.55f;
        const float y = earY - 3.0f - progress * 6.0f;
        const float radius = 4.0f + progress * 7.0f;
        GraphicsPath wave;
        addQuadBezier(wave, {x, y - radius}, {x + side * radius * 0.74f, y}, {x, y + radius});
        Pen outline(mkCol(26, 28, 38, alpha * 0.75f), 3.5f);
        Pen accent(mkCol(eyeC.GetR(), eyeC.GetG(), eyeC.GetB(), alpha), 1.9f);
        setRound(outline);
        setRound(accent);
        g.DrawPath(&outline, &wave);
        g.DrawPath(&accent, &wave);
      }
    }

    g.Restore(st);
  }

  static void drawHeadFeatures(Gdiplus::Graphics& g, Pt center, const CatPhysics& physics, EyeColorTheme eyeTheme, const SkinSpec& skin,
                float scruffStartle = 0.0f, float scruffWide = 0.0f, bool overrideSkinIris = false) {
    if (skin.hasPhotoHead) return;
    using namespace Gdiplus;
    GraphicsState st = g.Save();
    g.TranslateTransform(center.x, center.y);
    g.RotateTransform(physics.headTilt.value * RadToDeg);
    if (skin.shape.headScale != 1.0f) g.ScaleTransform(skin.shape.headScale, skin.shape.headScale);

    float yawRad = physics.headYaw.value * kurorig::YawPerUnit;
    float pitchRad = physics.headPitch.value * kurorig::PitchPerUnit;

    if (isDazed(skin)) {
      drawDazedFace(g, physics, eyeTheme, yawRad, pitchRad, skin, scruffStartle, scruffWide);
      g.Restore(st);
      return;
    }

    drawEye3D(g, true, yawRad, pitchRad, physics, eyeTheme, skin, scruffStartle, scruffWide, overrideSkinIris);
    drawEye3D(g, false, yawRad, pitchRad, physics, eyeTheme, skin, scruffStartle, scruffWide, overrideSkinIris);
    if (!skin.partTextureOptions.hideDefaultNose && skin.palette.nose.set) {
      Pt nose = projectHead3D(0.0f, 8.2f, 29.0f, yawRad, pitchRad);
      GraphicsPath np;
      addQuadBezier(np, { nose.x - 2.3f, nose.y - 1.1f }, { nose.x, nose.y - 1.6f }, { nose.x + 2.3f, nose.y - 1.1f });
      addQuadBezier(np, { nose.x + 2.3f, nose.y - 1.1f }, { nose.x + 1.8f, nose.y + 0.6f }, { nose.x, nose.y + 1.5f });
      addQuadBezier(np, { nose.x, nose.y + 1.5f }, { nose.x - 1.8f, nose.y + 0.6f }, { nose.x - 2.3f, nose.y - 1.1f });
      np.CloseFigure();
      fillPathC(g, col(skin.palette.nose), np);
    }
    if (!skin.partTextureOptions.hideDefaultMouth && skin.palette.mouth.set && skin.palette.mouth.a >= 0.01 && physics.yawnAmount < 0.15f) {
      Pt mL   = projectHead3D(-4.2f, 12.2f, 28.4f, yawRad, pitchRad);
      Pt mM   = projectHead3D(0.0f, 11.2f, 28.8f, yawRad, pitchRad);
      Pt mR   = projectHead3D(4.2f, 12.2f, 28.4f, yawRad, pitchRad);
      const float lick = physics.secret.lick*physics.secret.gain;
      if (secretrig::active(physics.secret) && lick > .015f && !isPatternedBuiltIn(skin)) {
        const auto save = g.Save();
        g.TranslateTransform(mM.x,mM.y+1.1f);
        g.RotateTransform(-.23f*RadToDeg);
        GraphicsPath tongue;
        tongue.AddBezier(-2.65f,0.f,-3.7f,7.8f*lick,3.9f,7.8f*lick,2.65f,0.f);
        tongue.CloseFigure();
        fillPathC(g,Color(250,237,120,138),tongue);
        g.Restore(save);
      }
      GraphicsPath mp;
      addQuadBezier(mp, mL, { (mL.x + mM.x) * 0.5f, mL.y + 1.6f }, mM);
      addQuadBezier(mp, mM, { (mM.x + mR.x) * 0.5f, mR.y + 1.6f }, mR);
      Pen mpen(col(skin.palette.mouth), 1.05f);
      mpen.SetStartCap(LineCapRound); mpen.SetEndCap(LineCapRound);
      g.DrawPath(&mpen, &mp);
    }
    if (isPatternedBuiltIn(skin)) drawPatternedMuzzle(g, yawRad, pitchRad);
    if (physics.yawnAmount > 0.03f) {
      float yawn = std::clamp(physics.yawnAmount, 0.0f, 1.0f);
      Pt mouthCenter = projectHead3D(0.0f, 16.2f + yawn * 2.2f, 30.2f, yawRad, pitchRad);
      drawYawnMouth(g, mouthCenter, yawn, skin);
    }
    drawWhiskers3D(g, yawRad, pitchRad, physics, skin);

    float anger = std::clamp(physics.angerIntensity.value, 0.0f, 1.0f);
    if (anger > 0.25f) {
      float aAlpha = std::min(1.0f, (anger - 0.25f) / 0.35f);
      float pulse = 1.0f + std::sin(physics.time * 14.0f) * 0.10f;
      Pt pt = projectHead3D(28.0f, -22.0f, 24.0f, yawRad, pitchRad);
      GraphicsState as = g.Save();
      g.TranslateTransform(pt.x, pt.y);
      g.ScaleTransform(pulse, pulse);
      Pen ap(Color((BYTE)(242 * aAlpha), 245, 56, 72), 2.0f);
      ap.SetStartCap(LineCapRound); ap.SetEndCap(LineCapRound);
      float d = 2.4f, r = 6.2f;
      float dirs[4][2] = { {-1,-1}, {1,-1}, {-1,1}, {1,1} };
      for (auto& dir : dirs) {
        GraphicsPath vp;
        addQuadBezier(vp, { dir[0]*r, dir[1]*d }, { dir[0]*d, dir[1]*d }, { dir[0]*d, dir[1]*r });
        g.DrawPath(&ap, &vp);
      }
      g.Restore(as);
    }
    g.Restore(st);
  }

  static void drawDazedFace(Gdiplus::Graphics& g, const CatPhysics& physics, EyeColorTheme eyeTheme, float yawRad, float pitchRad, const SkinSpec& skin,
               float scruffStartle = 0.0f, float scruffWide = 0.0f) {
    using namespace Gdiplus;
    Pt face = projectHead3D(0.0f, 4.0f, 22.0f, yawRad * 0.72f, pitchRad * 0.78f);
    g.TranslateTransform(face.x, face.y);
    g.ScaleTransform(std::cos(yawRad), std::cos(pitchRad));

    GraphicsPath opening;
    opening.AddBezier(0.0f, -22.0f, 17.0f, -23.0f, 32.0f, -9.0f, 32.0f, 8.0f);
    opening.AddBezier(32.0f, 8.0f, 32.0f, 22.0f, 17.0f, 27.5f, 0.0f, 27.5f);
    opening.AddBezier(0.0f, 27.5f, -17.0f, 27.5f, -32.0f, 22.0f, -32.0f, 8.0f);
    opening.AddBezier(-32.0f, 8.0f, -32.0f, -9.0f, -17.0f, -23.0f, 0.0f, -22.0f);
    opening.CloseFigure();
    LinearGradientBrush fur(PointF(-7.0f, -23.0f), PointF(8.0f, 29.0f), rgb(0xFFF4D4), rgb(0xDDBF91));
    fur.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&fur, &opening);
    drawPathC(g, rgb(0x34355D), 1.9f, opening);

    GraphicsPath colorPoint;
    colorPoint.AddEllipse(-21.0f, -8.0f, 42.0f, 34.0f);
    PathGradientBrush pointFur(&colorPoint);
    pointFur.SetCenterPoint(PointF(0.0f, 11.0f));
    Color tones[] = {rgb(0x8D5B44, 0), rgb(0x8D5B44, 5), rgb(0x8D5B44, 155), rgb(0x8D5B44, 220)};
    REAL stops[] = {0.0f, 0.17f, 0.38f, 1.0f};
    pointFur.SetInterpolationColors(tones, stops, 4);
    g.FillPath(&pointFur, &colorPoint);

    SolidBrush cheeks(rgb(0xCF8173, 94));
    g.FillEllipse(&cheeks, -23.0f, 10.0f, 9.0f, 4.0f);
    g.FillEllipse(&cheeks, 14.0f, 10.0f, 9.0f, 4.0f);

    Color ink = rgb(0x282333);
    Pen expression(ink, 1.7f);
    expression.SetStartCap(LineCapRound);
    expression.SetEndCap(LineCapRound);
    expression.SetLineJoin(LineJoinRound);
    if (!skin.partTextureOptions.hideDefaultMouth) {
      if (physics.yawnAmount > 0.03f) {
        float yawn = std::clamp(physics.yawnAmount, 0.0f, 1.0f);
        GraphicsState mouthState = g.Save();
        g.TranslateTransform(0.0f, 17.5f + yawn * 2.0f);
        g.ScaleTransform(1.0f, 0.75f);
        drawYawnMouth(g, {0.0f, 0.0f}, yawn, skin);
        g.Restore(mouthState);
      } else {
        GraphicsPath mouth;
        mouth.AddBezier(-6.5f, 12.0f, -5.9f, 17.0f, -1.8f, 17.5f, 0.0f, 13.4f);
        mouth.AddBezier(0.0f, 13.4f, 1.8f, 17.5f, 5.9f, 17.0f, 6.5f, 12.0f);
        g.DrawPath(&expression, &mouth);
      }
    }
    if (!skin.partTextureOptions.hideDefaultNose) {
      fillEllipseC(g, ink, -1.9f, 10.1f, 3.8f, 2.8f);
    }

    const float irisOpacityOpt = std::clamp(skin.partTextureOptions.irisOpacity, 0.0f, 1.0f);
    const float pupilOpacityOpt = std::clamp(skin.partTextureOptions.pupilOpacity, 0.0f, 1.0f);
    const float eyeVisibleAlpha = std::max(irisOpacityOpt, pupilOpacityOpt);
    if (eyeVisibleAlpha <= 0.002f) return;
    auto scaleAlpha = [](Color c, float factor) -> Color {
      return Color((BYTE)std::lround(std::clamp((float)c.GetA() * factor, 0.0f, 255.0f)), c.GetR(), c.GetG(), c.GetB());
    };

    float dazedDizzy = std::clamp(std::max(physics.dizzyIntensity.value, physics.scruffDizzyIntensity.value), 0.0f, 1.0f);
    if (dazedDizzy > 0.28f) {
      for (int side = 0; side < 2; ++side) {
        float x = (side == 0) ? -11.8f : 11.8f;
        fillEllipseC(g, scaleAlpha(Color(242, 250, 250, 245), eyeVisibleAlpha), x - 8.5f, 1.0f - 8.5f, 17.0f, 17.0f);
        Pen sp(scaleAlpha(ink, eyeVisibleAlpha), 1.6f);
        sp.SetStartCap(LineCapRound); sp.SetEndCap(LineCapRound);
        PointF pts[41];
        float spin = physics.dizzyPhase * (side == 0 ? 1.0f : -1.0f);
        for (int i = 0; i <= 40; ++i) {
          float t = (float)i / 40.0f;
          float theta = spin + t * 3.1415926f * 4.8f;
          float rad = 0.8f + t * 6.5f;
          pts[i] = PointF(x + std::cos(theta) * rad, 1.0f + std::sin(theta) * rad);
        }
        g.DrawLines(&sp, pts, 41);
      }
      return;
    }
    bool happy = physics.isHappyClosedEyes();
    bool squint = physics.isBlissfulSquint();
    if (happy || squint) {
      Pen lidPen(scaleAlpha(ink, eyeVisibleAlpha), 1.7f);
      lidPen.SetStartCap(LineCapRound);
      lidPen.SetEndCap(LineCapRound);
      lidPen.SetLineJoin(LineJoinRound);
      for (float x : {-11.8f, 11.8f}) {
        GraphicsPath lid;
        addQuadBezier(lid, {x - 7.2f, 2.0f}, {x, happy ? 7.0f : 4.0f}, {x + 7.2f, 2.0f});
        g.DrawPath(&lidPen, &lid);
      }
      return;
    }

    float open = 1.0f - std::clamp(std::max(physics.effectiveEyeClosure(), scruffStartle * 0.44f), 0.0f, 1.0f);
    if (open <= 0.025f) return;
    float hunt = std::clamp(std::max(physics.huntIntensity.value, scruffWide * 0.94f), 0.0f, 1.0f);
    Pt gaze = physics.eyeGaze.point();
    float gazeX = std::clamp(gaze.x, -1.0f, 1.0f) * (1.35f - hunt * 0.65f);
    float gazeY = std::clamp(gaze.y, -1.0f, 1.0f) * (1.1f - hunt * 0.55f);
    float radius = 8.5f + hunt * 1.0f;
    float pupilRadius = 6.25f + hunt * 1.35f;
    SolidBrush eyeRim(scaleAlpha(ink, irisOpacityOpt));
    SolidBrush iris(scaleAlpha(blendColor(rgb(0xFFF8E5), eyePrimary(eyeTheme), 0.20f), irisOpacityOpt));
    SolidBrush pupil(scaleAlpha(rgb(0x191825), pupilOpacityOpt));
    SolidBrush glint(scaleAlpha(rgb(0xFFF9EA), pupilOpacityOpt));
    for (float x : {-11.8f, 11.8f}) {
      GraphicsState eye = g.Save();
      g.TranslateTransform(x, 1.0f);
      g.ScaleTransform(1.0f, open);
      if (irisOpacityOpt > 0.002f) {
        g.FillEllipse(&eyeRim, -radius, -radius, 2.0f * radius, 2.0f * radius);
        float irisRadius = radius - 1.25f;
        g.FillEllipse(&iris, -irisRadius, -irisRadius, 2.0f * irisRadius, 2.0f * irisRadius);
      }
      if (pupilOpacityOpt > 0.002f) {
        g.FillEllipse(&pupil, gazeX - pupilRadius, gazeY - pupilRadius, 2.0f * pupilRadius, 2.0f * pupilRadius);
        if (hunt > 0.25f) {
          float shine = 1.1f + hunt * 0.6f;
          g.FillEllipse(&glint, gazeX - 3.4f, gazeY - 4.2f, 2.0f * shine, 2.0f * shine);
          if (scruffWide > 0.25f) {
            float sr = 1.1f;
            g.FillEllipse(&glint, gazeX + 2.2f - sr, gazeY + 2.5f - sr, 2.0f * sr, 2.0f * sr);
          }
        }
      }
      g.Restore(eye);
    }
  }

  static void drawYawnMouth(Gdiplus::Graphics& g, Pt center, float y, const SkinSpec& skin) {
    using namespace Gdiplus;
    float rx = 3.0f + y * 6.2f;
    float ry = 1.6f + y * 8.2f;

    GraphicsState st = g.Save();
    g.TranslateTransform(center.x, center.y);

    GraphicsPath mouth;
    mouth.AddBezier(0.0f, -ry * 0.86f, rx * 0.62f, -ry * 0.88f, rx * 1.06f, -ry * 0.64f, rx * 0.96f, -ry * 0.18f);
    mouth.AddBezier(rx * 0.96f, -ry * 0.18f, rx * 0.84f, ry * 0.34f, rx * 0.42f, ry * 0.96f, 0.0f, ry * 1.02f);
    mouth.AddBezier(0.0f, ry * 1.02f, -rx * 0.42f, ry * 0.96f, -rx * 0.84f, ry * 0.34f, -rx * 0.96f, -ry * 0.18f);
    mouth.AddBezier(-rx * 0.96f, -ry * 0.18f, -rx * 1.06f, -ry * 0.64f, -rx * 0.62f, -ry * 0.88f, 0.0f, -ry * 0.86f);
    mouth.CloseFigure();

    fillPathC(g, Color(250, 194, 46, 61), mouth);

    GraphicsState cs = g.Save();
    g.SetClip(&mouth, CombineModeIntersect);

    fillEllipseC(g, Color(153, 122, 20, 36), -rx * 0.54f, -ry * 0.80f, rx * 1.08f, ry * 0.94f);
    fillEllipseC(g, Color(102, 92, 13, 26), -rx * 0.34f, -ry * 0.52f, rx * 0.68f, ry * 0.56f);

    if (y > 0.18f) {
      float tAlpha = std::min(1.0f, (y - 0.18f) / 0.32f);
      SolidBrush tongueBrush(Color((BYTE)(242 * tAlpha), 245, 122, 143));
      GraphicsPath tongue;
      tongue.AddBezier(-rx * 0.72f, ry * 0.62f, -rx * 0.66f, ry * 0.14f, -rx * 0.26f, ry * 0.06f, 0.0f, ry * 0.22f);
      tongue.AddBezier(0.0f, ry * 0.22f, rx * 0.26f, ry * 0.06f, rx * 0.66f, ry * 0.14f, rx * 0.72f, ry * 0.62f);
      addQuadBezier(tongue, { rx * 0.72f, ry * 0.62f }, { 0.0f, ry * 1.24f }, { -rx * 0.72f, ry * 0.62f });
      tongue.CloseFigure();
      g.FillPath(&tongueBrush, &tongue);

      fillEllipseC(g, Color((BYTE)(122 * tAlpha), 255, 184, 199), -rx * 0.34f, ry * 0.16f, rx * 0.68f, ry * 0.24f);

      Pen groovePen(Color((BYTE)(128 * tAlpha), 199, 64, 87), 0.85f);
      setRound(groovePen);
      g.DrawLine(&groovePen, 0.0f, ry * 0.22f, 0.0f, ry * 0.50f);

      Pen curlPen(Color((BYTE)(115 * tAlpha), 184, 51, 74), 0.95f);
      setRound(curlPen);
      GraphicsPath curlArc;
      addQuadBezier(curlArc, { -rx * 0.42f, ry * 0.56f }, { 0.0f, ry * 0.42f }, { rx * 0.42f, ry * 0.56f });
      g.DrawPath(&curlPen, &curlArc);
    }

    if (y > 0.28f) {
      float fScale = std::min(1.0f, (y - 0.28f) / 0.32f);
      SolidBrush fangBrush(Color(250, 255, 252, 245));
      float uBaseY = -ry * 0.68f;
      float uLen = (2.1f + y * 1.9f) * fScale;
      float uHW = (0.95f + y * 0.42f) * fScale;
      for (float sign : { -1.0f, 1.0f }) {
        float fx = sign * rx * 0.26f;
        PointF pts[3] = { { fx - uHW, uBaseY - 0.8f }, { fx + uHW, uBaseY - 0.8f }, { fx - sign * 0.18f, uBaseY + uLen } };
        g.FillPolygon(&fangBrush, pts, 3);
      }
      float lBaseY = ry * 0.84f;
      float lLen = (1.4f + y * 1.2f) * fScale;
      float lHW = (0.78f + y * 0.30f) * fScale;
      for (float sign : { -1.0f, 1.0f }) {
        float fx = sign * rx * 0.42f;
        PointF pts[3] = { { fx - lHW, lBaseY + 0.8f }, { fx + lHW, lBaseY + 0.8f }, { fx - sign * 0.12f, lBaseY - lLen } };
        g.FillPolygon(&fangBrush, pts, 3);
      }
    }
    g.Restore(cs);

    bool darkRim = skin.colorpoint() || (!isDazed(skin) && skin.palette.body.luminance() < 0.25);
    drawPathC(g, darkRim ? Color(216, 107, 20, 31) : Color(184, 143, 56, 66), 1.0f, mouth);
    g.Restore(st);
  }

  static void drawPatternedMuzzle(Gdiplus::Graphics& g, float yawRad, float pitchRad) {
    using namespace Gdiplus;
    const Pt local[] = {{-2.90f, 8.50f}, {-1.80f, 8.10f}, {1.80f, 8.10f}, {2.90f, 8.50f}, {3.20f, 8.90f}, {0.80f, 12.10f}, {0.00f, 12.30f}, {-0.80f, 12.10f}, {-3.20f, 8.90f}, {-2.90f, 8.50f}, {-5.90f, 14.40f}, {-4.70f, 18.00f}, {-1.40f, 18.00f}, {0.00f, 14.30f}, {1.40f, 18.00f}, {4.70f, 18.00f}, {5.90f, 14.40f}, {0.00f, 12.00f}};
    Pt p[18];
    for (int i=0;i<18;++i) p[i]=projectHead3D(local[i].x,local[i].y,30.0f,yawRad,pitchRad);
    GraphicsPath nose;
    nose.AddBezier(p[0].x,p[0].y,p[1].x,p[1].y,p[2].x,p[2].y,p[3].x,p[3].y);
    nose.AddBezier(p[3].x,p[3].y,p[4].x,p[4].y,p[5].x,p[5].y,p[6].x,p[6].y);
    nose.AddBezier(p[6].x,p[6].y,p[7].x,p[7].y,p[8].x,p[8].y,p[9].x,p[9].y);
    nose.CloseFigure(); SolidBrush ink(Color(255,217,143,155)); g.FillPath(&ink,&nose);
    GraphicsPath mouth;
    mouth.AddLine(p[17].x,p[17].y,p[13].x,p[13].y); mouth.StartFigure();
    mouth.AddBezier(p[10].x,p[10].y,p[11].x,p[11].y,p[12].x,p[12].y,p[13].x,p[13].y);
    mouth.AddBezier(p[13].x,p[13].y,p[14].x,p[14].y,p[15].x,p[15].y,p[16].x,p[16].y);
    drawRoundPathC(g, Color(199,139,140,134), 1.15f, mouth);
  }

  static void drawEye3D(Gdiplus::Graphics& g, bool isLeft, float yawRad, float pitchRad, const CatPhysics& physics, EyeColorTheme eyeTheme, const SkinSpec& skin,
             float scruffStartle = 0.0f, float scruffWide = 0.0f, bool overrideSkinIris = false) {
    using namespace Gdiplus;
    float sign = isLeft ? -1.0f : 1.0f;
    const SkinColor& sideIris = isLeft ? skin.palette.irisLeft : skin.palette.irisRight;
    const SkinColor& activeIris = sideIris.set ? sideIris : skin.palette.iris;
    bool customIris = !overrideSkinIris && activeIris.set; // custom skin iris unless user explicitly switched eye color
    const float irisOpacityOpt = std::clamp(skin.partTextureOptions.irisOpacity, 0.0f, 1.0f);
    const float pupilOpacityOpt = std::clamp(skin.partTextureOptions.pupilOpacity, 0.0f, 1.0f);
    const SkinColor& sidePupil = isLeft ? skin.palette.pupilLeft : skin.palette.pupilRight;
    const SkinColor& activePupil = sidePupil.set ? sidePupil : skin.palette.pupil;
    const float effIrisAlpha = (customIris ? std::clamp((float)activeIris.a, 0.0f, 1.0f) : 1.0f) * irisOpacityOpt;
    const float effPupilAlpha = (activePupil.set ? std::clamp((float)activePupil.a, 0.0f, 1.0f) : 1.0f) * pupilOpacityOpt;
    const float eyeVisibleAlpha = std::max(effIrisAlpha, effPupilAlpha);
    if (eyeVisibleAlpha <= 0.002f) return;

    auto scaleAlpha = [](Color c, float factor) -> Color {
      return Color((BYTE)std::lround(std::clamp((float)c.GetA() * factor, 0.0f, 255.0f)), c.GetR(), c.GetG(), c.GetB());
    };
    Color baseEyeCol = customIris ? col(activeIris) : eyePrimary(eyeTheme);
    Color eyeCol = Color((BYTE)std::lround(std::clamp(effIrisAlpha * 255.0f, 0.0f, 255.0f)),
              baseEyeCol.GetR(), baseEyeCol.GetG(), baseEyeCol.GetB());
    Pt proj = projectHead3D(sign * 17.2f, -2.0f, 27.5f, yawRad, pitchRad);

    float eyeNormal = yawRad + sign * 0.34f;
    float foreX = std::clamp(std::cos(eyeNormal) / std::cos(0.34f), 0.64f, 1.06f);
    float foreY = std::clamp(std::cos(pitchRad * 0.85f), 0.78f, 1.03f);

    GraphicsState st = g.Save();
    g.TranslateTransform(proj.x, proj.y);
    g.ScaleTransform(foreX, foreY);

    float dizzy = std::clamp(std::max(physics.dizzyIntensity.value, physics.scruffDizzyIntensity.value), 0.0f, 1.0f);
    if (dizzy > 0.28f) {
      fillEllipseC(g, scaleAlpha(Color(242, 250, 250, 245), eyeVisibleAlpha), -11.5f, -11.0f, 23.0f, 22.0f);
      Pen sp(scaleAlpha(Color(242, 36, 36, 46), eyeVisibleAlpha), 1.85f);
      sp.SetStartCap(LineCapRound); sp.SetEndCap(LineCapRound);
      PointF pts[43];
      float spin = physics.dizzyPhase * (isLeft ? 1.0f : -1.0f);
      for (int i = 0; i <= 42; ++i) {
        float t = (float)i / 42.0f;
        float theta = spin + t * 3.1415926f * 5.2f;
        float rad = 1.0f + t * 8.6f;
        pts[i] = PointF(std::cos(theta) * rad, std::sin(theta) * rad);
      }
      g.DrawLines(&sp, pts, 43);
      g.Restore(st);
      return;
    }

    auto colorLuma = [](const SkinColor& c) -> float {
      return 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
    };
    float bodyLuma = colorLuma(skin.palette.headBody.set ? skin.palette.headBody : skin.palette.body);
    float pointsLuma = skin.palette.points.set ? colorLuma(skin.palette.points) : 1.0f;
    bool isDarkEyeArea = bodyLuma < 0.28f || (skin.colorpoint() && pointsLuma < 0.38f);
    Color closedLidCol = isTabby(skin)
      ? scaleAlpha(tabby::dark(), eyeVisibleAlpha)
      : Color((BYTE)std::lround(std::clamp(eyeVisibleAlpha * 255.0f, 0.0f, 255.0f)),
          baseEyeCol.GetR(), baseEyeCol.GetG(), baseEyeCol.GetB());

    if (physics.isHappyClosedEyes()) {
      GraphicsPath hp;
      addQuadBezier(hp, {-11.5f, 1.0f}, {sign * 1.5f, 3.4f}, {11.5f, 1.0f});
      Pen p(closedLidCol, 2.6f);
      p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
      g.DrawPath(&p, &hp);
      g.Restore(st);
      return;
    }

    const auto& pose = physics.secret;
    if (secretrig::active(pose) && (pose.closure*pose.gain > .82f ||
        (!isLeft && pose.is("peek") && pose.pawR*pose.gain > .94f) ||
        (pose.is("wash") && physics.effectiveEyeClosure() > .89f))) {
      GraphicsPath lid;
      const float curve = pose.is("wash") || pose.smile ? -3.35f : 5.5f;
      addQuadBezier(lid,{-10,2},{0,curve},{10,2});
      drawRoundPathC(g,closedLidCol,2.15f,lid);
      g.Restore(st);
      return;
    }

    if (!isDarkEyeArea && physics.sleepiness > 0.62f && scruffStartle < 0.15f) {
      GraphicsPath sp;
      addQuadBezier(sp, {-10.5f, 0.4f}, {0.0f, 5.2f}, {10.5f, 0.4f});
      Pen p(closedLidCol, 2.5f);
      p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
      g.DrawPath(&p, &sp);
      g.Restore(st);
      return;
    }

    if (physics.isBlissfulSquint()) {
      if (effIrisAlpha > 0.002f) {
        GraphicsPath sp;
        addQuadBezier(sp, {-11.5f, -0.5f}, {0.0f, 0.6f}, {11.5f, -0.5f});
        addQuadBezier(sp, {11.5f, -0.5f}, {0.0f, 4.8f}, {-11.5f, -0.5f});
        sp.CloseFigure();
        fillPathC(g, isTabby(skin) ? scaleAlpha(tabby::dark(), effIrisAlpha) : eyeCol, sp);
      }
      if (!isDarkEyeArea && !isTabby(skin)) {
        GraphicsPath rimP;
        addQuadBezier(rimP, {-11.2f, -0.5f}, {0.0f, 0.6f}, {11.2f, -0.5f});
        Pen rp(closedLidCol, 1.6f);
        rp.SetStartCap(LineCapRound); rp.SetEndCap(LineCapRound);
        g.DrawPath(&rp, &rimP);
      }
      g.Restore(st);
      return;
    }

    float hunt = std::clamp(std::max(physics.huntIntensity.value, scruffWide * 0.94f), 0.0f, 1.0f);
    g.RotateTransform(sign * (0.06f * (1.0f - hunt * 0.6f)) * RadToDeg);

    bool siameseBlue = !customIris && eyeTheme == EyeColorTheme::SiameseBlue;
    bool isSiameseEye = buildOf(skin).sleekEyes && siameseBlue;
    float rx = isSiameseEye ? (11.4f + hunt * 1.3f) : (12.0f + hunt * 1.1f);
    float ry = isSiameseEye ? (9.8f + hunt * 2.0f) : (10.8f + hunt * 1.8f);

    float closure = std::clamp(std::max(physics.effectiveEyeClosure(), scruffStartle * 0.44f), 0.0f, 1.0f);
    if (closure >= 1.0f) {
      g.Restore(st);
      return;
    }

    constexpr float kEyeHalf = 20.0f;
    constexpr float kSS = 2.0f;
    constexpr int kEyeBmp = (int)(kEyeHalf * 2.0f * kSS); // 80x80
    Bitmap* eyeBmpPtr = cachedScratchBitmap(kEyeBmp, kEyeBmp);
    if (!eyeBmpPtr) return;
    Bitmap& eyeBmp = *eyeBmpPtr;
    {
      Graphics eg(&eyeBmp);
      eg.SetSmoothingMode(SmoothingModeHighQuality);
      eg.SetPixelOffsetMode(PixelOffsetModeHighQuality);
      eg.SetCompositingQuality(CompositingQualityHighQuality);
      eg.Clear(Color(0, 0, 0, 0));
      eg.ScaleTransform(kSS, kSS);
      eg.TranslateTransform(kEyeHalf, kEyeHalf);

      GraphicsPath eyeClip;
      eyeClip.AddEllipse(-rx, -ry, rx * 2.0f, ry * 2.0f);
      eg.SetClip(&eyeClip, CombineModeIntersect);
      RectF opening(-rx - 2.0f, -ry + 2.0f * ry * closure,
             2.0f * rx + 4.0f, 2.0f * ry * (1.0f - closure));
      if (closure > 0.0f) eg.SetClip(opening, CombineModeIntersect);

      float anger = std::clamp(physics.angerIntensity.value, 0.0f, 1.0f);
      if (anger > 0.08f) {
        float drop = anger * 8.2f;
        GraphicsPath angryCut;
        PointF cutPts[4] = {
          PointF(-rx - 2.0f, -ry + (isLeft ? 1.0f : drop)),
          PointF( rx + 2.0f, -ry + (isLeft ? drop : 1.0f)),
          PointF( rx + 2.0f,  ry + 2.0f),
          PointF(-rx - 2.0f,  ry + 2.0f)
        };
        angryCut.AddPolygon(cutPts, 4);
        eg.SetClip(&angryCut, CombineModeIntersect);
      }

      if (effIrisAlpha > 0.002f) {
        const BYTE irisByteA = (BYTE)std::lround(std::clamp(effIrisAlpha * 255.0f, 0.0f, 255.0f));
        fillRectC(eg, eyeCol, -rx - 1.0f, -ry - 1.0f, rx * 2.0f + 2.0f, ry * 2.0f + 2.0f);
        if (siameseBlue) {
          LinearGradientBrush irisGrad(PointF(0.0f, -ry - 1.0f), PointF(0.0f, ry + 1.0f),
                        Color(irisByteA, 143, 196, 230), Color(irisByteA, 219, 241, 252));
          irisGrad.SetWrapMode(WrapModeTileFlipXY);
          Color iCols[3] = { Color(irisByteA, 143, 196, 230), Color(irisByteA, 181, 222, 245), Color(irisByteA, 219, 241, 252) };
          REAL iPos[3] = { 0.0f, 0.55f, 1.0f };
          irisGrad.SetInterpolationColors(iCols, iPos, 3);
          eg.FillRectangle(&irisGrad, -rx - 1.0f, -ry - 1.0f, rx * 2.0f + 2.0f, ry * 2.0f + 2.0f);
        }

        if (!customIris && eyeTheme == EyeColorTheme::OliveGold) {
          LinearGradientBrush iris(PointF(0, -ry - 1), PointF(0, ry + 1),
                      scaleAlpha(blendColor(baseEyeCol, tabby::brown(), .39f), effIrisAlpha),
                      scaleAlpha(blendColor(baseEyeCol, Color(250, 237, 189), .31f), effIrisAlpha));
          eg.FillRectangle(&iris, -rx - 1.f, -ry - 1.f, 2 * rx + 2, 2 * ry + 2);
          drawEllipseC(eg, scaleAlpha(tabby::dark(), effIrisAlpha), 1.5f, -rx + .4f, -ry + .4f, 2 * rx - .8f, 2 * ry - .8f);
        }
      }

      Pt gaze = physics.eyeGaze.point();
      float px = gaze.x * (4.2f - hunt * 1.2f);
      float py = gaze.y * (3.6f - hunt * 1.0f);
      const SkinPartTexture* irisTex = overrideSkinIris ? nullptr : skin.partTexture(isLeft ? "leftIris" : "rightIris");
      bool hidePupilOpt = skin.partTextureOptions.hideDefaultPupil;
      if (irisTex && effIrisAlpha > 0.002f) {
        if (Bitmap* irisBmp = partTextureBitmap(*irisTex)) {
          GraphicsState ist = eg.Save();
          if (hidePupilOpt) {
            eg.TranslateTransform(px * 0.55f, py * 0.55f);
            float irisHuntScale = 1.0f + hunt * 0.12f;
            eg.ScaleTransform(irisHuntScale, irisHuntScale);
          }
          if (effIrisAlpha < 0.999f) {
            ImageAttributes ia;
            ColorMatrix cm = { {
              { 1, 0, 0, 0, 0 },
              { 0, 1, 0, 0, 0 },
              { 0, 0, 1, 0, 0 },
              { 0, 0, 0, effIrisAlpha, 0 },
              { 0, 0, 0, 0, 1 }
            } };
            ia.SetColorMatrix(&cm, ColorMatrixFlagsDefault, ColorAdjustTypeBitmap);
            eg.DrawImage(irisBmp, RectF(partwarp::IRIS_UV.x0, partwarp::IRIS_UV.y0,
                          partwarp::IRIS_UV.x1 - partwarp::IRIS_UV.x0,
                          partwarp::IRIS_UV.y1 - partwarp::IRIS_UV.y0),
                  0.0f, 0.0f, (REAL)irisBmp->GetWidth(), (REAL)irisBmp->GetHeight(), UnitPixel, &ia);
          } else {
            eg.DrawImage(irisBmp, RectF(partwarp::IRIS_UV.x0, partwarp::IRIS_UV.y0,
                          partwarp::IRIS_UV.x1 - partwarp::IRIS_UV.x0,
                          partwarp::IRIS_UV.y1 - partwarp::IRIS_UV.y0));
          }
          eg.Restore(ist);
        }
      }

      if (!(irisTex && hidePupilOpt) && effPupilAlpha > 0.002f) {
        float pScale = physics.pupilScale.value;
        float normalW = 5.0f * pScale;
        float normalH = 13.5f * std::min(1.12f, pScale);
        float huntDiam = 18.8f;
        float pupilW = normalW + (huntDiam - normalW) * hunt;
        float pupilH = normalH + (huntDiam - normalH) * hunt;

        if (!irisTex && !customIris && eyeTheme == EyeColorTheme::ReferenceHazel && effIrisAlpha > 0.002f) {
          const BYTE hazelA = (BYTE)std::lround(std::clamp(effIrisAlpha * 255.0f, 0.0f, 255.0f));
          for (int i = 0; i <= 24; ++i) {
            float t = i / 24.0f, mix = t*t*(3-2*t), rim = (1-t)*2.2f;
            SolidBrush ring(Color(hazelA, (BYTE)std::lround(218-77*mix),
              (BYTE)std::lround(178-33*mix), (BYTE)std::lround(87+41*mix)));
            eg.FillEllipse(&ring, px-pupilW*0.5f-rim, py-pupilH*0.5f-rim,
              pupilW+2*rim, pupilH+2*rim);
          }
        }
        Color basePupilCol = activePupil.set ? col(activePupil) : catBlack();
        Color pupilCol((BYTE)std::lround(std::clamp(effPupilAlpha * 255.0f, 0.0f, 255.0f)),
               basePupilCol.GetR(), basePupilCol.GetG(), basePupilCol.GetB());
        fillEllipseC(eg, pupilCol, px - pupilW * 0.5f, py - pupilH * 0.5f, pupilW, pupilH);

        if (hunt > 0.25f) {
          BYTE ga = (BYTE)std::lround(std::min(1.0f, (hunt - 0.25f) / 0.55f) * 235.0f * effPupilAlpha);
          float gr = 2.1f + hunt * 0.9f;
          SolidBrush gb(Color(ga, 255, 255, 255));
          eg.FillEllipse(&gb, px - pupilW * 0.22f - gr * 0.5f, py - pupilH * 0.22f - gr * 0.5f, gr * 2.0f, gr * 2.0f);
          if (scruffWide > 0.25f) {
            BYTE sAlpha = (BYTE)std::lround(std::min(1.0f, (scruffWide - 0.25f) / 0.45f) * 0.88f * 255.0f * effPupilAlpha);
            SolidBrush sb2(Color(sAlpha, 255, 255, 255));
            float sr = 1.45f;
            eg.FillEllipse(&sb2, px + pupilW * 0.16f - sr, py + pupilH * 0.18f - sr, sr * 2.0f, sr * 2.0f);
          }
        } else if (siameseBlue) {
          float gr = 1.65f;
          BYTE sa = (BYTE)std::lround(220.0f * effPupilAlpha);
          fillEllipseC(eg, Color(sa, 255, 255, 255), px - 2.9f - gr, py - 3.6f - gr, gr * 2.0f, gr * 2.0f);
        }
      }
    }
    g.DrawImage(&eyeBmp, RectF(-kEyeHalf, -kEyeHalf, kEyeHalf * 2.0f, kEyeHalf * 2.0f),
          0.0f, 0.0f, (REAL)kEyeBmp, (REAL)kEyeBmp, UnitPixel);
    g.Restore(st);
  }

  static void drawWhiskers3D(Gdiplus::Graphics& g, float yawRad, float pitchRad, const CatPhysics& physics, const SkinSpec& skin) {
    using namespace Gdiplus;
    float wiggle = std::sin(physics.time * 4.5f) * (std::max(physics.petHeadIntensity, physics.petBodyIntensity) * 1.2f);
    Pen pen(col(skin.palette.whiskers), 1.35f);
    pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound); pen.SetLineJoin(LineJoinRound);

    const float rows[3][3] = {
      { 10.5f, 36.5f, 8.8f + wiggle },
      { 14.2f, 37.8f, 14.2f + wiggle * 0.5f },
      { 18.0f, 35.5f, 19.6f - wiggle * 0.4f }
    };

    for (float sign : {-1.0f, 1.0f}) {
      for (int i = 0; i < 3; ++i) {
        Pt p0 = projectHead3D(sign * 24.0f, rows[i][0], 23.0f, yawRad, pitchRad);
        Pt p2 = projectHead3D(sign * rows[i][1], rows[i][2], 14.0f, yawRad, pitchRad);
        Pt ctrl = { (p0.x + p2.x) * 0.5f, (p0.y + p2.y) * 0.5f - 0.8f };
        GraphicsPath wp;
        addQuadBezier(wp, p0, ctrl, p2);
        g.DrawPath(&pen, &wp);
      }
    }
  }

  class MemoryStream : public IStream {
  public:
    explicit MemoryStream(const std::vector<uint8_t>& bytes) : data_(bytes) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
      static const GUID unknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
      static const GUID stream = {0x0000000c, 0x0000, 0x0000, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
      static const GUID sequential = {0x0c733a30, 0x2a1c, 0x11ce, {0xad, 0xe5, 0x00, 0xaa, 0x00, 0x44, 0x77, 0x3d}};
      if (!out) return E_POINTER;
      if (std::memcmp(&riid, &unknown, sizeof(GUID)) == 0 || std::memcmp(&riid, &stream, sizeof(GUID)) == 0 ||
        std::memcmp(&riid, &sequential, sizeof(GUID)) == 0) { *out = this; AddRef(); return S_OK; }
      *out = nullptr;
      return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --refs_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Read(void* pv, ULONG cb, ULONG* read) override {
      size_t n = std::min<size_t>(cb, data_.size() - std::min(pos_, data_.size()));
      if (n) std::memcpy(pv, data_.data() + pos_, n);
      pos_ += n;
      if (read) *read = (ULONG)n;
      return n == cb ? S_OK : S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE Write(const void*, ULONG, ULONG*) override { return STG_E_ACCESSDENIED; }
    HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER move, DWORD origin, ULARGE_INTEGER* newPos) override {
      long long base = origin == STREAM_SEEK_SET ? 0 : origin == STREAM_SEEK_CUR ? (long long)pos_ : (long long)data_.size();
      long long p = base + move.QuadPart;
      if (p < 0) return STG_E_INVALIDFUNCTION;
      pos_ = (size_t)p;
      if (newPos) newPos->QuadPart = (ULONGLONG)pos_;
      return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Commit(DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE Revert() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Stat(STATSTG* st, DWORD) override {
      if (!st) return E_POINTER;
      std::memset(st, 0, sizeof(STATSTG));
      st->type = STGTY_STREAM;
      st->cbSize.QuadPart = (ULONGLONG)data_.size();
      return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Clone(IStream**) override { return E_NOTIMPL; }
  private:
    virtual ~MemoryStream() = default;
    const std::vector<uint8_t>& data_;
    size_t pos_ = 0;
    ULONG refs_ = 1;
  };

  static Gdiplus::Bitmap* decorationBitmap(const SkinDecoration& d) {
    using namespace Gdiplus;
    if (!d.nativeImage) {
      Bitmap* copy = nullptr;
      MemoryStream* stream = new MemoryStream(d.png);
      {
        Bitmap decoded(stream);
        if (decoded.GetLastStatus() == Ok && decoded.GetWidth() > 0) {
          copy = new Bitmap((INT)decoded.GetWidth(), (INT)decoded.GetHeight(), PixelFormat32bppPARGB);
          Graphics cg(copy);
          cg.DrawImage(&decoded, 0, 0, (INT)decoded.GetWidth(), (INT)decoded.GetHeight());
        }
      }
      stream->Release();
      d.nativeImage = std::shared_ptr<void>(copy ? (void*)copy : (void*)new Bitmap(1, 1, PixelFormat32bppPARGB),
                         [](void* p) { delete (Bitmap*)p; });
      if (!copy) return nullptr;
    }
    Bitmap* bmp = (Bitmap*)d.nativeImage.get();
    return bmp->GetWidth() > 1 || d.pixelWidth == 1 ? bmp : nullptr;
  }

  static constexpr int anchorBit(SkinAnchorPoint a) {
    switch (a) {
      case SkinAnchorPoint::HeadTop: return 1;
      case SkinAnchorPoint::Face:    return 2;
      case SkinAnchorPoint::Neck:    return 4;
      case SkinAnchorPoint::TailTip: return 8;
      case SkinAnchorPoint::Desk:    return 16;
    }
    return 0;
  }

  static Gdiplus::Bitmap* partTextureBitmap(const SkinPartTexture& tex) {
    using namespace Gdiplus;
    if (!tex.nativeImage && !tex.png.empty()) {
      Bitmap* copy = nullptr;
      if (MemoryStream* stream = new MemoryStream(tex.png)) {
        Bitmap decoded(stream);
        if (decoded.GetLastStatus() == Ok && decoded.GetWidth() > 0 && decoded.GetHeight() > 0) {
          UINT w = decoded.GetWidth(), h = decoded.GetHeight();
          copy = new Bitmap((INT)w, (INT)h, PixelFormat32bppPARGB);
          if (copy->GetLastStatus() == Ok) {
            Graphics cg(copy);
            cg.Clear(Color(0, 0, 0, 0));
            cg.SetSmoothingMode(SmoothingModeHighQuality);
            cg.DrawImage(&decoded, 0, 0, (INT)w, (INT)h);
            BitmapData bd{};
            Rect lr(0, 0, (INT)w, (INT)h);
            if (copy->LockBits(&lr, ImageLockModeRead, PixelFormat32bppPARGB, &bd) == Ok) {
              tex.premulRGBA.resize((size_t)w * (size_t)h * 4);
              const uint8_t* base = (const uint8_t*)bd.Scan0;
              for (UINT y = 0; y < h; ++y) {
                const uint8_t* row = base + (ptrdiff_t)y * bd.Stride;
                uint8_t* dstRow = tex.premulRGBA.data() + ((size_t)y * (size_t)w) * 4;
                for (UINT x = 0; x < w; ++x) {
                  dstRow[x * 4 + 0] = row[x * 4 + 2];
                  dstRow[x * 4 + 1] = row[x * 4 + 1];
                  dstRow[x * 4 + 2] = row[x * 4 + 0];
                  dstRow[x * 4 + 3] = row[x * 4 + 3];
                }
              }
              copy->UnlockBits(&bd);
            }
            if (tex.cacheTag == 0) {
              static uint64_t nextTag = 1;
              tex.cacheTag = ++nextTag;
            }
          } else {
            delete copy;
            copy = nullptr;
          }
        }
        stream->Release();
      }
      tex.nativeImage = std::shared_ptr<void>(
        copy ? (void*)copy : (void*)new Bitmap(1, 1, PixelFormat32bppPARGB),
        [](void* p) { delete (Bitmap*)p; });
    }
    Bitmap* bmp = (Bitmap*)tex.nativeImage.get();
    return (bmp && (bmp->GetWidth() > 1 || tex.pixelWidth == 1) && (bmp->GetHeight() > 1 || tex.pixelHeight == 1)) ? bmp : nullptr;
  }

  static Gdiplus::Bitmap* warpedHeadDomeBitmap(const SkinPartTexture& tex, bool dome, float yawRad, float pitchRad) {
    using namespace Gdiplus;
    if (!partTextureBitmap(tex) || tex.premulRGBA.empty() || tex.pixelWidth <= 0 || tex.pixelHeight <= 0) return nullptr;
    int qYaw = (int)std::lround((double)yawRad * 54.0);
    int qPitch = (int)std::lround((double)pitchRad * 54.0);
    std::string key = std::to_string(tex.cacheTag) + (dome ? "|1|" : "|0|") +
             std::to_string(qYaw) + "|" + std::to_string(qPitch);
    auto& pool = cachePool();
    auto it = pool.partHeadDomeCache.find(key);
    if (it != pool.partHeadDomeCache.end()) return it->second.get();

    while (pool.partHeadDomeOrder.size() >= 48) {
      pool.partHeadDomeCache.erase(pool.partHeadDomeOrder.front());
      pool.partHeadDomeOrder.erase(pool.partHeadDomeOrder.begin());
    }

    auto bmp = std::make_unique<Bitmap>(partwarp::HEAD_WARP_W, partwarp::HEAD_WARP_H, PixelFormat32bppPARGB);
    if (bmp->GetLastStatus() != Ok) return nullptr;
    BitmapData bd{};
    Rect lr(0, 0, partwarp::HEAD_WARP_W, partwarp::HEAD_WARP_H);
    if (bmp->LockBits(&lr, ImageLockModeWrite, PixelFormat32bppPARGB, &bd) != Ok) return nullptr;
    partwarp::warpHeadDomePixels(
      tex.premulRGBA.data(), tex.pixelWidth, tex.pixelHeight,
      dome, yawRad, pitchRad,
      (uint8_t*)bd.Scan0, (int)bd.Stride, true
    );
    bmp->UnlockBits(&bd);
    Bitmap* ptr = bmp.get();
    pool.partHeadDomeCache.emplace(key, std::move(bmp));
    pool.partHeadDomeOrder.push_back(std::move(key));
    return ptr;
  }

  static void drawStripMeshPartTexture(Gdiplus::Graphics& g, const SkinPartTexture& tex,
                    const std::vector<partwarp::StripSample>& samples, partwarp::UVBox uvBox, bool vertical = false, bool featherRoot = false) {
    using namespace Gdiplus;
    if (!partTextureBitmap(tex) || tex.premulRGBA.empty() || samples.size() < 2) return;
    std::vector<uint8_t> dst;
    auto res = partwarp::rasterizeStripMeshPixels(
      tex.premulRGBA.data(), tex.pixelWidth, tex.pixelHeight,
      samples.data(), (int)samples.size(), uvBox, 2.0f, dst, true, vertical, featherRoot
    );
    if (!res.valid || dst.empty()) return;
    Bitmap bmp(res.bmpW, res.bmpH, res.bmpW * 4, PixelFormat32bppPARGB, dst.data());
    if (bmp.GetLastStatus() != Ok) return;
    g.DrawImage(&bmp, RectF(res.minX, res.minY, res.width, res.height),
          0.0f, 0.0f, (REAL)res.bmpW, (REAL)res.bmpH, UnitPixel);
  }

  static void drawLimbPartTexture(Gdiplus::Graphics& g, const SkinPartTexture& tex,
                  Pt start, Pt ctrl, Pt end, float startW, float endW, float sideSign, bool articulated = false) {
    auto quadPt = [&](float t) -> Pt {
      float u = 1.0f - t;
      return { u * u * start.x + 2.0f * u * t * ctrl.x + t * t * end.x,
          u * u * start.y + 2.0f * u * t * ctrl.y + t * t * end.y };
    };
    auto quadTan = [&](float t) -> Pt {
      float u = 1.0f - t;
      return { 2.0f * u * (ctrl.x - start.x) + 2.0f * t * (end.x - ctrl.x),
          2.0f * u * (ctrl.y - start.y) + 2.0f * t * (end.y - ctrl.y) };
    };
    Pt t0 = quadTan(0.0f), t1 = quadTan(1.0f);
    float l0 = std::max(0.001f, std::hypot(t0.x, t0.y));
    float l1 = std::max(0.001f, std::hypot(t1.x, t1.y));
    float u0x = t0.x / l0, u0y = t0.y / l0, u1x = t1.x / l1, u1y = t1.y / l1;
    float spanEst = std::max(articulated ? 78.f : 10.f, std::hypot(end.x - start.x, end.y - start.y));
    constexpr int kSteps = 18;
    std::vector<partwarp::StripSample> samples;
    samples.reserve(kSteps + 1);
    for (int i = 0; i <= kSteps; ++i) {
      float xCoord = partwarp::LIMB_UV.x0 + ((float)i / (float)kSteps) * (partwarp::LIMB_UV.x1 - partwarp::LIMB_UV.x0);
      float tRaw = xCoord / 100.0f;
      float tC = std::clamp(tRaw, 0.0f, 1.0f);
      Pt p = quadPt(tC);
      Pt tan = quadTan(tC);
      float len = std::max(0.001f, std::hypot(tan.x, tan.y));
      float px = p.x, py = p.y;
      if (tRaw < 0.0f) { px += u0x * tRaw * spanEst; py += u0y * tRaw * spanEst; }
      else if (tRaw > 1.0f) { px += u1x * (tRaw - 1.0f) * spanEst; py += u1y * (tRaw - 1.0f) * spanEst; }
      float nx = -tan.y / len, ny = tan.x / len;
      float hw = (startW + (endW - startW) * tC) * 0.5f;
      float halfSpan = 1.4f * hw * sideSign;
      samples.push_back({ { px + nx * halfSpan, py + ny * halfSpan },
                { px - nx * halfSpan, py - ny * halfSpan }, xCoord });
    }
    drawStripMeshPartTexture(g, tex, samples, partwarp::LIMB_UV);
  }

  static void drawIdleArmPartTexture(Gdiplus::Graphics& g, const SkinPartTexture& tex,
                   Pt top, Pt bottom, float sign, bool blendCoat) {
    float dx = bottom.x - top.x, dy = bottom.y - top.y;
    float len = std::max(1.0f, std::hypot(dx, dy));
    float ux = dx / len, uy = dy / len;
    constexpr int kSteps = 10;
    std::vector<partwarp::StripSample> samples;
    samples.reserve(kSteps + 1);
    for (int i = 0; i <= kSteps; ++i) {
      float xCoord = partwarp::LIMB_UV.x0 + ((float)i / (float)kSteps) * (partwarp::LIMB_UV.x1 - partwarp::LIMB_UV.x0);
      float tRaw = xCoord / 100.0f;
      float px = top.x + ux * (tRaw * len);
      float py = top.y + uy * (tRaw * len);
      float tC = std::clamp(tRaw, 0.0f, 1.0f);
      float hw = 8.0f - 1.2f * tC;
      float halfSpan = 1.4f * hw * sign;
      samples.push_back({ { px + halfSpan, py }, { px - halfSpan, py }, xCoord });
    }
    drawStripMeshPartTexture(g, tex, samples, partwarp::LIMB_UV, false, blendCoat);
  }

  static void drawTailPartTexture(Gdiplus::Graphics& g, const SkinPartTexture& tex,
                  const TailCurve& c, float tStart, float tEnd, float tailThickness) {
    auto evalCurve = [&](float t, float& px, float& py, float& dx, float& dy, float& len) {
      float u = 1.0f - t;
      px = u*u*u*c.root.X + 3*u*u*t*c.c1.X + 3*u*t*t*c.c2.X + t*t*t*c.tip.X;
      py = u*u*u*c.root.Y + 3*u*u*t*c.c1.Y + 3*u*t*t*c.c2.Y + t*t*t*c.tip.Y;
      dx = 3*u*u*(c.c1.X - c.root.X) + 6*u*t*(c.c2.X - c.c1.X) + 3*t*t*(c.tip.X - c.c2.X);
      dy = 3*u*u*(c.c1.Y - c.root.Y) + 6*u*t*(c.c2.Y - c.c1.Y) + 3*t*t*(c.tip.Y - c.c2.Y);
      len = std::max(0.001f, std::hypot(dx, dy));
    };
    float x0, y0, dx0, dy0, l0, x1, y1, dx1, dy1, l1;
    evalCurve(0.0f, x0, y0, dx0, dy0, l0);
    evalCurve(1.0f, x1, y1, dx1, dy1, l1);
    float rootLen = std::max(20.0f, std::hypot(c.tip.X - c.root.X, c.tip.Y - c.root.Y));
    float xStart = (tStart <= 0.001f) ? partwarp::TAIL_UV.x0 : std::max(partwarp::TAIL_UV.x0, tStart * 100.0f - 4.0f);
    float xEnd   = (tEnd   >= 0.999f) ? partwarp::TAIL_UV.x1 : std::min(partwarp::TAIL_UV.x1, tEnd   * 100.0f + 4.0f);
    constexpr int kSteps = 20;
    float halfSpan = 10.0f * tailThickness;
    std::vector<partwarp::StripSample> samples;
    samples.reserve(kSteps + 1);
    for (int i = 0; i <= kSteps; ++i) {
      float xCoord = xStart + ((float)i / (float)kSteps) * (xEnd - xStart);
      float tRaw = xCoord / 100.0f;
      float px, py, dx, dy, len;
      if (tRaw < 0.0f) {
        px = x0 + (dx0 / l0) * tRaw * rootLen;
        py = y0 + (dy0 / l0) * tRaw * rootLen;
        dx = dx0; dy = dy0; len = l0;
      } else if (tRaw > 1.0f) {
        px = x1 + (dx1 / l1) * (tRaw - 1.0f) * rootLen;
        py = y1 + (dy1 / l1) * (tRaw - 1.0f) * rootLen;
        dx = dx1; dy = dy1; len = l1;
      } else {
        evalCurve(tRaw, px, py, dx, dy, len);
      }
      float nx = -dy / len, ny = dx / len;
      samples.push_back({ { px + nx * halfSpan, py + ny * halfSpan },
                { px - nx * halfSpan, py - ny * halfSpan }, xCoord });
    }
    drawStripMeshPartTexture(g, tex, samples, partwarp::TAIL_UV);
  }

  static bool resolveNeckPendant(const SkinDecoration& d, Gdiplus::Bitmap* img,
                 SkinPendantMode& modeOut, float& splitOut, float& slideOut) {
    if (d.anchor != SkinAnchorPoint::Neck || !img) return false;
    if (d.pendantMode != SkinPendantMode::None) {
      modeOut = d.pendantMode;
      splitOut = d.pendantSplitY;
      slideOut = d.pendantSlide;
      return true;
    }
    if (d.legacyPendantResolved >= 0) {
      if (d.legacyPendantResolved == 0) return false;
      modeOut = static_cast<SkinPendantMode>(d.legacyPendantResolved);
      splitOut = d.legacyPendantSplitY;
      slideOut = d.legacyPendantSlide;
      return true;
    }

    d.legacyPendantResolved = 0;
    const UINT bw = img->GetWidth();
    const UINT bh = img->GetHeight();
    auto alphaRatio = [&](int x0, int y0, int x1, int y1, int step) -> float {
      int total = 0, opaque = 0;
      for (int y = y0; y <= y1; y += step) {
        for (int x = x0; x <= x1; x += step) {
          if (x < 0 || y < 0 || x >= (int)bw || y >= (int)bh) continue;
          Gdiplus::Color px;
          if (img->GetPixel(x, y, &px) == Gdiplus::Ok) {
            ++total;
            if (px.GetAlpha() > 24) ++opaque;
          }
        }
      }
      return total > 0 ? (float)opaque / (float)total : 0.0f;
    };

    if (bw == 500 && bh == 216) {
      const float topLeftCorner = alphaRatio(0, 0, 10, 10, 2);
      const float topRightCorner = alphaRatio(489, 0, 499, 10, 2);
      const float botLeftQuad = alphaRatio(0, 118, 115, 215, 6);
      const float botRightQuad = alphaRatio(385, 118, 499, 215, 6);
      const float leftWing = alphaRatio(125, 20, 225, 82, 5);
      const float rightWing = alphaRatio(275, 20, 375, 82, 5);
      const float lowerCenter = alphaRatio(155, 100, 345, 192, 6);
      if (topLeftCorner < 0.01f && topRightCorner < 0.01f &&
        botLeftQuad < 0.01f && botRightQuad < 0.01f &&
        leftWing > 0.08f && rightWing > 0.08f && lowerCenter > 0.18f) {
        d.legacyPendantResolved = static_cast<int8_t>(SkinPendantMode::CollarSplit);
        d.legacyPendantSplitY = 84.0f / 216.0f;
        d.legacyPendantSlide = 6.4f;
      }
    } else if (bw == 260 && bh == 148) {
      const float topLeftCorner = alphaRatio(0, 0, 16, 16, 2);
      const float topRightCorner = alphaRatio(243, 0, 259, 16, 2);
      const float leftShoulder = alphaRatio(18, 4, 42, 18, 3);
      const float rightShoulder = alphaRatio(218, 4, 242, 18, 3);
      const float bodyCenter = alphaRatio(60, 56, 200, 118, 6);
      int ringTopY = -1;
      for (int y = 6; y <= 36; ++y) {
        Gdiplus::Color px;
        if (img->GetPixel(130, y, &px) == Gdiplus::Ok && px.GetAlpha() > 120) {
          ringTopY = y;
          break;
        }
      }
      bool narrowTopRing = false;
      if (ringTopY >= 6 && ringTopY <= 34) {
        Gdiplus::Color fl, fr;
        const int probeY = std::min(44, ringTopY + 4);
        const bool flOk = img->GetPixel(95, probeY, &fl) == Gdiplus::Ok && fl.GetAlpha() <= 24;
        const bool frOk = img->GetPixel(165, probeY, &fr) == Gdiplus::Ok && fr.GetAlpha() <= 24;
        narrowTopRing = flOk && frOk;
      }
      if (topLeftCorner < 0.01f && topRightCorner < 0.01f &&
        leftShoulder < 0.02f && rightShoulder < 0.02f &&
        bodyCenter > 0.40f && narrowTopRing) {
        d.legacyPendantResolved = static_cast<int8_t>(SkinPendantMode::TopRing);
        d.legacyPendantSplitY = std::clamp((ringTopY + 14.0f) / 148.0f, 0.10f, 0.30f);
        d.legacyPendantSlide = 5.6f;
      }
    } else if (bw == 58 && bh == 102) {
      const float topLeft = alphaRatio(0, 0, 10, 10, 2);
      const float topRight = alphaRatio(47, 0, 57, 10, 2);
      const float botLeft = alphaRatio(0, 86, 12, 101, 2);
      const float botRight = alphaRatio(45, 86, 57, 101, 2);
      const float centerSpine = alphaRatio(23, 12, 35, 88, 4);
      if (topLeft < 0.01f && topRight < 0.01f &&
        botLeft < 0.01f && botRight < 0.01f && centerSpine > 0.65f) {
        d.legacyPendantResolved = static_cast<int8_t>(SkinPendantMode::TopRing);
        d.legacyPendantSplitY = 0.16f;
        d.legacyPendantSlide = 5.6f;
      }
    }

    if (d.legacyPendantResolved == 0) return false;
    modeOut = static_cast<SkinPendantMode>(d.legacyPendantResolved);
    splitOut = d.legacyPendantSplitY;
    slideOut = d.legacyPendantSlide;
    return true;
  }

  // Build only the small opaque date panel. Keep the portable PNG intact for older viewers.
  static Gdiplus::Bitmap* countdownTile(DeskCountdown kind, std::time_t now) {
    using namespace Gdiplus;
    using namespace sangou::greetings;
    const bool bonus = kind == DeskCountdown::Bonus;
    struct Slot { std::time_t day = -1; std::unique_ptr<Bitmap> image; };
    static thread_local Slot slots[2];
    Slot& slot = slots[bonus ? 1 : 0];
    const std::time_t china = now + 8 * 3600, day = china / 86400;
    if (slot.day == day) return slot.image.get();
    std::tm t{};
    if (gmtime_s(&t, &china) != 0) return nullptr;
    const CivilDay today{t.tm_year + 1900, t.tm_mon + 1, t.tm_mday};
    const int n = bonus ? daysUntilBonus(today) : daysUntilPayday(today);
    slot.image = std::make_unique<Bitmap>(272, 120, PixelFormat32bppPARGB);
    slot.day = day;
    Graphics tile(slot.image.get());
    tile.Clear(Color(255, 255, 255, 255));
    tile.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    FontFamily ui(L"Microsoft YaHei UI"), yahei(L"Microsoft YaHei");
    const FontFamily* family = ui.IsAvailable() ? &ui : yahei.IsAvailable() ? &yahei : nullptr;
    const auto text = n == 0 ? std::wstring(L"今天") : std::to_wstring(n) + L"天";
    const float size = n >= 100 ? 82.f : 90.f;
    Font font(family ? family : FontFamily::GenericSansSerif(), size, FontStyleBold, UnitPixel);
    StringFormat fmt(StringFormat::GenericTypographic());
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    fmt.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
    SolidBrush ink(bonus ? Color(255, 176, 59, 20) : Color(255, 20, 64, 135));
    // Some offline Windows images lack CJK fonts. Keep both labels readable there too.
    auto chinese = [&](bool jin, float x) {
      GraphicsState state = tile.Save();
      tile.TranslateTransform(x, 60);
      tile.SetSmoothingMode(SmoothingModeAntiAlias);
      Pen pen(&ink, 9.f);
      pen.SetLineJoin(LineJoinRound);
      if (jin) {
        tile.DrawBezier(&pen,-37,-4,-21,-12,-10,-23,0,-36);
        tile.DrawBezier(&pen,-3,-36,8,-21,22,-11,37,-5);
        tile.DrawLine(&pen,-7,-12,5,0);
        tile.DrawLine(&pen,-27,6,25,6);
        tile.DrawLine(&pen,23,6,0,36);
      } else {
        tile.DrawLine(&pen,-30,-28,30,-28);
        tile.DrawLine(&pen,-36,-4,36,-4);
        tile.DrawBezier(&pen,0,-28,0,0,-1,18,-34,33);
        tile.DrawBezier(&pen,1,-4,6,14,17,25,35,33);
      }
      tile.Restore(state);
    };
    Status result = Ok;
    if (family) {
      result = tile.DrawString(text.c_str(), -1, &font, RectF(-120, -60, 512, 240), &fmt, &ink);
    } else if (n == 0) {
      chinese(true, 89); chinese(false, 183);
    } else {
      const auto digits = std::to_wstring(n);
      const float width = (float)digits.size() * size * 0.59f;
      result = tile.DrawString(digits.c_str(), -1, &font, RectF(-66, -60, 320, 240), &fmt, &ink);
      chinese(false, 139 + width / 2);
    }
    if (result != Ok) {
      slot.day = -1;
      return nullptr;
    }
    return slot.image.get();
  }

  static void drawDecorations(Gdiplus::Graphics& g, float seatX, float seatY, Pt head, const CatPhysics& physics, const SkinSpec& skin,
                const Pt* neckOverride = nullptr, const Pt* tailTipOverride = nullptr, int anchorMask = 0xF, bool flipped = false, bool chinUnderlay = false) {
    using namespace Gdiplus;
    float yawRad = physics.headYaw.value * kurorig::YawPerUnit, pitchRad = physics.headPitch.value * kurorig::PitchPerUnit;
    const bool isHiddenBaseBody = skin.palette.body.set && skin.palette.body.a < 0.05;
    for (const SkinDecoration& d : skin.decorations) {
      if (chinUnderlay && !d.photoHead) continue;
      if ((anchorMask & anchorBit(d.anchor)) == 0) continue;
      Bitmap* img = decorationBitmap(d);
      if (!img) continue;
      PointF at;
      float rot = 0, kx = 1, ky = 1;
      switch (d.anchor) {
        case SkinAnchorPoint::HeadTop:
        case SkinAnchorPoint::Face: {
          float baseY = d.anchor == SkinAnchorPoint::HeadTop ? -30.0f : 4.0f;
          at = headPoint({d.offsetX, baseY + d.offsetY}, false, skin, head, physics);
          rot = physics.headTilt.value;
          kx = std::max(0.55f, std::cos(yawRad)) * skin.shape.headScale;
          ky = std::max(0.70f, std::cos(pitchRad)) * skin.shape.headScale;
          if (d.photoHead) {
            at = headPoint({d.offsetX, baseY + d.offsetY}, true, skin, head, physics);
            // Use the same moving jaw that clips the torso. Preserve the
            // photograph's authored offset, with a little horizontal parallax.
            const auto jaw = headPoint({0, 34}, false, skin, head, physics);
            const auto pivot = headPoint({0, 34}, true, skin, head, physics);
            at.X += (jaw.X - pivot.X) * .4f;
            at.Y += jaw.Y - pivot.Y;
            kx = ky = skin.shape.headScale;
          }
          break;
        }
        case SkinAnchorPoint::Neck:
          if (neckOverride) {
            at = PointF(neckOverride->x + d.offsetX, neckOverride->y + d.offsetY);
            rot = 0.0f;
          } else if (isHiddenBaseBody) {
            PointF baseNeck = bodyPoint({0.0f, -64.0f}, skin, seatX, seatY, physics);
            float minChinNeckY = head.y + 36.0f * skin.shape.headScale;
            float chinDrop = std::max(0.0f, minChinNeckY - baseNeck.Y);
            PointF rawPt = bodyPoint({d.offsetX, -64.0f + d.offsetY}, skin, seatX, seatY, physics);
            at = PointF(rawPt.X, rawPt.Y + chinDrop);
            rot = physics.bodyTilt.value;
          } else {
            PointF baseNeck = bodyPoint({0.0f, -64.0f}, skin, seatX, seatY, physics);
            const float hs = skin.shape.headScale;
            const float cH = std::cos(physics.headTilt.value), sH = std::sin(physics.headTilt.value);
            const float neckShift = physics.headYaw.value * 3.0f * 0.4f;
            const float throatX = head.x + (neckShift * cH - 36.0f * sH) * hs;
            const float throatY = head.y + (neckShift * sH + 36.0f * cH) * hs;
            const float anchorX = throatX * 0.70f + baseNeck.X * 0.30f;
            const float anchorY = std::max(throatY, baseNeck.Y);
            const float neckRot = physics.bodyTilt.value * 0.72f + physics.headTilt.value * 0.28f;
            const float cN = std::cos(neckRot), sN = std::sin(neckRot);
            const float ox = d.offsetX * skin.shape.bodyWidth;
            const float oy = d.offsetY * physics.bodySquash.value;
            at = PointF(anchorX + ox * cN - oy * sN, anchorY + ox * sN + oy * cN);
            rot = neckRot;
            kx = 1.0f - (1.0f - std::cos(yawRad)) * 0.05f;
          }
          break;
        case SkinAnchorPoint::TailTip: {
          if (tailTipOverride) {
            at = PointF(tailTipOverride->x + d.offsetX, tailTipOverride->y + d.offsetY);
          } else {
            TailCurve c = tailCurve(seatX, seatY, physics, skin);
            at = PointF(c.tip.X + d.offsetX, c.tip.Y + d.offsetY);
          }
          break;
        }
        case SkinAnchorPoint::Desk:
          at = PointF(CatPhysics::SeatAnchor.x + d.offsetX,
                CatPhysics::SeatAnchor.y + d.offsetY);
          break;
      }
      float scale = 0.5f * d.scale; // stickers are authored at 2x: 1 image px = 0.5 canvas units
      float w = (float)img->GetWidth(), h = (float)img->GetHeight();
      const float sx = scale * kx;
      const float sy = scale * ky;
      const bool unflipSprite = flipped && (d.anchor == SkinAnchorPoint::Desk || (d.anchor == SkinAnchorPoint::Neck && !isHiddenBaseBody));
      const float flipDir = unflipSprite ? -1.0f : 1.0f;
      GraphicsState st = g.Save();
      if (chinUnderlay) {
        const float hs = skin.shape.headScale;
        GraphicsPath chin;
        const auto jaw = headPoint({0, 34}, false, skin, head, physics);
        chin.AddEllipse(jaw.X - 27*hs, jaw.Y - 14*hs, 54*hs, 28*hs);
        g.SetClip(&chin, CombineModeIntersect);
      }
      g.TranslateTransform(at.X, at.Y);
      if (unflipSprite) {
        g.RotateTransform(rot * RadToDeg);
        g.ScaleTransform(-1.0f, 1.0f);
        g.RotateTransform(d.rotation);
        g.ScaleTransform(sx, sy);
      } else {
        g.RotateTransform(rot * RadToDeg + d.rotation);
        g.ScaleTransform(sx, sy);
      }
      g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
      g.SetPixelOffsetMode(PixelOffsetModeHalf);

      if (d.photoHead) {
        static PhotoHeadSurface active;
        float widthFactor;
        Bitmap* pose = active.view(d, img, physics.headYaw.value, physics.headPitch.value, widthFactor);
        const float dw = w * widthFactor;
        const float reach = (5 + 4 * std::abs(physics.headYaw.value) + 3 * std::abs(physics.headPitch.value)
                             + 8 * std::abs(physics.bodyTilt.value)) * skin.shape.headScale;
        float dy = chinUnderlay ? std::min(.16f * h, reach / sy) : 0.f;
        g.DrawImage(pose, RectF(-dw/2, -h/2 + dy, dw, h), 0.f, 0.f, float(pose->GetWidth()), float(pose->GetHeight()), UnitPixel);
        g.Restore(st);
        continue;
      }

      SkinPendantMode pendantMode = SkinPendantMode::None;
      float splitRatio = 0.0f, slideUnits = 0.0f;
      if (!isHiddenBaseBody && resolveNeckPendant(d, img, pendantMode, splitRatio, slideUnits)) {
        ImageAttributes attrs;
        attrs.SetWrapMode(WrapModeTileFlipXY);
        const float pendulum = physics.neckPendulumAngle;
        if (pendantMode == SkinPendantMode::CollarSplit) {
          const float splitPx = std::round(h * splitRatio);
          const float halfW = w * 0.5f;
          const float slidePxX = flipDir * std::clamp((std::sin(yawRad) * slideUnits) / std::max(0.08f, sx),
                                -halfW * 0.28f, halfW * 0.28f);
          const float leftScaleX = (halfW + slidePxX) / halfW;
          const float rightScaleX = (halfW - slidePxX) / halfW;

          {
            GraphicsState ls = g.Save();
            g.TranslateTransform(slidePxX, -h * 0.5f);
            g.ScaleTransform(leftScaleX, 1.0f);
            g.DrawImage(img, RectF(-halfW, 0.0f, halfW, splitPx),
                  0.0f, 0.0f, halfW, splitPx, UnitPixel, &attrs);
            g.Restore(ls);
          }
          {
            GraphicsState rs = g.Save();
            g.TranslateTransform(slidePxX, -h * 0.5f);
            g.ScaleTransform(rightScaleX, 1.0f);
            g.DrawImage(img, RectF(0.0f, 0.0f, halfW, splitPx),
                  halfW, 0.0f, halfW, splitPx, UnitPixel, &attrs);
            g.Restore(rs);
          }
          {
            const float gravityComp = -rot * 0.85f;
            const float yawDrape = -std::sin(yawRad) * 0.055f;
            const float swingRot = flipDir * std::clamp(gravityComp + yawDrape + pendulum, -0.48f, 0.48f);
            const float pendantKx = std::max(0.84f, std::cos(yawRad * 0.76f));
            GraphicsState ps = g.Save();
            g.TranslateTransform(slidePxX, -h * 0.5f + splitPx);
            g.RotateTransform(swingRot * RadToDeg);
            g.ScaleTransform(pendantKx, 1.0f);
            g.DrawImage(img, RectF(-halfW, 0.0f, w, h - splitPx),
                  0.0f, splitPx, w, h - splitPx, UnitPixel, &attrs);
            g.Restore(ps);
          }
        } else {
          const float hingePx = h * splitRatio;
          const float slidePxX = flipDir * ((std::sin(yawRad) * slideUnits) / std::max(0.08f, sx));
          const float gravityComp = -rot * 0.84f;
          const float yawDrape = -std::sin(yawRad) * 0.06f;
          const float swingRot = flipDir * std::clamp(gravityComp + yawDrape + pendulum, -0.48f, 0.48f);
          const float pendantKx = std::max(0.83f, std::cos(yawRad * 0.78f));
          GraphicsState ps = g.Save();
          g.TranslateTransform(slidePxX, -h * 0.5f + hingePx);
          g.RotateTransform(swingRot * RadToDeg);
          g.ScaleTransform(pendantKx, 1.0f);
          g.DrawImage(img, RectF(-w * 0.5f, -hingePx, w, h),
                0.0f, 0.0f, w, h, UnitPixel, &attrs);
          g.Restore(ps);
        }
      } else {
        g.DrawImage(img, RectF(-w * 0.5f, -h * 0.5f, w, h));
        if (d.countdown != DeskCountdown::Off) {
          auto* tile=(d.countdown==DeskCountdown::Offwork || d.countdown==DeskCountdown::Holiday)
            ? catdesk::calendarTile(d,std::time(nullptr)) : countdownTile(d.countdown,std::time(nullptr));
          if(tile) {
            const float height=tile->GetHeight()*.5f;
            g.DrawImage(tile,RectF(-68.f,50.f-height,136.f,height));
          }
        }
      }
      g.Restore(st);
    }
  }

  inline static sangou::greetings::DailyDeskOrnament previewDeskOrnamentOverride = sangou::greetings::DailyDeskOrnament::None;

  static void drawDeskDecorations(Gdiplus::Graphics& g, const CatPhysics& physics, const SkinSpec& skin, bool flipped = false) {
    const Pt desk = CatPhysics::SeatAnchor;
    drawDecorations(g, desk.x, desk.y, desk, physics, skin, nullptr, nullptr, anchorBit(SkinAnchorPoint::Desk), flipped);

    const auto ornament = (previewDeskOrnamentOverride != sangou::greetings::DailyDeskOrnament::None)
      ? previewDeskOrnamentOverride
      : sangou::greetings::currentDailyDeskOrnament();
    if (ornament != sangou::greetings::DailyDeskOrnament::None) {
      drawDailyDeskOrnament(g, ornament, physics.time, flipped);
    }
  }

  CAT_NOINLINE static void ornamentGlow(Gdiplus::Graphics& g, float gx, float gy, float rad, Gdiplus::Color inner) {
    Gdiplus::GraphicsPath gp;
    gp.AddEllipse(gx - rad, gy - rad, rad * 2.0f, rad * 2.0f);
    Gdiplus::PathGradientBrush pgb(&gp);
    pgb.SetCenterColor(inner);
    Gdiplus::Color sur(0, inner.GetR(), inner.GetG(), inner.GetB());
    int cnt = 1;
    pgb.SetSurroundColors(&sur, &cnt);
    g.FillPath(&pgb, &gp);
  }
  CAT_NOINLINE static void ornamentGlyph(Gdiplus::Graphics& g, const wchar_t* txt, float x, float y, float sz, Gdiplus::Color c) {
    Gdiplus::Font font(L"Microsoft YaHei UI", sz, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush br(c);
    g.DrawString(txt, -1, &font, Gdiplus::PointF(x, y), &sf, &br);
  }
  CAT_NOINLINE static void ornamentSparkle(Gdiplus::Graphics& g, float sx, float sy, float r, float alpha) {
    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(sx, sy);
    Gdiplus::GraphicsPath p;
    addQuadBezier(p, {0.0f, -r}, {r * 0.16f, -r * 0.16f}, {r, 0.0f});
    addQuadBezier(p, {r, 0.0f}, {r * 0.16f, r * 0.16f}, {0.0f, r});
    addQuadBezier(p, {0.0f, r}, {-r * 0.16f, r * 0.16f}, {-r, 0.0f});
    addQuadBezier(p, {-r, 0.0f}, {-r * 0.16f, -r * 0.16f}, {0.0f, -r});
    p.CloseFigure();
    fillPathC(g, Gdiplus::Color(static_cast<BYTE>(std::clamp((int)std::lround(alpha * 255.0f), 0, 255)), 255, 250, 210), p);
    g.Restore(st);
  }
  CAT_NOINLINE static void ornamentRoundedRect(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float rad) {
    const float d = std::min(rad * 2.0f, std::min(w, h));
    p.AddArc(x, y, d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    p.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
  }
  CAT_NOINLINE static void ornamentYuanbao(Gdiplus::Graphics& g, float ox, float oy, float sc) {
    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(ox, oy);
    g.ScaleTransform(sc, sc);
    fillEllipseC(g, Gdiplus::Color(255, 253, 224, 71), -10.5f, -12.5f, 21.0f, 15.0f);
    drawEllipseC(g, Gdiplus::Color(255, 161, 98, 7), 1.5f, -10.5f, -12.5f, 21.0f, 15.0f);
    Gdiplus::GraphicsPath boat;
    addQuadBezier(boat, {-20.0f, -5.5f}, {-9.0f, 1.5f}, {0.0f, 0.5f});
    addQuadBezier(boat, {0.0f, 0.5f}, {9.0f, 1.5f}, {20.0f, -5.5f});
    addQuadBezier(boat, {20.0f, -5.5f}, {19.5f, 5.5f}, {13.5f, 9.5f});
    addQuadBezier(boat, {13.5f, 9.5f}, {0.0f, 12.5f}, {-13.5f, 9.5f});
    addQuadBezier(boat, {-13.5f, 9.5f}, {-19.5f, 5.5f}, {-20.0f, -5.5f});
    boat.CloseFigure();
    fillPathC(g, Gdiplus::Color(255, 245, 158, 11), boat);
    drawRoundPathC(g, Gdiplus::Color(255, 146, 64, 14), 1.6f, boat);
    fillEllipseC(g, Gdiplus::Color(216, 254, 249, 195), -5.5f, -10.0f, 7.0f, 3.2f);
    g.Restore(st);
  }

  static void drawDailyDeskOrnament(Gdiplus::Graphics& g, sangou::greetings::DailyDeskOrnament ornament,
                   float time, bool flipped) {
    using namespace Gdiplus;
    using Ornament = sangou::greetings::DailyDeskOrnament;
    const float cx = 296.0f;
    const float cy = 216.0f;
    const float pulse = 0.5f + 0.5f * std::sin(time * 2.4f);

    auto rgba = [](int r, int gr, int b, int a = 255) -> Color {
      return Color(static_cast<BYTE>(std::clamp(a, 0, 255)),
            static_cast<BYTE>(std::clamp(r, 0, 255)),
            static_cast<BYTE>(std::clamp(gr, 0, 255)),
            static_cast<BYTE>(std::clamp(b, 0, 255)));
    };
    auto drawGlow = [&](float gx, float gy, float rad, Color inner) { ornamentGlow(g, gx, gy, rad, inner); };
    auto drawGlyph = [&](const wchar_t* txt, float x, float y, float sz, Color c) { ornamentGlyph(g, txt, x, y, sz, c); };
    auto drawSparkle = [&](float sx, float sy, float r, float alpha) { ornamentSparkle(g, sx, sy, r, alpha); };
    auto addRoundedRect = [](GraphicsPath& p, float x, float y, float w, float h, float rad) { ornamentRoundedRect(p, x, y, w, h, rad); };
    auto drawYuanbao = [&](float ox, float oy, float sc) { ornamentYuanbao(g, ox, oy, sc); };

    GraphicsState rootSt = g.Save();
    g.TranslateTransform(cx, cy);
    if (flipped) g.ScaleTransform(-1.0f, 1.0f);

    fillEllipseC(g, rgba(24, 24, 34, 42), -21.0f, 11.0f, 42.0f, 9.0f);

    switch (ornament) {
      case Ornament::Payday: {
        drawGlow(-2.0f, -2.0f, 24.0f, rgba(254, 240, 138, static_cast<int>((0.36f + 0.16f * pulse) * 255.0f)));
        GraphicsPath tin;
        addRoundedRect(tin, 3.0f, -4.0f, 17.5f, 15.0f, 3.5f);
        SolidBrush tinBr(rgba(56, 189, 248));
        Pen tinPen(rgba(12, 74, 110), 1.4f);
        g.FillPath(&tinBr, &tin); g.DrawPath(&tinPen, &tin);
        fillEllipseC(g, rgba(224, 242, 254), 3.5f, -6.5f, 16.5f, 5.5f);
        g.DrawEllipse(&tinPen, 3.5f, -6.5f, 16.5f, 5.5f);
        drawYuanbao(-4.5f, 4.0f, 0.92f);
        drawGlyph(L"\u85AA", -4.5f, 7.2f, 7.5f, rgba(140, 56, 10));
        drawSparkle(-16.0f, -11.0f, 4.5f + pulse * 1.2f, 0.75f + 0.25f * pulse);
        drawSparkle(13.0f, -13.0f, 3.2f + pulse * 0.9f, 0.65f + 0.30f * pulse);
        break;
      }
      case Ornament::YearEndBonus: {
        drawGlow(0.0f, -4.0f, 27.0f, rgba(253, 224, 71, static_cast<int>((0.44f + 0.16f * pulse) * 255.0f)));
        GraphicsState est = g.Save();
        g.RotateTransform(-5.8f);
        GraphicsPath env;
        addRoundedRect(env, -14.0f, -22.0f, 25.0f, 32.0f, 4.0f);
        SolidBrush envBr(rgba(220, 38, 38));
        Pen envPen(rgba(153, 27, 27), 1.5f);
        g.FillPath(&envBr, &env); g.DrawPath(&envPen, &env);
        GraphicsPath flap;
        addQuadBezier(flap, {-13.0f, -12.0f}, {-1.5f, -4.0f}, {10.0f, -12.0f});
        drawPathC(g, rgba(250, 204, 21), 1.4f, flap);
        fillEllipseC(g, rgba(250, 204, 21), -6.5f, -12.5f, 10.0f, 10.0f);
        drawGlyph(L"\u5956", -1.5f, -7.2f, 6.8f, rgba(184, 28, 28));
        g.Restore(est);
        drawYuanbao(6.0f, 6.5f, 0.78f);
        drawSparkle(-17.0f, -17.0f, 4.8f + pulse * 1.1f, 0.80f + 0.20f * pulse);
        drawSparkle(18.0f, -12.0f, 3.6f + pulse * 0.9f, 0.70f + 0.25f * pulse);
        break;
      }
      case Ornament::SpringFestival: {
        drawGlow(0.0f, -4.0f, 25.0f, rgba(251, 146, 60, static_cast<int>((0.34f + 0.14f * pulse) * 255.0f)));
        Pen tassel(rgba(234, 179, 8), 2.0f);
        tassel.SetStartCap(LineCapRound); tassel.SetEndCap(LineCapRound);
        g.DrawLine(&tassel, 0.0f, 9.0f, 0.0f, 15.5f);
        SolidBrush bodyBr(rgba(220, 38, 38));
        Pen bodyPen(rgba(153, 27, 27), 1.5f);
        g.FillEllipse(&bodyBr, -15.5f, -18.0f, 31.0f, 24.5f);
        g.DrawEllipse(&bodyPen, -15.5f, -18.0f, 31.0f, 24.5f);
        drawEllipseC(g, rgba(251, 191, 36, 165), 1.1f, -8.5f, -17.5f, 17.0f, 23.5f);
        GraphicsPath topCap, botCap;
        addRoundedRect(topCap, -7.5f, -21.0f, 15.0f, 4.5f, 1.5f);
        addRoundedRect(botCap, -7.0f, 5.0f, 14.0f, 4.2f, 1.5f);
        SolidBrush capBr(rgba(245, 158, 11));
        Pen capPen(rgba(146, 64, 14), 1.3f);
        g.FillPath(&capBr, &topCap); g.DrawPath(&capPen, &topCap);
        g.FillPath(&capBr, &botCap); g.DrawPath(&capPen, &botCap);
        GraphicsState dst = g.Save();
        g.TranslateTransform(0.0f, -5.8f);
        g.RotateTransform(45.0f);
        fillRectC(g, rgba(254, 240, 138), -5.8f, -5.8f, 11.6f, 11.6f);
        g.Restore(dst);
        drawGlyph(L"\u798F", 0.0f, -5.5f, 8.5f, rgba(184, 20, 20));
        break;
      }
      case Ornament::LanternFestival: {
        drawGlow(0.0f, -2.0f, 23.0f, rgba(254, 215, 170, static_cast<int>((0.36f + 0.12f * pulse) * 255.0f)));
        Pen steam(rgba(255, 255, 255, 170), 1.4f);
        steam.SetStartCap(LineCapRound); steam.SetEndCap(LineCapRound);
        for (float sx : {-7.0f, 0.0f, 7.0f}) {
          GraphicsPath sp;
          addQuadBezier(sp, {sx, -11.0f}, {sx - 2.2f, -15.0f}, {sx + (pulse - 0.5f) * 2.4f, -19.5f});
          g.DrawPath(&steam, &sp);
        }
        struct Ball { float x, y; Color c; };
        const Ball balls[] = {
          {-6.5f, -5.0f, rgba(255, 250, 240)},
          {6.0f, -5.0f, rgba(254, 226, 226)},
          {0.0f, -7.8f, rgba(254, 249, 195)}
        };
        Pen bp(rgba(168, 162, 158), 1.2f);
        for (const auto& b : balls) {
          fillEllipseC(g, b.c, b.x - 5.2f, b.y - 4.8f, 10.4f, 9.6f);
          g.DrawEllipse(&bp, b.x - 5.2f, b.y - 4.8f, 10.4f, 9.6f);
        }
        GraphicsPath bowl;
        bowl.AddLine(-17.5f, -3.0f, 17.5f, -3.0f);
        addQuadBezier(bowl, {17.5f, -3.0f}, {17.0f, 9.5f}, {9.5f, 12.0f});
        bowl.AddLine(9.5f, 12.0f, -9.5f, 12.0f);
        addQuadBezier(bowl, {-9.5f, 12.0f}, {-17.0f, 9.5f}, {-17.5f, -3.0f});
        bowl.CloseFigure();
        SolidBrush bowlBr(rgba(239, 68, 68));
        Pen bowlPen(rgba(153, 27, 27), 1.5f);
        g.FillPath(&bowlBr, &bowl); g.DrawPath(&bowlPen, &bowl);
        drawLineC(g, rgba(253, 224, 71), 1.4f, -15.5f, 0.5f, 15.5f, 0.5f);
        break;
      }
      case Ornament::Qingming: {
        GraphicsPath leaf;
        addQuadBezier(leaf, {-20.0f, 8.5f}, {0.0f, -2.0f}, {20.0f, 5.5f});
        addQuadBezier(leaf, {20.0f, 5.5f}, {0.0f, 16.5f}, {-20.0f, 8.5f});
        leaf.CloseFigure();
        SolidBrush leafBr(rgba(134, 239, 172));
        Pen leafPen(rgba(22, 101, 52), 1.3f);
        g.FillPath(&leafBr, &leaf); g.DrawPath(&leafPen, &leaf);
        SolidBrush qtBr(rgba(34, 197, 94));
        Pen qtPen(rgba(20, 83, 45), 1.6f);
        g.FillEllipse(&qtBr, -13.5f, -11.0f, 27.0f, 21.0f);
        g.DrawEllipse(&qtPen, -13.5f, -11.0f, 27.0f, 21.0f);
        fillEllipseC(g, rgba(187, 247, 208, 184), -7.5f, -7.5f, 8.5f, 4.0f);
        fillEllipseC(g, rgba(249, 168, 212), 6.0f, -13.5f, 7.0f, 7.0f);
        fillEllipseC(g, rgba(253, 224, 71), 8.2f, -11.3f, 2.6f, 2.6f);
        break;
      }
      case Ornament::LaborDay: {
        GraphicsPath base;
        addRoundedRect(base, -11.0f, 7.5f, 22.0f, 6.0f, 2.0f);
        fillPathC(g, rgba(120, 53, 15), base);
        fillRectC(g, rgba(217, 119, 6), -3.2f, 1.5f, 6.4f, 6.5f);
        Pen hdlPen(rgba(245, 158, 11), 2.4f);
        g.DrawEllipse(&hdlPen, -17.0f, -13.0f, 9.0f, 10.5f);
        g.DrawEllipse(&hdlPen, 8.0f, -13.0f, 9.0f, 10.5f);
        GraphicsPath cup;
        cup.AddLine(-12.0f, -16.5f, 12.0f, -16.5f);
        addQuadBezier(cup, {12.0f, -16.5f}, {11.5f, 1.0f}, {0.0f, 3.0f});
        addQuadBezier(cup, {0.0f, 3.0f}, {-11.5f, 1.0f}, {-12.0f, -16.5f});
        cup.CloseFigure();
        SolidBrush cupBr(rgba(250, 204, 21));
        Pen cupPen(rgba(161, 98, 7), 1.5f);
        g.FillPath(&cupBr, &cup); g.DrawPath(&cupPen, &cup);
        drawGlyph(L"\u2605", 0.0f, -7.8f, 9.5f, rgba(184, 28, 28));
        drawSparkle(14.0f, -18.0f, 3.8f + pulse * 0.9f, 0.75f + 0.25f * pulse);
        break;
      }
      case Ornament::DragonBoat: {
        GraphicsPath zongzi;
        addQuadBezier(zongzi, {0.0f, -17.5f}, {13.5f, -5.5f}, {17.5f, 8.5f});
        addQuadBezier(zongzi, {17.5f, 8.5f}, {0.0f, 15.0f}, {-17.5f, 8.5f});
        addQuadBezier(zongzi, {-17.5f, 8.5f}, {-13.5f, -5.5f}, {0.0f, -17.5f});
        zongzi.CloseFigure();
        SolidBrush zBr(rgba(34, 197, 94));
        Pen zPen(rgba(20, 83, 45), 1.6f);
        zPen.SetLineJoin(LineJoinRound);
        g.FillPath(&zBr, &zongzi); g.DrawPath(&zPen, &zongzi);
        drawLineC(g, rgba(21, 128, 61, 190), 1.4f, 0.0f, -16.0f, 3.5f, 11.5f);
        GraphicsPath str;
        addQuadBezier(str, {-11.0f, 0.0f}, {0.0f, 3.5f}, {11.0f, 0.0f});
        drawPathC(g, rgba(220, 38, 38), 2.0f, str);
        SolidBrush bowBr(rgba(239, 68, 68));
        g.FillEllipse(&bowBr, -4.2f, -1.0f, 4.5f, 4.0f);
        g.FillEllipse(&bowBr, -0.2f, -1.0f, 4.5f, 4.0f);
        break;
      }
      case Ornament::Qixi: {
        auto drawHeart = [&](float hx, float hy, float sc, Color fill, Color stroke) {
          GraphicsState hst = g.Save();
          g.TranslateTransform(hx, hy);
          g.ScaleTransform(sc, sc);
          GraphicsPath hp;
          hp.AddBezier(0.0f, 10.0f, -11.0f, 4.0f, -13.0f, -2.0f, -12.0f, -2.0f);
          hp.AddBezier(-12.0f, -2.0f, -12.0f, -10.0f, -2.0f, -11.0f, 0.0f, -5.0f);
          hp.AddBezier(0.0f, -5.0f, 2.0f, -11.0f, 12.0f, -10.0f, 12.0f, -2.0f);
          hp.AddBezier(12.0f, -2.0f, 13.0f, -2.0f, 11.0f, 4.0f, 0.0f, 10.0f);
          hp.CloseFigure();
          SolidBrush br(fill);
          Pen pen(stroke, 1.6f);
          g.FillPath(&br, &hp); g.DrawPath(&pen, &hp);
          g.Restore(hst);
        };
        drawHeart(6.5f, -3.5f, 0.82f, rgba(244, 114, 182), rgba(190, 24, 93));
        drawHeart(-5.5f, 1.5f, 1.0f, rgba(251, 113, 133), rgba(190, 18, 60));
        drawSparkle(-14.0f, -14.0f, 4.2f + pulse * 1.1f, 0.75f + 0.25f * pulse);
        drawSparkle(15.0f, -14.0f, 3.4f + pulse * 0.8f, 0.70f + 0.25f * pulse);
        break;
      }
      case Ornament::MidAutumn: {
        drawGlow(8.0f, -12.0f, 20.0f, rgba(254, 240, 138, static_cast<int>((0.42f + 0.14f * pulse) * 255.0f)));
        fillEllipseC(g, rgba(254, 240, 138), 2.0f, -22.0f, 16.0f, 16.0f);
        SolidBrush cakeBr(rgba(217, 119, 6));
        Pen cakePen(rgba(120, 53, 15), 1.5f);
        for (int i = 0; i < 8; ++i) {
          const float a = i * (3.1415926f / 4.0f);
          g.FillEllipse(&cakeBr, -2.0f + std::cos(a) * 11.5f - 5.2f, 1.5f + std::sin(a) * 8.2f - 4.5f, 10.4f, 9.0f);
        }
        g.FillEllipse(&cakeBr, -16.0f, -9.5f, 28.0f, 22.0f);
        g.DrawEllipse(&cakePen, -16.0f, -9.5f, 28.0f, 22.0f);
        fillEllipseC(g, rgba(245, 158, 11), -12.5f, -6.5f, 21.0f, 16.0f);
        drawEllipseC(g, rgba(146, 64, 14), 1.1f, -11.0f, -5.2f, 18.0f, 13.4f);
        drawGlyph(L"\u6708", -2.0f, 1.8f, 8.5f, rgba(122, 51, 13));
        break;
      }
      case Ornament::NationalDay: {
        drawGlow(0.0f, -4.0f, 24.0f, rgba(252, 165, 165, static_cast<int>((0.34f + 0.14f * pulse) * 255.0f)));
        fillRectC(g, rgba(180, 83, 9), -9.0f, 10.0f, 18.0f, 3.5f);
        SolidBrush redBr(rgba(220, 38, 38));
        Pen redPen(rgba(153, 27, 27), 1.5f);
        g.FillEllipse(&redBr, -15.0f, -17.5f, 30.0f, 26.0f);
        g.DrawEllipse(&redPen, -15.0f, -17.5f, 30.0f, 26.0f);
        SolidBrush goldBr(rgba(250, 204, 21));
        g.FillRectangle(&goldBr, -7.0f, -19.8f, 14.0f, 3.8f);
        g.FillRectangle(&goldBr, -6.5f, 7.0f, 13.0f, 3.5f);
        drawGlyph(L"\u2605", 0.0f, -4.2f, 12.0f, rgba(253, 224, 71));
        drawSparkle(-16.0f, -15.0f, 3.6f + pulse * 0.9f, 0.80f);
        drawSparkle(16.0f, -14.0f, 3.4f + pulse * 0.9f, 0.75f);
        break;
      }
      case Ornament::WinterSolstice: {
        Pen steam(rgba(255, 255, 255, 184), 1.4f);
        steam.SetStartCap(LineCapRound); steam.SetEndCap(LineCapRound);
        for (float sx : {-6.5f, 0.5f, 7.5f}) {
          GraphicsPath sp;
          addQuadBezier(sp, {sx, -10.5f}, {sx + 2.2f, -15.0f}, {sx + (pulse - 0.5f) * 2.5f, -19.5f});
          g.DrawPath(&steam, &sp);
        }
        struct Dmp { float x, y, deg; };
        const Dmp dmps[] = {{-6.0f, -4.5f, -12.6f}, {5.5f, -5.0f, 13.8f}, {0.0f, -7.2f, 2.3f}};
        SolidBrush dBr(rgba(255, 251, 235));
        Pen dPen(rgba(180, 154, 118), 1.2f);
        for (const auto& d : dmps) {
          GraphicsState dst = g.Save();
          g.TranslateTransform(d.x, d.y);
          g.RotateTransform(d.deg);
          GraphicsPath dp;
          addQuadBezier(dp, {-7.5f, 2.0f}, {0.0f, -8.0f}, {7.5f, 2.0f});
          addQuadBezier(dp, {7.5f, 2.0f}, {0.0f, 5.0f}, {-7.5f, 2.0f});
          dp.CloseFigure();
          g.FillPath(&dBr, &dp); g.DrawPath(&dPen, &dp);
          g.Restore(dst);
        }
        GraphicsPath bowl;
        bowl.AddLine(-17.5f, -2.0f, 17.5f, -2.0f);
        addQuadBezier(bowl, {17.5f, -2.0f}, {16.5f, 10.0f}, {9.5f, 12.5f});
        bowl.AddLine(9.5f, 12.5f, -9.5f, 12.5f);
        addQuadBezier(bowl, {-9.5f, 12.5f}, {-16.5f, 10.0f}, {-17.5f, -2.0f});
        bowl.CloseFigure();
        SolidBrush bowlBr(rgba(241, 245, 249));
        Pen bowlPen(rgba(30, 64, 175), 1.5f);
        g.FillPath(&bowlBr, &bowl); g.DrawPath(&bowlPen, &bowl);
        drawLineC(g, rgba(59, 130, 246), 1.8f, -14.5f, 2.5f, 14.5f, 2.5f);
        break;
      }
      case Ornament::Christmas: {
        drawGlow(0.0f, -16.0f, 24.0f, rgba(254, 240, 138, static_cast<int>((0.36f + 0.14f * pulse) * 255.0f)));
        GraphicsPath trunk;
        addRoundedRect(trunk, -4.2f, 6.5f, 8.4f, 7.5f, 1.5f);
        SolidBrush trBr(rgba(120, 53, 15));
        Pen trPen(rgba(69, 26, 3), 1.3f);
        g.FillPath(&trBr, &trunk); g.DrawPath(&trPen, &trunk);
        auto drawTier = [&](float topY, float botY, float halfW, Color fill) {
          GraphicsPath p;
          p.AddLine(0.0f, topY, halfW, botY);
          addQuadBezier(p, {halfW, botY}, {0.0f, botY + 3.2f}, {-halfW, botY});
          p.AddLine(-halfW, botY, 0.0f, topY);
          p.CloseFigure();
          SolidBrush br(fill);
          Pen pen(rgba(20, 83, 45), 1.4f);
          pen.SetLineJoin(LineJoinRound);
          g.FillPath(&br, &p); g.DrawPath(&pen, &p);
        };
        drawTier(-6.5f, 8.0f, 17.5f, rgba(21, 128, 61));
        drawTier(-14.5f, 0.5f, 13.8f, rgba(22, 163, 74));
        drawTier(-22.5f, -7.5f, 9.8f, rgba(34, 197, 94));
        Pen tinsel(rgba(253, 224, 71, 218), 1.3f);
        tinsel.SetStartCap(LineCapRound); tinsel.SetEndCap(LineCapRound);
        {
          GraphicsPath t1, t2;
          addQuadBezier(t1, {-7.0f, -11.0f}, {1.0f, -7.0f}, {8.5f, -6.0f});
          addQuadBezier(t2, {-11.5f, -1.5f}, {0.5f, 3.5f}, {12.0f, 4.5f});
          g.DrawPath(&tinsel, &t1); g.DrawPath(&tinsel, &t2);
        }
        struct Bauble { float x, y; Color c; };
        const Bauble baubles[] = {
          {-6.5f, 4.5f, rgba(239, 68, 68)},
          {7.5f, 4.0f, rgba(250, 204, 21)},
          {0.5f, 1.5f, rgba(59, 130, 246)},
          {-5.0f, -4.5f, rgba(250, 204, 21)},
          {5.0f, -5.0f, rgba(239, 68, 68)},
          {0.0f, -12.5f, rgba(244, 114, 182)}
        };
        for (const auto& b : baubles) {
          fillEllipseC(g, b.c, b.x - 2.3f, b.y - 2.3f, 4.6f, 4.6f);
        }
        drawSparkle(0.0f, -24.5f, 5.5f + pulse * 0.9f, 0.95f);
        drawGlyph(L"\u2605", 0.0f, -24.2f, 9.0f, rgba(252, 204, 21));
        break;
      }
      case Ornament::NewYear: {
        GraphicsPath cone;
        cone.AddLine(0.0f, -21.0f, 15.0f, 10.5f);
        addQuadBezier(cone, {15.0f, 10.5f}, {0.0f, 15.0f}, {-15.0f, 10.5f});
        cone.AddLine(-15.0f, 10.5f, 0.0f, -21.0f);
        cone.CloseFigure();
        SolidBrush cBr(rgba(37, 99, 235));
        Pen cPen(rgba(30, 58, 138), 1.5f);
        cPen.SetLineJoin(LineJoinRound);
        g.FillPath(&cBr, &cone); g.DrawPath(&cPen, &cone);
        Pen stripe(rgba(250, 204, 21), 2.4f);
        g.DrawLine(&stripe, -5.0f, -8.0f, 7.5f, -2.0f);
        g.DrawLine(&stripe, -10.5f, 3.0f, 11.5f, 9.0f);
        SolidBrush pomBr(rgba(253, 224, 71));
        Pen pomPen(rgba(180, 83, 9), 1.2f);
        g.FillEllipse(&pomBr, -4.5f, -24.5f, 9.0f, 9.0f);
        g.DrawEllipse(&pomPen, -4.5f, -24.5f, 9.0f, 9.0f);
        drawSparkle(-16.0f, -12.0f, 4.0f + pulse * 1.0f, 0.85f);
        drawSparkle(16.5f, -10.0f, 3.4f + pulse * 0.9f, 0.80f);
        break;
      }
      case Ornament::None:
        break;
    }
    g.Restore(rootSt);
  }

  static void drawMovingArm(Gdiplus::Graphics& g, const CatPhysics& f, const SkinSpec& skin,
                            bool left, Pt shoulder, Pt rest, Pt head, Pt physical, bool usingPaw,
                            bool outlineOnly, catdesk::Scene* desk) {
    using namespace Gdiplus;
    const auto& p = f.secret;
    const auto& bd = buildOf(skin);
    const auto a = secretrig::solve(f,skin,left,shoulder,rest,head,physical,usingPaw);
    auto limb = [&](Graphics& layer) {
      drawLimb(layer,a.root,a.control,a.wrist,bd.limbStartW,bd.limbEndW+a.amount*1.7f,
               !left,.85f,skin,true,outlineOnly,true);
    };
    if (outlineOnly || a.curl <= .01f) limb(g);
    else {
      // The crop follows the paw and includes the curve's hull and soft edge.
      const float x = std::floor(std::min({a.root.x,a.control.x,a.wrist.x}))-20;
      const float y = std::floor(std::min({a.root.y,a.control.y,a.wrist.y}))-20;
      // A mouse/keyboard interruption can start from beyond the idle reach.
      const float w = std::max({a.root.x,a.control.x,a.wrist.x})-x > 124 ? 256.f : 144.f;
      const float h = std::max({a.root.y,a.control.y,a.wrist.y})-y > 124 ? 256.f : 144.f;
      drawWithRectLayerAlpha(g,x,y,w,h,1,limb,&a);
    }
    if (outlineOnly) return;
    const auto st = g.Save();
    const float radius = bd.limbEndW*.59f+a.amount*.95f;
    if (desk && p.id==catdesk::CarePose)
      desk->watering(g,left,{a.wrist.x,a.wrist.y},false);
    g.TranslateTransform(a.wrist.x,a.wrist.y);
    g.RotateTransform(std::atan2(a.wrist.y-a.control.y,a.wrist.x-a.control.x)*RadToDeg);
    if (p.exposePad > 0 && (p.id==catdesk::CarePose || (left ? p.is("beans") || p.is("highfive") || p.is("satchel") : p.is("proud")))) {
      const float k = std::clamp(p.exposePad*p.gain,0.f,1.f);
      const Color pads = skin.palette.pawPads.set ? withAlpha(skin.palette.pawPads,BYTE(242*k))
                                                : Color(BYTE(242*k),235,135,156);
      const auto padState = g.Save();
      g.ScaleTransform(1,.55f+.45f*k);
      fillEllipseC(g,pads,-4,-3.7f,5.6f,7.4f);
      for (int i : {-1,0,1}) fillEllipseC(g,pads,3.6f-std::abs(i)*1.6f,i*3.7f-1.45f,3.2f,2.9f);
      g.Restore(padState);
    }
    g.ScaleTransform(.9f,1);
    GraphicsPath seam;
    seam.AddArc(-radius,-radius,2*radius,2*radius,-1.7f*RadToDeg,3.27f*RadToDeg);
    if (a.amount > .35f) {
      for (float sign : {-1.f,1.f}) {
        seam.StartFigure();
        addQuadBezier(seam,{radius-.8f,sign*2.7f},{radius-2,sign*1.88f},{radius-3.45f,sign*2.35f});
      }
    }
    drawRoundPathC(g,colMul(skin.palette.crease,.8f*a.amount),1.15f,seam);
    g.Restore(st);
  }

  static void drawDreamPaws(Gdiplus::Graphics& g, float seatX, float seatY,
                            const CatPhysics& f, const SkinSpec& skin, bool outlineOnly = false) {
    using namespace Gdiplus;
    const auto& p = f.secret;
    if (!secretrig::active(p) || !p.isSleep()) return;
    const float lie = restBlend(f);
    const float dx = std::clamp(skin.shape.armSpacing*skin.shape.bodyWidth,.8f,1.2f)*17;
    for (bool left : {true,false}) {
      const float amount = (left ? p.dreamL : p.dreamR)*p.gain*lie;
      if (amount <= .01f) continue;
      const float s = left ? -1.f : 1.f;
      const float x = seatX+s*dx;
      Pt wrist{x+s*(2+amount*6),seatY+3+amount*18};
      Pt root{x-s*1.5f,seatY-6};
      Pt elbow{x+s*4*amount,seatY+1};
      drawWithRectLayerAlpha(g,x-26,seatY-22,52,62,secretrig::smooth(amount/.23f),[&](Graphics& layer) {
        drawLimb(layer,root,elbow,wrist,14,14.3f,!left,.60f,skin,true,outlineOnly,true);
        if (outlineOnly) return;
        GraphicsPath toes;
        toes.AddBezier(wrist.x-8,wrist.y-3,wrist.x-9,wrist.y+10,wrist.x+9,wrist.y+10,wrist.x+8,wrist.y-2);
        for (float d : {-2.8f,2.8f}) {
          toes.StartFigure();
          toes.AddLine(wrist.x+d,wrist.y+6,wrist.x+d*.85f,wrist.y+3.8f);
        }
        drawRoundPathC(layer,colMul(skin.palette.crease,.86f),1.2f,toes);
      });
    }
  }

  static void drawFrontPaws(Gdiplus::Graphics& g, float seatX, float seatY, float breath, const CatPhysics& physics,
                            const SkinSpec& skin, bool outlineOnly = false, bool overFace = false, catdesk::Scene* desk = nullptr, bool waterOnly = false) {
    Pt lPos = physics.leftPaw.point();
    Pt rPos = physics.rightPaw.point();

    float lDist = std::hypot(lPos.x - CatPhysics::LeftPawRest.x, lPos.y - CatPhysics::LeftPawRest.y);
    float rDist = std::hypot(rPos.x - CatPhysics::RightPawRest.x, rPos.y - CatPhysics::RightPawRest.y);

    const Build& bd = buildOf(skin);
    float bw = skin.shape.bodyWidth;
    float headLift = bd.headLift;
    float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    float lieS = lie * lie * (3.0f - 2.0f * lie);
    float armSp = skin.shape.armSpacing;
    float armLen = skin.shape.armLength;
    float armRY = skin.shape.armRootY;
    float shX = bd.shoulderX * bw * armSp;
    float limbStartW = bd.limbStartW;
    float limbEndW = bd.limbEndW;

    const bool approved = !skin.palette.points.set && skin.palette.belly.set && skin.palette.belly.sameAs(skin.palette.legs) && !skin.idleLegsTinted && !skin.marks.empty();
    float shoulderDepth = std::max(16.0f, (approved ? 43.0f : 49.0f) - armRY);
    float tiltChinDrop = std::fabs(std::sin(physics.headTilt.value)) * 20.0f * skin.shape.cheekFullness * skin.shape.headScale
             + std::max(0.0f, skin.shape.headScale - 1.0f) * 32.0f;
    float faceClearance = (approved ? 52.0f : 51.0f) + tiltChinDrop;
    float headBottom = 126.0f + headLift + lieS * 60.0f + physics.headOffsetY.value + physics.headPitch.value * 4.8f
            + breath * 1.1f + faceClearance;
    float idleAlpha = 1.0f - smoothstep(0.48f, 0.78f, lieS);
    const bool blendCoat = skin.hasPhotoCoat();
    const float collarFollow = blendCoat ? .33f*(1.f-lieS) : 0.f;
    auto shoulder = [&](float x) -> Pt {
      float sy=physics.bodySquash.value*(1.0f-lieS*0.42f), sx=(1+(1-physics.bodySquash.value)*0.55f)*(1.0f+lieS*0.03f);
      float c=std::cos(physics.bodyTilt.value), s=std::sin(physics.bodyTilt.value);
      const float dx=collarFollow*(physics.headYaw.value*(kurorig::HeadShiftPerYaw+1.2f)-physics.bodyTilt.value*13.f);
      const float dy=collarFollow*x*std::sin(physics.headTilt.value-physics.bodyTilt.value);
      return {seatX+x*sx*c+shoulderDepth*sy*s+dx, std::max(seatY+x*sx*s-shoulderDepth*sy*c, headBottom - std::max(0.0f, -armRY) * 0.6f)+dy};
    };
    Pt leftShoulder=shoulder(-shX), rightShoulder=shoulder(shX);
    Pt leftIdleTop = { leftShoulder.x + lieS * 5.0f, leftShoulder.y + lieS * 16.0f };
    Pt rightIdleTop = { rightShoulder.x - lieS * 5.0f, rightShoulder.y + lieS * 16.0f };
    float idleBotX = bd.idleBotX * bw * armSp - lieS * 4.5f;
    float idleBotY = std::max(std::max(leftIdleTop.y, rightIdleTop.y) + 14.0f, (seatY + 12.0f + (armLen - 1.0f) * 16.0f) + lieS * 12.0f);
    float elbowFlare = (armLen - 1.0f) * 18.0f;
    if (waterOnly) {
      const bool left=desk->director.m.side()<0;
      if (secretrig::weight(physics.secret,left)>.001f) {
        auto arm=secretrig::solve(physics,skin,left,left?leftShoulder:rightShoulder,
          {seatX+(left?-idleBotX:idleBotX),idleBotY},restingHeadPosition(physics,skin,lieS),left?lPos:rPos,
          left?(lDist>=6||physics.leftPawOnMouse||physics.leftPawTyping):(rDist>=6||physics.rightPawTyping));
        desk->watering(g,left,{arm.wrist.x,arm.wrist.y},true);
      }
      return;
    }

    if (secretrig::weight(physics.secret,true) > .001f) {
      if (overFace || outlineOnly)
        drawMovingArm(g,physics,skin,true,leftShoulder,{seatX-idleBotX,idleBotY},
                      restingHeadPosition(physics,skin,lieS),lPos,
                      lDist >= 6 || physics.leftPawOnMouse || physics.leftPawTyping,outlineOnly,desk);
    } else if (overFace) {
      // The unraised paw was painted in the first pass.
    } else if (lDist < 6.0f && !physics.leftPawOnMouse && !physics.leftPawTyping) {
      if (lieS < 0.78f) {
        auto drawLeftIdle = [&](Gdiplus::Graphics& lg) {
          drawIdleFrontLeg(lg, leftIdleTop, { seatX - idleBotX, idleBotY }, true, skin, outlineOnly);
        };
        if (!outlineOnly && idleAlpha < 0.999f) drawWithLayerAlpha(g, idleAlpha, drawLeftIdle);
        else drawLeftIdle(g);
      }
    } else {
      Pt mid = { (leftShoulder.x + lPos.x) * 0.5f - (physics.leftPawOnMouse ? 8.0f : 6.0f) - elbowFlare,
           (leftShoulder.y + lPos.y) * 0.5f - 6.0f + elbowFlare * 0.4f };
      drawLimb(g, leftShoulder, mid, lPos, limbStartW, limbEndW, false, 0.78f, skin, true, outlineOnly);
    }

    if (secretrig::weight(physics.secret,false) > .001f) {
      if (overFace || outlineOnly)
        drawMovingArm(g,physics,skin,false,rightShoulder,{seatX+idleBotX,idleBotY},
                      restingHeadPosition(physics,skin,lieS),rPos,rDist >= 6 || physics.rightPawTyping,outlineOnly,desk);
      return;
    }
    if (overFace) return;
    if (rDist < 6.0f && !physics.rightPawTyping) {
      if (lieS < 0.78f) {
        auto drawRightIdle = [&](Gdiplus::Graphics& lg) {
          drawIdleFrontLeg(lg, rightIdleTop, { seatX + idleBotX, idleBotY }, false, skin, outlineOnly);
        };
        if (!outlineOnly && idleAlpha < 0.999f) drawWithLayerAlpha(g, idleAlpha, drawRightIdle);
        else drawRightIdle(g);
      }
    } else {
      Pt mid = { (rightShoulder.x + rPos.x) * 0.5f + 4.0f + elbowFlare,
           (rightShoulder.y + rPos.y) * 0.5f - 6.0f + elbowFlare * 0.4f };
      drawLimb(g, rightShoulder, mid, rPos, limbStartW, limbEndW, true, 0.78f, skin, true, outlineOnly);
    }
  }

  static void drawIdleFrontLeg(Gdiplus::Graphics& g, Pt top, Pt bottom, bool isLeft, const SkinSpec& skin, bool outlineOnly = false) {
    using namespace Gdiplus;
    const SkinPalette& pal = skin.palette;
    float sign = isLeft ? -1.0f : 1.0f;
    if (isDazed(skin)) {
      Pt shoulder = {top.x + sign * 2.0f, top.y + 13.0f};
      Pt elbow = {top.x + sign * 9.0f, top.y + 20.0f};
      Pt paw = {top.x + sign * 8.0f, top.y + 34.0f};
      drawLimb(g, shoulder, elbow, paw, 19.0f, 14.0f, !isLeft, 0.78f, skin, true, outlineOnly);
      return;
    }
    if (outlineOnly) return;

    GraphicsPath legShape;
    addQuadBezier(legShape, { top.x + sign * 8.5f, top.y }, { top.x + sign * 9.5f, (top.y + bottom.y) * 0.5f }, { bottom.x + sign * 7.5f, bottom.y - 1.0f });
    addQuadBezier(legShape, { bottom.x + sign * 7.5f, bottom.y - 1.0f }, { bottom.x + sign * 7.0f, bottom.y + 5.2f }, { bottom.x + sign * 0.8f, bottom.y + 5.2f });
    addQuadBezier(legShape, { bottom.x + sign * 0.8f, bottom.y + 5.2f }, { bottom.x - sign * 6.2f, bottom.y + 5.2f }, { bottom.x - sign * 6.0f, bottom.y - 1.0f });
    addQuadBezier(legShape, { bottom.x - sign * 6.0f, bottom.y - 1.0f }, { top.x - sign * 6.5f, (top.y + bottom.y) * 0.5f }, { top.x - sign * 7.0f, top.y + 4.0f });
    legShape.CloseFigure();

    if (skin.colorpoint()) {
      const char* armKey = isLeft ? "leftArm" : "rightArm";
      if (auto ag = skin.partGradients.find(armKey); ag != skin.partGradients.end()) {
        fillPartGradient(g, &legShape, PointF(top.x, top.y), PointF(bottom.x, bottom.y + 5.0f), ag->second);
      } else {
        float pad = 10.0f;
        float span = std::max(1.0f, (bottom.y + 5.0f) - top.y);
        float total = span + pad * 2.0f;
        LinearGradientBrush grad(PointF(bottom.x, top.y - pad), PointF(bottom.x, bottom.y + 5.0f + pad), withAlpha(pal.body, 0), withAlpha(pal.points, 255));
        grad.SetWrapMode(WrapModeTileFlipXY);
        Color cols[5] = { withAlpha(pal.body, 0), withAlpha(pal.body, 0), withAlpha(pal.pointsMid, 190), withAlpha(pal.points, 255), withAlpha(pal.points, 255) };
        REAL pos[5] = { 0.0f, pad / total, (pad + span * 0.50f) / total, (pad + span * 0.82f) / total, 1.0f };
        grad.SetInterpolationColors(cols, pos, 5);
        g.FillPath(&grad, &legShape);
      }
      if (const SkinPartTexture* armTex = skin.partTexture(armKey)) {
        GraphicsState acs = g.Save();
        g.SetClip(&legShape, CombineModeIntersect);
        drawIdleArmPartTexture(g, *armTex, top, bottom, sign, skin.hasPhotoCoat());
        g.Restore(acs);
      }
    } else {
      SkinSpace armSpace = isLeft ? SkinSpace::LeftArm : SkinSpace::RightArm;
      const char* armKey = isLeft ? "leftArm" : "rightArm";
      const SkinPartTexture* armTex = skin.partTexture(armKey);
      if (auto ag = skin.partGradients.find(armKey); ag != skin.partGradients.end()) {
        fillPartGradient(g, &legShape, PointF(top.x, top.y), PointF(bottom.x, bottom.y + 5.0f), ag->second);
      } else if (skin.idleLegsTinted) {
        float pad = 10.0f;
        float span = std::max(1.0f, (bottom.y + 5.0f) - top.y);
        float total = span + pad * 2.0f;
        LinearGradientBrush legGrad(PointF(bottom.x, top.y - pad), PointF(bottom.x, bottom.y + 5.0f + pad), withAlpha(pal.legs, 0), col(pal.legs));
        legGrad.SetWrapMode(WrapModeTileFlipXY);
        Color legCols[4] = { withAlpha(pal.legs, 0), withAlpha(pal.legs, 0), col(pal.legs), col(pal.legs) };
        REAL legPos[4] = { 0.0f, (pad + span * 0.04f) / total, (pad + span * 0.32f) / total, 1.0f };
        legGrad.SetInterpolationColors(legCols, legPos, 4);
        g.FillPath(&legGrad, &legShape);
      }

      if (skin.hasPartArt(armSpace)) {
        auto map = [&](SkinPoint p) {
          float t = std::clamp(p.x / 100.0f, 0.0f, 1.0f);
          float cx = top.x + (bottom.x - top.x) * t;
          float cy = top.y + (bottom.y - top.y) * t;
          float hw = 8.0f - 1.2f * t;
          return PointF(cx + sign * (p.y / 10.0f) * hw, cy);
        };
        GraphicsState cs = g.Save();
        g.SetClip(&legShape, CombineModeIntersect);
        for (const SkinRegion& r : skin.regions) if (r.space == armSpace) drawRegion(g, r, map);
        for (const SkinMark& mk : skin.marks) if (mk.space == armSpace) drawMark(g, mk, map);
        g.Restore(cs);
      }

      if (whiteOutlineEnabled()) {
        Pen outPen(blackOutline(), BlackOutlineW * 1.8f);
        outPen.SetStartCap(LineCapRound); outPen.SetEndCap(LineCapRound);
        g.DrawArc(&outPen, bottom.x - 7.2f, bottom.y - 8.7f, 14.4f, 14.4f, 10.0f, 160.0f);
      }

      if (armTex) {
        GraphicsState acs = g.Save();
        g.SetClip(&legShape, CombineModeIntersect);
        drawIdleArmPartTexture(g, *armTex, top, bottom, sign, skin.hasPhotoCoat());
        g.Restore(acs);
      } else if (auto ag = skin.partGradients.find(armKey); ag != skin.partGradients.end()) {
        if (!pal.paws.sameAs(ag->second.to)) {
          Color cuffCols[3] = { withAlpha(pal.paws, 0), col(pal.paws), col(pal.paws) };
          REAL cuffLocs[3] = { 0.58f, 0.78f, 1.0f };
          fillClampedLinearGradient(g, &legShape, nullptr, PointF(top.x, top.y), PointF(bottom.x, bottom.y + 5.0f), cuffCols, cuffLocs, 3);
        }
      } else if (skin.idleLegsTinted && !pal.paws.sameAs(pal.legs)) {
        Color cuffCols[3] = { withAlpha(pal.paws, 0), col(pal.paws), col(pal.paws) };
        REAL cuffLocs[3] = { 0.58f, 0.78f, 1.0f };
        fillClampedLinearGradient(g, &legShape, nullptr, PointF(top.x, top.y), PointF(bottom.x, bottom.y + 5.0f), cuffCols, cuffLocs, 3);
      } else {
        SolidBrush cuff(col(pal.paws));
        g.FillRectangle(&cuff, bottom.x-7.5f, bottom.y-13.0f, 15.0f, 13.0f);
        g.FillEllipse(&cuff, bottom.x-7.5f, bottom.y-5.0f, 15.0f, 10.0f);
      }
    }
    Pen p(isClassicBlackRim(skin) ? blackOutline(190) : col(pal.crease), 1.45f);
    p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);

    GraphicsPath p1;
    addQuadBezier(p1, { top.x + sign * 8.5f, top.y }, { top.x + sign * 9.5f, (top.y + bottom.y) * 0.5f }, { bottom.x + sign * 7.5f, bottom.y - 1.0f });
    g.DrawPath(&p, &p1);

    GraphicsPath p2;
    addQuadBezier(p2, { top.x - sign * 7.0f, top.y + 4.0f }, { top.x - sign * 6.5f, (top.y + bottom.y) * 0.5f }, { bottom.x - sign * 6.0f, bottom.y - 1.0f });
    g.DrawPath(&p, &p2);
  }

  static void drawDazedArm(Gdiplus::Graphics& g, Gdiplus::GraphicsPath& arm, const std::vector<Gdiplus::PointF>& left,
    const std::vector<Gdiplus::PointF>& right, Gdiplus::RectF paw) {
    using namespace Gdiplus;
    SolidBrush cloth(rgb(0x465189));
    g.FillPath(&cloth, &arm);

    constexpr float sleeveLength = 15.0f;
    float distance = 0.0f;
    for (size_t i = 1; i < left.size(); ++i) {
      float dx = (left[i].X + right[i].X - left[i - 1].X - right[i - 1].X) * 0.5f;
      float dy = (left[i].Y + right[i].Y - left[i - 1].Y - right[i - 1].Y) * 0.5f;
      float segment = std::hypot(dx, dy);
      if (distance + segment < sleeveLength && i < left.size() - 1) {
        distance += segment;
        continue;
      }

      float t = std::clamp((sleeveLength - distance) / std::max(segment, 0.001f), 0.0f, 1.0f);
      auto interpolate = [](PointF from, PointF to, float fraction) {
        return PointF(from.X + (to.X - from.X) * fraction, from.Y + (to.Y - from.Y) * fraction);
      };
      PointF leftCuff = interpolate(left[i - 1], left[i], t);
      PointF rightCuff = interpolate(right[i - 1], right[i], t);
      PointF leftLip = interpolate(rightCuff, leftCuff, 1.23f);
      PointF rightLip = interpolate(leftCuff, rightCuff, 1.23f);
      auto offsetAlongArm = [dx, dy, segment](PointF point, float offset) {
        float scale = offset / std::max(segment, 0.001f);
        return PointF(point.X + dx * scale, point.Y + dy * scale);
      };
      PointF leftFront = offsetAlongArm(leftLip, 4.0f);
      PointF rightFront = offsetAlongArm(rightLip, 4.0f);
      GraphicsPath flare;
      flare.AddLine(offsetAlongArm(leftCuff, -8.0f), leftLip);
      flare.AddBezier(leftLip, leftFront, rightFront, rightLip);
      flare.AddLine(rightLip, offsetAlongArm(rightCuff, -8.0f));
      flare.CloseFigure();
      g.FillPath(&cloth, &flare);
      GraphicsPath opening;
      opening.AddBezier(leftLip, leftFront, rightFront, rightLip);
      opening.AddBezier(rightLip, offsetAlongArm(rightLip, -3.5f), offsetAlongArm(leftLip, -3.5f), leftLip);
      opening.CloseFigure();
      fillPathC(g, rgb(0x252D54), opening);

      std::vector<PointF> forearm{leftCuff};
      forearm.insert(forearm.end(), left.begin() + i, left.end());
      for (size_t j = right.size(); j > i; --j) forearm.push_back(right[j - 1]);
      forearm.push_back(rightCuff);

      SolidBrush fur(rgb(0xE3C99F));
      g.FillPolygon(&fur, forearm.data(), static_cast<INT>(forearm.size()));
      drawDazedPaw(g, paw);
      Pen seam(rgb(0x8790C8), 1.25f);
      seam.SetStartCap(LineCapRound);
      seam.SetEndCap(LineCapRound);
      g.DrawBezier(&seam, leftLip, leftFront, rightFront, rightLip);
      break;
    }
  }

  static void clipLimbAndPaw(Gdiplus::Graphics& g, Gdiplus::GraphicsPath& limb,
                             Gdiplus::RectF paw, bool articulated) {
    using namespace Gdiplus;
    GraphicsPath clip;
    if (articulated) {
      // Alternate fill punches out the overlap of the paw and the arm. It
      // exposes the base paint as a hard line across a raised photo paw.
      clip.AddEllipse(paw);
      Region combined(&limb);
      combined.Union(&clip);
      g.SetClip(&combined,CombineModeIntersect);
    } else {
      clip.AddPath(&limb,FALSE);
      clip.AddEllipse(paw);
      g.SetClip(&clip,CombineModeIntersect);
    }
  }

  static void drawLimb(Gdiplus::Graphics& g, Pt start, Pt ctrl, Pt end, float startW, float endW, bool outlineOnLeft,
    float outlineAlpha, const SkinSpec& skin, bool frontPaw = false, bool outlineOnly = false, bool articulated = false) {
    using namespace Gdiplus;
    const SkinPalette& pal = skin.palette;
    constexpr int steps = 14;
    std::vector<PointF> leftEdge, rightEdge;
    leftEdge.reserve(steps + 1);
    rightEdge.reserve(steps + 1);

    for (int i = 0; i <= steps; ++i) {
      float t = (float)i / (float)steps;
      Pt p = quadPoint(start, ctrl, end, t);
      Pt tan = quadTangent(start, ctrl, end, t);
      float len = std::max(0.001f, std::hypot(tan.x, tan.y));
      float nx = -tan.y / len, ny = tan.x / len;
      float hw = (startW + (endW - startW) * t) * 0.5f;
      leftEdge.push_back(PointF(p.x + nx * hw, p.y + ny * hw));
      rightEdge.push_back(PointF(p.x - nx * hw, p.y - ny * hw));
    }

    std::vector<PointF> poly = leftEdge;
    for (int i = steps; i >= 0; --i) poly.push_back(rightEdge[i]);

    GraphicsPath limbPath;
    limbPath.AddLines(poly.data(), (INT)poly.size());
    Pt tangent=quadTangent(start,ctrl,end,0);
    float length=std::max(0.001f,std::hypot(tangent.x,tangent.y));
    Pt cap = {start.x - tangent.x / length * startW * 0.5f, start.y - tangent.y / length * startW * 0.5f};
    addQuadBezier(limbPath, {rightEdge[0].X,rightEdge[0].Y}, cap, {leftEdge[0].X,leftEdge[0].Y});
    limbPath.CloseFigure();

    float pawR = endW * 0.58f;
    const float capHeight = pawR * (articulated ? .98f : .85f);
    RectF pawRect(end.x - pawR, end.y - capHeight, pawR * 2.0f, capHeight * 2);
    const SkinColor& lineCol = pal.outline.set ? pal.outline : pal.crease;

    if (outlineOnly) {
      if (!whiteOutlineEnabled()) return;
      RectF rimPawRect = pawRect;
      if (isDazed(skin)) rimPawRect.Inflate(pawR * 0.28f, pawR * 0.46f);
      Pen outPen(blackOutline(), BlackOutlineW * 2.0f);
      outPen.SetStartCap(LineCapRound); outPen.SetEndCap(LineCapRound); outPen.SetLineJoin(LineJoinRound);
      if (leftEdge.size() > 1) {
        g.DrawLines(&outPen, leftEdge.data(), (INT)leftEdge.size());
        g.DrawLines(&outPen, rightEdge.data(), (INT)rightEdge.size());
      }
      g.DrawEllipse(&outPen, rimPawRect);
      return;
    }

    if (isDazed(skin)) {
      pawRect.Inflate(pawR * 0.28f, pawR * 0.46f);
      if (frontPaw) {
        drawDazedArm(g, limbPath, leftEdge, rightEdge, pawRect);
      } else {
        fillPathC(g, rgb(0xE3C99F), limbPath);
        drawDazedPaw(g, pawRect);
      }
      return;
    }

    const SkinColor& limbPawCol = frontPaw ? pal.paws : (pal.hindPaw.set ? pal.hindPaw : pal.paws);
    auto drawSmoothPawOverlay = [&](const SkinColor& pawColor, float loc0 = 0.70f, float loc1 = 0.86f) {
      Region unionReg(&limbPath);
      GraphicsPath pawPath;
      pawPath.AddEllipse(pawRect);
      unionReg.Union(&pawPath);
      RectF regBounds;
      unionReg.GetBounds(&regBounds, &g);
      GraphicsState pcs = g.Save();
      g.SetClip(&unionReg, CombineModeIntersect);
      Color cuffCols[3] = { withAlpha(pawColor, 0), col(pawColor), col(pawColor) };
      REAL cuffLocs[3] = { loc0, loc1, 1.0f };
      fillClampedLinearGradient(g, nullptr, &regBounds, PointF(start.x, start.y), PointF(end.x, end.y), cuffCols, cuffLocs, 3);
      g.Restore(pcs);
    };

    if (isTabby(skin)) {
      tabby::drawLimb(g, limbPath, pawRect, start, ctrl, end, startW, endW);
    } else if (!skin.colorpoint()) {
      bool isLeftArm = frontPaw && !outlineOnLeft;
      SkinSpace limbSpace = frontPaw ? (isLeftArm ? SkinSpace::LeftArm : SkinSpace::RightArm) : SkinSpace::HindLeg;
      const char* limbKey = frontPaw ? (isLeftArm ? "leftArm" : "rightArm") : "hindLeg";
      const SkinPartTexture* limbTex = skin.partTexture(limbKey);
      float sideSign = isLeftArm ? 1.0f : -1.0f;
      const SkinColor& limbBase = frontPaw ? pal.legs : (pal.hindLeg.set ? pal.hindLeg : pal.legs);
      const SkinColor& limbPaw = limbPawCol;
      auto pgIt = skin.partGradients.find(limbKey);
      Color legs = col(limbBase);
      SolidBrush b(legs);
      if (pgIt != skin.partGradients.end()) {
        fillPartGradient(g, &limbPath, PointF(start.x, start.y), PointF(end.x, end.y), pgIt->second);
      } else if (frontPaw && pal.belly.set && !pal.belly.sameAs(limbBase)) {
        Color chest = col(pal.belly);
        LinearGradientBrush gradient(PointF(start.x,start.y),PointF(end.x,end.y),chest,legs);
        gradient.SetWrapMode(WrapModeTileFlipXY);
        Color colors[3]={chest,legs,legs};
        REAL positions[3]={0,0.30f,1};gradient.SetInterpolationColors(colors,positions,3);
        g.FillPath(&gradient,&limbPath);
      } else g.FillPath(&b, &limbPath);
      if (skin.hasPartArt(limbSpace)) {
        auto map = [&](SkinPoint pt) {
          float t = std::clamp(pt.x / 100.0f, 0.0f, 1.0f);
          Pt p = quadPoint(start, ctrl, end, t);
          Pt tan = quadTangent(start, ctrl, end, t);
          float len = std::max(0.001f, std::hypot(tan.x, tan.y));
          float nx = -tan.y / len, ny = tan.x / len;
          float hw = (startW + (endW - startW) * t) * 0.5f;
          float off = sideSign * (pt.y / 10.0f) * hw;
          return PointF(p.x + nx * off, p.y + ny * off);
        };
        GraphicsState cs = g.Save();
        g.SetClip(&limbPath, CombineModeIntersect);
        for (const SkinRegion& r : skin.regions) if (r.space == limbSpace) drawRegion(g, r, map);
        for (const SkinMark& mk : skin.marks) if (mk.space == limbSpace) drawMark(g, mk, map);
        g.Restore(cs);
      }
      if (limbTex) {
        SolidBrush pawB(col(limbPaw));
        g.FillEllipse(&pawB, pawRect);
        GraphicsState lcs = g.Save();
        clipLimbAndPaw(g,limbPath,pawRect,articulated);
        drawLimbPartTexture(g, *limbTex, start, ctrl, end, startW, endW, sideSign, articulated);
        g.Restore(lcs);
      } else if (pgIt != skin.partGradients.end()) {
        SolidBrush tipB(col(pgIt->second.to));
        g.FillEllipse(&tipB, pawRect);
        if (!limbPaw.sameAs(pgIt->second.to)) {
          drawSmoothPawOverlay(limbPaw);
        }
      } else if (limbPaw.sameAs(limbBase)) {
        g.FillEllipse(&b, pawRect);
      } else {
        g.FillEllipse(&b, pawRect);
        drawSmoothPawOverlay(limbPaw);
      }
    } else {
      bool isLeftArm = frontPaw && !outlineOnLeft;
      const char* limbKey = frontPaw ? (isLeftArm ? "leftArm" : "rightArm") : "hindLeg";
      auto pgIt = frontPaw ? skin.partGradients.find(limbKey) : skin.partGradients.end();
      if (pgIt != skin.partGradients.end()) {
        GraphicsPath pawPath;
        pawPath.AddEllipse(pawRect);
        fillPartGradient(g, &limbPath, PointF(start.x, start.y), PointF(end.x, end.y), pgIt->second);
        fillPartGradient(g, &pawPath, PointF(start.x, start.y), PointF(end.x, end.y), pgIt->second);
        if (!limbPawCol.sameAs(pgIt->second.to)) {
          drawSmoothPawOverlay(limbPawCol);
        }
      } else {
        float dx = end.x - start.x, dy = end.y - start.y;
        float span = std::hypot(dx, dy);
        float ux = (span > 1.0f) ? (dx / span) : 0.0f;
        float uy = (span > 1.0f) ? (dy / span) : 1.0f;
        span = std::max(1.0f, span);
        float padStart = startW + 18.0f;
        float padEnd = endW + 18.0f;
        float total = padStart + span + padEnd;

        PointF gStart(start.x - ux * padStart, start.y - uy * padStart);
        PointF gEnd(end.x + ux * padEnd, end.y + uy * padEnd);

        LinearGradientBrush grad(gStart, gEnd, withAlpha(pal.body, 0), withAlpha(pal.points, 255));
        grad.SetWrapMode(WrapModeTileFlipXY);
        Color cols[6] = {
          withAlpha(pal.body, 0),
          withAlpha(pal.body, 0),
          withAlpha(pal.body, 255),
          withAlpha(pal.pointsMid, 255),
          withAlpha(pal.points, 255),
          withAlpha(pal.points, 255)
        };
        REAL pos[6] = {
          0.0f,
          padStart / total,
          (padStart + span * 0.16f) / total,
          (padStart + span * 0.48f) / total,
          (padStart + span * 0.78f) / total,
          1.0f
        };
        grad.SetInterpolationColors(cols, pos, 6);
        g.FillPath(&grad, &limbPath);

        if (limbPawCol.sameAs(pal.points)) {
          SolidBrush pawBrush(col(limbPawCol));
          g.FillEllipse(&pawBrush, pawRect);
        } else {
          SolidBrush pawBrush(col(pal.points));
          g.FillEllipse(&pawBrush, pawRect);
          drawSmoothPawOverlay(limbPawCol);
        }
      }

      if (const SkinPartTexture* limbTex = skin.partTexture(limbKey)) {
        GraphicsState lcs = g.Save();
        clipLimbAndPaw(g,limbPath,pawRect,articulated);
        drawLimbPartTexture(g, *limbTex, start, ctrl, end, startW, endW, isLeftArm ? 1.0f : -1.0f, articulated);
        g.Restore(lcs);
      }

      const auto& outerEdge = outlineOnLeft ? rightEdge : leftEdge;
      Pen op(colMul(lineCol, 0.72f), 1.25f);
      op.SetStartCap(LineCapRound); op.SetEndCap(LineCapRound); op.SetLineJoin(LineJoinRound);
      g.DrawLines(&op, outerEdge.data() + 3, (INT)outerEdge.size() - 4);
    }

    const auto& hiEdge = outlineOnLeft ? leftEdge : rightEdge;
    if (articulated) {
      const auto& inner = outlineOnLeft ? rightEdge : leftEdge;
      Pen edge(colMul(pal.crease,outlineAlpha*.81f),1.12f);
      edge.SetStartCap(LineCapRound); edge.SetEndCap(LineCapRound); edge.SetLineJoin(LineJoinRound);
      g.DrawLines(&edge,inner.data()+1,(INT)inner.size()-1);
    }
    int startIdx = articulated ? 1 : 2;
    int endIdx = articulated ? (int)hiEdge.size()-1 : (int)((hiEdge.size() - 1) * 0.68f);
    if (endIdx > startIdx) {
      Color sc = skin.colorpoint()
        ? colMul(lineCol, outlineAlpha * 0.78f)
        : colMul(pal.crease, outlineAlpha * 0.90f);
      Pen hp(sc, 1.35f);
      hp.SetStartCap(LineCapRound); hp.SetEndCap(LineCapRound); hp.SetLineJoin(LineJoinRound);
      g.DrawLines(&hp, hiEdge.data() + startIdx, endIdx - startIdx + 1);
    }
  }

  static void drawFloatingKeycaps(Gdiplus::Graphics& g, const CatPhysics& physics, bool flipped = false) {
    using namespace Gdiplus;
    FontFamily ff(L"Segoe UI");
    std::unique_ptr<FontFamily> chineseFont;
    bool hasChineseFont = false;
    StringFormat sf(StringFormat::GenericTypographic());
    sf.SetAlignment(StringAlignmentCenter);
    sf.SetLineAlignment(StringAlignmentCenter);
    sf.SetFormatFlags(sf.GetFormatFlags() | StringFormatFlagsNoClip);

    for (const auto& b : physics.floatingKeycaps) {
      float prog = b.age / b.lifetime;
      float scale = 1.0f;
      if (b.age < 0.09f) {
        scale = 0.72f + 0.38f * std::sin((b.age / 0.09f) * 3.14159f * 0.65f);
      } else if (b.age < 0.18f) {
        scale = 1.10f - 0.10f * ((b.age - 0.09f) / 0.09f);
      }

      float alphaF = prog < 0.62f ? 1.0f : std::max(0.0f, 1.0f - (prog - 0.62f) / 0.38f);
      BYTE a = (BYTE)(alphaF * 255.0f);
      if (a < 4) continue;

      size_t len = b.label.size();
      bool hasWide = !b.label.empty() && b.label[0] > 0x7F;
      const float w = b.isMouseBadge ? 38.0f
        : (len <= 1 ? (hasWide ? 26.0f : 23.0f) : (len == 2 ? (hasWide ? 34.0f : 30.0f) : 38.0f));
      const float h = b.isMouseBadge ? 24.0f : 22.0f;

      GraphicsState st = g.Save();
      g.TranslateTransform(b.position.x, b.position.y);
      g.RotateTransform(b.rotation * RadToDeg);
      g.ScaleTransform(flipped ? -scale : scale, scale);

      GraphicsPath basePath;
      addRoundedRect(basePath, -w * 0.5f, -h * 0.5f + 2.5f, w, h, 5.5f);
      fillPathC(g, Color((BYTE)(alphaF * 242), 38, 38, 43), basePath);

      GraphicsPath facePath;
      addRoundedRect(facePath, -w * 0.5f, -h * 0.5f, w, h, 5.2f);
      SolidBrush faceBrush(Color(a, 249, 248, 243));
      Pen facePen(Color(a, 41, 41, 46), 1.45f);
      g.FillPath(&faceBrush, &facePath);
      g.DrawPath(&facePen, &facePath);

      if (b.label == L"\u21B5") {
        Pen ep(Color(a, 31, 31, 36), 1.85f);
        ep.SetStartCap(LineCapRound); ep.SetEndCap(LineCapRound); ep.SetLineJoin(LineJoinRound);
        PointF shaft[3] = { PointF(5.2f, -3.4f), PointF(5.2f, 1.8f), PointF(-4.6f, 1.8f) };
        g.DrawLines(&ep, shaft, 3);
        PointF head[3] = { PointF(-1.6f, -1.1f), PointF(-5.0f, 1.8f), PointF(-1.6f, 4.7f) };
        g.DrawLines(&ep, head, 3);
      } else if (b.label == L"\u2423") {
        Pen sp(Color(a, 31, 31, 36), 1.85f);
        sp.SetStartCap(LineCapRound); sp.SetEndCap(LineCapRound); sp.SetLineJoin(LineJoinRound);
        PointF bracket[4] = { PointF(-5.5f, -0.5f), PointF(-5.5f, 3.0f), PointF(5.5f, 3.0f), PointF(5.5f, -0.5f) };
        g.DrawLines(&sp, bracket, 4);
      } else {
        if (b.isMouseBadge && hasWide && !chineseFont) {
          chineseFont = std::make_unique<FontFamily>(L"Microsoft YaHei UI");
          hasChineseFont = chineseFont->GetLastStatus() == Ok && chineseFont->IsStyleAvailable(FontStyleBold);
        }
        const auto* family = b.isMouseBadge && hasWide && hasChineseFont ? chineseFont.get() : &ff;
        Font font(family, b.isMouseBadge ? 12.0f : (len <= 1 ? 11.0f : 9.2f), FontStyleBold, UnitPixel);
        SolidBrush txtBrush(Color(a, 31, 31, 36));
        g.DrawString(b.label.c_str(), -1, &font, RectF(-w * 0.5f, -h * 0.5f, w, h), &sf, &txtBrush);
      }

      g.Restore(st);
    }
  }

  static void drawSparkles(Gdiplus::Graphics& g, const CatPhysics& physics, EyeColorTheme eyeTheme, bool flipped = false) {
    using namespace Gdiplus;
    Color baseCol = eyePrimary(eyeTheme);
    FontFamily ff(L"Segoe UI");

    for (const auto& sp : physics.sparkles) {
      float p = std::min(1.0f, sp.age / sp.lifetime);
      BYTE a = (BYTE)(std::sin(p * 3.14159f) * 215.0f);
      if (a < 4) continue;

      Color c(a, baseCol.GetR(), baseCol.GetG(), baseCol.GetB());
      if (sp.isSleepZ) {
        Font f(&ff, 11.0f + p * 3.0f, FontStyleBold, UnitPixel);
        SolidBrush sb(c);
        if (flipped) {
          RectF mZ;
          g.MeasureString(L"z", -1, &f, PointF(0.0f, 0.0f), &mZ);
          GraphicsState zs = g.Save();
          g.TranslateTransform(sp.position.x + mZ.Width * 0.5f, sp.position.y);
          g.ScaleTransform(-1.0f, 1.0f);
          g.DrawString(L"z", -1, &f, PointF(-mZ.Width * 0.5f, 0.0f), &sb);
          g.Restore(zs);
        } else {
          g.DrawString(L"z", -1, &f, PointF(sp.position.x, sp.position.y), &sb);
        }
      } else {
        float r = 3.5f + p * 1.5f;
        GraphicsState st = g.Save();
        g.TranslateTransform(sp.position.x, sp.position.y);
        GraphicsPath star;
        addQuadBezier(star, {0, -r}, {0.8f, -0.8f}, {r, 0});
        addQuadBezier(star, {r, 0}, {0.8f, 0.8f}, {0, r});
        addQuadBezier(star, {0, r}, {-0.8f, 0.8f}, {-r, 0});
        addQuadBezier(star, {-r, 0}, {-0.8f, -0.8f}, {0, -r});
        star.CloseFigure();
        fillPathC(g, c, star);
        g.Restore(st);
      }
    }
  }

  static void setRound(Gdiplus::Pen& p) {
    p.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    p.SetLineJoin(Gdiplus::LineJoinRound);
  }

  static Gdiplus::Color scaleAlpha(Gdiplus::Color c, float factor) {
    BYTE a = (BYTE)std::clamp((int)std::lround((float)c.GetA() * std::clamp(factor, 0.0f, 1.0f)), 0, 255);
    return Gdiplus::Color(a, c.GetR(), c.GetG(), c.GetB());
  }

  static Gdiplus::Color withColorAlpha(Gdiplus::Color c, float alpha01) {
    BYTE a = (BYTE)std::clamp((int)std::lround(std::clamp(alpha01, 0.0f, 1.0f) * 255.0f), 0, 255);
    return Gdiplus::Color(a, c.GetR(), c.GetG(), c.GetB());
  }

  static float lerpF(float a, float b, float t) {
    return a + (b - a) * t;
  }

  static Pt lerpPt(Pt a, Pt b, float t) {
    return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
  }

  static float smoothstep(float edge0, float edge1, float x) {
    float t = std::clamp((x - edge0) / std::max(0.0001f, edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
  }

  static Gdiplus::Color douniInkColor()   { return Gdiplus::Color(255, 38, 30, 24); }    // #261E18
  static Gdiplus::Color douniCreamColor() { return Gdiplus::Color(255, 246, 239, 230); } // #F6EFE6
  static Gdiplus::Color douniTaupeColor() { return Gdiplus::Color(255, 168, 147, 123); } // #A8937B
  static Gdiplus::Color douniIceIris()    { return Gdiplus::Color(255, 216, 239, 234); } // #D8EFEA
  static Gdiplus::Color douniV2Sclera()   { return Gdiplus::Color(255, 234, 235, 231); } // #EAEBE7

  // Equivalent to destination-in on the raised arm only. Fade the shoulder
  // into the coat without fading the cuff, the toes or the underlying face.
  static void featherArm(Gdiplus::Bitmap& layer, int bw, int bh, float x, float y, float w, float h,
                         const secretrig::Arm& arm) {
    using namespace Gdiplus;
    if (arm.feather <= .001f) return;
    const float dx = arm.wrist.x-arm.root.x, dy = arm.wrist.y-arm.root.y;
    const float d = std::hypot(dx,dy);
    if (d < 1) return;
    const float scale = arm.feather/(d*std::min(16.f,d*.54f));
    const float inc = w/bw*dx*scale;
    Rect bounds(0,0,bw,bh);
    BitmapData data{};
    if (layer.LockBits(&bounds,ImageLockModeRead|ImageLockModeWrite,PixelFormat32bppPARGB,&data) != Ok) return;
    for (int j = 0; j < bh; ++j) {
      auto* row = static_cast<BYTE*>(data.Scan0)+j*data.Stride;
      float t = ((x+.5f*w/bw-arm.root.x)*dx+(y+(j+.5f)*h/bh-arm.root.y)*dy)*scale;
      for (int i = 0; i < bw; ++i, t += inc, row += 4) {
        if (!row[3] || t >= arm.feather) continue;
        const auto alpha = int((1-arm.feather+std::max(0.f,t))*255+.5f);
        for (int k = 0; k < 4; ++k) row[k] = BYTE((row[k]*alpha+127)/255);
      }
    }
    layer.UnlockBits(&data);
  }

  template <typename Fn>
  static void drawWithRectLayerAlpha(Gdiplus::Graphics& g, float x, float y, float w, float h, float alpha, Fn&& drawFn,
                                     const secretrig::Arm* arm = nullptr) {
    using namespace Gdiplus;
    if (alpha <= 0.005f) return;
    if (alpha >= 0.995f && !arm) {
      drawFn(g);
      return;
    }
    Matrix mat;
    g.GetTransform(&mat);
    REAL m[6] = {};
    mat.GetElements(m);
    float sx = std::hypot(m[0], m[1]);
    float sy = std::hypot(m[2], m[3]);
    float ss = std::clamp(std::max(sx, sy), 0.35f, 3.0f);
    int bw = std::max(1, (int)std::ceil(w * ss));
    int bh = std::max(1, (int)std::ceil(h * ss));

    Bitmap* layerPtr = cachedScratchBitmap(bw, bh);
    if (!layerPtr || layerPtr->GetLastStatus() != Ok) {
      drawFn(g);
      return;
    }
    Bitmap& layer = *layerPtr;
    {
      Graphics lg(&layer);
      lg.Clear(Color(0, 0, 0, 0));
      lg.SetSmoothingMode(SmoothingModeAntiAlias);
      lg.SetPixelOffsetMode(PixelOffsetModeHighQuality);
      lg.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
      lg.ScaleTransform((float)bw / w, (float)bh / h);
      lg.TranslateTransform(-x, -y);
      drawFn(lg);
    }
    if (arm) {
      featherArm(layer,bw,bh,x,y,w,h,*arm);
      // A soft contact shadow under the wrist, confined to this transient layer.
      ColorMatrix shadow = {};
      shadow.m[3][3] = .043f*arm->curl;
      shadow.m[4][4] = 1;
      ImageAttributes attr;
      attr.SetColorMatrix(&shadow,ColorMatrixFlagsDefault,ColorAdjustTypeBitmap);
      for (float ox : {-2.f,.4f}) for (float oy : {-2.6f,-.2f})
        g.DrawImage(&layer,RectF(x+ox,y+oy,w,h),0.f,0.f,(REAL)bw,(REAL)bh,UnitPixel,&attr);
      g.DrawImage(&layer,RectF(x,y,w,h),0.f,0.f,(REAL)bw,(REAL)bh,UnitPixel);
      return;
    }
    ColorMatrix cm = { {
      { 1.0f, 0.0f, 0.0f, 0.0f,  0.0f },
      { 0.0f, 1.0f, 0.0f, 0.0f,  0.0f },
      { 0.0f, 0.0f, 1.0f, 0.0f,  0.0f },
      { 0.0f, 0.0f, 0.0f, alpha, 0.0f },
      { 0.0f, 0.0f, 0.0f, 0.0f,  1.0f }
    } };
    ImageAttributes ia;
    ia.SetColorMatrix(&cm, ColorMatrixFlagsDefault, ColorAdjustTypeBitmap);
    PointF dest[3] = {
      PointF(x, y),
      PointF(x + w, y),
      PointF(x, y + h)
    };
    g.DrawImage(&layer, dest, 3, 0.0f, 0.0f, (REAL)bw, (REAL)bh, UnitPixel, &ia);
  }

  template <typename Fn>
  static void drawWithLayerAlpha(Gdiplus::Graphics& g, float alpha, Fn&& drawFn) {
    drawWithRectLayerAlpha(g, 0.0f, 0.0f, CatPhysics::CanvasWidth, CatPhysics::CanvasHeight, alpha, std::forward<Fn>(drawFn));
  }

  static void fillClampedLinearGradient(
    Gdiplus::Graphics& g,
    const Gdiplus::GraphicsPath* path,
    const Gdiplus::RectF* rect,
    Gdiplus::PointF p0,
    Gdiplus::PointF p1,
    const Gdiplus::Color* cols,
    const Gdiplus::REAL* locs,
    INT count
  ) {
    using namespace Gdiplus;
    if (count <= 0) return;
    float dx = p1.X - p0.X;
    float dy = p1.Y - p0.Y;
    float span = std::hypot(dx, dy);
    if (span < 1.0f || count == 1) {
      SolidBrush sb(cols[count - 1]);
      if (path) g.FillPath(&sb, path);
      else if (rect && rect->Width > 0.0f && rect->Height > 0.0f) g.FillRectangle(&sb, *rect);
      return;
    }
    float ux = dx / span, uy = dy / span;
    constexpr float pad = 1200.0f;
    float total = span + 2.0f * pad;
    PointF gStart(p0.X - ux * pad, p0.Y - uy * pad);
    PointF gEnd(p1.X + ux * pad, p1.Y + uy * pad);

    std::vector<Color> extCols((size_t)count + 2);
    std::vector<REAL> extPos((size_t)count + 2);
    extCols[0] = cols[0];
    extPos[0] = 0.0f;
    for (INT i = 0; i < count; ++i) {
      extCols[(size_t)i + 1] = cols[i];
      float lp = (pad + span * std::clamp((float)locs[i], 0.0f, 1.0f)) / total;
      extPos[(size_t)i + 1] = std::clamp(lp, extPos[(size_t)i], 1.0f);
    }
    extCols[(size_t)count + 1] = cols[count - 1];
    extPos[(size_t)count + 1] = 1.0f;

    LinearGradientBrush brush(gStart, gEnd, extCols.front(), extCols.back());
    brush.SetWrapMode(WrapModeTileFlipXY);
    brush.SetInterpolationColors(extCols.data(), extPos.data(), count + 2);
    if (path) g.FillPath(&brush, path);
    else if (rect && rect->Width > 0.0f && rect->Height > 0.0f) g.FillRectangle(&brush, *rect);
  }

  static void fillPartGradient(
    Gdiplus::Graphics& g,
    const Gdiplus::GraphicsPath* path,
    Gdiplus::PointF p0,
    Gdiplus::PointF p1,
    const SkinPartGradient& pg
  ) {
    using namespace Gdiplus;
    float stop = std::clamp(pg.stop, 0.1f, 0.9f);
    Color cols[3] = { col(pg.from), col(pg.to), col(pg.to) };
    REAL locs[3] = { 0.0f, stop, 1.0f };
    fillClampedLinearGradient(g, path, nullptr, p0, p1, cols, locs, 3);
  }

  static void addRoundedQuadPath(Gdiplus::GraphicsPath& p, Pt tl, Pt tr, Pt br, Pt bl, float radius) {
    using namespace Gdiplus;
    const Pt v[4] = { tl, tr, br, bl };
    Pt a[4], b[4];
    PointF c1[4], c2[4];
    for (int i = 0; i < 4; ++i) {
      Pt prev = v[(i + 3) & 3];
      Pt cur  = v[i];
      Pt next = v[(i + 1) & 3];
      float d1x = prev.x - cur.x, d1y = prev.y - cur.y;
      float d2x = next.x - cur.x, d2y = next.y - cur.y;
      float l1 = std::max(0.001f, std::hypot(d1x, d1y));
      float l2 = std::max(0.001f, std::hypot(d2x, d2y));
      float u1x = d1x / l1, u1y = d1y / l1;
      float u2x = d2x / l2, u2y = d2y / l2;
      float dot = std::clamp(u1x * u2x + u1y * u2y, -0.999f, 0.999f);
      float halfTheta = 0.5f * std::acos(dot);
      float tanHalf = std::max(0.20f, std::tan(halfTheta));
      float t = std::min(radius / tanHalf, std::min(l1, l2) * 0.45f);
      float actualR = t * tanHalf;
      float sweep = 3.14159265f - 2.0f * halfTheta;
      float h = (4.0f / 3.0f) * std::tan(sweep * 0.25f) * actualR;
      a[i] = { cur.x + u1x * t, cur.y + u1y * t };
      b[i] = { cur.x + u2x * t, cur.y + u2y * t };
      c1[i] = PointF(a[i].x - u1x * h, a[i].y - u1y * h);
      c2[i] = PointF(b[i].x - u2x * h, b[i].y - u2y * h);
    }
    for (int i = 0; i < 4; ++i) {
      if (i > 0) p.AddLine(PointF(b[i - 1].x, b[i - 1].y), PointF(a[i].x, a[i].y));
      p.AddBezier(PointF(a[i].x, a[i].y), c1[i], c2[i], PointF(b[i].x, b[i].y));
    }
    p.CloseFigure();
  }

  static void drawRadialGlow(Gdiplus::Graphics& g, Pt center, float radius, Gdiplus::Color color) {
    using namespace Gdiplus;
    if (radius < 1.0f || color.GetA() == 0) return;
    GraphicsPath gp;
    gp.AddEllipse(center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);
    PathGradientBrush pgb(&gp);
    pgb.SetCenterPoint(PointF(center.x, center.y));
    pgb.SetCenterColor(color);
    Color surr[1] = { Color(0, color.GetR(), color.GetG(), color.GetB()) };
    INT cnt = 1;
    pgb.SetSurroundColors(surr, &cnt);
    g.FillPath(&pgb, &gp);
  }

  static void addDouniMochiOvalPath(Gdiplus::GraphicsPath& p, float cx, float cy, float rx, float ry,
                   float kx = 0.63f, float ky = 0.60f) {
    using namespace Gdiplus;
    PointF top(cx, cy - ry);
    PointF right(cx + rx, cy);
    PointF bot(cx, cy + ry);
    PointF left(cx - rx, cy);
    p.AddBezier(top,   PointF(cx + rx * kx, cy - ry), PointF(cx + rx, cy - ry * ky), right);
    p.AddBezier(right, PointF(cx + rx, cy + ry * ky), PointF(cx + rx * kx, cy + ry), bot);
    p.AddBezier(bot,   PointF(cx - rx * kx, cy + ry), PointF(cx - rx, cy + ry * ky), left);
    p.AddBezier(left,  PointF(cx - rx, cy - ry * ky), PointF(cx - rx * kx, cy - ry), top);
    p.CloseFigure();
  }

  struct V2PoseOverride {
    float leftPose = 0.0f;
    float rightPose = 0.0f;
    float mouseBlend = 0.0f;
  };

  static Gdiplus::Bitmap* getBeagleAtlasBitmap() {
    static Gdiplus::Bitmap* bmp = []() -> Gdiplus::Bitmap* {
      std::vector<uint8_t> png = beagle_atlas::decodePng();
      if (png.empty()) return nullptr;
      HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, png.size());
      if (!hMem) return nullptr;
      void* ptr = GlobalLock(hMem);
      if (ptr) { std::memcpy(ptr, png.data(), png.size()); GlobalUnlock(hMem); }
      IStream* stream = nullptr;
      if (FAILED(CreateStreamOnHGlobal(hMem, TRUE, &stream)) || !stream) { GlobalFree(hMem); return nullptr; }
      Gdiplus::Bitmap* out = Gdiplus::Bitmap::FromStream(stream);
      stream->Release();
      if (!out || out->GetLastStatus() != Gdiplus::Ok) { delete out; return nullptr; }
      return out;
    }();
    return bmp;
  }

  static void drawBeagleSprite(Gdiplus::Graphics& g, Gdiplus::Bitmap* atlas, beagle_atlas::SpriteId id,
                float cx, float cy, float sc, float rotRad = 0.0f, bool flipX = false) {
    if (!atlas) return;
    const beagle_atlas::Rect& r = beagle_atlas::kRects[id];
    float dw = r.w * sc, dh = r.h * sc;
    Gdiplus::GraphicsState st = g.Save();
    g.TranslateTransform(cx, cy);
    if (rotRad != 0.0f) g.RotateTransform(rotRad * 57.29578f);
    if (flipX) g.ScaleTransform(-1.0f, 1.0f);
    g.DrawImage(atlas, Gdiplus::RectF(-dw * 0.5f, -dh * 0.5f, dw, dh),
          (Gdiplus::REAL)r.x, (Gdiplus::REAL)r.y, (Gdiplus::REAL)r.w, (Gdiplus::REAL)r.h, Gdiplus::UnitPixel);
    g.Restore(st);
  }

  static void drawBeagleScene(Gdiplus::Graphics& g, const CatPhysics& physics, const SkinSpec& skin,
                const KeyboardSkinSpec& kbSkin, const CatSettings& settings, bool peek = false) {
    using namespace Gdiplus;
    using namespace beagle_atlas;
    EyeColorTheme eyeTheme = settings.eyeTheme;
    float scruff = std::clamp(physics.scruffDrag.value, 0.0f, 1.0f);
    float scruffS = smoothstep(0.0f, 1.0f, scruff);
    float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    float sleepVal = std::max(lie, physics.sleepiness > 0.48f ? std::min(1.0f, (physics.sleepiness - 0.48f) / 0.35f) : 0.0f);
    float sleepS = smoothstep(0.0f, 1.0f, sleepVal) * (1.0f - scruffS);
    float anger = std::clamp(physics.angerIntensity.value, 0.0f, 1.0f);
    float happy = std::max(physics.petHeadIntensity, physics.petBodyIntensity);
    float t = physics.time;
    float breath = std::sin(t * 2.3f) * 1.6f;
    float seatX = CatPhysics::SeatAnchor.x + physics.bodyShiftX.value;

    constexpr float deskV2Scale = 0.405f;
    float deskTx = 14.0f + physics.bodyShiftX.value;
    constexpr float deskTy = 22.0f;

    bool useDefaultRetroGrey = (kbSkin.id == "builtin:0");
    Color kbDeckColor     = useDefaultRetroGrey ? Color(255, 185, 187, 187) : col(kbSkin.deck);
    Color kbBevelColor    = useDefaultRetroGrey ? Color(255, 155, 157, 156) : col(kbSkin.base);
    Color kbKeyColor      = useDefaultRetroGrey ? Color(255, 178, 180, 179) : col(kbSkin.key);
    Color kbAccentColor   = useDefaultRetroGrey ? Color(255, 168, 170, 169) : col(kbSkin.accent);
    Color mouseBodyColor  = useDefaultRetroGrey ? Color(255, 190, 192, 192) : col(kbSkin.mouseBody);
    Color mouseWheelColor = useDefaultRetroGrey ? Color(255,  92,  89,  87) : col(kbSkin.wheel);
    Color baseGlow        = useDefaultRetroGrey ? Color(255, 255, 214,  61) : eyeGlow(eyeTheme);
    Color glowBaseColor   = (anger > 0.05f)
      ? blendColor(baseGlow, Color(255, 255, 87, 36), std::min(0.88f, anger * 0.88f))
      : baseGlow;
    Color ink = skin.palette.outline.set ? col(skin.palette.outline) : douniInkColor();
    constexpr float catLW = 10.8f;
    constexpr float kbLW = 12.6f;

    float impY = std::clamp(physics.kbImpactY.value, -0.4f, 1.3f);
    float impT = std::clamp(physics.kbImpactTilt.value, -0.9f, 0.9f);
    float leftPose = std::clamp(physics.douniLeftRaise.value, -1.08f, 1.08f);
    float rightPose = std::clamp(physics.douniRightRaise.value, -1.08f, 1.08f);
    float mouseBlend = std::clamp(physics.douniMouseBlend.value, 0.0f, 1.0f);

    Pt mouseCenter = {
      168.0f + physics.mouseOffset.point().x * 5.2f,
      286.0f + physics.mouseOffset.point().y * 4.5f
    };
    float mousePress = std::max(physics.mousePressLeft.value, std::max(physics.mousePressRight.value, physics.mousePressMiddle.value));

    auto drawV2DeskOnly = [&](float alpha, float dropY) {
      if (alpha <= 0.01f) return;
      drawWithRectLayerAlpha(g, 0.0f, 0.0f, 360.0f, 320.0f, alpha, [&](Graphics& lg) {
        GraphicsState gs = lg.Save();
        lg.TranslateTransform(deskTx, deskTy + dropY);
        lg.ScaleTransform(deskV2Scale, deskV2Scale);
        drawDouniComicMouse(lg, mouseCenter, physics.mousePressLeft.value, physics.mousePressRight.value,
                  mouseBodyColor, kbBevelColor, mouseWheelColor, glowBaseColor, ink, catLW, physics.mousePressMiddle.value);
        drawDouniV2Keyboard(lg, physics, kbDeckColor, kbBevelColor, kbKeyColor, kbAccentColor, glowBaseColor,
                  settings.keyboardMarquee, ink, kbLW, impY, impT);
        lg.Restore(gs);
      });
    };

    Gdiplus::Bitmap* atlas = getBeagleAtlasBitmap();
    if (!atlas) { if (!peek && scruffS < 0.50f) drawV2DeskOnly(1.0f, 0.0f); return; }

    const float S = 0.56f;
    const float SB = 1.48f;
    float gazeX = std::clamp(physics.eyeGaze.point().x, -1.0f, 1.0f) * 4.5f;
    float gazeY = std::clamp(physics.eyeGaze.point().y, -1.0f, 1.0f) * 3.5f;
    bool blinking = physics.blinkProgress() > 0.55f;

    auto drawFace = [&](Graphics& lg, float hx, float hy, float sc, int mode) {
      float gx = gazeX * sc, gy = gazeY * sc;
      if (mode == 3) {
        drawBeagleSprite(lg, atlas, SP_EYE_CLOSED, hx - 42*sc, hy + 24*sc, sc);
        drawBeagleSprite(lg, atlas, SP_EYE_CLOSED, hx + 26*sc, hy + 28*sc, sc, 0, true);
        drawBeagleSprite(lg, atlas, SP_NOSE, hx - 12*sc, hy + 46*sc, sc);
        float bubSc = sc * (0.88f + 0.18f * std::sin(t * 2.2f));
        drawBeagleSprite(lg, atlas, SP_BUBBLE, hx + 5*sc, hy + 54*sc, bubSc);
        return;
      }
      if (blinking && mode != 2 && mode != 4) {
        drawBeagleSprite(lg, atlas, SP_EYE_CLOSED, hx - 40*sc, hy + 22*sc, sc);
        drawBeagleSprite(lg, atlas, SP_EYE_CLOSED, hx + 26*sc, hy + 26*sc, sc, 0, true);
        drawBeagleSprite(lg, atlas, SP_NOSE, hx - 10*sc, hy + 44*sc, sc);
        return;
      }
      if (mode == 2) {
        drawBeagleSprite(lg, atlas, SP_ANGRY_FRAME_R, hx - 38*sc, hy + 18*sc, sc);
        drawBeagleSprite(lg, atlas, SP_ANGRY_FRAME_L, hx + 28*sc, hy + 24*sc, sc);
        drawBeagleSprite(lg, atlas, SP_PUPIL_L, hx - 38*sc + gx*0.6f, hy + 22*sc + gy*0.6f, sc);
        drawBeagleSprite(lg, atlas, SP_PUPIL_R, hx + 28*sc + gx*0.6f, hy + 28*sc + gy*0.6f, sc);
        drawBeagleSprite(lg, atlas, SP_NOSE, hx - 10*sc, hy + 46*sc, sc);
        float pulse = 1.0f + std::sin(t * 14.0f) * 0.10f;
        drawBeagleSprite(lg, atlas, SP_ANGER_MARK, hx + 36*sc, hy - 44*sc, sc * pulse);
        drawBeagleSprite(lg, atlas, SP_SWEAT, hx - 44*sc, hy - 36*sc, sc);
        return;
      }
      drawBeagleSprite(lg, atlas, SP_EYE_FRAME_L, hx - 38*sc, hy + 16*sc, sc);
      drawBeagleSprite(lg, atlas, SP_EYE_FRAME_R, hx + 28*sc, hy + 22*sc, sc);
      drawBeagleSprite(lg, atlas, SP_PUPIL_L, hx - 38*sc + gx, hy + 18*sc + gy, sc);
      drawBeagleSprite(lg, atlas, SP_PUPIL_R, hx + 28*sc + gx, hy + 24*sc + gy, sc);
      if (mode == 1) {
        drawBeagleSprite(lg, atlas, SP_EYE_HI, hx - 36*sc + gx*0.5f, hy + 12*sc + gy*0.5f, sc);
        drawBeagleSprite(lg, atlas, SP_EYE_HI, hx + 30*sc + gx*0.5f, hy + 18*sc + gy*0.5f, sc);
        drawBeagleSprite(lg, atlas, SP_BLUSH, hx - 60*sc, hy + 44*sc, sc);
        drawBeagleSprite(lg, atlas, SP_BLUSH, hx + 42*sc, hy + 48*sc, sc);
      } else if (mode == 4) {
        drawBeagleSprite(lg, atlas, SP_LIFT_EYE_HI, hx - 36*sc + gx*0.4f, hy + 16*sc + gy*0.4f, sc);
        drawBeagleSprite(lg, atlas, SP_LIFT_EYE_HI, hx + 30*sc + gx*0.4f, hy + 22*sc + gy*0.4f, sc);
        drawBeagleSprite(lg, atlas, SP_SWEAT, hx - 44*sc, hy - 36*sc, sc);
      }
      drawBeagleSprite(lg, atlas, SP_NOSE, hx - 10*sc, hy + 44*sc, sc);
    };

    if (!peek && scruffS > 0.35f) {
      drawV2DeskOnly(1.0f - smoothstep(0.0f, 0.48f, scruffS), scruffS * 28.0f);
      float swing = std::clamp(physics.scruffSwing.value, -0.5f, 0.5f);
      float hx = seatX - 10.0f + swing * 18.0f;
      float hy = 132.0f + std::sin(t * 3.0f) * 3.5f;
      float wag = std::sin(t * 11.0f) * 0.24f;
      float legSwing = std::sin(t * 7.5f) * 0.18f + swing * 0.45f;
      GraphicsState st = g.Save();
      g.TranslateTransform(hx, hy);
      g.RotateTransform(swing * 0.25f * 57.29578f);
      drawBeagleSprite(g, atlas, SP_LIFT_TAIL, 124*S, -34*S, S, wag);
      drawBeagleSprite(g, atlas, SP_LIFT_HIND_PAW, 82*S, 86*S, S, -legSwing * 0.8f);
      drawBeagleSprite(g, atlas, SP_LIFT_BODY, 34*S, 26*S, S);
      drawBeagleSprite(g, atlas, SP_LIFT_FRONT_PAW, -52*S, 92*S, S, legSwing);
      drawBeagleSprite(g, atlas, SP_LIFT_FRONT_PAW, 18*S, 100*S, S, -legSwing * 0.9f);
      drawBeagleSprite(g, atlas, SP_EAR_L, -74*S, 12*S, S, -swing * 0.35f + std::sin(t * 5.0f) * 0.05f);
      drawBeagleSprite(g, atlas, SP_HEAD, 0, 0, S);
      drawFace(g, 0, 0, S, physics.isMeetingOvertime ? 2 : 4);
      drawBeagleSprite(g, atlas, SP_EAR_R, 86*S, 22*S, S, -swing * 0.35f - std::sin(t * 5.0f) * 0.05f);
      g.Restore(st);
      if (physics.musicIntensity > 0.01f) drawMeetingHeadphones(g, { hx, hy }, physics, eyeTheme, skin);
      return;
    }
    if (peek || sleepS > 0.45f) {
      if (!peek) {
        drawV2DeskOnly(1.0f - smoothstep(0.45f, 0.80f, sleepS),
               smoothstep(0.45f, 0.80f, sleepS) * 34.0f);
      }
      const float slAlpha = peek ? 1.0f : smoothstep(0.45f, 0.65f, sleepS);
      float hx = seatX - 24.0f + (peek ? physics.headYaw.value * 4.5f : 0.0f);
      float hy = 178.0f + breath * 0.7f + (peek ? physics.headPitch.value * 3.0f : 0.0f);
      drawWithRectLayerAlpha(g, 0.0f, 0.0f, 360.0f, 320.0f, slAlpha, [&](Graphics& lg) {
        drawBeagleSprite(lg, atlas, SP_SLEEP_TAIL, hx + 158*S, hy + 44*S, S, std::sin(t * 1.8f) * 0.08f);
        drawBeagleSprite(lg, atlas, SP_SLEEP_HIND_PAW, hx + 104*S, hy + 68*S, S);
        drawBeagleSprite(lg, atlas, SP_SLEEP_BODY, hx + 54*S, hy + 22*S + breath * 0.35f, S);
        GraphicsState hst = lg.Save();
        if (peek && std::fabs(physics.headTilt.value) > 0.002f) {
          lg.TranslateTransform(hx, hy);
          lg.RotateTransform(physics.headTilt.value * 0.45f * 57.29578f);
          lg.TranslateTransform(-hx, -hy);
        }
        drawBeagleSprite(lg, atlas, SP_SLEEP_EAR_L, hx - 68*S, hy + 12*S, S);
        drawBeagleSprite(lg, atlas, SP_SLEEP_FRONT_PAW, hx - 74*S, hy + 72*S, S);
        drawBeagleSprite(lg, atlas, SP_HEAD, hx, hy, S);
        const int awakeFace = physics.isMeetingOvertime ? 2 : (happy > 0.22f ? 1 : 0);
        drawFace(lg, hx, hy, S, peek ? awakeFace : 3);
        drawBeagleSprite(lg, atlas, SP_SLEEP_EAR_R, hx + 70*S, hy + 18*S, S);
        lg.Restore(hst);
        drawBeagleSprite(lg, atlas, SP_SLEEP_FRONT_PAW, hx + 18*S, hy + 74*S, S);
      });
      if (physics.musicIntensity > 0.01f) drawMeetingHeadphones(g, { hx, hy }, physics, eyeTheme, skin);
      return;
    }

    auto drawBeagleV2Paw = [&](Pt sh, Pt tip) {
      float dx = tip.x - sh.x, dy = tip.y - sh.y;
      float dist = std::max(60.0f, std::hypot(dx, dy));
      float lenScale = std::clamp(dist / (104.0f * SB), 0.76f, 1.62f);
      float angle = std::atan2(dy, dx);
      GraphicsState ps = g.Save();
      g.TranslateTransform(tip.x, tip.y);
      g.RotateTransform((angle - 3.14159265f) * 57.29578f);
      g.ScaleTransform(lenScale, 1.0f);
      drawBeagleSprite(g, atlas, SP_PAW, 52.0f * SB, 0.0f, SB);
      g.Restore(ps);
    };

    float angerShakeX = (anger > 0.08f) ? std::sin(t * 42.0f) * 3.2f * anger : 0.0f;
    float headBobY = std::fabs(leftPose - rightPose) * 2.5f + breath * 1.4f + impY * 5.2f + anger * 5.0f;
    float headTiltRad = -rightPose * 0.010f + leftPose * 0.012f + physics.headTilt.value * 0.10f + impT * 0.014f;
    float earBob = std::sin(t * 2.3f - 0.5f) * 0.03f + (leftPose - rightPose) * 0.04f;
    int faceMode = anger > 0.32f ? 2 : (happy > 0.22f ? 1 : 0);

    GraphicsState v2st = g.Save();
    g.TranslateTransform(deskTx, deskTy);
    g.ScaleTransform(deskV2Scale, deskV2Scale);

    drawDouniComicMouse(g, mouseCenter, physics.mousePressLeft.value, physics.mousePressRight.value,
              mouseBodyColor, kbBevelColor, mouseWheelColor, glowBaseColor, ink, catLW, physics.mousePressMiddle.value);

    {
      GraphicsState hs = g.Save();
      g.TranslateTransform(582.0f + angerShakeX, 248.0f + headBobY);
      g.RotateTransform(headTiltRad * 57.29578f);
      drawBeagleSprite(g, atlas, SP_BODY, 14*SB, 92*SB, SB);
      drawBeagleSprite(g, atlas, SP_EAR_L, -74*SB, 12*SB, SB, earBob);
      drawBeagleSprite(g, atlas, SP_HEAD, 0, 0, SB);
      drawFace(g, 0, 0, SB, faceMode);
      drawBeagleSprite(g, atlas, SP_EAR_R, 86*SB, 22*SB, SB, -earBob);
      g.Restore(hs);
    }

    drawDouniV2Keyboard(g, physics, kbDeckColor, kbBevelColor, kbKeyColor, kbAccentColor, glowBaseColor,
              settings.keyboardMarquee, ink, kbLW, impY, impT);

    Pt lTarget = { physics.douniLeftKeyTarget.point().x + impT * 10.0f, physics.douniLeftKeyTarget.point().y + impY * 8.5f };
    Pt leftToolTarget = Pt{ mouseCenter.x + 10.0f, mouseCenter.y - 2.0f + mousePress * 8.0f };
    Pt lIdleSh = { 468.0f, 344.0f }, lIdleTip = { 242.0f, 346.0f };
    Pt lSlamSh = { 468.0f, 350.0f }, lSlamTip = lTarget;
    Pt lHighSh = { 468.0f, 302.0f }, lHighTip = { 258.0f, 248.0f };
    Pt lMouseSh = { 468.0f, 326.0f }, lMouseTip = leftToolTarget;
    float lTypT = std::clamp(std::fabs(leftPose), 0.0f, 1.05f);
    Pt lTypSh = leftPose >= 0.0f ? lerpPt(lIdleSh, lHighSh, lTypT) : lerpPt(lIdleSh, lSlamSh, lTypT);
    Pt lTypTip = leftPose >= 0.0f ? lerpPt(lIdleTip, lHighTip, lTypT) : lerpPt(lIdleTip, lSlamTip, lTypT);
    Pt lSh = mouseBlend > 0.01f ? lerpPt(lTypSh, lMouseSh, mouseBlend) : lTypSh;
    Pt lTip = mouseBlend > 0.01f ? lerpPt(lTypTip, lMouseTip, mouseBlend) : lTypTip;
    drawBeagleV2Paw(lSh, lTip);

    Pt rTarget = { physics.douniRightKeyTarget.point().x + impT * 10.0f, physics.douniRightKeyTarget.point().y + impY * 8.5f };
    Pt rIdleSh = { 616.0f, 374.0f }, rIdleTip = { 410.0f, 368.0f };
    Pt rSlamSh = { 604.0f, 372.0f }, rSlamTip = rTarget;
    Pt rHighSh = { 622.0f, 356.0f }, rHighTip = { 422.0f, 294.0f };
    float rTypT = std::clamp(std::fabs(rightPose), 0.0f, 1.05f);
    Pt rSh = rightPose >= 0.0f ? lerpPt(rIdleSh, rHighSh, rTypT) : lerpPt(rIdleSh, rSlamSh, rTypT);
    Pt rTip = rightPose >= 0.0f ? lerpPt(rIdleTip, rHighTip, rTypT) : lerpPt(rIdleTip, rSlamTip, rTypT);
    drawBeagleV2Paw(rSh, rTip);

    g.Restore(v2st);
    if (physics.musicIntensity > 0.01f) {
      drawMeetingHeadphones(g, { deskTx + (582.0f + angerShakeX) * deskV2Scale, deskTy + (248.0f + headBobY) * deskV2Scale }, physics, eyeTheme, skin);
    }
  }

  static void drawDouniScene(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    const KeyboardSkinSpec& kbSkin,
    EyeColorTheme eyeTheme,
    bool marquee,
    bool flipped = false
  ) {
    using namespace Gdiplus;
    float scruff = std::clamp(physics.scruffDrag.value, 0.0f, 1.0f);
    float scruffS = smoothstep(0.0f, 1.0f, scruff);
    float loafRaw = std::clamp(physics.douniLoafBlend.value, 0.0f, 1.0f);
    float loafS = smoothstep(0.0f, 1.0f, loafRaw);

    if (scruff > 0.02f) {
      float deskFade = 1.0f - smoothstep(0.0f, 0.48f, scruffS);
      if (deskFade > 0.01f && loafS < 0.85f) {
        drawWithLayerAlpha(g, deskFade * (1.0f - loafS), [&](Graphics& lg) {
          GraphicsState s = lg.Save();
          lg.TranslateTransform(0.0f, scruffS * 28.0f);
          drawDouniV2InCanvas(lg, physics, skin, kbSkin, eyeTheme, marquee, 0.0f);
          lg.Restore(s);
        });
      }
      if (deskFade > 0.01f && loafS > 0.02f) {
        drawWithLayerAlpha(g, deskFade * loafS, [&](Graphics& lg) {
          GraphicsState s = lg.Save();
          lg.TranslateTransform(0.0f, scruffS * 20.0f);
          drawDouniV1LoafInCanvas(lg, physics, skin, eyeTheme, 1.0f, flipped);
          lg.Restore(s);
        });
      }
      GraphicsState ds = g.Save();
      g.TranslateTransform((1.0f - scruffS) * 40.0f * (1.0f - loafS), (1.0f - scruffS) * 30.0f);
      drawVideo1DragCatInCanvas(g, physics, skin, eyeTheme, scruff);
      g.Restore(ds);
      return;
    }

    if (loafS < 0.99f) {
      drawDouniV2InCanvas(g, physics, skin, kbSkin, eyeTheme, marquee, loafS);
    }

    if (loafS > 0.01f) {
      drawDouniV1LoafInCanvas(g, physics, skin, eyeTheme, loafS, flipped);
    }
  }

  static void drawDouniV1LoafInCanvas(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    EyeColorTheme eyeTheme,
    float loafMorph = 1.0f,
    bool flipped = false
  ) {
    using namespace Gdiplus;
    float m = std::clamp(loafMorph, 0.0f, 1.0f);
    float alpha = smoothstep(0.36f, 0.56f, m);
    if (alpha <= 0.01f) return;
    float arrive = smoothstep(0.30f, 0.64f, m);
    float settlePhase = std::clamp((m - 0.52f) / 0.48f, 0.0f, 1.0f);
    float bounce = std::sin(settlePhase * 3.14159265f) * 0.08f * (1.0f - settlePhase * 0.35f);

    drawWithLayerAlpha(g, alpha, [&](Graphics& lg) {
      GraphicsState st = lg.Save();
      constexpr float scale = 0.345f;
      float tx = 20.0f + physics.bodyShiftX.value + (1.0f - arrive) * 26.0f;
      float ty = 46.0f - (1.0f - arrive) * 14.0f;
      float pivotX = tx + 440.0f * scale;
      float pivotY = ty + 616.0f * scale;
      float sx = 0.94f + 0.06f * arrive + bounce;
      float sy = 1.08f - 0.08f * arrive - bounce * 1.15f;
      lg.TranslateTransform(pivotX, pivotY);
      lg.ScaleTransform(sx, sy);
      lg.TranslateTransform(-pivotX, -pivotY);
      lg.TranslateTransform(tx, ty);
      lg.ScaleTransform(scale, scale);
      drawDouniV1LoafInSpace(lg, physics, skin, eyeTheme, true, flipped);
      lg.Restore(st);
    });
  }

  static void drawVideo1DragCatInCanvas(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    EyeColorTheme eyeTheme,
    float lift
  ) {
    using namespace Gdiplus;
    float liftS = smoothstep(0.0f, 1.0f, lift);
    float startleTarget = 0.0f;
    if (physics.isScruffDragging_) {
      if (physics.scruffHoldTime < 0.14f) {
        startleTarget = 1.0f;
      } else {
        startleTarget = std::max(0.0f, 1.0f - (physics.scruffHoldTime - 0.14f) / 0.07f);
      }
    } else {
      startleTarget = (physics.scruffDropTimer > 0.01f) ? std::min(1.0f, physics.scruffDropTimer / 0.12f) : 1.0f;
    }
    float swing = std::clamp(physics.scruffSwing.value * 0.38f, -0.32f, 0.32f) + std::sin(physics.time * 4.6f) * 0.055f * (1.0f - startleTarget);

    drawWithLayerAlpha(g, smoothstep(0.0f, 0.22f, lift), [&](Graphics& lg) {
      GraphicsState st = lg.Save();
      constexpr float scale = 0.330f;
      float tx = 24.0f + physics.bodyShiftX.value - physics.scruffSwing.value * 14.0f;
      float ty = 68.0f - liftS * 22.0f + physics.scruffSwingY.value * 8.0f + std::sin(physics.time * 3.8f) * 2.5f * (1.0f - startleTarget);
      lg.TranslateTransform(tx, ty);
      lg.ScaleTransform(scale, scale);
      drawVideo1DragInSpace(lg, physics, skin, eyeTheme, startleTarget, swing);
      lg.Restore(st);
    });
  }

  static void drawDouniV2InCanvas(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    const KeyboardSkinSpec& kbSkin,
    EyeColorTheme eyeTheme,
    bool marquee,
    float loafMorph = 0.0f
  ) {
    using namespace Gdiplus;
    GraphicsState st = g.Save();
    constexpr float scale = 0.405f;
    float tx = 14.0f + physics.bodyShiftX.value;
    float ty = 22.0f;
    g.TranslateTransform(tx, ty);
    g.ScaleTransform(scale, scale);
    drawDouniV2InSpace(g, physics, skin, kbSkin, eyeTheme, marquee, true, nullptr, loafMorph);
    g.Restore(st);
  }

  static void drawDouniV1LoafInSpace(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    EyeColorTheme eyeTheme,
    bool showStatusAccents = true,
    bool flipped = false,
    bool peek = false
  ) {
    using namespace Gdiplus;
    Color ink = skin.palette.outline.set ? col(skin.palette.outline) : douniInkColor();
    Color cream = col(skin.palette.body);
    Color taupe = skin.palette.points.set ? col(skin.palette.points) : col(skin.palette.paws);
    constexpr float lw = 13.2f;

    bool isPet = showStatusAccents && (physics.petHeadIntensity > 0.12f || physics.petBodyIntensity > 0.22f);
    bool isSleep = showStatusAccents && physics.sleepiness > 0.45f && !isPet;
    float petAmt = isPet ? std::max(physics.petHeadIntensity, physics.petBodyIntensity) : 0.0f;
    float breathWave = showStatusAccents ? std::sin(physics.time * (isSleep ? 1.7f : 2.3f)) : 0.0f;
    float squishY = 1.0f - petAmt * 0.065f + breathWave * (isSleep ? 0.028f : 0.015f);
    float squishX = 1.0f + petAmt * 0.032f - breathWave * (isSleep ? 0.014f : 0.008f);
    float purrShiftX = isPet ? std::sin(physics.time * 13.0f) * 4.5f * petAmt : 0.0f;

    GraphicsState st = g.Save();
    g.TranslateTransform(440.0f + purrShiftX, 616.0f);
    g.ScaleTransform(squishX, squishY);
    g.TranslateTransform(-440.0f, -616.0f);

    Pen inkPen(ink, lw);
    setRound(inkPen);
    SolidBrush taupeBrush(taupe);
    SolidBrush creamBrush(cream);

    GraphicsPath backPaw, backDome, leftPaw, rightPaw, loafHeadRim;
    backPaw.AddBezier(786.0f, 492.0f, 852.0f, 472.0f, 898.0f, 506.0f, 896.0f, 554.0f);
    backPaw.AddBezier(896.0f, 554.0f, 894.0f, 590.0f, 866.0f, 602.0f, 830.0f, 598.0f);
    backPaw.AddBezier(830.0f, 598.0f, 802.0f, 596.0f, 784.0f, 588.0f, 778.0f, 576.0f);
    backPaw.CloseFigure();

    backDome.AddBezier(338.0f, 318.0f, 400.0f, 282.0f, 486.0f, 272.0f, 562.0f, 274.0f);
    backDome.AddBezier(562.0f, 274.0f, 702.0f, 278.0f, 836.0f, 368.0f, 838.0f, 492.0f);
    backDome.AddBezier(838.0f, 492.0f, 840.0f, 562.0f, 790.0f, 594.0f, 708.0f, 594.0f);
    backDome.AddLine(708.0f, 594.0f, 340.0f, 590.0f);
    backDome.CloseFigure();

    leftPaw.AddBezier(118.0f, 478.0f, 54.0f, 474.0f, 8.0f, 506.0f, 8.0f, 554.0f);
    leftPaw.AddBezier(8.0f, 554.0f, 8.0f, 590.0f, 38.0f, 600.0f, 86.0f, 598.0f);
    leftPaw.AddLine(86.0f, 598.0f, 158.0f, 594.0f);
    leftPaw.CloseFigure();

    rightPaw.AddBezier(542.0f, 586.0f, 540.0f, 534.0f, 576.0f, 506.0f, 632.0f, 508.0f);
    rightPaw.AddBezier(632.0f, 508.0f, 688.0f, 508.0f, 724.0f, 538.0f, 724.0f, 588.0f);
    rightPaw.AddBezier(724.0f, 588.0f, 724.0f, 626.0f, 682.0f, 636.0f, 632.0f, 635.0f);
    rightPaw.AddBezier(632.0f, 635.0f, 578.0f, 634.0f, 544.0f, 622.0f, 542.0f, 586.0f);
    rightPaw.CloseFigure();

    addV1UnifiedHeadWithEarsPath(loafHeadRim, 380.0f, 472.0f, 292.0f, 144.0f, 165.0f, 0.0f);
    if (whiteOutlineEnabled()) {
      Pen rimPen(blackOutline(), lw + 10.6f);
      setRound(rimPen);
      g.DrawPath(&rimPen, &backPaw);
      g.DrawPath(&rimPen, &backDome);
      g.DrawPath(&rimPen, &leftPaw);
      g.DrawPath(&rimPen, &loafHeadRim);
      g.DrawPath(&rimPen, &rightPaw);
    }

    {
      g.FillPath(&taupeBrush, &backPaw);
      g.DrawPath(&inkPen, &backPaw);
      Pen toePen(ink, lw * 0.88f);
      setRound(toePen);
      g.DrawLine(&toePen, 844.0f, 574.0f, 855.0f, 594.0f);
      g.DrawLine(&toePen, 872.0f, 562.0f, 884.0f, 580.0f);
    }

    {
      g.FillPath(&creamBrush, &backDome);
      g.DrawPath(&inkPen, &backDome);
    }

    {
      g.FillPath(&taupeBrush, &leftPaw);
      g.DrawPath(&inkPen, &leftPaw);
      Pen toePen(ink, lw * 0.90f);
      setRound(toePen);
      g.DrawLine(&toePen, 50.0f, 564.0f, 50.0f, 596.0f);
      g.DrawLine(&toePen, 90.0f, 562.0f, 90.0f, 596.0f);
    }

    drawV1UnifiedHeadAndEars(
      g, 380.0f, 472.0f, 292.0f, 144.0f, 165.0f, 0.0f,
      cream, taupe, ink, lw,
      { 376.0f, 474.0f }, 98.0f, 78.0f,
      isPet ? 0.34f * petAmt : 0.0f
    );

    if (peek && (!isPet || physics.isMeetingOvertime)) {
      const float anger = std::clamp(physics.angerIntensity.value, 0.0f, 1.0f);
      const Pt gaze = physics.eyeGaze.point();
      drawV2BobaEye(g, {254.0f, 466.0f}, 55.0f, true, gaze.x, gaze.y,
             physics.blinkProgress(), 0.0f, 0.0f, 0.0f, anger, cream, ink, lw);
      drawV2BobaEye(g, {493.0f, 474.0f}, 55.0f, false, gaze.x, gaze.y,
             physics.blinkProgress(), 0.0f, 0.0f, 0.0f, anger, cream, ink, lw);
      if (anger > 0.14f) {
        drawDouniAngerVein(g, {494.0f, 364.0f}, 1.2f, smoothstep(0.14f, 0.55f, anger));
      }
    } else {
      Pen eyePen(ink, lw * 1.10f);
      setRound(eyePen);
      GraphicsPath lEye, rEye;
      addQuadBezier(lEye, { 174.0f, 452.0f }, { 264.0f, 453.0f }, { 334.0f, 488.0f });
      addQuadBezier(rEye, { 410.0f, 490.0f }, { 486.0f, 456.0f }, { 576.0f, 462.0f });
      g.DrawPath(&eyePen, &lEye);
      g.DrawPath(&eyePen, &rEye);
    }

    {
      g.FillPath(&taupeBrush, &rightPaw);
      g.DrawPath(&inkPen, &rightPaw);
      Pen toePen(ink, lw * 0.90f);
      setRound(toePen);
      g.DrawLine(&toePen, 591.0f, 596.0f, 591.0f, 632.0f);
      g.DrawLine(&toePen, 636.0f, 598.0f, 636.0f, 633.0f);
    }

    {
      Pen wPen(ink, lw * 0.95f);
      setRound(wPen);
      g.DrawLine(&wPen,  69.0f, 259.0f, 110.0f, 326.0f);
      g.DrawLine(&wPen,  46.0f, 307.0f,  89.0f, 341.0f);
      g.DrawLine(&wPen, 614.0f, 318.0f, 636.0f, 286.0f);
      g.DrawLine(&wPen, 642.0f, 328.0f, 665.0f, 298.0f);
    }

    if (showStatusAccents && physics.musicIntensity > 0.01f) {
      drawMeetingHeadphones(g, {380.0f, 472.0f}, physics, eyeTheme, skin, {6.3f, 4.6f});
    }
    g.Restore(st);

    if (isPet) {
      float phase = std::fmod(physics.time * 1.4f, 1.0f);
      if (phase < 0.0f) phase += 1.0f;
      float hy = 152.0f - phase * 62.0f;
      float hx = 684.0f + std::sin(physics.time * 3.2f) * 16.0f;
      float alpha = std::min(1.0f, (1.0f - phase) * 1.6f) * std::min(1.0f, petAmt * 1.4f);
      drawComicHeart(g, { hx, hy }, 32.0f, alpha, ink);
    } else if (isSleep) {
      for (int i = 0; i < 2; ++i) {
        float p = std::fmod(physics.time * 0.45f + (float)i * 0.5f, 1.0f);
        if (p < 0.0f) p += 1.0f;
        float zx = 668.0f + p * 74.0f + std::sin(p * 5.0f) * 12.0f;
        float zy = 218.0f - p * 112.0f;
        float alpha = std::sin(p * 3.14159265f) * std::min(1.0f, physics.sleepiness * 1.3f);
        float sz = 24.0f + p * 18.0f;
        drawComicZ(g, { zx, zy }, sz, alpha, ink, flipped);
      }
    }
  }

  static void drawVideo1DragInSpace(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    EyeColorTheme eyeTheme,
    float startle,
    float swing
  ) {
    using namespace Gdiplus;
    (void)physics;
    float s = std::clamp(startle, 0.0f, 1.0f);
    bool isDouni = (skin.renderStyle == SkinRenderStyle::Douni);
    bool isBlackRim = isClassicBlackRim(skin);

    Color bodyColor = isDouni ? douniCreamColor() : col(skin.palette.body);
    Color earOuterColor = isDouni ? douniTaupeColor() : col(skin.palette.earOuter);
    bool hasEarInner = !isDouni && skin.palette.earInner.set;
    Color earInnerColor = hasEarInner ? col(skin.palette.earInner) : Color(0, 0, 0, 0);
    Color pointColor = isDouni ? douniTaupeColor() : (skin.palette.points.set ? col(skin.palette.points) : col(skin.palette.earOuter));
    Color legColor = isDouni ? douniTaupeColor() : col(skin.palette.paws);
    Color tailColor = isDouni ? douniTaupeColor() : col(skin.palette.tail);
    Color inkColor = isDouni
      ? (skin.palette.outline.set ? col(skin.palette.outline) : douniInkColor())
      : (isBlackRim ? Color(255, 10, 10, 10)
       : (skin.colorpoint() ? Color(255, 69, 54, 43)
         : (skin.palette.outline.set ? col(skin.palette.outline) : Color(255, 41, 36, 31))));
    Color toeInkColor = isBlackRim ? Color(87, 217, 217, 217) : inkColor;
    float lw = isDouni ? 13.5f : (isBlackRim ? 7.5f : 10.2f);
    float whiteRimW = lw + 11.0f;

    float headCX = lerpF(400.0f, 380.0f, s);
    float headCY = lerpF(236.0f, 333.0f, s);
    constexpr float headRX = 292.0f;
    float headRY = lerpF(148.0f, 149.0f, s);
    float headTopY = headCY - headRY;
    float earShiftX = headCX - 380.0f;
    float earTipY = headTopY - 164.0f;

    GraphicsPath headPath, backPath;
    addV1UnifiedHeadWithEarsPath(headPath, headCX, headCY, headRX, headRY, earTipY, earShiftX);
    addV1DragBackPath(backPath, s);

    GraphicsPath tailFill, tailStroke;
    buildV1DragTailPaths(tailFill, tailStroke, s, swing);
    GraphicsPath backLeftFill, backLeftStroke;
    buildV1DragBackLeftLegPaths(backLeftFill, backLeftStroke, s, swing);
    GraphicsPath backRightFill, backRightStroke;
    buildV1DragBackRightLegPaths(backRightFill, backRightStroke, s, swing);
    GraphicsPath frontLeftFill, frontLeftStroke;
    buildV1DragFrontLeftLegPaths(frontLeftFill, frontLeftStroke, s, swing);
    GraphicsPath frontRightFill, frontRightStroke;
    buildV1DragFrontRightLegPaths(frontRightFill, frontRightStroke, s, swing);

    if (whiteOutlineEnabled()) {
      Pen rimPen(blackOutline(), whiteRimW);
      setRound(rimPen);
      if (s < 0.45f) g.DrawPath(&rimPen, &tailStroke);
      g.DrawPath(&rimPen, &backLeftStroke);
      g.DrawPath(&rimPen, &backRightStroke);
      g.DrawPath(&rimPen, &backPath);
      g.DrawPath(&rimPen, &frontLeftStroke);
      g.DrawPath(&rimPen, &frontRightStroke);
      g.DrawPath(&rimPen, &headPath);
    }

    if (s < 0.85f) {
      float tailAlpha = 1.0f - smoothstep(0.45f, 0.85f, s);
      if (tailAlpha > 0.01f) {
        if (isDouni || skin.colorpoint()) {
          Color cols[2] = { scaleAlpha(bodyColor, tailAlpha), scaleAlpha(tailColor, tailAlpha) };
          REAL locs[2] = { 0.0f, 1.0f };
          fillClampedLinearGradient(g, &tailFill, nullptr, PointF(0.0f, 225.0f), PointF(0.0f, 325.0f), cols, locs, 2);
        } else {
          fillPathC(g, scaleAlpha(tailColor, tailAlpha), tailFill);
        }
        Pen tPen(scaleAlpha(inkColor, tailAlpha), lw);
        setRound(tPen);
        g.DrawPath(&tPen, &tailStroke);
      }
    }

    std::vector<std::pair<Pt, Pt>> blToes;
    if (s > 0.85f) {
      blToes.push_back({ { lerpF(576.0f, 338.0f, s), lerpF(456.0f, 578.0f, s) },
               { lerpF(574.0f, 332.0f, s), lerpF(472.0f, 598.0f, s) } });
      blToes.push_back({ { lerpF(594.0f, 360.0f, s), lerpF(458.0f, 580.0f, s) },
               { lerpF(592.0f, 354.0f, s), lerpF(472.0f, 600.0f, s) } });
    }
    drawV1Limb(g, backLeftFill, backLeftStroke, bodyColor, legColor,
         lerpF(404.0f, 515.0f, s), lerpF(440.0f, 560.0f, s),
         isDouni || skin.colorpoint(), inkColor, toeInkColor, lw, blToes);

    {
      fillPathC(g, bodyColor, backPath);
      if (!isDouni) {
        GraphicsState bs = g.Save();
        g.SetClip(&backPath, CombineModeIntersect);
        drawV1SkinBackMarkings(g, skin, s);
        g.Restore(bs);
      }
      Pen bp(inkColor, lw);
      setRound(bp);
      g.DrawPath(&bp, &backPath);
    }

    {
      Pt brPivot = { lerpF(710.0f, 810.0f, s), lerpF(345.0f, 470.0f, s) };
      float brAng = swing * (1.0f - s);
      std::vector<std::pair<Pt, Pt>> brToes = {
        { v1RotatePoint({ lerpF(684.0f, 808.0f, s), lerpF(452.0f, 574.0f, s) }, brPivot, brAng),
         v1RotatePoint({ lerpF(682.0f, 818.0f, s), lerpF(485.0f, 600.0f, s) }, brPivot, brAng) },
        { v1RotatePoint({ lerpF(712.0f, 838.0f, s), lerpF(455.0f, 566.0f, s) }, brPivot, brAng),
         v1RotatePoint({ lerpF(710.0f, 850.0f, s), lerpF(486.0f, 592.0f, s) }, brPivot, brAng) }
      };
      drawV1Limb(g, backRightFill, backRightStroke, bodyColor, legColor,
           lerpF(330.0f, 468.0f, s), lerpF(405.0f, 540.0f, s),
           isDouni || skin.colorpoint(), inkColor, toeInkColor, lw, brToes);
    }

    {
      Pt flPivot = { lerpF(276.0f, 198.0f, s), lerpF(352.0f, 430.0f, s) };
      float flAng = swing * (1.0f - s);
      std::vector<std::pair<Pt, Pt>> flToes = {
        { v1RotatePoint({ lerpF(272.0f, 108.0f, s), lerpF(516.0f, 566.0f, s) }, flPivot, flAng),
         v1RotatePoint({ lerpF(272.0f, 102.0f, s), lerpF(552.0f, 598.0f, s) }, flPivot, flAng) },
        { v1RotatePoint({ lerpF(304.0f, 146.0f, s), lerpF(514.0f, 570.0f, s) }, flPivot, flAng),
         v1RotatePoint({ lerpF(304.0f, 142.0f, s), lerpF(548.0f, 601.0f, s) }, flPivot, flAng) }
      };
      drawV1Limb(g, frontLeftFill, frontLeftStroke, bodyColor, legColor,
           lerpF(354.0f, 432.0f, s), lerpF(420.0f, 498.0f, s),
           isDouni || skin.colorpoint(), inkColor, toeInkColor, lw, flToes);
    }
    {
      Pt frPivot = { lerpF(514.0f, 586.0f, s), lerpF(362.0f, 442.0f, s) };
      float frAng = swing * (1.0f - s);
      std::vector<std::pair<Pt, Pt>> frToes = {
        { v1RotatePoint({ lerpF(478.0f, 598.0f, s), lerpF(532.0f, 592.0f, s) }, frPivot, frAng),
         v1RotatePoint({ lerpF(478.0f, 598.0f, s), lerpF(568.0f, 626.0f, s) }, frPivot, frAng) },
        { v1RotatePoint({ lerpF(510.0f, 636.0f, s), lerpF(534.0f, 590.0f, s) }, frPivot, frAng),
         v1RotatePoint({ lerpF(510.0f, 638.0f, s), lerpF(568.0f, 624.0f, s) }, frPivot, frAng) }
      };
      drawV1Limb(g, frontRightFill, frontRightStroke, bodyColor, legColor,
           lerpF(366.0f, 448.0f, s), lerpF(436.0f, 516.0f, s),
           isDouni || skin.colorpoint(), inkColor, toeInkColor, lw, frToes);
    }

    if (isDouni) {
      drawV1UnifiedHeadAndEars(
        g, headCX, headCY, headRX, headRY, earTipY, earShiftX,
        bodyColor, pointColor, inkColor, lw,
        { headCX - 8.0f, headCY + lerpF(-12.0f, 0.0f, s) }, 88.0f, 78.0f, 0.0f
      );
    } else {
      drawV1DouniEar(g, true, headTopY + 8.0f, earTipY, earShiftX, earOuterColor, inkColor, lw, false, hasEarInner, earInnerColor);
      drawV1DouniEar(g, false, headTopY + 8.0f, earTipY, earShiftX, earOuterColor, inkColor, lw, false, hasEarInner, earInnerColor);
      fillPathC(g, bodyColor, headPath);
      GraphicsState hs = g.Save();
      g.SetClip(&headPath, CombineModeIntersect);
      drawV1SkinHeadMarkings(g, skin, headCX, headCY, headRX, headRY);
      g.Restore(hs);
      Pen hp(inkColor, lw);
      setRound(hp);
      g.DrawPath(&hp, &headPath);
    }

    Color irisColor = isDouni
      ? douniIceIris()
      : blendColor(skin.palette.iris.set ? col(skin.palette.iris) : eyePrimary(eyeTheme), Color(255, 255, 255, 255), 0.28f);
    Pt leftEyeCenter  = { lerpF(273.0f, 268.0f, s), lerpF(223.0f, 324.0f, s) };
    Pt rightEyeCenter = { lerpF(510.0f, 501.0f, s), lerpF(222.0f, 324.0f, s) };
    float eyeRX = lerpF(87.0f, 89.0f, s);
    float eyeRY = lerpF(91.0f, 84.0f, s);
    if (physics.scruffDizzyIntensity.value > 0.28f) {
      for (int side = 0; side < 2; ++side) {
        Pt ec = (side == 0) ? leftEyeCenter : rightEyeCenter;
        float er = (side == 0) ? eyeRX : (eyeRX + 2.0f);
        fillEllipseC(g, Color(246, 250, 250, 245), ec.x - er, ec.y - eyeRY, er * 2.0f, eyeRY * 2.0f);
        Pen ep(inkColor, lw * 0.94f);
        setRound(ep);
        g.DrawEllipse(&ep, ec.x - er, ec.y - eyeRY, er * 2.0f, eyeRY * 2.0f);
        Pen sp(inkColor, lw * 0.72f);
        setRound(sp);
        PointF pts[45];
        float spin = physics.dizzyPhase * (side == 0 ? 1.0f : -1.0f);
        float maxR = std::min(er, eyeRY) * 0.78f;
        for (int i = 0; i <= 44; ++i) {
          float t = (float)i / 44.0f;
          float theta = spin + t * 3.1415926f * 4.4f;
          float rad = t * maxR;
          pts[i] = PointF(ec.x + std::cos(theta) * rad, ec.y + std::sin(theta) * rad);
        }
        g.DrawLines(&sp, pts, 45);
      }
    } else {
      drawV1WateryEye(g, leftEyeCenter, eyeRX, eyeRY, true, irisColor, inkColor, lw, s, isBlackRim);
      drawV1WateryEye(g, rightEyeCenter, eyeRX + 2.0f, eyeRY, false, irisColor, inkColor, lw, s, isBlackRim);
    }

    if (!isDouni && !isBlackRim && !skin.colorpoint()) {
      Color noseC = skin.palette.nose.set ? col(skin.palette.nose) : Color(235, 230, 143, 148);
      SolidBrush nb(noseC);
      float ny = headCY + lerpF(44.0f, 52.0f, s);
      g.FillEllipse(&nb, headCX - 14.0f, ny - 9.0f, 28.0f, 18.0f);
    }

    {
      Pen wPen(isBlackRim ? Color(230, 235, 235, 235) : inkColor, lw * 0.92f);
      setRound(wPen);
      if (s < 0.5f) {
        g.DrawLine(&wPen, 84.0f,  18.0f, 132.0f,  92.0f);
        g.DrawLine(&wPen, 62.0f,  74.0f, 108.0f, 108.0f);
      } else {
        g.DrawLine(&wPen, 56.0f, 168.0f, 118.0f, 184.0f);
        g.DrawLine(&wPen, 62.0f, 222.0f, 106.0f, 214.0f);
      }
    }
    if (physics.musicIntensity > 0.01f) {
      drawMeetingHeadphones(g, {headCX, headCY}, physics, eyeTheme, skin, {6.3f, 4.6f});
    }
  }

  static Pt v1RotatePoint(Pt pt, Pt pivot, float angle) {
    float dx = pt.x - pivot.x, dy = pt.y - pivot.y;
    float c = std::cos(angle), s = std::sin(angle);
    return { pivot.x + dx * c - dy * s, pivot.y + dx * s + dy * c };
  }

  static void addV1UnifiedHeadWithEarsPath(
    Gdiplus::GraphicsPath& p,
    float headCX, float headCY, float headRX, float headRY,
    float earTipY, float shiftX
  ) {
    using namespace Gdiplus;
    float headTopY = headCY - headRY;
    Pt leftEarOut  = { headCX - headRX * 0.709f, headCY - headRY * 0.903f };
    Pt leftEarTip  = { 284.0f + shiftX, earTipY };
    Pt leftEarIn   = { 339.0f + shiftX, headTopY };
    Pt rightEarIn  = { 399.0f + shiftX, headTopY };
    Pt rightEarTip = { 460.0f + shiftX, earTipY };
    Pt rightEarOut = { headCX + headRX * 0.640f, headCY - headRY * 0.945f };
    float cheekY   = headCY - headRY * 0.021f;
    Pt rightCheek  = { headCX + headRX * 1.000f, cheekY };
    Pt chin        = { headCX, headCY + headRY * 1.007f };
    Pt leftCheek   = { headCX - headRX * 1.002f, cheekY };

    p.AddBezier(PointF(leftEarOut.x, leftEarOut.y),
          PointF(202.0f + shiftX, lerpF(leftEarOut.y, earTipY, 0.345f)),
          PointF(214.0f + shiftX, lerpF(leftEarOut.y, earTipY, 0.853f)),
          PointF(leftEarTip.x, leftEarTip.y));
    p.AddBezier(PointF(leftEarTip.x, leftEarTip.y),
          PointF(350.0f + shiftX, lerpF(leftEarIn.y, earTipY, 0.897f)),
          PointF(329.0f + shiftX, lerpF(leftEarIn.y, earTipY, 0.320f)),
          PointF(leftEarIn.x, leftEarIn.y));
    addQuadBezier(p, leftEarIn, { 369.0f + shiftX, headTopY - 1.0f }, rightEarIn);
    p.AddBezier(PointF(rightEarIn.x, rightEarIn.y),
          PointF(416.0f + shiftX, lerpF(rightEarIn.y, earTipY, 0.308f)),
          PointF(403.0f + shiftX, lerpF(rightEarIn.y, earTipY, 0.856f)),
          PointF(rightEarTip.x, rightEarTip.y));
    p.AddBezier(PointF(rightEarTip.x, rightEarTip.y),
          PointF(529.0f + shiftX, lerpF(rightEarOut.y, earTipY, 0.876f)),
          PointF(539.0f + shiftX, lerpF(rightEarOut.y, earTipY, 0.344f)),
          PointF(rightEarOut.x, rightEarOut.y));
    p.AddBezier(PointF(rightEarOut.x, rightEarOut.y),
          PointF(headCX + headRX * 0.838f, headCY - headRY * 0.818f),
          PointF(headCX + headRX * 1.020f, headCY - headRY * 0.470f),
          PointF(rightCheek.x, rightCheek.y));
    p.AddBezier(PointF(rightCheek.x, rightCheek.y),
          PointF(headCX + headRX * 0.976f, headCY + headRY * 0.924f),
          PointF(headCX + headRX * 0.352f, headCY + headRY * 1.054f),
          PointF(chin.x, chin.y));
    p.AddBezier(PointF(chin.x, chin.y),
          PointF(headCX - headRX * 0.346f, headCY + headRY * 1.009f),
          PointF(headCX - headRX * 0.972f, headCY + headRY * 0.927f),
          PointF(leftCheek.x, leftCheek.y));
    p.AddBezier(PointF(leftCheek.x, leftCheek.y),
          PointF(headCX - headRX * 1.014f, headCY - headRY * 0.419f),
          PointF(headCX - headRX * 0.866f, headCY - headRY * 0.720f),
          PointF(leftEarOut.x, leftEarOut.y));
    p.CloseFigure();
  }

  static void drawV1UnifiedHeadAndEars(
    Gdiplus::Graphics& g,
    float headCX, float headCY, float headRX, float headRY,
    float earTipY, float shiftX,
    Gdiplus::Color cream, Gdiplus::Color taupe, Gdiplus::Color ink, float lw,
    Pt muzzleCenter, float muzzleRX, float muzzleRY, float petBlushAlpha
  ) {
    using namespace Gdiplus;
    float headTopY = headCY - headRY;
    GraphicsPath unified;
    addV1UnifiedHeadWithEarsPath(unified, headCX, headCY, headRX, headRY, earTipY, shiftX);

    fillPathC(g, cream, unified);

    {
      GraphicsState cs = g.Save();
      g.SetClip(&unified, CombineModeIntersect);

      Color earCols[3] = { taupe, taupe, Color(0, cream.GetR(), cream.GetG(), cream.GetB()) };
      REAL earLocs[3] = { 0.0f, 0.78f, 1.0f };
      float bandH = std::max(1.0f, (headTopY + 34.0f) - (earTipY - 12.0f));
      RectF leftBand(145.0f + shiftX, earTipY - 12.0f, 205.0f, bandH);
      fillClampedLinearGradient(g, nullptr, &leftBand, PointF(260.0f + shiftX, earTipY), PointF(260.0f + shiftX, headTopY + 28.0f), earCols, earLocs, 3);
      RectF rightBand(390.0f + shiftX, earTipY - 12.0f, 205.0f, bandH);
      fillClampedLinearGradient(g, nullptr, &rightBand, PointF(470.0f + shiftX, earTipY), PointF(470.0f + shiftX, headTopY + 28.0f), earCols, earLocs, 3);

      drawSoftTaupePatch(g, muzzleCenter, muzzleRX, muzzleRY, taupe, 0.78f);

      if (petBlushAlpha > 0.01f) {
        SolidBrush blush(Color((BYTE)std::clamp((int)std::lround(petBlushAlpha * 255.0f), 0, 255), 255, 143, 153));
        g.FillEllipse(&blush, 158.0f + shiftX, headCY + 14.0f, 74.0f, 34.0f);
        g.FillEllipse(&blush, 514.0f + shiftX, headCY + 14.0f, 74.0f, 34.0f);
      }
      g.Restore(cs);
    }

    Pen inkPen(ink, lw);
    setRound(inkPen);
    g.DrawPath(&inkPen, &unified);

    drawV1EarTufts(g, true, headTopY + 12.0f, shiftX, ink, lw);
    drawV1EarTufts(g, false, headTopY + 12.0f, shiftX, ink, lw);
  }

  static void addV1EarOpenPath(Gdiplus::GraphicsPath& p, bool isLeft, float baseY, float tipY, float shiftX) {
    using namespace Gdiplus;
    if (isLeft) {
      p.AddBezier(PointF(171.0f + shiftX, baseY + 14.0f),
            PointF(204.0f + shiftX, lerpF(baseY, tipY, 0.56f)),
            PointF(242.0f + shiftX, tipY),
            PointF(278.0f + shiftX, tipY));
      p.AddBezier(PointF(278.0f + shiftX, tipY),
            PointF(318.0f + shiftX, tipY),
            PointF(338.0f + shiftX, lerpF(baseY, tipY, 0.48f)),
            PointF(342.0f + shiftX, baseY + 4.0f));
    } else {
      p.AddBezier(PointF(398.0f + shiftX, baseY + 4.0f),
            PointF(402.0f + shiftX, lerpF(baseY, tipY, 0.48f)),
            PointF(420.0f + shiftX, tipY),
            PointF(455.0f + shiftX, tipY));
      p.AddBezier(PointF(455.0f + shiftX, tipY),
            PointF(496.0f + shiftX, tipY),
            PointF(536.0f + shiftX, lerpF(baseY, tipY, 0.56f)),
            PointF(568.0f + shiftX, baseY + 14.0f));
    }
  }

  static void drawV1EarTufts(Gdiplus::Graphics& g, bool isLeft, float baseY, float shiftX, Gdiplus::Color ink, float lw) {
    using namespace Gdiplus;
    Pen pen(ink, lw * 0.85f);
    setRound(pen);
    if (isLeft) {
      g.DrawLine(&pen, 256.0f + shiftX, baseY - 6.0f, 248.0f + shiftX, baseY - 34.0f);
      g.DrawLine(&pen, 282.0f + shiftX, baseY - 7.0f, 274.0f + shiftX, baseY - 48.0f);
      g.DrawLine(&pen, 306.0f + shiftX, baseY - 6.0f, 300.0f + shiftX, baseY - 66.0f);
    } else {
      g.DrawLine(&pen, 434.0f + shiftX, baseY - 6.0f, 441.0f + shiftX, baseY - 66.0f);
      g.DrawLine(&pen, 460.0f + shiftX, baseY - 7.0f, 469.0f + shiftX, baseY - 48.0f);
      g.DrawLine(&pen, 486.0f + shiftX, baseY - 6.0f, 500.0f + shiftX, baseY - 34.0f);
    }
  }

  static void drawV1DouniEar(
    Gdiplus::Graphics& g, bool isLeft, float baseY, float tipY, float shiftX,
    Gdiplus::Color fill, Gdiplus::Color ink, float lw, bool drawTufts,
    bool hasInnerFill, Gdiplus::Color innerFill
  ) {
    using namespace Gdiplus;
    GraphicsPath closedPath, openPath;
    addV1EarOpenPath(openPath, isLeft, baseY, tipY, shiftX);
    addV1EarOpenPath(closedPath, isLeft, baseY, tipY, shiftX);
    closedPath.CloseFigure();

    fillPathC(g, fill, closedPath);
    if (hasInnerFill) {
      GraphicsState cs = g.Save();
      g.SetClip(&closedPath, CombineModeIntersect);
      GraphicsPath ip;
      if (isLeft) {
        addQuadBezier(ip, { 212.0f + shiftX, baseY + 6.0f }, { 234.0f + shiftX, lerpF(baseY, tipY, 0.45f) }, { 274.0f + shiftX, tipY + 42.0f });
        addQuadBezier(ip, { 274.0f + shiftX, tipY + 42.0f }, { 312.0f + shiftX, lerpF(baseY, tipY, 0.40f) }, { 320.0f + shiftX, baseY + 6.0f });
      } else {
        addQuadBezier(ip, { 420.0f + shiftX, baseY + 6.0f }, { 428.0f + shiftX, lerpF(baseY, tipY, 0.40f) }, { 458.0f + shiftX, tipY + 42.0f });
        addQuadBezier(ip, { 458.0f + shiftX, tipY + 42.0f }, { 504.0f + shiftX, lerpF(baseY, tipY, 0.45f) }, { 528.0f + shiftX, baseY + 6.0f });
      }
      ip.CloseFigure();
      fillPathC(g, innerFill, ip);
      g.Restore(cs);
    }
    Pen pen(ink, lw);
    setRound(pen);
    g.DrawPath(&pen, &openPath);
    if (drawTufts) {
      drawV1EarTufts(g, isLeft, baseY, shiftX, ink, lw);
    }
  }

  static void drawSoftTaupePatch(Gdiplus::Graphics& g, Pt center, float rx, float ry, Gdiplus::Color color, float solidStop = 0.72f) {
    using namespace Gdiplus;
    rx = std::max(1.0f, rx);
    ry = std::max(1.0f, ry);
    GraphicsPath ep;
    ep.AddEllipse(center.x - rx, center.y - ry, rx * 2.0f, ry * 2.0f);
    PathGradientBrush pgb(&ep);
    pgb.SetCenterPoint(PointF(center.x, center.y));
    Color cols[3] = {
      Color(0, color.GetR(), color.GetG(), color.GetB()),
      scaleAlpha(color, 0.96f),
      color
    };
    REAL pos[3] = {
      0.0f,
      std::clamp(1.0f - solidStop, 0.02f, 0.98f),
      1.0f
    };
    pgb.SetInterpolationColors(cols, pos, 3);
    g.FillPath(&pgb, &ep);
  }

  static void drawV1Limb(
    Gdiplus::Graphics& g,
    const Gdiplus::GraphicsPath& fillPath,
    const Gdiplus::GraphicsPath& strokePath,
    Gdiplus::Color topColor,
    Gdiplus::Color pawColor,
    float gradientTopY,
    float gradientBotY,
    bool useGradient,
    Gdiplus::Color ink,
    Gdiplus::Color toeInk,
    float lw,
    const std::vector<std::pair<Pt, Pt>>& toes
  ) {
    using namespace Gdiplus;
    if (useGradient) {
      Color cols[2] = { topColor, pawColor };
      REAL locs[2] = { 0.0f, 1.0f };
      fillClampedLinearGradient(g, &fillPath, nullptr, PointF(0.0f, gradientTopY), PointF(0.0f, gradientBotY), cols, locs, 2);
    } else {
      fillPathC(g, pawColor, fillPath);
    }
    Pen pen(ink, lw);
    setRound(pen);
    g.DrawPath(&pen, &strokePath);
    if (!toes.empty()) {
      Pen tPen(toeInk, lw * 0.88f);
      setRound(tPen);
      for (const auto& seg : toes) {
        g.DrawLine(&tPen, seg.first.x, seg.first.y, seg.second.x, seg.second.y);
      }
    }
  }

  static void addV1DragBackPath(Gdiplus::GraphicsPath& p, float s) {
    using namespace Gdiplus;
    PointF p0(lerpF(346.0f, 352.0f, s), lerpF( 88.0f, 178.0f, s));
    PointF p1(lerpF(548.0f, 580.0f, s), lerpF( -6.0f, 124.0f, s));
    PointF p2(lerpF(765.0f, 836.0f, s), lerpF(236.0f, 442.0f, s));
    PointF p3(lerpF(624.0f, 720.0f, s), lerpF(414.0f, 540.0f, s));
    PointF p4(lerpF(282.0f, 276.0f, s), lerpF(388.0f, 524.0f, s));
    p.AddBezier(p0, PointF(lerpF(418.0f, 420.0f, s), lerpF( 14.0f, 134.0f, s)), PointF(lerpF(488.0f, 514.0f, s), lerpF(-10.0f, 120.0f, s)), p1);
    p.AddBezier(p1, PointF(lerpF(672.0f, 744.0f, s), lerpF(  6.0f, 172.0f, s)), PointF(lerpF(768.0f, 838.0f, s), lerpF(112.0f, 304.0f, s)), p2);
    p.AddBezier(p2, PointF(lerpF(764.0f, 834.0f, s), lerpF(348.0f, 526.0f, s)), PointF(lerpF(708.0f, 782.0f, s), lerpF(412.0f, 542.0f, s)), p3);
    p.AddBezier(p3, PointF(lerpF(512.0f, 558.0f, s), lerpF(418.0f, 536.0f, s)), PointF(lerpF(378.0f, 362.0f, s), lerpF(404.0f, 528.0f, s)), p4);
    p.CloseFigure();
  }

  static void buildV1DragTailPaths(Gdiplus::GraphicsPath& closed, Gdiplus::GraphicsPath& open, float s, float swing) {
    using namespace Gdiplus;
    Pt pivot = { 754.0f, 222.0f };
    float ang = swing * 1.18f * (1.0f - s);
    auto pt = [&](float x, float y) -> PointF {
      Pt r = v1RotatePoint({ x, y }, pivot, ang);
      return PointF(r.x, r.y);
    };
    auto build = [&](GraphicsPath& gp) {
      gp.AddBezier(pt(726.0f, 224.0f), pt(730.0f, 326.0f), pt(722.0f, 444.0f), pt(724.0f, 520.0f));
      gp.AddBezier(pt(724.0f, 520.0f), pt(726.0f, 554.0f), pt(744.0f, 568.0f), pt(764.0f, 566.0f));
      gp.AddBezier(pt(764.0f, 566.0f), pt(790.0f, 564.0f), pt(804.0f, 540.0f), pt(804.0f, 504.0f));
      gp.AddBezier(pt(804.0f, 504.0f), pt(806.0f, 390.0f), pt(796.0f, 286.0f), pt(766.0f, 212.0f));
    };
    build(open);
    build(closed);
    closed.CloseFigure();
  }

  static void buildV1DragBackLeftLegPaths(Gdiplus::GraphicsPath& closed, Gdiplus::GraphicsPath& open, float s, float swing) {
    using namespace Gdiplus;
    Pt pivot = { lerpF(590.0f, 368.0f, s), lerpF(404.0f, 524.0f, s) };
    float ang = swing * 0.9f * (1.0f - s);
    auto lp = [&](Pt a, Pt b) -> PointF {
      Pt r = v1RotatePoint(lerpPt(a, b, s), pivot, ang);
      return PointF(r.x, r.y);
    };
    auto build = [&](GraphicsPath& gp) {
      PointF p0 = lp({ 568.0f, 404.0f }, { 318.0f, 524.0f });
      PointF p1 = lp({ 586.0f, 474.0f }, { 350.0f, 602.0f });
      PointF p2 = lp({ 616.0f, 404.0f }, { 434.0f, 526.0f });
      gp.AddBezier(p0, lp({ 564.0f, 446.0f }, { 304.0f, 576.0f }), lp({ 572.0f, 472.0f }, { 318.0f, 602.0f }), p1);
      gp.AddBezier(p1, lp({ 606.0f, 476.0f }, { 398.0f, 600.0f }), lp({ 616.0f, 448.0f }, { 428.0f, 564.0f }), p2);
    };
    build(open);
    build(closed);
    closed.CloseFigure();
  }

  static void buildV1DragBackRightLegPaths(Gdiplus::GraphicsPath& closed, Gdiplus::GraphicsPath& open, float s, float swing) {
    using namespace Gdiplus;
    Pt pivot = { lerpF(710.0f, 810.0f, s), lerpF(345.0f, 470.0f, s) };
    float ang = swing * 1.0f * (1.0f - s);
    auto lp = [&](Pt a, Pt b) -> PointF {
      Pt r = v1RotatePoint(lerpPt(a, b, s), pivot, ang);
      return PointF(r.x, r.y);
    };
    auto build = [&](GraphicsPath& gp) {
      PointF p0 = lp({ 654.0f, 398.0f }, { 758.0f, 526.0f });
      PointF p1 = lp({ 706.0f, 489.0f }, { 822.0f, 601.0f });
      PointF p2 = lp({ 774.0f, 332.0f }, { 876.0f, 534.0f });
      PointF p3 = lp({ 756.0f, 298.0f }, { 836.0f, 468.0f });
      gp.AddBezier(p0, lp({ 642.0f, 454.0f }, { 760.0f, 582.0f }), lp({ 668.0f, 490.0f }, { 786.0f, 602.0f }), p1);
      gp.AddBezier(p1, lp({ 756.0f, 486.0f }, { 870.0f, 598.0f }), lp({ 780.0f, 424.0f }, { 882.0f, 568.0f }), p2);
      gp.AddBezier(p2, lp({ 770.0f, 312.0f }, { 866.0f, 492.0f }), lp({ 762.0f, 302.0f }, { 848.0f, 474.0f }), p3);
    };
    build(open);
    build(closed);
    closed.CloseFigure();
  }

  static void buildV1DragFrontLeftLegPaths(Gdiplus::GraphicsPath& closed, Gdiplus::GraphicsPath& open, float s, float swing) {
    using namespace Gdiplus;
    Pt pivot = { lerpF(276.0f, 198.0f, s), lerpF(352.0f, 430.0f, s) };
    float ang = swing * 1.05f * (1.0f - s);
    auto lp = [&](Pt a, Pt b) -> PointF {
      Pt r = v1RotatePoint(lerpPt(a, b, s), pivot, ang);
      return PointF(r.x, r.y);
    };
    auto build = [&](GraphicsPath& gp) {
      PointF p0 = lp({ 208.0f, 356.0f }, { 146.0f, 428.0f });
      PointF p1 = lp({ 288.0f, 554.0f }, { 138.0f, 601.0f });
      PointF p2 = lp({ 348.0f, 376.0f }, { 282.0f, 484.0f });
      gp.AddBezier(p0, lp({ 204.0f, 472.0f }, {  66.0f, 520.0f }), lp({ 222.0f, 554.0f }, {  74.0f, 602.0f }), p1);
      gp.AddBezier(p1, lp({ 356.0f, 554.0f }, { 226.0f, 600.0f }), lp({ 358.0f, 478.0f }, { 274.0f, 544.0f }), p2);
    };
    build(open);
    build(closed);
    closed.CloseFigure();
  }

  static void buildV1DragFrontRightLegPaths(Gdiplus::GraphicsPath& closed, Gdiplus::GraphicsPath& open, float s, float swing) {
    using namespace Gdiplus;
    Pt pivot = { lerpF(514.0f, 586.0f, s), lerpF(362.0f, 442.0f, s) };
    float ang = swing * 1.05f * (1.0f - s);
    auto lp = [&](Pt a, Pt b) -> PointF {
      Pt r = v1RotatePoint(lerpPt(a, b, s), pivot, ang);
      return PointF(r.x, r.y);
    };
    auto build = [&](GraphicsPath& gp) {
      PointF p0 = lp({ 458.0f, 382.0f }, { 498.0f, 472.0f });
      PointF p1 = lp({ 498.0f, 571.0f }, { 616.0f, 626.0f });
      PointF p2 = lp({ 578.0f, 372.0f }, { 656.0f, 448.0f });
      gp.AddBezier(p0, lp({ 454.0f, 472.0f }, { 494.0f, 590.0f }), lp({ 432.0f, 570.0f }, { 558.0f, 628.0f }), p1);
      gp.AddBezier(p1, lp({ 564.0f, 570.0f }, { 696.0f, 622.0f }), lp({ 586.0f, 482.0f }, { 690.0f, 536.0f }), p2);
    };
    build(open);
    build(closed);
    closed.CloseFigure();
  }

  static void drawV1WateryEye(
    Gdiplus::Graphics& g, Pt center, float rx, float ry, bool isLeft,
    Gdiplus::Color iris, Gdiplus::Color ink, float lw, float s, bool isBlackRim
  ) {
    using namespace Gdiplus;
    RectF eyeRect(center.x - rx, center.y - ry, rx * 2.0f, ry * 2.0f);
    float lidY = center.y - ry - 6.0f + s * (ry * 0.80f);

    {
      GraphicsState st = g.Save();
      if (s > 0.02f) {
        g.SetClip(RectF(center.x - rx - 14.0f, lidY, rx * 2.0f + 28.0f, ry * 2.0f + 28.0f), CombineModeIntersect);
      }

      SolidBrush irisBrush(iris);
      g.FillEllipse(&irisBrush, eyeRect);

      {
        GraphicsState ec = g.Save();
        GraphicsPath ep;
        ep.AddEllipse(eyeRect);
        g.SetClip(&ep, CombineModeIntersect);

        float pRX = rx * 0.86f;
        float pRY = ry * 0.81f;
        Pt pCenter = { center.x + (isLeft ? 4.0f : -2.0f), center.y - ry * 0.14f + s * 10.0f };
        fillEllipseC(g, Color(255, 0, 0, 0), pCenter.x - pRX, pCenter.y - pRY, pRX * 2.0f, pRY * 2.0f);

        SolidBrush whiteBrush(Color(255, 255, 255, 255));
        float bigDX = isLeft ? 19.0f : -21.0f;
        float bigDY = lerpF(-34.0f, -4.0f, s);
        float bigRX = isLeft ? 26.0f : 28.0f;
        float bigRY = isLeft ? 21.0f : 22.0f;
        g.FillEllipse(&whiteBrush, center.x + bigDX - bigRX, center.y + bigDY - bigRY, bigRX * 2.0f, bigRY * 2.0f);

        float smDX = isLeft ? 28.0f : -8.0f;
        float smDY = lerpF(24.0f, 34.0f, s);
        constexpr float smR = 11.0f;
        g.FillEllipse(&whiteBrush, center.x + smDX - smR, center.y + smDY - smR, smR * 2.0f, smR * 2.0f);
        g.Restore(ec);
      }

      Pen borderPen(isBlackRim ? Color(255, 41, 41, 41) : ink, lw * 0.94f);
      setRound(borderPen);
      g.DrawEllipse(&borderPen, eyeRect);
      g.Restore(st);
    }

    if (s > 0.04f) {
      float dy = lidY - center.y;
      float ratio = std::clamp(dy / std::max(1.0f, ry), -0.98f, 0.98f);
      float halfSpan = rx * std::sqrt(std::max(0.04f, 1.0f - ratio * ratio)) + 3.0f;
      Pen lidPen(isBlackRim ? Color(235, 230, 230, 230) : ink, lw * 0.96f);
      setRound(lidPen);
      g.DrawLine(&lidPen, center.x - halfSpan, lidY, center.x + halfSpan, lidY);
    }
  }

  static void drawV1SkinHeadMarkings(
    Gdiplus::Graphics& g, const SkinSpec& skin,
    float headCX, float headCY, float headRX, float headRY
  ) {
    using namespace Gdiplus;
    if (skin.colorpoint()) {
      Color seal = skin.palette.points.set ? col(skin.palette.points) : col(skin.palette.earOuter);
      drawSoftTaupePatch(g, { headCX, headCY + 4.0f }, headRX * 0.56f, headRY * 0.64f, seal);
      return;
    }
    float sx = headRX / 44.0f;
    float sy = headRY / 33.0f;
    auto mapHead = [&](SkinPoint pt) -> PointF {
      return PointF(headCX + pt.x * sx, headCY + pt.y * sy);
    };
    for (const SkinRegion& region : skin.regions) {
      if ((region.space == SkinSpace::Head || region.space == SkinSpace::Skull) && region.flat.size() >= 3) {
        drawRegion(g, region, mapHead);
      }
    }
    for (const SkinMark& mark : skin.marks) {
      if ((mark.space == SkinSpace::Head || mark.space == SkinSpace::Skull) && mark.points.size() >= 2) {
        if (mark.stroke) {
          std::vector<PointF> pts = mapPoints(mark.points, mapHead);
          GraphicsPath p;
          p.AddLines(pts.data(), (INT)pts.size());
          Pen pen(col(mark.color), std::max(4.0f, mark.width * sy));
          setRound(pen);
          g.DrawPath(&pen, &p);
        } else {
          drawMark(g, mark, mapHead);
        }
      }
    }
  }

  static void drawV1SkinBackMarkings(Gdiplus::Graphics& g, const SkinSpec& skin, float s) {
    using namespace Gdiplus;
    float bx = lerpF(560.0f, 590.0f, s);
    float by = lerpF(220.0f, 330.0f, s);
    constexpr float sx = 3.6f;
    constexpr float sy = 2.6f;
    auto mapBack = [&](SkinPoint pt) -> PointF {
      return PointF(bx + pt.x * sx, by + (pt.y + 42.0f) * sy);
    };
    for (const SkinRegion& region : skin.regions) {
      if (region.space == SkinSpace::Body && region.flat.size() >= 3) {
        drawRegion(g, region, mapBack);
      }
    }
    for (const SkinMark& mark : skin.marks) {
      if (mark.space == SkinSpace::Body && mark.points.size() >= 2) {
        if (mark.stroke) {
          std::vector<PointF> pts = mapPoints(mark.points, mapBack);
          GraphicsPath p;
          p.AddLines(pts.data(), (INT)pts.size());
          Pen pen(col(mark.color), std::max(5.0f, mark.width * sy));
          setRound(pen);
          g.DrawPath(&pen, &p);
        } else {
          drawMark(g, mark, mapBack);
        }
      }
    }
    if (skin.palette.belly.set) {
      fillEllipseC(g, withAlpha(skin.palette.belly, 235), bx - 170.0f, by + lerpF(110.0f, 130.0f, s), 290.0f, 110.0f);
    }
  }

  static void drawComicHeart(Gdiplus::Graphics& g, Pt center, float size, float alpha, Gdiplus::Color ink) {
    using namespace Gdiplus;
    if (alpha <= 0.02f) return;
    GraphicsState st = g.Save();
    g.TranslateTransform(center.x, center.y);
    GraphicsPath p;
    p.AddBezier(0.0f, size * 0.65f, -size * 0.65f, size * 0.35f, -size, size * 0.15f, -size, -size * 0.15f);
    p.AddBezier(-size, -size * 0.15f, -size, -size * 0.78f, -size * 0.25f, -size * 0.82f, 0.0f, -size * 0.38f);
    p.AddBezier(0.0f, -size * 0.38f, size * 0.25f, -size * 0.82f, size, -size * 0.78f, size, -size * 0.15f);
    p.AddBezier(size, -size * 0.15f, size, size * 0.15f, size * 0.65f, size * 0.35f, 0.0f, size * 0.65f);
    p.CloseFigure();
    fillPathC(g, withColorAlpha(Color(255, 255, 112, 143), alpha), p);
    Pen pen(scaleAlpha(ink, alpha), 6.5f);
    setRound(pen);
    g.DrawPath(&pen, &p);
    g.Restore(st);
  }

  static void drawComicZ(Gdiplus::Graphics& g, Pt center, float size, float alpha, Gdiplus::Color ink, bool flipped = false) {
    using namespace Gdiplus;
    if (alpha <= 0.02f) return;
    float r = size * 0.55f;
    Pen pen(scaleAlpha(ink, alpha), 7.5f);
    setRound(pen);
    if (flipped) {
      GraphicsState zs = g.Save();
      g.TranslateTransform(center.x, center.y);
      g.ScaleTransform(-1.0f, 1.0f);
      PointF pts[4] = {
        PointF(-r, -r),
        PointF(r, -r),
        PointF(-r, r),
        PointF(r, r)
      };
      g.DrawLines(&pen, pts, 4);
      g.Restore(zs);
    } else {
      PointF pts[4] = {
        PointF(center.x - r, center.y - r),
        PointF(center.x + r, center.y - r),
        PointF(center.x - r, center.y + r),
        PointF(center.x + r, center.y + r)
      };
      g.DrawLines(&pen, pts, 4);
    }
  }

  static void drawDouniV2InSpace(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    const KeyboardSkinSpec& kbSkin,
    EyeColorTheme eyeTheme,
    bool marquee,
    bool showMouse = true,
    const V2PoseOverride* poseOverride = nullptr,
    float loafMorph = 0.0f
  ) {
    using namespace Gdiplus;
    Color ink = skin.palette.outline.set ? col(skin.palette.outline) : douniInkColor();
    Color cream = col(skin.palette.body);
    Color taupe = skin.palette.points.set ? col(skin.palette.points) : col(skin.palette.paws);
    constexpr float catLW = 10.8f;
    constexpr float kbLW = 12.6f;
    float morph = std::clamp(loafMorph, 0.0f, 1.0f);

    float leftPose = 0.0f, rightPose = 0.0f, mouseBlend = 0.0f;
    if (poseOverride) {
      leftPose = poseOverride->leftPose;
      rightPose = poseOverride->rightPose;
      mouseBlend = poseOverride->mouseBlend;
    } else {
      leftPose = std::clamp(physics.douniLeftRaise.value, -1.08f, 1.08f);
      rightPose = std::clamp(physics.douniRightRaise.value, -1.08f, 1.08f);
      mouseBlend = std::clamp(physics.douniMouseBlend.value, 0.0f, 1.0f);
    }

    float hunt = poseOverride ? 0.0f : std::clamp(physics.huntIntensity.value, 0.0f, 1.0f);
    float dizzy = poseOverride ? 0.0f : std::clamp(physics.dizzyIntensity.value, 0.0f, 1.0f);
    float anger = poseOverride ? 0.0f : std::clamp(physics.angerIntensity.value, 0.0f, 1.0f);

    float impY = std::clamp(physics.kbImpactY.value, -0.4f, 1.3f);
    float impT = std::clamp(physics.kbImpactTilt.value, -0.9f, 0.9f);
    float dizzyWobble = std::sin(physics.time * 9.5f) * 0.14f * dizzy;
    float angerShakeX = (anger > 0.08f) ? std::sin(physics.time * 42.0f) * 3.2f * anger : 0.0f;
    float headTiltRad = -rightPose * 0.010f + leftPose * 0.012f + physics.headTilt.value * 0.08f + impT * 0.014f + dizzyWobble;
    float headBobY = std::fabs(leftPose - rightPose) * 2.5f + physics.breathingOffset() * 1.4f + impY * 5.2f
      + hunt * 16.0f + anger * 5.0f + std::fabs(std::sin(physics.time * 4.8f)) * 9.0f * dizzy;
    float headSquashY = 1.0f - std::max(0.0f, impY) * 0.028f - hunt * 0.062f - anger * 0.022f;
    float headSquashX = 1.0f + std::max(0.0f, impY) * 0.014f + hunt * 0.045f + anger * 0.018f;
    float earLagX = poseOverride ? 0.0f : std::clamp(physics.earTwitch.value * 2.8f, -9.0f, 9.0f);
    float earFlare = hunt * 9.0f - anger * 10.0f;

    bool useDefaultRetroGrey = (kbSkin.id == "builtin:0");
    Color kbDeckColor     = useDefaultRetroGrey ? Color(255, 185, 187, 187) : col(kbSkin.deck);
    Color kbBevelColor    = useDefaultRetroGrey ? Color(255, 155, 157, 156) : col(kbSkin.base);
    Color kbKeyColor      = useDefaultRetroGrey ? Color(255, 178, 180, 179) : col(kbSkin.key);
    Color kbAccentColor   = useDefaultRetroGrey ? Color(255, 168, 170, 169) : col(kbSkin.accent);
    Color mouseBodyColor  = useDefaultRetroGrey ? Color(255, 190, 192, 192) : col(kbSkin.mouseBody);
    Color mouseWheelColor = useDefaultRetroGrey ? Color(255,  92,  89,  87) : col(kbSkin.wheel);
    Color baseGlow        = useDefaultRetroGrey ? Color(255, 255, 214,  61) : eyeGlow(eyeTheme);
    Color glowBaseColor   = (anger > 0.05f)
      ? blendColor(baseGlow, Color(255, 255, 87, 36), std::min(0.88f, anger * 0.88f))
      : baseGlow;

    float gearAlpha = 1.0f - smoothstep(0.0f, 0.42f, morph);
    float gearDropY = smoothstep(0.0f, 0.46f, morph) * 86.0f;
    float catAlpha = 1.0f - smoothstep(0.36f, 0.56f, morph);
    float catGlide = smoothstep(0.0f, 0.54f, morph);
    float catMorphX = -catGlide * 185.0f;
    float catMorphY = catGlide * 145.0f;
    float catMorphSX = 1.0f + catGlide * 0.22f;
    float catMorphSY = 1.0f - catGlide * 0.28f;

    Pt mouseCenter = {
      168.0f + physics.mouseOffset.point().x * 5.2f,
      286.0f + physics.mouseOffset.point().y * 4.5f
    };
    float mousePress = std::max(physics.mousePressLeft.value, physics.mousePressRight.value);

    if (showMouse && gearAlpha > 0.01f) {
      drawWithRectLayerAlpha(g, -80.0f, -40.0f, 980.0f, 780.0f, gearAlpha, [&](Graphics& lg) {
        GraphicsState gs = lg.Save();
        if (morph > 0.005f) {
          lg.TranslateTransform(0.0f, gearDropY);
        }
        drawDouniComicMouse(lg, mouseCenter, physics.mousePressLeft.value, physics.mousePressRight.value,
                  mouseBodyColor, kbBevelColor, mouseWheelColor, glowBaseColor, ink, catLW, physics.mousePressMiddle.value);
        lg.Restore(gs);
      });
    }

    if (catAlpha > 0.01f) {
      drawWithRectLayerAlpha(g, -80.0f, -40.0f, 980.0f, 780.0f, catAlpha, [&](Graphics& lg) {
        GraphicsState hs = lg.Save();
        if (morph > 0.005f) {
          lg.TranslateTransform(582.0f + catMorphX, 340.0f + catMorphY);
          lg.ScaleTransform(catMorphSX, catMorphSY);
          lg.TranslateTransform(-582.0f, -340.0f);
        }
        lg.TranslateTransform(582.0f + angerShakeX, 340.0f + headBobY);
        lg.RotateTransform(headTiltRad * RadToDeg);
        lg.ScaleTransform(headSquashX, headSquashY);
        lg.TranslateTransform(-582.0f, -340.0f);

        if (whiteOutlineEnabled()) {
          Pen wr(blackOutline(), catLW + 9.2f);
          setRound(wr);
          lg.DrawBezier(&wr, PointF(716.0f, 326.0f), PointF(742.0f, 356.0f), PointF(758.0f, 400.0f), PointF(762.0f, 444.0f));
          GraphicsPath headRim;
          addV2UnifiedHeadOuterContour(headRim, earLagX, earFlare);
          lg.DrawPath(&wr, &headRim);
        }

        {
          GraphicsPath bodyPath;
          bodyPath.AddLine(416.0f, 316.0f, 718.0f, 326.0f);
          bodyPath.AddBezier(718.0f, 326.0f, 742.0f, 358.0f, 758.0f, 402.0f, 762.0f, 444.0f);
          bodyPath.AddLine(762.0f, 444.0f, 416.0f, 422.0f);
          bodyPath.CloseFigure();
          fillPathC(lg, cream, bodyPath);
          Pen bp(ink, catLW);
          setRound(bp);
          lg.DrawBezier(&bp, PointF(716.0f, 326.0f), PointF(742.0f, 356.0f), PointF(758.0f, 400.0f), PointF(762.0f, 444.0f));
        }

        {
          float wTwitch = (hunt > 0.15f) ? std::sin(physics.time * 30.0f) * 3.5f * hunt : 0.0f;
          Pen wp(ink, catLW * 0.90f);
          setRound(wp);
          lg.DrawLine(&wp, 420.0f, 168.0f + wTwitch, 446.0f, 194.0f);
          lg.DrawLine(&wp, 444.0f, 146.0f - wTwitch, 462.0f, 178.0f);
          lg.DrawLine(&wp, 728.0f, 206.0f, 754.0f, 174.0f + wTwitch);
          lg.DrawLine(&wp, 740.0f, 224.0f, 772.0f, 208.0f - wTwitch);
        }

        drawV2UnifiedHeadAndEars(lg, earLagX, earFlare, cream, taupe, ink, catLW, anger);

        float gazeX = poseOverride ? 0.0f : physics.eyeGaze.x.value;
        float gazeY = poseOverride ? 0.0f : physics.eyeGaze.y.value;
        float baseBlink = poseOverride ? 0.0f : physics.blinkProgress();
        float blink = std::max(baseBlink, smoothstep(0.04f, 0.44f, morph));
        float v2Dizzy = std::max(dizzy, std::clamp(physics.scruffDizzyIntensity.value, 0.0f, 1.0f));
        drawV2BobaEye(lg, { 518.0f, 262.0f }, 47.5f, true, gazeX, gazeY, blink,
               hunt, v2Dizzy, physics.dizzyPhase, anger, cream, ink, catLW);
        drawV2BobaEye(lg, { 652.0f, 274.0f }, 46.5f, false, gazeX, gazeY, blink,
               hunt, v2Dizzy, physics.dizzyPhase, anger, cream, ink, catLW);

        if (anger > 0.14f) {
          float aAlpha = smoothstep(0.14f, 0.55f, anger);
          float pulse = (1.0f + std::sin(physics.time * 16.0f) * 0.12f) * 0.90f;
          drawDouniAngerVein(lg, { 682.0f, 198.0f }, pulse, aAlpha);
        }
        if (hunt > 0.35f && v2Dizzy < 0.15f) {
          float hAlpha = smoothstep(0.35f, 0.78f, hunt);
          Pen hp(scaleAlpha(ink, hAlpha), catLW * 0.68f);
          setRound(hp);
          lg.DrawLine(&hp, 472.0f, 112.0f, 454.0f,  92.0f);
          lg.DrawLine(&hp, 454.0f, 138.0f, 432.0f, 130.0f);
        }
        if (v2Dizzy > 0.08f) {
          drawDouniDizzyStars(lg, { 590.0f, 74.0f }, physics.dizzyPhase, v2Dizzy, ink);
        }
        if (!poseOverride && physics.musicIntensity > 0.01f) {
          drawMeetingHeadphones(lg, {590.0f, 275.0f}, physics, eyeTheme, skin, {3.7f, 3.05f});
        }

        lg.Restore(hs);
      });
    }

    if (gearAlpha > 0.01f) {
      drawWithRectLayerAlpha(g, -80.0f, -40.0f, 980.0f, 780.0f, gearAlpha, [&](Graphics& lg) {
        GraphicsState gs = lg.Save();
        if (morph > 0.005f) {
          lg.TranslateTransform(0.0f, gearDropY);
        }
        bool kbShakeActive = (poseOverride == nullptr);
        drawDouniV2Keyboard(lg, physics, kbDeckColor, kbBevelColor, kbKeyColor, kbAccentColor, glowBaseColor,
                  marquee, ink, kbLW, kbShakeActive ? impY : 0.0f, kbShakeActive ? impT : 0.0f);
        lg.Restore(gs);
      });
    }

    if (catAlpha > 0.01f) {
      drawWithRectLayerAlpha(g, -80.0f, -40.0f, 980.0f, 780.0f, catAlpha, [&](Graphics& lg) {
        GraphicsState as = lg.Save();
        if (morph > 0.005f) {
          lg.TranslateTransform(582.0f + catMorphX, 340.0f + catMorphY);
          lg.ScaleTransform(catMorphSX, catMorphSY);
          lg.TranslateTransform(-582.0f, -340.0f);
        }

        float huntTremble = (hunt > 0.18f && std::fabs(leftPose) < 0.25f && std::fabs(rightPose) < 0.25f)
          ? std::sin(physics.time * 32.0f) * 0.08f * hunt : 0.0f;
        float effectiveLeftPose = leftPose * (1.0f - morph * 0.85f) + huntTremble;
        float effectiveRightPose = rightPose * (1.0f - morph * 0.85f) - huntTremble;
        float effectiveMouseBlend = (showMouse ? mouseBlend : 0.0f) * (1.0f - morph);

        float lVel = poseOverride ? 0.0f : physics.douniLeftRaise.velocity;
        Pt lTarget = {
          physics.douniLeftKeyTarget.point().x + impT * 10.0f,
          physics.douniLeftKeyTarget.point().y + impY * 8.5f
        };
        Pt leftToolTarget = Pt{ mouseCenter.x + 8.0f, mouseCenter.y - 2.0f + mousePress * 8.0f };

        drawV2LeftArm(lg, effectiveLeftPose, effectiveMouseBlend, leftToolTarget,
               poseOverride ? nullptr : &lTarget,
               cream, taupe, ink, catLW, lVel);

        float rVel = poseOverride ? 0.0f : physics.douniRightRaise.velocity;
        Pt rTarget = {
          physics.douniRightKeyTarget.point().x + impT * 10.0f,
          physics.douniRightKeyTarget.point().y + impY * 8.5f
        };
        drawV2RightArm(lg, effectiveRightPose, poseOverride ? nullptr : &rTarget,
               cream, taupe, ink, catLW, rVel);

        lg.Restore(as);
      });
    }
  }

  static void addV2UnifiedHeadOuterContour(Gdiplus::GraphicsPath& gp, float earLagX, float earFlare) {
    using namespace Gdiplus;
    float dxL = earLagX - earFlare;
    float dxR = earLagX + earFlare;
    float dyPin = std::max(0.0f, -earFlare) * 0.9f;
    Pt neckLeft    = { 576.0f, 365.0f };
    Pt leftCheek   = { 421.0f, 275.0f };
    Pt leftEarOut  = { 483.5f, 180.0f };
    Pt leftEarTip  = { 573.0f + dxL, 62.0f + dyPin };
    Pt leftEarIn   = { 596.0f, 174.0f };
    Pt rightEarIn  = { 618.0f, 178.0f };
    Pt rightEarTip = { 679.5f + dxR, 76.0f + dyPin };
    Pt rightEarOut = { 714.0f, 196.0f };
    Pt rightCheek  = { 757.0f, 280.0f };
    Pt neckRight   = { 722.0f, 350.0f };

    gp.AddBezier(PointF(neckLeft.x, neckLeft.y), PointF(520.3f, 369.5f), PointF(416.7f, 351.4f), PointF(leftCheek.x, leftCheek.y));
    gp.AddBezier(PointF(leftCheek.x, leftCheek.y), PointF(423.2f, 235.2f), PointF(442.5f, 192.8f), PointF(leftEarOut.x, leftEarOut.y));
    gp.AddBezier(PointF(leftEarOut.x, leftEarOut.y), PointF(519.3f, 147.1f), PointF(529.2f + dxL * 0.6f, 90.3f + dyPin * 0.6f), PointF(leftEarTip.x, leftEarTip.y));
    gp.AddBezier(PointF(leftEarTip.x, leftEarTip.y), PointF(596.8f + dxL * 0.4f, 94.0f + dyPin * 0.5f), PointF(592.7f, 136.4f), PointF(leftEarIn.x, leftEarIn.y));
    addQuadBezier(gp, leftEarIn, { 607.0f, 176.0f }, rightEarIn);
    gp.AddBezier(PointF(rightEarIn.x, rightEarIn.y), PointF(640.1f, 146.2f), PointF(642.6f + dxR * 0.6f, 97.9f + dyPin * 0.6f), PointF(rightEarTip.x, rightEarTip.y));
    gp.AddBezier(PointF(rightEarTip.x, rightEarTip.y), PointF(717.7f + dxR * 0.4f, 102.3f + dyPin * 0.5f), PointF(709.7f, 155.8f), PointF(rightEarOut.x, rightEarOut.y));
    gp.AddBezier(PointF(rightEarOut.x, rightEarOut.y), PointF(738.0f, 217.2f), PointF(757.4f, 246.8f), PointF(rightCheek.x, rightCheek.y));
    gp.AddBezier(PointF(rightCheek.x, rightCheek.y), PointF(756.3f, 307.2f), PointF(745.0f, 334.2f), PointF(neckRight.x, neckRight.y));
  }

  static void drawV2UnifiedHeadAndEars(
    Gdiplus::Graphics& g, float earLagX, float earFlare,
    Gdiplus::Color cream, Gdiplus::Color taupe, Gdiplus::Color ink, float lw,
    float angerBlush = 0.0f
  ) {
    using namespace Gdiplus;
    Pt neckRight   = { 722.0f, 350.0f };
    Pt chin        = { 589.0f, 366.0f };
    Pt neckLeft    = { 576.0f, 365.0f };

    GraphicsPath strokePath, fillPath;
    addV2UnifiedHeadOuterContour(strokePath, earLagX, earFlare);
    addV2UnifiedHeadOuterContour(fillPath, earLagX, earFlare);
    addQuadBezier(fillPath, neckRight, { 660.0f, 366.0f }, chin);
    fillPath.AddLine(PointF(chin.x, chin.y), PointF(neckLeft.x, neckLeft.y));
    fillPath.CloseFigure();

    fillPathC(g, cream, fillPath);

    {
      GraphicsState cs = g.Save();
      g.SetClip(&fillPath, CombineModeIntersect);
      Color earCols[3] = { taupe, taupe, Color(0, cream.GetR(), cream.GetG(), cream.GetB()) };
      REAL earLocs[3] = { 0.0f, 0.72f, 1.0f };
      RectF lBand(472.0f, 52.0f, 130.0f, 158.0f);
      fillClampedLinearGradient(g, nullptr, &lBand, PointF(545.0f, 62.0f), PointF(545.0f, 204.0f), earCols, earLocs, 3);
      RectF rBand(612.0f, 64.0f, 118.0f, 158.0f);
      fillClampedLinearGradient(g, nullptr, &rBand, PointF(672.0f, 76.0f), PointF(672.0f, 214.0f), earCols, earLocs, 3);
      drawSoftTaupePatch(g, { 586.0f, 270.0f }, 52.0f, 48.0f, taupe, 0.72f);
      if (angerBlush > 0.08f) {
        BYTE ba = (BYTE)std::clamp((int)std::lround(std::min(0.42f, angerBlush * 0.42f) * 255.0f), 0, 255);
        SolidBrush blushBrush(Color(ba, 255, 112, 122));
        g.FillEllipse(&blushBrush, 432.0f, 294.0f, 56.0f, 30.0f);
        g.FillEllipse(&blushBrush, 680.0f, 304.0f, 56.0f, 30.0f);
      }
      g.Restore(cs);
    }

    Pen inkPen(ink, lw);
    setRound(inkPen);
    g.DrawPath(&inkPen, &strokePath);

    drawV2EarTufts(g, true, ink, lw);
    drawV2EarTufts(g, false, ink, lw);
  }

  static void drawV2EarTufts(Gdiplus::Graphics& g, bool isLeft, Gdiplus::Color ink, float lw) {
    using namespace Gdiplus;
    Pen pen(ink, lw * 0.72f);
    setRound(pen);
    if (isLeft) {
      g.DrawLine(&pen, 550.0f, 176.0f, 544.0f, 158.0f);
      g.DrawLine(&pen, 564.0f, 176.0f, 558.0f, 146.0f);
      g.DrawLine(&pen, 578.0f, 175.0f, 572.0f, 134.0f);
    } else {
      g.DrawLine(&pen, 632.0f, 182.0f, 644.0f, 144.0f);
      g.DrawLine(&pen, 646.0f, 184.0f, 660.0f, 158.0f);
      g.DrawLine(&pen, 660.0f, 186.0f, 674.0f, 172.0f);
    }
  }

  static void drawV2BobaEye(
    Gdiplus::Graphics& g, Pt center, float r, bool isLeft, float gazeX, float gazeY,
    float blink, float hunt, float dizzy, float dizzyPhase, float anger,
    Gdiplus::Color cream, Gdiplus::Color ink, float lw
  ) {
    using namespace Gdiplus;
    if (blink > 0.72f && dizzy < 0.25f) {
      Pen pen(ink, lw * 1.05f);
      setRound(pen);
      GraphicsPath bp;
      addQuadBezier(bp, { center.x - r * 0.88f, center.y + 4.0f }, { center.x, center.y + 14.0f }, { center.x + r * 0.88f, center.y + 4.0f });
      g.DrawPath(&pen, &bp);
      return;
    }
    float openScaleY = (dizzy > 0.28f) ? 1.0f : std::max(0.18f, 1.0f - blink * 0.85f);
    GraphicsState st = g.Save();
    g.TranslateTransform(center.x, center.y);
    g.ScaleTransform(1.0f, openScaleY);
    RectF rect(-r, -r, r * 2.0f, r * 2.0f);

    SolidBrush scleraBrush(douniV2Sclera());
    g.FillEllipse(&scleraBrush, rect);

    {
      GraphicsState cs = g.Save();
      GraphicsPath ep;
      ep.AddEllipse(rect);
      g.SetClip(&ep, CombineModeIntersect);
      if (dizzy > 0.28f) {
        float dir = isLeft ? 1.0f : -1.0f;
        float phase = dizzyPhase * dir;
        constexpr int steps = 44;
        constexpr float maxTheta = 3.14159265f * 4.4f;
        float maxR = r * 0.78f;
        PointF pts[steps + 1];
        for (int i = 0; i <= steps; ++i) {
          float t = (float)i / (float)steps;
          float theta = t * maxTheta + phase;
          float rad = t * maxR;
          pts[i] = PointF(std::cos(theta) * rad, std::sin(theta) * rad);
        }
        Pen spPen(ink, lw * 0.72f);
        setRound(spPen);
        g.DrawLines(&spPen, pts, steps + 1);
      } else {
        float pr = r * (0.80f + hunt * 0.11f);
        float baseX = lerpF(-5.5f, 0.0f, hunt);
        float baseY = lerpF(7.5f, 0.0f, hunt);
        float px = baseX + gazeX * (7.5f + hunt * 10.5f);
        float py = baseY + gazeY * (5.5f + hunt * 8.5f);
        fillEllipseC(g, Color(255, 0, 0, 0), px - pr, py - pr, pr * 2.0f, pr * 2.0f);

        if (hunt > 0.12f) {
          float ha = smoothstep(0.12f, 0.65f, hunt);
          SolidBrush whiteBrush(withColorAlpha(Color(255, 255, 255, 255), ha));
          float sx = px - pr * 0.34f, sy = py - pr * 0.32f;
          float sr = r * (0.28f + hunt * 0.08f);
          GraphicsPath star;
          addQuadBezier(star, { sx, sy - sr }, { sx + sr * 0.18f, sy - sr * 0.18f }, { sx + sr, sy });
          addQuadBezier(star, { sx + sr, sy }, { sx + sr * 0.18f, sy + sr * 0.18f }, { sx, sy + sr });
          addQuadBezier(star, { sx, sy + sr }, { sx - sr * 0.18f, sy + sr * 0.18f }, { sx - sr, sy });
          addQuadBezier(star, { sx - sr, sy }, { sx - sr * 0.18f, sy - sr * 0.18f }, { sx, sy - sr });
          star.CloseFigure();
          g.FillPath(&whiteBrush, &star);
          float dotR = r * 0.12f;
          g.FillEllipse(&whiteBrush, px + pr * 0.28f - dotR, py + pr * 0.26f - dotR, dotR * 2.0f, dotR * 2.0f);
        } else if (anger > 0.18f) {
          float fa = smoothstep(0.18f, 0.60f, anger);
          SolidBrush glintBrush(withColorAlpha(Color(255, 255, 255, 255), 0.85f * fa));
          float dotR = r * 0.11f;
          g.FillEllipse(&glintBrush, px + (isLeft ? -11.0f : 11.0f) - dotR, py + 6.0f - dotR, dotR * 2.0f, dotR * 2.0f);
        }
      }
      g.Restore(cs);
    }

    Pen rimPen(ink, lw * 0.94f);
    setRound(rimPen);
    g.DrawEllipse(&rimPen, rect);

    if (anger > 0.06f && dizzy < 0.25f) {
      float a = smoothstep(0.06f, 0.72f, anger);
      float tiltAngle = (isLeft ? 1.0f : -1.0f) * (0.32f * a);
      float lidY = -r + a * (r * 0.62f);
      GraphicsState as = g.Save();
      g.RotateTransform(tiltAngle * RadToDeg);
      float maskH = lidY - (-r - 22.0f);
      if (maskH > 0.5f) {
        fillRectC(g, cream, -r - 16.0f, -r - 22.0f, r * 2.0f + 32.0f, maskH);
      }
      float span = r * 1.12f;
      float outerLift = -6.0f * a;
      Pt pL = { -span, lidY + (isLeft ? outerLift : 2.0f) };
      Pt pR = {  span, lidY + (isLeft ? 2.0f : outerLift) };
      Pen browPen(ink, lw * 1.12f);
      setRound(browPen);
      GraphicsPath brow;
      addQuadBezier(brow, pL, { 0.0f, lidY + 4.0f * a }, pR);
      g.DrawPath(&browPen, &brow);
      g.Restore(as);
    }

    g.Restore(st);
  }

  static void drawDouniAngerVein(Gdiplus::Graphics& g, Pt center, float scale, float alpha) {
    using namespace Gdiplus;
    if (alpha <= 0.02f) return;
    GraphicsState st = g.Save();
    g.TranslateTransform(center.x, center.y);
    g.ScaleTransform(scale, scale);
    Pen pen(withColorAlpha(Color(255, 240, 56, 71), alpha), 8.6f);
    setRound(pen);
    constexpr float d = 9.0f, r = 24.0f;
    constexpr float signs[4][2] = { {-1.0f, -1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f} };
    for (const auto& s : signs) {
      GraphicsPath gp;
      addQuadBezier(gp, { s[0] * r, s[1] * d }, { s[0] * d, s[1] * d }, { s[0] * d, s[1] * r });
      g.DrawPath(&pen, &gp);
    }
    g.Restore(st);
  }

  static void drawDouniDizzyStars(Gdiplus::Graphics& g, Pt center, float phase, float dizzy, Gdiplus::Color ink) {
    using namespace Gdiplus;
    float a = smoothstep(0.08f, 0.40f, dizzy);
    if (a <= 0.01f) return;
    constexpr float rx = 136.0f, ry = 32.0f;
    SolidBrush fillBrush(withColorAlpha(Color(255, 255, 214, 61), a));
    Pen strokePen(scaleAlpha(ink, a), 6.5f);
    setRound(strokePen);
    for (int i = 0; i < 3; ++i) {
      float ang = phase * 0.72f + (float)i * (3.14159265f * 2.0f / 3.0f);
      float sx = center.x + std::cos(ang) * rx;
      float sy = center.y + std::sin(ang) * ry;
      float sz = 20.0f + std::sin(ang) * 4.5f;
      PointF pts[8];
      for (int k = 0; k < 8; ++k) {
        float ka = (float)k * (3.14159265f / 4.0f) + phase * 0.4f;
        float rad = (k % 2 == 0) ? sz : sz * 0.42f;
        pts[k] = PointF(sx + std::cos(ka) * rad, sy + std::sin(ka) * rad);
      }
      GraphicsPath star;
      star.AddPolygon(pts, 8);
      g.FillPath(&fillBrush, &star);
      g.DrawPath(&strokePen, &star);
    }
  }

  static void drawDouniV2Keyboard(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    Gdiplus::Color deckColor,
    Gdiplus::Color bevelColor,
    Gdiplus::Color keyColor,
    Gdiplus::Color accentColor,
    Gdiplus::Color glowColor,
    bool marquee,
    Gdiplus::Color ink,
    float lw,
    float impactY = 0.0f,
    float impactTilt = 0.0f
  ) {
    using namespace Gdiplus;
    Pt tl = KeyboardLayout::v2KbPoint(0.0f, 0.0f);
    Pt tr = KeyboardLayout::v2KbPoint(1.0f, 0.0f);
    Pt br = KeyboardLayout::v2KbPoint(1.0f, 1.0f);
    Pt bl = KeyboardLayout::v2KbPoint(0.0f, 1.0f);
    constexpr float depth = 28.0f;

    {
      float cordWhipX = impactTilt * 24.0f;
      float cordWhipY = impactY * 12.0f;
      Pen cordPen(ink, lw * 1.05f);
      setRound(cordPen);
      GraphicsPath cord;
      cord.AddBezier(PointF(268.0f + impactTilt * 8.0f, 522.0f + impactY * 8.0f),
             PointF(220.0f + cordWhipX * 0.4f, 536.0f + cordWhipY * 0.5f),
             PointF(218.0f + cordWhipX * 0.9f, 572.0f + cordWhipY * 0.8f),
             PointF(224.0f + cordWhipX * 0.7f, 598.0f + cordWhipY * 0.6f));
      cord.AddBezier(PointF(224.0f + cordWhipX * 0.7f, 598.0f + cordWhipY * 0.6f),
             PointF(230.0f + cordWhipX * 0.6f, 632.0f + cordWhipY * 0.4f),
             PointF(186.0f + cordWhipX * 0.3f, 648.0f),
             PointF(132.0f + cordWhipX * 0.35f, 646.0f + cordWhipY * 0.25f));
      g.DrawPath(&cordPen, &cord);
    }

    GraphicsState kbState = g.Save();
    constexpr float kbPivotX = 410.0f, kbPivotY = 584.0f;
    float sx = 1.0f + std::max(0.0f, impactY) * 0.026f;
    float sy = 1.0f - std::max(0.0f, impactY) * 0.052f;
    g.TranslateTransform(kbPivotX + impactTilt * 11.0f, kbPivotY + impactY * 9.5f);
    g.RotateTransform(impactTilt * 0.024f * RadToDeg);
    g.ScaleTransform(sx, sy);
    g.TranslateTransform(-kbPivotX, -kbPivotY);

    Pen kbPen(ink, lw);
    setRound(kbPen);

    {
      GraphicsPath bevelPath;
      addRoundedQuadPath(bevelPath,
               { tl.x, tl.y + depth * 0.45f },
               { tr.x, tr.y + depth },
               { br.x, br.y + depth },
               { bl.x, bl.y + depth * 0.85f },
               28.0f);
      fillPathC(g, bevelColor, bevelPath);
      g.DrawPath(&kbPen, &bevelPath);
    }

    {
      GraphicsPath topPath;
      addRoundedQuadPath(topPath, tl, tr, br, bl, 28.0f);
      fillPathC(g, deckColor, topPath);
      g.DrawPath(&kbPen, &topPath);
    }

    {
      GraphicsPath padPath;
      addRoundedQuadPath(padPath,
               KeyboardLayout::v2KbPoint(0.06f, 0.14f),
               KeyboardLayout::v2KbPoint(0.28f, 0.14f),
               KeyboardLayout::v2KbPoint(0.28f, 0.84f),
               KeyboardLayout::v2KbPoint(0.06f, 0.84f),
               14.0f);
      fillPathC(g, keyColor, padPath);
      Pen padPen(ink, lw * 0.82f);
      setRound(padPen);
      g.DrawPath(&padPen, &padPath);
    }

    constexpr float wellU0 = 0.31f, wellU1 = 0.95f;
    constexpr float wellV0 = 0.11f, wellV1 = 0.87f;
    GraphicsPath wellPath;
    addRoundedQuadPath(wellPath,
             KeyboardLayout::v2KbPoint(wellU0, wellV0),
             KeyboardLayout::v2KbPoint(wellU1, wellV0),
             KeyboardLayout::v2KbPoint(wellU1, wellV1),
             KeyboardLayout::v2KbPoint(wellU0, wellV1),
             16.0f);

    std::vector<std::pair<Pt, float>> glowBlooms;
    bool hasSparkCenter = false;
    Pt sparkCenter = { 0.0f, 0.0f };

    {
      GraphicsState ws = g.Save();
      fillPathC(g, keyColor, wellPath);
      g.SetClip(&wellPath, CombineModeIntersect);

      if (marquee) {
        const float phase = physics.marqueePhase;
        const Pt start = KeyboardLayout::v2KbPoint(wellU0, 0.5f);
        const Pt end = KeyboardLayout::v2KbPoint(wellU1, 0.5f);
        const Color band = hsvColor(phase + 0.52f, 0.58f, 1.0f);
        drawKeyboardMarquee(g, wellPath, physics.effectiveMarqueeMode, phase, start, end, band, 160.0f, 86.0f);
      }

      float cellGlow[4][8] = {};
      for (const auto& kv : physics.keyGlow) {
        if (kv.second <= 0.03f) continue;
        auto info = KeyboardLayout::v2KeyCellInfo(kv.first);
        cellGlow[info.row][info.col] = std::max(cellGlow[info.row][info.col], kv.second);
        if (kv.first == physics.kbSparkKey) {
          hasSparkCenter = true;
          sparkCenter = info.center;
        }
      }

      constexpr int rows = 4, cols = 8;
      for (int r = 0; r < rows; ++r) {
        float rv0 = lerpF(wellV0, wellV1, (float)r / (float)rows);
        float rv1 = lerpF(wellV0, wellV1, (float)(r + 1) / (float)rows);
        for (int c = 0; c < cols; ++c) {
          if (r == 3 && c > 2 && c <= 5) continue;
          int cEnd = (r == 3 && c == 2) ? 6 : (c + 1);
          float cu0 = lerpF(wellU0, wellU1, (float)c / (float)cols);
          float cu1 = lerpF(wellU0, wellU1, (float)cEnd / (float)cols);
          float gl = cellGlow[r][c];
          if (r == 3 && c == 2) {
            for (int sc = 2; sc < 6; ++sc) gl = std::max(gl, cellGlow[3][sc]);
          }
          bool isAccent = (r == 0 && c == 0) || (r == 2 && c == 7);
          if (isAccent || gl > 0.03f) {
            Pt pTL = KeyboardLayout::v2KbPoint(cu0, rv0);
            Pt pTR = KeyboardLayout::v2KbPoint(cu1, rv0);
            Pt pBR = KeyboardLayout::v2KbPoint(cu1, rv1);
            Pt pBL = KeyboardLayout::v2KbPoint(cu0, rv1);
            PointF quad[4] = { { pTL.x, pTL.y }, { pTR.x, pTR.y }, { pBR.x, pBR.y }, { pBL.x, pBL.y } };
            if (gl > 0.03f) {
              Color vivid = blendColor(withColorAlpha(glowColor, 1.0f), Color(255, 255, 245, 184), std::min(0.55f, gl * 0.55f));
              Color fill = blendColor(isAccent ? accentColor : keyColor, vivid, std::min(1.0f, 0.45f + gl * 0.55f));
              SolidBrush fb(fill);
              g.FillPolygon(&fb, quad, 4);

              Pt pInL = lerpPt(pTL, pBL, 0.24f);
              Pt pInR = lerpPt(pTR, pBR, 0.24f);
              PointF dep[4] = { { pTL.x, pTL.y }, { pTR.x, pTR.y }, { pInR.x, pInR.y }, { pInL.x, pInL.y } };
              SolidBrush db(Color((BYTE)std::clamp((int)std::lround(41.0f * gl), 0, 255), 0, 0, 0));
              g.FillPolygon(&db, dep, 4);

              Pt ctr = { (pTL.x + pTR.x + pBR.x + pBL.x) * 0.25f, (pTL.y + pTR.y + pBR.y + pBL.y) * 0.25f };
              glowBlooms.push_back({ ctr, gl });
            } else {
              SolidBrush ab(accentColor);
              g.FillPolygon(&ab, quad, 4);
            }
          }
        }
      }

      float keyBright = (float)std::max({ keyColor.GetR(), keyColor.GetG(), keyColor.GetB() }) / 255.0f;
      Color gridInk = (keyBright < 0.28f) ? Color(235, 87, 92, 105) : ink;
      Pen gridPen(gridInk, lw * 0.78f);
      setRound(gridPen);
      for (int r = 1; r < rows; ++r) {
        float rv = lerpF(wellV0, wellV1, (float)r / (float)rows);
        Pt a = KeyboardLayout::v2KbPoint(wellU0, rv);
        Pt b = KeyboardLayout::v2KbPoint(wellU1, rv);
        g.DrawLine(&gridPen, a.x, a.y, b.x, b.y);
      }
      for (int c = 1; c < cols; ++c) {
        float cu = lerpF(wellU0, wellU1, (float)c / (float)cols);
        float stopV = (c >= 3 && c <= 5) ? lerpF(wellV0, wellV1, 3.0f / 4.0f) : wellV1;
        Pt a = KeyboardLayout::v2KbPoint(cu, wellV0);
        Pt b = KeyboardLayout::v2KbPoint(cu, stopV);
        g.DrawLine(&gridPen, a.x, a.y, b.x, b.y);
      }
      g.Restore(ws);
    }

    {
      Pen wellPen(ink, lw * 0.84f);
      setRound(wellPen);
      g.DrawPath(&wellPen, &wellPath);
    }

    for (const auto& blm : glowBlooms) {
      drawRadialGlow(g, blm.first, 56.0f + blm.second * 18.0f, withColorAlpha(glowColor, 0.62f * blm.second));
    }

    if (physics.kbSparkTimer > 0.005f && hasSparkCenter) {
      float t = std::clamp(physics.kbSparkTimer / 0.14f, 0.0f, 1.0f);
      float spread = 14.0f + (1.0f - t) * 26.0f;
      float len = 14.0f * t + 6.0f;
      float sAlpha = std::min(1.0f, t * 1.4f);
      Pen outerSpark(scaleAlpha(ink, sAlpha), 9.5f);
      Pen innerSpark(scaleAlpha(withColorAlpha(glowColor, 1.0f), sAlpha), 4.5f);
      setRound(outerSpark);
      setRound(innerSpark);
      const float angles[3] = { -2.35f, -1.55f, -0.75f };
      for (float ang : angles) {
        float x0 = sparkCenter.x + std::cos(ang) * spread;
        float y0 = sparkCenter.y + std::sin(ang) * spread - 6.0f;
        float x1 = sparkCenter.x + std::cos(ang) * (spread + len);
        float y1 = sparkCenter.y + std::sin(ang) * (spread + len) - 6.0f;
        g.DrawLine(&outerSpark, x0, y0, x1, y1);
        g.DrawLine(&innerSpark, x0, y0, x1, y1);
      }
    }

    g.Restore(kbState);
  }

  static void drawDouniComicMouse(
    Gdiplus::Graphics& g,
    Pt center,
    float pressLeft,
    float pressRight,
    Gdiplus::Color bodyColor,
    Gdiplus::Color bevelColor,
    Gdiplus::Color wheelColor,
    Gdiplus::Color glowColor,
    Gdiplus::Color ink,
    float lw,
    float pressMiddle = 0.0f
  ) {
    using namespace Gdiplus;
    float pressShift = std::max({pressLeft, pressRight, pressMiddle}) * 5.0f;
    GraphicsState st = g.Save();

    {
      Pen cordPen(ink, lw * 0.88f);
      setRound(cordPen);
      g.DrawBezier(&cordPen,
            PointF(center.x - 42.0f, center.y - 10.0f + pressShift),
            PointF(center.x - 66.0f, center.y - 36.0f),
            PointF(center.x - 86.0f, center.y - 42.0f),
            PointF(center.x - 102.0f, center.y - 16.0f));
    }

    g.TranslateTransform(center.x, center.y + pressShift);
    g.RotateTransform(-0.34f * RadToDeg);

    constexpr float rx = 46.0f, ry = 33.0f;
    Pen inkPen(ink, lw);
    setRound(inkPen);

    RectF lipRect(-rx, -ry + 10.0f, rx * 2.0f, ry * 2.0f);
    SolidBrush bevelBrush(bevelColor);
    g.FillEllipse(&bevelBrush, lipRect);
    g.DrawEllipse(&inkPen, lipRect);

    RectF topRect(-rx, -ry, rx * 2.0f, ry * 2.0f);
    SolidBrush bodyBrush(bodyColor);
    g.FillEllipse(&bodyBrush, topRect);

    if (pressLeft > 0.04f || pressRight > 0.04f) {
      GraphicsState cs = g.Save();
      GraphicsPath ep;
      ep.AddEllipse(topRect);
      g.SetClip(&ep, CombineModeIntersect);
      if (pressLeft > 0.04f) {
        fillRectC(g, withColorAlpha(glowColor, 0.55f * pressLeft), -rx, 0.0f, rx * 0.96f, ry);
      }
      if (pressRight > 0.04f) {
        fillRectC(g, withColorAlpha(glowColor, 0.55f * pressRight), -rx, -ry, rx * 0.96f, ry);
      }
      g.Restore(cs);
    }

    {
      Pen seamPen(ink, lw * 0.72f);
      setRound(seamPen);
      GraphicsPath seam;
      addQuadBezier(seam, { -4.0f, -ry + 4.0f }, { 4.0f, 0.0f }, { -4.0f, ry - 4.0f });
      g.DrawPath(&seamPen, &seam);
      g.DrawLine(&seamPen, -rx + 5.0f, 0.0f, -4.0f, 0.0f);
    }

    {
      float wpMix = std::clamp(pressMiddle, 0.0f, 1.0f);
      Color wCol = (wpMix > 0.02f) ? blendColor(wheelColor, Color(255, 255, 255, 255), 0.6f * wpMix) : wheelColor;
      GraphicsPath wheelPath;
      addRoundedRect(wheelPath, -29.0f + wpMix * 2.0f, -5.5f + wpMix * 0.6f, 17.0f - wpMix * 2.0f, 11.0f - wpMix * 1.2f, 5.0f);
      fillPathC(g, wCol, wheelPath);
      Pen wp(ink, lw * 0.62f);
      setRound(wp);
      g.DrawPath(&wp, &wheelPath);
    }

    g.DrawEllipse(&inkPen, topRect);
    g.Restore(st);
  }

  struct V2ArmShape {
    Pt shTop, shBot, tip, topC1, topC2, botC1, botC2;
    Pt toe1A, toe1B, toe2A, toe2B;
  };

  static V2ArmShape blendV2ArmShape(const V2ArmShape& a, const V2ArmShape& b, float t) {
    return {
      lerpPt(a.shTop, b.shTop, t), lerpPt(a.shBot, b.shBot, t), lerpPt(a.tip, b.tip, t),
      lerpPt(a.topC1, b.topC1, t), lerpPt(a.topC2, b.topC2, t),
      lerpPt(a.botC1, b.botC1, t), lerpPt(a.botC2, b.botC2, t),
      lerpPt(a.toe1A, b.toe1A, t), lerpPt(a.toe1B, b.toe1B, t),
      lerpPt(a.toe2A, b.toe2A, t), lerpPt(a.toe2B, b.toe2B, t)
    };
  }

/// Builds a guaranteed constant-volume chubby Video-2 mitten arm from `shoulder` to exact key center `keyPoint`.
  static V2ArmShape v2ChubbySlamArm(Pt shoulder, Pt keyPoint, float archSign) {
    (void)archSign;
    Pt target = { keyPoint.x, keyPoint.y - 4.0f };
    float dx = target.x - shoulder.x;
    float dy = target.y - shoulder.y;
    float dist = std::max(56.0f, std::hypot(dx, dy));
    float ux = dx / dist, uy = dy / dist;
    float nx = -uy, ny = ux;
    if (ny > 0.0f) { nx = -nx; ny = -ny; }

    constexpr float rS = 34.0f;
    constexpr float rP = 33.0f;
    float archLift = 14.0f * std::fabs(ux);

    Pt shTop = { shoulder.x + nx * rS, std::max(shoulder.y + ny * rS, 304.0f) };
    Pt shBot = { shoulder.x - nx * rS, shoulder.y - ny * rS };
    Pt tip   = { target.x + ux * 16.0f, target.y + uy * 16.0f };

    Pt topC1 = { lerpF(shTop.x, target.x + nx * rP, 0.42f), std::max(lerpF(shTop.y, target.y + ny * rP, 0.42f) - archLift, 286.0f) };
    Pt topC2 = { target.x + nx * (rP * 1.15f) + ux * 8.0f, target.y + ny * (rP * 1.15f) + uy * 8.0f };
    Pt botC1 = { target.x - nx * (rP * 1.15f) + ux * 8.0f, target.y - ny * (rP * 1.15f) + uy * 8.0f };
    Pt botC2 = { lerpF(shBot.x, target.x - nx * rP, 0.42f), lerpF(shBot.y, target.y - ny * rP, 0.42f) - archLift * 0.4f };

    Pt tBase = { target.x - ux * 10.0f, target.y - uy * 10.0f };
    constexpr float tLen = 24.0f;
    Pt toe1A = { tBase.x + nx * 10.0f, tBase.y + ny * 10.0f };
    Pt toe1B = { toe1A.x + ux * tLen, toe1A.y + uy * tLen };
    Pt toe2A = { tBase.x - nx * 12.0f, tBase.y - ny * 12.0f };
    Pt toe2B = { toe2A.x + ux * tLen, toe2A.y + uy * tLen };

    return { shTop, shBot, tip, topC1, topC2, botC1, botC2, toe1A, toe1B, toe2A, toe2B };
  }

  static void drawV2LeftArm(
    Gdiplus::Graphics& g, float pose, float mouseBlend, Pt mouseTarget,
    const Pt* slamTarget, Gdiplus::Color cream, Gdiplus::Color taupe, Gdiplus::Color ink,
    float lw, float swingVelocity = 0.0f
  ) {
    using namespace Gdiplus;
    const V2ArmShape poseA = {
      { 416.0f, 312.0f }, { 416.0f, 374.0f }, { 242.0f, 346.0f },
      { 344.0f, 288.0f }, { 260.0f, 298.0f }, { 242.0f, 392.0f }, { 332.0f, 386.0f },
      { 256.0f, 356.0f }, { 258.0f, 380.0f }, { 278.0f, 360.0f }, { 280.0f, 384.0f }
    };
    V2ArmShape poseB = slamTarget
      ? v2ChubbySlamArm({ 426.0f, 350.0f }, *slamTarget, -1.0f)
      : V2ArmShape{
        { 422.0f, 326.0f }, { 432.0f, 392.0f }, { 274.0f, 412.0f },
        { 348.0f, 318.0f }, { 284.0f, 356.0f }, { 272.0f, 454.0f }, { 348.0f, 434.0f },
        { 288.0f, 414.0f }, { 292.0f, 440.0f }, { 310.0f, 416.0f }, { 314.0f, 442.0f }
      };
    const V2ArmShape poseC = {
      { 422.0f, 262.0f }, { 434.0f, 336.0f }, { 258.0f, 248.0f },
      { 360.0f, 222.0f }, { 286.0f, 204.0f }, { 254.0f, 298.0f }, { 352.0f, 312.0f },
      { 274.0f, 246.0f }, { 274.0f, 278.0f }, { 296.0f, 254.0f }, { 296.0f, 286.0f }
    };
    const V2ArmShape poseM = {
      { 414.0f, 298.0f }, { 414.0f, 356.0f }, { mouseTarget.x - 16.0f, mouseTarget.y - 2.0f },
      { 330.0f, 274.0f }, { mouseTarget.x + 28.0f, mouseTarget.y - 36.0f },
      { mouseTarget.x - 12.0f, mouseTarget.y + 38.0f }, { 312.0f, 358.0f },
      { mouseTarget.x - 2.0f, mouseTarget.y + 6.0f }, { mouseTarget.x - 2.0f, mouseTarget.y + 28.0f },
      { mouseTarget.x + 18.0f, mouseTarget.y + 8.0f }, { mouseTarget.x + 18.0f, mouseTarget.y + 30.0f }
    };

    V2ArmShape typingShape = (pose >= 0.0f)
      ? blendV2ArmShape(poseA, poseC, std::min(1.05f, pose))
      : blendV2ArmShape(poseA, poseB, std::min(1.05f, -pose));
    V2ArmShape sh = (mouseBlend > 0.01f) ? blendV2ArmShape(typingShape, poseM, mouseBlend) : typingShape;

    GraphicsPath fillPath, strokePath;
    strokePath.AddBezier(PointF(sh.shTop.x, sh.shTop.y), PointF(sh.topC1.x, sh.topC1.y), PointF(sh.topC2.x, sh.topC2.y), PointF(sh.tip.x, sh.tip.y));
    strokePath.AddBezier(PointF(sh.tip.x, sh.tip.y), PointF(sh.botC1.x, sh.botC1.y), PointF(sh.botC2.x, sh.botC2.y), PointF(sh.shBot.x, sh.shBot.y));
    fillPath.AddBezier(PointF(sh.shTop.x, sh.shTop.y), PointF(sh.topC1.x, sh.topC1.y), PointF(sh.topC2.x, sh.topC2.y), PointF(sh.tip.x, sh.tip.y));
    fillPath.AddBezier(PointF(sh.tip.x, sh.tip.y), PointF(sh.botC1.x, sh.botC1.y), PointF(sh.botC2.x, sh.botC2.y), PointF(sh.shBot.x, sh.shBot.y));
    fillPath.CloseFigure();

    if (whiteOutlineEnabled()) {
      Pen rimPen(blackOutline(), lw + 9.0f);
      setRound(rimPen);
      g.DrawPath(&rimPen, &strokePath);
    }

    {
      Color cols[3] = { taupe, taupe, cream };
      REAL locs[3] = { 0.0f, 0.42f, 0.80f };
      PointF start(sh.tip.x, sh.tip.y);
      PointF end((sh.shTop.x + sh.shBot.x) * 0.5f, (sh.shTop.y + sh.shBot.y) * 0.5f);
      fillClampedLinearGradient(g, &fillPath, nullptr, start, end, cols, locs, 3);
    }

    Pen pen(ink, lw);
    setRound(pen);
    g.DrawPath(&pen, &strokePath);

    Pen toePen(ink, lw * 0.88f);
    setRound(toePen);
    g.DrawLine(&toePen, sh.toe1A.x, sh.toe1A.y, sh.toe1B.x, sh.toe1B.y);
    g.DrawLine(&toePen, sh.toe2A.x, sh.toe2A.y, sh.toe2B.x, sh.toe2B.y);

    float spd = std::fabs(swingVelocity);
    if (spd > 4.2f && mouseBlend < 0.2f) {
      float a = std::min(0.45f, (spd - 4.2f) / 10.0f);
      float dir = (swingVelocity > 0.0f) ? 1.0f : -1.0f;
      Pen arcPen(scaleAlpha(ink, a), lw * 0.55f);
      setRound(arcPen);
      GraphicsPath a1, a2;
      addQuadBezier(a1, { sh.tip.x - 16.0f, sh.tip.y + dir * 22.0f }, { sh.tip.x - 24.0f, sh.tip.y + dir * 48.0f }, { sh.tip.x + 14.0f, sh.tip.y + dir * 68.0f });
      addQuadBezier(a2, { sh.tip.x +  6.0f, sh.tip.y + dir * 28.0f }, { sh.tip.x +  2.0f, sh.tip.y + dir * 50.0f }, { sh.tip.x + 34.0f, sh.tip.y + dir * 64.0f });
      g.DrawPath(&arcPen, &a1);
      g.DrawPath(&arcPen, &a2);
    }
  }

  static void drawV2RightArm(
    Gdiplus::Graphics& g, float pose, const Pt* slamTarget,
    Gdiplus::Color cream, Gdiplus::Color taupe, Gdiplus::Color ink,
    float lw, float swingVelocity = 0.0f
  ) {
    using namespace Gdiplus;
    const V2ArmShape poseA = {
      { 616.0f, 344.0f }, { 618.0f, 406.0f }, { 410.0f, 368.0f },
      { 544.0f, 306.0f }, { 432.0f, 306.0f }, { 406.0f, 414.0f }, { 522.0f, 414.0f },
      { 426.0f, 374.0f }, { 426.0f, 402.0f }, { 452.0f, 378.0f }, { 452.0f, 404.0f }
    };
    const V2ArmShape poseB = {
      { 626.0f, 344.0f }, { 608.0f, 382.0f }, { 422.0f, 294.0f },
      { 564.0f, 278.0f }, { 458.0f, 226.0f }, { 416.0f, 344.0f }, { 518.0f, 350.0f },
      { 440.0f, 296.0f }, { 442.0f, 332.0f }, { 464.0f, 306.0f }, { 466.0f, 338.0f }
    };
    V2ArmShape poseC = slamTarget
      ? v2ChubbySlamArm({ 604.0f, 372.0f }, *slamTarget, 1.0f)
      : V2ArmShape{
        { 586.0f, 346.0f }, { 608.0f, 404.0f }, { 406.0f, 414.0f },
        { 498.0f, 344.0f }, { 422.0f, 356.0f }, { 404.0f, 464.0f }, { 500.0f, 446.0f },
        { 420.0f, 422.0f }, { 420.0f, 452.0f }, { 446.0f, 426.0f }, { 446.0f, 454.0f }
      };

    V2ArmShape sh = (pose >= 0.0f)
      ? blendV2ArmShape(poseA, poseB, std::min(1.05f, pose))
      : blendV2ArmShape(poseA, poseC, std::min(1.05f, -pose));

    if (pose > 0.35f) {
      fillRectC(g, scaleAlpha(cream, smoothstep(0.35f, 0.85f, pose)), 446.0f, 332.0f, 164.0f, 32.0f);
    }

    GraphicsPath fillPath, strokePath;
    strokePath.AddBezier(PointF(sh.shTop.x, sh.shTop.y), PointF(sh.topC1.x, sh.topC1.y), PointF(sh.topC2.x, sh.topC2.y), PointF(sh.tip.x, sh.tip.y));
    strokePath.AddBezier(PointF(sh.tip.x, sh.tip.y), PointF(sh.botC1.x, sh.botC1.y), PointF(sh.botC2.x, sh.botC2.y), PointF(sh.shBot.x, sh.shBot.y));
    fillPath.AddBezier(PointF(sh.shTop.x, sh.shTop.y), PointF(sh.topC1.x, sh.topC1.y), PointF(sh.topC2.x, sh.topC2.y), PointF(sh.tip.x, sh.tip.y));
    fillPath.AddBezier(PointF(sh.tip.x, sh.tip.y), PointF(sh.botC1.x, sh.botC1.y), PointF(sh.botC2.x, sh.botC2.y), PointF(sh.shBot.x, sh.shBot.y));
    fillPath.CloseFigure();

    if (whiteOutlineEnabled()) {
      Pen rimPen(blackOutline(), lw + 8.4f);
      setRound(rimPen);
      g.DrawPath(&rimPen, &strokePath);
    }

    {
      Color cols[3] = { taupe, taupe, cream };
      REAL locs[3] = { 0.0f, 0.45f, 0.84f };
      PointF start(sh.tip.x, sh.tip.y);
      PointF end((sh.shTop.x + sh.shBot.x) * 0.5f, (sh.shTop.y + sh.shBot.y) * 0.5f);
      fillClampedLinearGradient(g, &fillPath, nullptr, start, end, cols, locs, 3);
    }

    Pen pen(ink, lw);
    setRound(pen);
    g.DrawPath(&pen, &strokePath);

    Pen toePen(ink, lw * 0.88f);
    setRound(toePen);
    g.DrawLine(&toePen, sh.toe1A.x, sh.toe1A.y, sh.toe1B.x, sh.toe1B.y);
    g.DrawLine(&toePen, sh.toe2A.x, sh.toe2A.y, sh.toe2B.x, sh.toe2B.y);

    float spd = std::fabs(swingVelocity);
    if (spd > 4.2f) {
      float a = std::min(0.45f, (spd - 4.2f) / 10.0f);
      float dir = (swingVelocity > 0.0f) ? 1.0f : -1.0f;
      Pen arcPen(scaleAlpha(ink, a), lw * 0.55f);
      setRound(arcPen);
      GraphicsPath a1;
      addQuadBezier(a1, { sh.tip.x - 14.0f, sh.tip.y + dir * 24.0f }, { sh.tip.x - 20.0f, sh.tip.y + dir * 48.0f }, { sh.tip.x + 12.0f, sh.tip.y + dir * 68.0f });
      g.DrawPath(&arcPen, &a1);
    }
  }

  static void drawNativeScruffDragCat(
    Gdiplus::Graphics& g,
    const CatPhysics& physics,
    const SkinSpec& skin,
    EyeColorTheme eyeTheme,
    const KeyboardSkinSpec& kbSkin,
    KeyboardTheme kbTheme,
    bool showKeyLegends,
    bool keyboardMarquee,
    bool overrideSkinIris,
    float lift,
    bool flipped = false
  ) {
    using namespace Gdiplus;
    float liftS = smoothstep(0.0f, 1.0f, lift);
    float startle = 0.0f;
    if (physics.isScruffDragging_) {
      if (physics.scruffHoldTime < 0.14f) {
        startle = 1.0f;
      } else {
        startle = std::max(0.0f, 1.0f - (physics.scruffHoldTime - 0.14f) / 0.08f);
      }
    } else {
      startle = (physics.scruffDropTimer > 0.01f) ? std::min(1.0f, physics.scruffDropTimer / 0.12f) : 1.0f;
    }
    float swingH = std::clamp(physics.scruffSwing.value, -1.0f, 1.0f);
    float swingY = std::clamp(physics.scruffSwingY.value, -0.92f, 0.92f);
    float tailSwing = std::clamp(physics.scruffTailSwing.value, -1.25f, 1.25f);
    float idleSway = std::sin(physics.time * 4.2f) * 0.045f * (1.0f - startle);
    float limbSwing = std::clamp(swingH * 0.85f, -0.82f, 0.82f) * (1.0f - startle * 0.45f) + idleSway;
    float upBillow = std::max(0.0f, -swingY);

    const SkinPalette& pal = skin.palette;
    const Build& bd = buildOf(skin);
    float hs = skin.shape.headScale;
    float bw = skin.shape.bodyWidth;
    float nw = skin.shape.neckWidth;
    bool isDazed = (skin.renderStyle == SkinRenderStyle::Dazed);
    bool isBlackRim = isClassicBlackRim(skin);
    Color limbInk = isBlackRim
      ? Color(72, 240, 240, 240)
      : (pal.outline.set ? col(pal.outline) : Color(66, 46, 38, 31));

    bool isSleek = (skin.shape.build == SkinBuild::Sleek);
    float plump = std::clamp((bw - 1.0f) + (isSleek ? -0.15f : 0.0f), -0.35f, 0.38f);
    float limbWScale = std::clamp((bd.limbStartW / 19.0f) * (1.0f + plump * 0.62f), 0.72f, 1.30f);
    float limbLenScale = std::clamp(1.0f - plump * 0.28f + (isSleek ? 0.07f : 0.0f), 0.84f, 1.18f);

    float baseShiftX = physics.bodyShiftX.value + swingH * 10.0f;
    float liftY = -liftS * 12.0f + std::sin(physics.time * 3.8f) * 2.0f * (1.0f - startle) + swingY * 5.0f;
    Pt headCenter = {
      180.0f + baseShiftX,
      lerpF(94.0f, 108.0f, startle) + liftY + (hs - 1.0f) * 6.0f
    };

    float cheekHalfW = bd.cheekHalfW * skin.shape.cheekFullness * hs;
    float crownY = bd.crownBaseY * hs;
    float cheekY = bd.cheekY * hs;
    float chinY = 33.0f * hs;

    float scruffTuftH = lerpF(6.2f, 3.8f, startle) * hs;
    Pt scruffPinch = { headCenter.x, headCenter.y + crownY - scruffTuftH };

    float torsoLen = lerpF(124.0f - plump * 18.0f + (isSleek ? 10.0f : 0.0f), 104.0f - plump * 12.0f, startle) * (1.0f + swingY * 0.08f);
    float torsoBottomY = headCenter.y + torsoLen;
    float hipLagX = (swingH * 22.0f + idleSway * 16.0f) * (1.0f - startle * 0.35f);

    float neckHalfW = std::max(18.0f * hs, (cheekHalfW - bd.neckPinchX * hs) * nw);
    float waistHalfW = bd.waistCtrlW * bw * lerpF(0.84f + plump * 0.24f, 0.92f + plump * 0.20f, startle);
    float hipHalfW = bd.hipHalfW * bw * lerpF(0.95f + plump * 0.26f, 1.00f + plump * 0.20f, startle);
    float bottomDip = 12.0f + std::max(0.0f, plump) * 14.0f;
    float rumpCenterX = headCenter.x + hipLagX;

    auto rot = [](Pt pt, Pt pivot, float angle) -> Pt {
      float dx = pt.x - pivot.x, dy = pt.y - pivot.y;
      float c = std::cos(angle), s = std::sin(angle);
      return { pivot.x + dx * c - dy * s, pivot.y + dx * s + dy * c };
    };

    GraphicsPath longCatPath;
    {
      float tuftBaseX = std::min(12.5f * hs, cheekHalfW * 0.31f);
      float rCheekX = headCenter.x + cheekHalfW;
      float lCheekX = headCenter.x - cheekHalfW;
      float cheekPosY = headCenter.y + cheekY;
      float neckCtrlY = headCenter.y + bd.neckCtrlY * hs;
      float waistY = headCenter.y + torsoLen * 0.48f;
      float hipY = torsoBottomY - 14.0f;
      float waistCenterX = headCenter.x + hipLagX * 0.34f;
      float botHalf = hipHalfW * 0.62f;

      PointF pPinch(scruffPinch.x, scruffPinch.y);
      PointF pRBase(headCenter.x + tuftBaseX, headCenter.y + crownY + 0.5f * hs);
      PointF pRCheek(rCheekX, cheekPosY);
      PointF pRHip(rumpCenterX + hipHalfW, hipY);
      PointF pBot(rumpCenterX, torsoBottomY + bottomDip);
      PointF pLHip(rumpCenterX - hipHalfW, hipY);
      PointF pLCheek(lCheekX, cheekPosY);
      PointF pLBase(headCenter.x - tuftBaseX, headCenter.y + crownY + 0.5f * hs);

      longCatPath.AddBezier(pPinch, PointF(headCenter.x + tuftBaseX * 0.56f, scruffPinch.y + scruffTuftH * 0.06f), PointF(headCenter.x + tuftBaseX * 0.80f, headCenter.y + crownY - scruffTuftH * 0.14f), pRBase);
      longCatPath.AddBezier(pRBase, PointF(headCenter.x + bd.crownCtrlW * hs, headCenter.y + crownY), PointF(rCheekX + 1.5f * hs, headCenter.y + bd.cheekCtrlTopY * hs), pRCheek);
      longCatPath.AddBezier(pRCheek, PointF(headCenter.x + neckHalfW, neckCtrlY), PointF(waistCenterX + waistHalfW, waistY), pRHip);
      longCatPath.AddBezier(pRHip, PointF(rumpCenterX + hipHalfW * 0.96f, torsoBottomY + bottomDip * 0.55f), PointF(rumpCenterX + botHalf, torsoBottomY + bottomDip), pBot);
      longCatPath.AddBezier(pBot, PointF(rumpCenterX - botHalf, torsoBottomY + bottomDip), PointF(rumpCenterX - hipHalfW * 0.96f, torsoBottomY + bottomDip * 0.55f), pLHip);
      longCatPath.AddBezier(pLHip, PointF(waistCenterX - waistHalfW, waistY), PointF(headCenter.x - neckHalfW, neckCtrlY), pLCheek);
      longCatPath.AddBezier(pLCheek, PointF(lCheekX - 1.5f * hs, headCenter.y + bd.cheekCtrlTopY * hs), PointF(headCenter.x - bd.crownCtrlW * hs, headCenter.y + crownY), pLBase);
      longCatPath.AddBezier(pLBase, PointF(headCenter.x - tuftBaseX * 0.80f, headCenter.y + crownY - scruffTuftH * 0.14f), PointF(headCenter.x - tuftBaseX * 0.56f, scruffPinch.y + scruffTuftH * 0.06f), pPinch);
      longCatPath.CloseFigure();
    }

    auto dragBodyMap = [&](SkinPoint pt) -> PointF {
      float u = (pt.y + 98.0f) / 110.0f;
      float uC = std::clamp(u, 0.0f, 1.15f);
      float ySpan = (torsoBottomY + bottomDip * 0.78f) - headCenter.y;
      float mappedY = headCenter.y + u * ySpan;
      float baseRefW = std::max(1.0f, bd.hipHalfW * bw);
      float targetW = lerpF(waistHalfW / std::max(1.0f, bd.waistCtrlW * bw), hipHalfW / baseRefW, smoothstep(0.35f, 0.95f, uC));
      float wScale = lerpF(1.0f, targetW, smoothstep(0.18f, 0.55f, uC));
      float swayX = hipLagX * uC * uC;
      return PointF(headCenter.x + pt.x * bw * wScale + swayX, mappedY);
    };

    Pt tailPivot = { rumpCenterX + hipHalfW * 0.60f, torsoBottomY - 16.0f };
    float tailLen = 76.0f * skin.shape.tailLength * (1.0f + swingY * 0.14f);
    float tailW = std::max(8.0f, (isDazed ? 13.0f : bd.tailWidth * skin.shape.tailThickness) * 1.08f);
    float rawTailAng = (tailSwing * (1.0f - startle * 0.25f) + idleSway * 1.5f) * 0.85f;
    float tailAng = std::clamp(rawTailAng, -1.05f, 0.75f);
    Pt tailRoot = tailPivot;
    Pt baseC1 = { tailPivot.x + 26.0f + upBillow * 10.0f, tailPivot.y + tailLen * 0.22f - upBillow * 10.0f };
    Pt baseC2 = { tailPivot.x + 36.0f + upBillow * 18.0f, tailPivot.y + tailLen * 0.64f - upBillow * 26.0f };
    Pt baseTip = { tailPivot.x + 24.0f + upBillow * 24.0f, tailPivot.y + tailLen - upBillow * 40.0f };
    Pt tailC1 = rot(baseC1, tailPivot, tailAng * 0.45f);
    Pt tailC2 = rot(baseC2, tailPivot, tailAng * 0.92f);
    Pt tailTip = rot(baseTip, tailPivot, tailAng * 1.26f);
    GraphicsPath tailCurvePath;
    tailCurvePath.AddBezier(PointF(tailRoot.x, tailRoot.y), PointF(tailC1.x, tailC1.y), PointF(tailC2.x, tailC2.y), PointF(tailTip.x, tailTip.y));

    struct DragLimb {
      Pt root, tip;
      float startW, endW, bendX;
      int armDir; // -1 = leftArm, +1 = rightArm, 0 = hind
      bool isBehindBody;
    };
    auto makeLimb = [&](Pt rootA, Pt tipA, Pt rootB, Pt tipB, float w0, float w1, float bendX, float swingScale, float splayDir, int armDir, bool isBehindBody) -> DragLimb {
      Pt r = lerpPt(rootA, rootB, startle);
      Pt baseTip = lerpPt(tipA, tipB, startle);
      float lenFactor = (1.0f + swingY * 0.16f) * limbLenScale;
      Pt stretched = {
        r.x + (baseTip.x - r.x) * lenFactor,
        r.y + (baseTip.y - r.y) * lenFactor - upBillow * 6.0f
      };
      float ang = limbSwing * swingScale + upBillow * 0.20f * splayDir;
      Pt t = rot(stretched, r, ang);
      float dynBendX = bendX + limbSwing * 11.0f * swingScale;
      return { r, t, w0 * limbWScale, w1 * limbWScale, dynBendX, armDir, isBehindBody };
    };

    float shoulderY = headCenter.y + 42.0f * hs;
    float shoulderInX = std::max(12.0f * hs, std::min(neckHalfW * 0.72f, waistHalfW * 0.56f));
    float armLen = 56.0f;
    DragLimb frontLeftLimb = makeLimb(
      { headCenter.x - shoulderInX + hipLagX * 0.16f, shoulderY },
      { headCenter.x - shoulderInX + 1.5f + hipLagX * 0.30f, shoulderY + armLen },
      { headCenter.x - shoulderInX + hipLagX * 0.12f, shoulderY + 3.0f },
      { headCenter.x - shoulderInX - 4.0f + hipLagX * 0.22f, shoulderY + armLen * 0.84f },
      13.6f, 12.4f, -1.5f, 0.42f, -0.65f, -1, false
    );
    DragLimb frontRightLimb = makeLimb(
      { headCenter.x + shoulderInX + hipLagX * 0.16f, shoulderY },
      { headCenter.x + shoulderInX - 1.5f + hipLagX * 0.30f, shoulderY + armLen },
      { headCenter.x + shoulderInX + hipLagX * 0.12f, shoulderY + 3.0f },
      { headCenter.x + shoulderInX + 4.0f + hipLagX * 0.22f, shoulderY + armLen * 0.84f },
      13.6f, 12.4f, 1.5f, 0.42f, 0.65f, 1, false
    );

    float hindRootX = std::max(13.0f, hipHalfW * 0.42f);
    float hindRootY = torsoBottomY + bottomDip * 0.20f - 12.0f;
    float hindLen = 46.0f;
    DragLimb backLeftLimb = makeLimb(
      { rumpCenterX - hindRootX, hindRootY },
      { rumpCenterX - hindRootX - 2.5f, hindRootY + hindLen },
      { rumpCenterX - hindRootX - 1.0f, hindRootY - 3.0f },
      { rumpCenterX - hindRootX - 7.5f, hindRootY + hindLen * 0.80f },
      15.2f, 12.8f, -1.5f, 0.68f, -0.65f, 0, true
    );
    DragLimb backRightLimb = makeLimb(
      { rumpCenterX + hindRootX, hindRootY },
      { rumpCenterX + hindRootX + 2.5f, hindRootY + hindLen },
      { rumpCenterX + hindRootX + 1.0f, hindRootY - 3.0f },
      { rumpCenterX + hindRootX + 7.5f, hindRootY + hindLen * 0.80f },
      15.2f, 12.8f, 1.5f, 0.68f, 0.65f, 0, true
    );

    struct LimbGeo {
      Pt p0L, p0R, p1L, p1R, midL, midR;
      float r1;
    };
    auto buildLimbPaths = [](const DragLimb& limb, GraphicsPath& closed, GraphicsPath& rim, GraphicsPath& ink) -> LimbGeo {
      float dx = limb.tip.x - limb.root.x, dy = limb.tip.y - limb.root.y;
      float len = std::max(1.0f, std::hypot(dx, dy));
      float ux = dx / len, uy = dy / len;
      float nx = -uy, ny = ux;
      float r0 = limb.startW * 0.5f, r1 = limb.endW * 0.5f;
      Pt p0L = { limb.root.x + nx * r0, limb.root.y + ny * r0 };
      Pt p0R = { limb.root.x - nx * r0, limb.root.y - ny * r0 };
      Pt p1L = { limb.tip.x + nx * r1, limb.tip.y + ny * r1 };
      Pt p1R = { limb.tip.x - nx * r1, limb.tip.y - ny * r1 };
      Pt midL = { (p0L.x + p1L.x) * 0.5f + limb.bendX * 0.5f + nx * 1.2f, (p0L.y + p1L.y) * 0.5f + ny * 1.2f };
      Pt midR = { (p0R.x + p1R.x) * 0.5f + limb.bendX * 0.5f - nx * 1.2f, (p0R.y + p1R.y) * 0.5f - ny * 1.2f };
      PointF pawC1(p1L.x + ux * r1 * 1.25f, p1L.y + uy * r1 * 1.25f);
      PointF pawC2(p1R.x + ux * r1 * 1.25f, p1R.y + uy * r1 * 1.25f);
      auto addRim = [&](GraphicsPath& gp) {
        addQuadBezier(gp, p0L, midL, p1L);
        gp.AddBezier(PointF(p1L.x, p1L.y), pawC1, pawC2, PointF(p1R.x, p1R.y));
        addQuadBezier(gp, p1R, midR, p0R);
      };
      addRim(rim);
      addRim(closed);
      closed.AddBezier(PointF(p0R.x, p0R.y),
              PointF(p0R.x - ux * r0 * 0.85f, p0R.y - uy * r0 * 0.85f),
              PointF(p0L.x - ux * r0 * 0.85f, p0L.y - uy * r0 * 0.85f),
              PointF(p0L.x, p0L.y));
      closed.CloseFigure();

      constexpr float t0 = 0.24f;
      constexpr float omt = 1.0f - t0;
      Pt s0L = { omt * omt * p0L.x + 2.0f * omt * t0 * midL.x + t0 * t0 * p1L.x,
           omt * omt * p0L.y + 2.0f * omt * t0 * midL.y + t0 * t0 * p1L.y };
      Pt scL = { omt * midL.x + t0 * p1L.x, omt * midL.y + t0 * p1L.y };
      Pt s0R = { omt * omt * p0R.x + 2.0f * omt * t0 * midR.x + t0 * t0 * p1R.x,
           omt * omt * p0R.y + 2.0f * omt * t0 * midR.y + t0 * t0 * p1R.y };
      Pt scR = { omt * midR.x + t0 * p1R.x, omt * midR.y + t0 * p1R.y };
      addQuadBezier(ink, s0L, scL, p1L);
      ink.AddBezier(PointF(p1L.x, p1L.y), pawC1, pawC2, PointF(p1R.x, p1R.y));
      addQuadBezier(ink, p1R, scR, s0R);
      return { p0L, p0R, p1L, p1R, midL, midR, r1 };
    };

    drawWithLayerAlpha(g, smoothstep(0.0f, 0.22f, lift), [&](Graphics& lg) {
      GraphicsState pState = lg.Save();
      float bodyPendulum = std::clamp(swingH * 0.16f, -0.17f, 0.17f);
      if (std::fabs(bodyPendulum) > 0.001f) {
        lg.TranslateTransform(scruffPinch.x, scruffPinch.y);
        lg.RotateTransform(bodyPendulum * RadToDeg);
        lg.TranslateTransform(-scruffPinch.x, -scruffPinch.y);
      }

      auto drawDragLimb = [&](const DragLimb& limb) {
        GraphicsPath fillP, rimP, inkP;
        LimbGeo geo = buildLimbPaths(limb, fillP, rimP, inkP);
        if (isDazed && limb.armDir != 0) {
          std::vector<PointF> leftEdge, rightEdge;
          for (int i = 0; i <= 8; ++i) {
            float t = (float)i / 8.0f, omt = 1.0f - t;
            leftEdge.emplace_back(
              omt * omt * geo.p0L.x + 2.0f * omt * t * geo.midL.x + t * t * geo.p1L.x,
              omt * omt * geo.p0L.y + 2.0f * omt * t * geo.midL.y + t * t * geo.p1L.y);
            rightEdge.emplace_back(
              omt * omt * geo.p0R.x + 2.0f * omt * t * geo.midR.x + t * t * geo.p1R.x,
              omt * omt * geo.p0R.y + 2.0f * omt * t * geo.midR.y + t * t * geo.p1R.y);
          }
          RectF pawRect(limb.tip.x - geo.r1, limb.tip.y - geo.r1 * 0.4f, geo.r1 * 2.0f, geo.r1 * 1.8f);
          drawDazedArm(lg, fillP, leftEdge, rightEdge, pawRect);
          return;
        }

        SkinSpace limbSpace = (limb.armDir < 0) ? SkinSpace::LeftArm : ((limb.armDir > 0) ? SkinSpace::RightArm : SkinSpace::HindLeg);
        const char* limbKey = (limb.armDir < 0) ? "leftArm" : ((limb.armDir > 0) ? "rightArm" : "hindLeg");
        if (isDazed) {
          Color cols[2] = { Color(255, 227, 201, 159), Color(255, 200, 167, 122) };
          REAL locs[2] = { 0.0f, 1.0f };
          fillClampedLinearGradient(lg, &fillP, nullptr, PointF(limb.root.x, limb.root.y), PointF(limb.tip.x, limb.tip.y), cols, locs, 2);
        } else if (isTabby(skin)) {
          Pt ctrl = { (limb.root.x + limb.tip.x) * 0.5f + limb.bendX * 0.5f, (limb.root.y + limb.tip.y) * 0.5f };
          RectF pawRect(limb.tip.x - geo.r1 * 0.9f, limb.tip.y - geo.r1 * 0.45f, geo.r1 * 1.8f, geo.r1 * 1.35f);
          GraphicsState ts = lg.Save();
          lg.SetClip(&fillP, CombineModeIntersect);
          tabby::drawLimb(lg, fillP, pawRect, limb.root, ctrl, limb.tip, limb.startW, limb.endW);
          lg.Restore(ts);
        } else if (skin.colorpoint()) {
          const SkinColor& midC = pal.pointsMid.set ? pal.pointsMid : pal.legs;
          const SkinColor& pointC = pal.points.set ? pal.points : pal.paws;
          if (pointC.sameAs(pal.paws)) {
            Color cols[4] = { withAlpha(pal.body, 0), col(pal.body), col(midC), col(pal.paws) };
            REAL locs[4] = { 0.0f, 0.16f, 0.48f, 0.78f };
            fillClampedLinearGradient(lg, &fillP, nullptr, PointF(limb.root.x, limb.root.y), PointF(limb.tip.x, limb.tip.y), cols, locs, 4);
          } else {
            Color cols[5] = { withAlpha(pal.body, 0), col(pal.body), col(midC), col(pointC), col(pal.paws) };
            REAL locs[5] = { 0.0f, 0.16f, 0.46f, 0.72f, 0.88f };
            fillClampedLinearGradient(lg, &fillP, nullptr, PointF(limb.root.x, limb.root.y), PointF(limb.tip.x, limb.tip.y), cols, locs, 5);
          }
        } else if (auto pgIt = skin.partGradients.find(limbKey); pgIt != skin.partGradients.end()) {
          fillPartGradient(lg, &fillP, PointF(limb.root.x, limb.root.y), PointF(limb.tip.x, limb.tip.y), pgIt->second);
        } else if (!limb.isBehindBody) {
          if (skin.idleLegsTinted) {
            Color cols[3] = { withAlpha(pal.legs, 0), col(pal.legs), col(pal.legs) };
            REAL locs[3] = { 0.04f, 0.32f, 1.0f };
            fillClampedLinearGradient(lg, &fillP, nullptr, PointF(limb.root.x, limb.root.y), PointF(limb.tip.x, limb.tip.y), cols, locs, 3);
          } else {
            fillPathC(lg, col(pal.belly.set ? pal.belly : pal.body), fillP);
          }
        } else {
          const SkinColor& legC = pal.hindLeg.set ? pal.hindLeg : pal.legs;
          const SkinColor& pawC = pal.hindPaw.set ? pal.hindPaw : pal.paws;
          Color cols[2] = { col(legC), col(pawC) };
          REAL locs[2] = { 0.22f, 0.75f };
          fillClampedLinearGradient(lg, &fillP, nullptr, PointF(limb.root.x, limb.root.y), PointF(limb.tip.x, limb.tip.y), cols, locs, 2);
        }

        if (skin.hasPartArt(limbSpace)) {
          float sign = (limb.armDir != 0) ? (float)limb.armDir : ((limb.bendX < 0.0f) ? -1.0f : 1.0f);
          auto armMap = [&](SkinPoint p) -> PointF {
            float t = std::clamp(p.x / 100.0f, 0.0f, 1.0f);
            float omt = 1.0f - t;
            float lx = omt * omt * geo.p0L.x + 2.0f * omt * t * geo.midL.x + t * t * geo.p1L.x;
            float ly = omt * omt * geo.p0L.y + 2.0f * omt * t * geo.midL.y + t * t * geo.p1L.y;
            float rx = omt * omt * geo.p0R.x + 2.0f * omt * t * geo.midR.x + t * t * geo.p1R.x;
            float ry = omt * omt * geo.p0R.y + 2.0f * omt * t * geo.midR.y + t * t * geo.p1R.y;
            float cx = (lx + rx) * 0.5f, cy = (ly + ry) * 0.5f;
            float hx = (rx - lx) * 0.5f, hy = (ry - ly) * 0.5f;
            float u = sign * (p.y / 10.0f);
            return PointF(cx + hx * u, cy + hy * u);
          };
          GraphicsState as = lg.Save();
          lg.SetClip(&fillP, CombineModeIntersect);
          for (const SkinRegion& region : skin.regions) if (region.space == limbSpace) drawRegion(lg, region, armMap);
          for (const SkinMark& mark : skin.marks) if (mark.space == limbSpace) drawMark(lg, mark, armMap);
          lg.Restore(as);
        }

        const SkinPartTexture* dragLimbTex = !isDazed ? skin.partTexture(limbKey) : nullptr;
        if (dragLimbTex) {
          float dx = limb.tip.x - limb.root.x, dy = limb.tip.y - limb.root.y;
          float spanEst = std::max(10.0f, std::hypot(dx, dy));
          float ux = dx / spanEst, uy = dy / spanEst;
          float sign = (limb.armDir != 0) ? (float)limb.armDir : ((limb.bendX < 0.0f) ? -1.0f : 1.0f);
          constexpr int kSteps = 12;
          std::vector<partwarp::StripSample> samples;
          samples.reserve(kSteps + 1);
          for (int i = 0; i <= kSteps; ++i) {
            float xCoord = partwarp::LIMB_UV.x0 + ((float)i / (float)kSteps) * (partwarp::LIMB_UV.x1 - partwarp::LIMB_UV.x0);
            float tRaw = xCoord / 100.0f;
            float tC = std::clamp(tRaw, 0.0f, 1.0f);
            float omt = 1.0f - tC;
            float lx = omt * omt * geo.p0L.x + 2.0f * omt * tC * geo.midL.x + tC * tC * geo.p1L.x;
            float ly = omt * omt * geo.p0L.y + 2.0f * omt * tC * geo.midL.y + tC * tC * geo.p1L.y;
            float rx = omt * omt * geo.p0R.x + 2.0f * omt * tC * geo.midR.x + tC * tC * geo.p1R.x;
            float ry = omt * omt * geo.p0R.y + 2.0f * omt * tC * geo.midR.y + tC * tC * geo.p1R.y;
            if (tRaw < 0.0f) {
              float ex = ux * tRaw * spanEst, ey = uy * tRaw * spanEst;
              lx += ex; ly += ey; rx += ex; ry += ey;
            } else if (tRaw > 1.0f) {
              float ex = ux * (tRaw - 1.0f) * spanEst, ey = uy * (tRaw - 1.0f) * spanEst;
              lx += ex; ly += ey; rx += ex; ry += ey;
            }
            float cx = (lx + rx) * 0.5f, cy = (ly + ry) * 0.5f;
            float hx = (rx - lx) * 0.5f * 1.4f, hy = (ry - ly) * 0.5f * 1.4f;
            samples.push_back({ { cx + hx * sign, cy + hy * sign },
                      { cx - hx * sign, cy - hy * sign }, xCoord });
          }
          GraphicsState dls = lg.Save();
          lg.SetClip(&fillP, CombineModeIntersect);
          drawStripMeshPartTexture(lg, *dragLimbTex, samples, partwarp::LIMB_UV);
          lg.Restore(dls);
        }

        if (!dragLimbTex && !isDazed && !isTabby(skin) && !skin.colorpoint() && !limb.isBehindBody &&
          skin.partGradients.find(limbKey) == skin.partGradients.end() &&
          !pal.paws.sameAs(pal.legs)) {
          Color cuffCols[3] = { withAlpha(pal.paws, 0), col(pal.paws), col(pal.paws) };
          REAL cuffLocs[3] = { 0.74f, 0.85f, 1.0f };
          fillClampedLinearGradient(lg, &fillP, nullptr, PointF(limb.root.x, limb.root.y), PointF(limb.tip.x, limb.tip.y), cuffCols, cuffLocs, 3);
        }

        Pen limbPen(limbInk, isBlackRim ? 1.15f : 1.2f);
        setRound(limbPen);
        lg.DrawPath(&limbPen, &inkP);

        float dx = limb.tip.x - limb.root.x, dy = limb.tip.y - limb.root.y;
        float len = std::max(1.0f, std::hypot(dx, dy));
        float ux = dx / len, uy = dy / len;
        float nx = -uy, ny = ux;
        for (float side : { -1.0f, 1.0f }) {
          float ax = limb.tip.x + nx * side * 2.5f + ux * 1.6f;
          float ay = limb.tip.y + ny * side * 2.5f + uy * 1.6f;
          float bx = limb.tip.x + nx * side * 2.5f + ux * (limb.endW * 0.44f);
          float by = limb.tip.y + ny * side * 2.5f + uy * (limb.endW * 0.44f);
          lg.DrawLine(&limbPen, ax, ay, bx, by);
        }
      };

      const DragLimb* limbs[4] = { &backLeftLimb, &backRightLimb, &frontLeftLimb, &frontRightLimb };
      if (whiteOutlineEnabled()) {
        float whiteRimW = BlackOutlineW * 2.0f + (pal.outline.set ? 2.0f : 0.0f);
        Pen tailRimPen(blackOutline(), tailW + whiteRimW);
        setRound(tailRimPen);
        lg.DrawPath(&tailRimPen, &tailCurvePath);

        Pen rimPen(blackOutline(), whiteRimW);
        setRound(rimPen);
        for (const DragLimb* l : limbs) {
          GraphicsPath fp, rp, ip;
          buildLimbPaths(*l, fp, rp, ip);
          lg.DrawPath(&rimPen, &rp);
        }
        drawEarsLayer(lg, headCenter, physics, skin, true);
        auto outlineState = lg.Save();
          clipTemplateSkull(lg, skin, headCenter, physics, true);
          lg.DrawPath(&rimPen, &longCatPath);
          lg.Restore(outlineState);
      }

      if (pal.outline.set && !isDazed) {
        Pen tailOutPen(col(pal.outline), tailW + 2.4f);
        setRound(tailOutPen);
        lg.DrawPath(&tailOutPen, &tailCurvePath);
        Pen outPen(col(pal.outline), 2.4f);
        setRound(outPen);
        for (const DragLimb* l : limbs) {
          GraphicsPath fp, rp, ip;
          buildLimbPaths(*l, fp, rp, ip);
          lg.DrawPath(&outPen, &rp);
        }
        auto outlineState = lg.Save();
          clipTemplateSkull(lg, skin, headCenter, physics, true);
          lg.DrawPath(&outPen, &longCatPath);
          lg.Restore(outlineState);
      }

      {
        Pen tailPen(isDazed ? Color(255, 40, 49, 87) : col(pal.tail), tailW);
        setRound(tailPen);
        if (isTabby(skin) && !isDazed) {
          tabby::drawTail(lg, tailPen, PointF(tailRoot.x, tailRoot.y), PointF(tailC1.x, tailC1.y), PointF(tailC2.x, tailC2.y), PointF(tailTip.x, tailTip.y));
        } else {
          if (!isBlackRim && !pal.outline.set) {
            Pen subtlePen(Color(41, 0, 0, 0), tailW + 2.0f);
            setRound(subtlePen);
            lg.DrawPath(&subtlePen, &tailCurvePath);
          }
          if (!isDazed && skin.partGradients.count("tail")) {
            GraphicsPath tailFill;
            tailFill.AddBezier(PointF(tailRoot.x, tailRoot.y), PointF(tailC1.x, tailC1.y), PointF(tailC2.x, tailC2.y), PointF(tailTip.x, tailTip.y));
            tailFill.Widen(&tailPen);
            fillPartGradient(lg, &tailFill, PointF(tailRoot.x, tailRoot.y), PointF(tailTip.x, tailTip.y), skin.partGradients.at("tail"));
          } else {
            lg.DrawPath(&tailPen, &tailCurvePath);
          }
          if (pal.stripes.set && !isBlackRim && !skin.colorpoint() && !isDazed) {
            auto evalTailPt = [&](float t) -> PointF {
              float u = 1.0f - t;
              return PointF(
                u*u*u*tailRoot.x + 3*u*u*t*tailC1.x + 3*u*t*t*tailC2.x + t*t*t*tailTip.x,
                u*u*u*tailRoot.y + 3*u*u*t*tailC1.y + 3*u*t*t*tailC2.y + t*t*t*tailTip.y
              );
            };
            Pen ringPen(colMul(pal.stripes, 0.42f), tailW * 0.88f);
            ringPen.SetStartCap(LineCapFlat); ringPen.SetEndCap(LineCapFlat);
            for (float t0 : { 0.24f, 0.50f, 0.74f }) {
              lg.DrawLine(&ringPen, evalTailPt(t0), evalTailPt(t0 + 0.09f));
            }
          }
          const SkinPartTexture* dragTailTex = !isDazed ? skin.partTexture("tail") : nullptr;
          if (!dragTailTex && !isDazed && pal.tailTip.set) {
            const float tipT = 0.78f;
            Pt ta = lerpPt(tailRoot, tailC1, tipT), tb = lerpPt(tailC1, tailC2, tipT), tq = lerpPt(tailC2, tailTip, tipT);
            Pt td = lerpPt(ta, tb, tipT), te = lerpPt(tb, tq, tipT), ts = lerpPt(td, te, tipT);
            Pen tipPen(col(pal.tailTip), tailW);
            setRound(tipPen);
            lg.DrawBezier(&tipPen, PointF(ts.x, ts.y), PointF(te.x, te.y), PointF(tq.x, tq.y), PointF(tailTip.x, tailTip.y));
          }
          if (dragTailTex) {
            GraphicsPath tailOutline;
            tailOutline.AddBezier(PointF(tailRoot.x, tailRoot.y), PointF(tailC1.x, tailC1.y), PointF(tailC2.x, tailC2.y), PointF(tailTip.x, tailTip.y));
            tailOutline.Widen(&tailPen);
            GraphicsState tcs = lg.Save();
            lg.SetClip(&tailOutline, CombineModeIntersect);
            TailCurve tc{};
            tc.root = PointF(tailRoot.x, tailRoot.y);
            tc.c1 = PointF(tailC1.x, tailC1.y);
            tc.c2 = PointF(tailC2.x, tailC2.y);
            tc.tip = PointF(tailTip.x, tailTip.y);
            tc.thickness = skin.shape.tailThickness;
            drawTailPartTexture(lg, *dragTailTex, tc, 0.0f, 1.0f, skin.shape.tailThickness);
            lg.Restore(tcs);
          }
        }
      }

      if (!skin.decorations.empty()) {
        drawDecorations(lg, rumpCenterX, torsoBottomY, headCenter, physics, skin, nullptr, &tailTip, anchorBit(SkinAnchorPoint::TailTip));
      }

      drawDragLimb(backLeftLimb);
      drawDragLimb(backRightLimb);

      drawEarsLayer(lg, headCenter, physics, skin);
      if (skin.hasPhotoHead)
        drawDecorations(lg, rumpCenterX, torsoBottomY, headCenter, physics, skin, nullptr, nullptr, anchorBit(SkinAnchorPoint::Face), flipped, true);
      auto torsoState = lg.Save();
      clipTemplateSkull(lg, skin, headCenter, physics);

      auto headMap = [&](SkinPoint p) { return headPoint(p, false, skin, headCenter, physics, false); };
      auto headWhiteMap = [&](SkinPoint p) { return headPoint(p, false, skin, headCenter, physics, true); };
      auto skullMap = [&](SkinPoint p) { return headPoint(p, true, skin, headCenter, physics, false); };

      if (isDazed) {
        Color bellyCols[2] = { Color(255, 244, 223, 184), Color(255, 200, 167, 122) };
        REAL bLocs[2] = { 0.0f, 1.0f };
        fillClampedLinearGradient(lg, &longCatPath, nullptr, PointF(headCenter.x, headCenter.y + 30.0f), PointF(rumpCenterX, torsoBottomY + bottomDip), bellyCols, bLocs, 2);

        GraphicsState ds = lg.Save();
        lg.SetClip(&longCatPath, CombineModeIntersect);
        float tunicBotY = headCenter.y + torsoLen * 0.74f;
        GraphicsPath tunic;
        tunic.AddLine(PointF(headCenter.x - cheekHalfW * 1.4f, headCenter.y), PointF(headCenter.x + cheekHalfW * 1.4f, headCenter.y));
        tunic.AddLine(PointF(headCenter.x + cheekHalfW * 1.4f, headCenter.y), PointF(rumpCenterX + hipHalfW * 1.2f, tunicBotY));
        tunic.AddBezier(PointF(rumpCenterX + hipHalfW * 1.2f, tunicBotY), PointF(rumpCenterX + hipHalfW * 0.5f, tunicBotY + 14.0f), PointF(rumpCenterX - hipHalfW * 0.5f, tunicBotY + 14.0f), PointF(rumpCenterX - hipHalfW * 1.2f, tunicBotY));
        tunic.CloseFigure();
        Color clothCols[2] = { Color(255, 85, 95, 155), Color(255, 37, 46, 88) };
        REAL cLocs[2] = { 0.0f, 1.0f };
        fillClampedLinearGradient(lg, &tunic, nullptr, PointF(headCenter.x - 16.0f, headCenter.y + 20.0f), PointF(rumpCenterX + 12.0f, tunicBotY + 10.0f), clothCols, cLocs, 2);

        Pen hemPen(Color(166, 124, 134, 188), 1.3f);
        setRound(hemPen);
        lg.DrawBezier(&hemPen, PointF(rumpCenterX - hipHalfW, tunicBotY - 1.0f), PointF(rumpCenterX - hipHalfW * 0.45f, tunicBotY + 11.0f), PointF(rumpCenterX + hipHalfW * 0.45f, tunicBotY + 11.0f), PointF(rumpCenterX + hipHalfW, tunicBotY - 1.0f));
        lg.Restore(ds);

        GraphicsState hsSave = lg.Save();
        lg.TranslateTransform(headCenter.x, headCenter.y);
        lg.RotateTransform(physics.headTilt.value * RadToDeg);
        GraphicsPath hood;
        PointF hTop(0.0f, -33.0f - scruffTuftH);
        PointF hR(48.0f, 9.0f), hBot(0.0f, 41.0f), hL(-48.0f, 9.0f);
        hood.AddBezier(hTop, PointF(28.0f, -35.0f), PointF(48.0f, -16.0f), hR);
        hood.AddBezier(hR, PointF(48.0f, 32.0f), PointF(25.0f, 41.0f), hBot);
        hood.AddBezier(hBot, PointF(-25.0f, 41.0f), PointF(-48.0f, 32.0f), hL);
        hood.AddBezier(hL, PointF(-48.0f, -16.0f), PointF(-28.0f, -35.0f), hTop);
        hood.CloseFigure();
        Color hoodCols[2] = { Color(255, 104, 113, 180), Color(255, 47, 56, 109) };
        REAL hLocs[2] = { 0.0f, 1.0f };
        fillClampedLinearGradient(lg, &hood, nullptr, PointF(-16.0f, -38.0f), PointF(15.0f, 42.0f), hoodCols, hLocs, 2);
        lg.Restore(hsSave);
      } else {
        if (isTabby(skin)) {
          auto tabbyFace = [&](float x, float y) -> PointF {
            float depth = std::clamp(29.0f - 0.012f * x * x - 0.22f * std::fabs(y + 2.0f), 3.0f, 28.0f);
            Pt projected = projectHead3D(x, y, depth, physics.headYaw.value * 0.50f, physics.headPitch.value * 0.36f);
            float cH = std::cos(physics.headTilt.value), sH = std::sin(physics.headTilt.value);
            float px = projected.x * hs, py = projected.y * hs;
            return PointF(headCenter.x + px * cH - py * sH, headCenter.y + px * sH + py * cH);
          };
          auto tabbyBack = [&](float x, float y) -> PointF {
            return dragBodyMap(SkinPoint{ x, y - 44.0f });
          };
          GraphicsPath tabbyJawBody;
          jawSide(tabbyJawBody, false, skin, headCenter, physics);
          tabby::drawBody(lg, longCatPath, tabbyJawBody, tabbyFace, tabbyBack, physics);
        } else {
          fillPathC(lg, col(pal.body), longCatPath);
          GraphicsState bcs = lg.Save();
          lg.SetClip(&longCatPath, CombineModeIntersect);

          if (pal.bodyShade.set) {
            Color cols[2] = { col(pal.body), col(pal.bodyShade) };
            REAL locs[2] = { 0.15f, 1.0f };
            fillClampedLinearGradient(lg, &longCatPath, nullptr, PointF(headCenter.x, headCenter.y - 36.0f), PointF(rumpCenterX, torsoBottomY + bottomDip), cols, locs, 2);
          }

          if (auto bg = skin.partGradients.find("body"); bg != skin.partGradients.end()) {
            GraphicsState bsState = lg.Save();
            GraphicsPath bodySide;
            jawSide(bodySide, false, skin, headCenter, physics);
            lg.SetClip(&bodySide, CombineModeIntersect);
            fillPartGradient(lg, &longCatPath, PointF(headCenter.x, headCenter.y + 20.0f), PointF(rumpCenterX, torsoBottomY + bottomDip), bg->second);
            lg.Restore(bsState);
          }

          if (pal.headBody.set && !pal.headBody.sameAs(pal.body)) {
            GraphicsState hsState = lg.Save();
            GraphicsPath headSide;
            jawSide(headSide, true, skin, headCenter, physics);
            lg.SetClip(&headSide, CombineModeIntersect);
            fillPathC(lg, col(pal.headBody), longCatPath);
            lg.Restore(hsState);
          }

          if (auto hg = skin.partGradients.find("head"); hg != skin.partGradients.end()) {
            GraphicsState hgState = lg.Save();
            GraphicsPath headSide;
            jawSide(headSide, true, skin, headCenter, physics);
            lg.SetClip(&headSide, CombineModeIntersect);
            fillPartGradient(lg, &longCatPath, PointF(headCenter.x, headCenter.y - 48.0f), PointF(headCenter.x, headCenter.y + 40.0f), hg->second);
            lg.Restore(hgState);
          }

          if (!skin.hasPhotoHead && pal.points.set) {
            const SkinColor& point = pal.points;
            const SkinColor& mid = pal.pointsMid.set ? pal.pointsMid : pal.points;
            GraphicsState ms = lg.Save();
            lg.TranslateTransform(headCenter.x, headCenter.y + 3.0f);
            lg.ScaleTransform(1.22f * hs, 0.88f * hs);
            GraphicsPath maskEllipse;
            maskEllipse.AddEllipse(-31.0f, -31.0f, 62.0f, 62.0f);
            PathGradientBrush maskBrush(&maskEllipse);
            Color mCols[4] = { withAlpha(mid, 0), withAlpha(mid, 158), withAlpha(point, 235), withAlpha(point, 255) };
            REAL mPos[4] = { 0.0f, 0.26f, 0.58f, 1.0f };
            maskBrush.SetInterpolationColors(mCols, mPos, 4);
            lg.FillPath(&maskBrush, &maskEllipse);
            lg.Restore(ms);
          }

          for (const SkinRegion& region : skin.regions) {
            if (region.space != SkinSpace::Body) continue;
            GraphicsState rs = lg.Save();
            GraphicsPath side;
            jawSide(side, false, skin, headCenter, physics);
            lg.SetClip(&side, CombineModeIntersect);
            drawRegion(lg, region, dragBodyMap);
            lg.Restore(rs);
          }
          for (const SkinRegion& region : skin.regions) {
            if (region.space != SkinSpace::Head && region.space != SkinSpace::Skull) continue;
            GraphicsState rs = lg.Save();
            GraphicsPath side;
            jawSide(side, true, skin, headCenter, physics);
            lg.SetClip(&side, CombineModeIntersect);
            if (region.space == SkinSpace::Skull) drawRegion(lg, region, skullMap);
            else drawRegion(lg, region, headMap);
            lg.Restore(rs);
          }

          for (const SkinMark& mark : skin.marks) {
            if (mark.space == SkinSpace::Body) {
              GraphicsState msState = lg.Save();
              GraphicsPath bodySide;
              jawSide(bodySide, false, skin, headCenter, physics);
              lg.SetClip(&bodySide, CombineModeIntersect);
              drawMark(lg, mark, dragBodyMap);
              lg.Restore(msState);
            } else if (mark.space == SkinSpace::Skull || mark.space == SkinSpace::Head) {
              auto mapFn = [&](SkinPoint p) -> PointF {
                if (mark.space == SkinSpace::Skull) return skullMap(p);
                return (skin.builtIn && isMilkMark(mark)) ? headWhiteMap(p) : headMap(p);
              };
              if (shouldSkipJawHeadClip(mark)) {
                drawMark(lg, mark, mapFn);
              } else {
                GraphicsState hsState = lg.Save();
                GraphicsPath headSide;
                jawSide(headSide, true, skin, headCenter, physics);
                lg.SetClip(&headSide, CombineModeIntersect);
                drawMark(lg, mark, mapFn);
                lg.Restore(hsState);
              }
            }
          }
          const SkinPartTexture* dragHeadTex = skin.partTexture("head");
          if (const SkinPartTexture* bodyTex = skin.partTexture("body")) {
            GraphicsState bsState = lg.Save();
            GraphicsPath bodySide;
            jawSide(bodySide, false, skin, headCenter, physics);
            if (dragHeadTex) {
              Matrix shiftUp(1.0f, 0.0f, 0.0f, 1.0f, 0.0f, -1.5f);
              bodySide.Transform(&shiftUp);
            }
            lg.SetClip(&bodySide, CombineModeIntersect);
            std::vector<partwarp::StripSample> samples;
            constexpr int kSteps = 12;
            samples.reserve(kSteps + 1);
            for (int i = 0; i <= kSteps; ++i) {
              float y = partwarp::BODY_UV.y0 + ((float)i / (float)kSteps) * (partwarp::BODY_UV.y1 - partwarp::BODY_UV.y0);
              PointF lp = dragBodyMap(SkinPoint{ partwarp::BODY_UV.x0, y });
              PointF rp = dragBodyMap(SkinPoint{ partwarp::BODY_UV.x1, y });
              samples.push_back({ { lp.X, lp.Y }, { rp.X, rp.Y }, y });
            }
            drawStripMeshPartTexture(lg, *bodyTex, samples, partwarp::BODY_UV, true);
            lg.Restore(bsState);
          }
          if (dragHeadTex) {
            bool isDome = skin.headSurface == SkinHeadSurface::Dome;
            if (Bitmap* headBmp = warpedHeadDomeBitmap(*dragHeadTex, isDome,
                                 physics.headYaw.value * kurorig::YawPerUnit,
                                 physics.headPitch.value * kurorig::PitchPerUnit)) {
              GraphicsState hsState = lg.Save();
              GraphicsPath headSide;
              jawSide(headSide, true, skin, headCenter, physics);
              lg.SetClip(&headSide, CombineModeIntersect);
              lg.TranslateTransform(headCenter.x, headCenter.y);
              lg.RotateTransform(physics.headTilt.value * RadToDeg);
              if (hs != 1.0f) lg.ScaleTransform(hs, hs);
              lg.DrawImage(headBmp, RectF(partwarp::HEAD_WARP_X0, partwarp::HEAD_WARP_Y0,
                            partwarp::HEAD_WARP_X1 - partwarp::HEAD_WARP_X0,
                            partwarp::HEAD_WARP_Y1 - partwarp::HEAD_WARP_Y0));
              lg.Restore(hsState);
            }
          }
          lg.Restore(bcs);
        }

        if (!isBlackRim) {
          Pen bp(pal.outline.set ? col(pal.outline) : Color(56, 46, 38, 31), pal.outline.set ? 1.5f : 1.05f);
          setRound(bp);
          auto outlineState = lg.Save();
          clipTemplateSkull(lg, skin, headCenter, physics, true);
          lg.DrawPath(&bp, &longCatPath);
          lg.Restore(outlineState);
        }

        if (!skin.hasPhotoHead && !skin.partTexture("head")) {
          Pen chinPen(isBlackRim
            ? Color(41, 255, 255, 255)
            : (pal.outline.set ? colMul(pal.outline, 0.45f) : Color(41, 46, 38, 31)),
            isBlackRim ? 1.05f : 1.0f);
          setRound(chinPen);
          GraphicsPath chinArc;
          addQuadBezier(chinArc,
                 { headCenter.x - cheekHalfW * 0.56f, headCenter.y + chinY - 2.5f * hs },
                 { headCenter.x, headCenter.y + chinY + 3.5f * hs },
                 { headCenter.x + cheekHalfW * 0.56f, headCenter.y + chinY - 2.5f * hs });
          lg.DrawPath(&chinPen, &chinArc);
        }
      }

      lg.Restore(torsoState);
      drawHeadFeatures(lg, headCenter, physics, eyeTheme, skin, 0.0f, 0.0f, overrideSkinIris);

      constexpr float carryScale = 0.74f;
      float carryAngle = bodyPendulum * 0.85f + swingH * 0.14f;
      Pt kbMid = KeyboardLayout::screenQuadPoint(0.5f, 0.5f);
      Pt deskAnchor = { 166.0f, kbMid.y };
      Pt carryPivot = {
        rumpCenterX + 4.0f,
        std::min(226.0f, shoulderY + armLen + 36.0f)
      };
      float carryCos = std::cos(carryAngle), carrySin = std::sin(carryAngle);
      auto mapDesk = [&](Pt dp) -> Pt {
        float dx = (dp.x - deskAnchor.x) * carryScale;
        float dy = (dp.y - deskAnchor.y) * carryScale;
        return { carryPivot.x + dx * carryCos - dy * carrySin,
            carryPivot.y + dx * carrySin + dy * carryCos };
      };

      DragLimb carriedLeftLimb = frontLeftLimb;
      DragLimb carriedRightLimb = frontRightLimb;
      Pt leftGearTarget = mapDesk({ CatPhysics::MouseBaseCenter.x + physics.mouseOffset.point().x, CatPhysics::MouseBaseCenter.y + physics.mouseOffset.point().y - 4.0f });
      Pt rightGearTarget = mapDesk(KeyboardLayout::screenQuadPoint(0.52f, 0.12f));
      carriedLeftLimb.tip = lerpPt(leftGearTarget, frontLeftLimb.tip, startle);
      carriedRightLimb.tip = lerpPt(rightGearTarget, frontRightLimb.tip, startle);

      {
        GraphicsState gs = lg.Save();
        lg.TranslateTransform(carryPivot.x, carryPivot.y);
        lg.RotateTransform(carryAngle * RadToDeg);
        lg.ScaleTransform(carryScale, carryScale);
        lg.TranslateTransform(-deskAnchor.x, -deskAnchor.y);
        drawMouse(lg, physics, kbSkin);
        drawKeyboard(lg, physics, kbSkin, eyeTheme, showKeyLegends, keyboardMarquee, flipped);
        lg.Restore(gs);
      }

      drawDragLimb(carriedLeftLimb);
      drawDragLimb(carriedRightLimb);

      if (!skin.decorations.empty()) {
        Pt dragNeck = { headCenter.x + hipLagX * 0.08f, headCenter.y + 36.0f * hs };
        drawDecorations(lg, rumpCenterX, torsoBottomY, headCenter, physics, skin, &dragNeck, &tailTip,
                anchorBit(SkinAnchorPoint::HeadTop) | anchorBit(SkinAnchorPoint::Face) | anchorBit(SkinAnchorPoint::Neck),
                flipped);
      }
      if (physics.musicIntensity > 0.01f) {
        drawMeetingHeadphones(lg, headCenter, physics, eyeTheme, skin);
      }
      lg.Restore(pState);
    });
  }
};
