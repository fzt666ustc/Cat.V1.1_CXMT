#pragma once
#include "../../shared/SkinSpec.hpp"
#include "../../shared/photo-head.h"
#include <gdiplus.h>
#include <deque>

// Only the active photograph owns a depth field and up to eight recent head poses.
class PhotoHeadSurface {
  using Bitmap = Gdiplus::Bitmap;
  struct Frame { int yawStep, pitchStep; std::unique_ptr<Bitmap> bitmap; };
  std::weak_ptr<void> source;
  std::weak_ptr<const SkinPhotoTuning> tuning;
  int width = 0, height = 0;
  std::vector<unsigned char> rgba;
  std::vector<float> depth;
  std::deque<Frame> frames;

  static bool transfer(Bitmap& bitmap, std::vector<unsigned char>& pixels, bool writing) {
    using namespace Gdiplus;
    const int w = bitmap.GetWidth(), h = bitmap.GetHeight();
    Rect rect(0, 0, w, h);
    BitmapData data{};
    if (bitmap.LockBits(&rect, writing ? ImageLockModeWrite : ImageLockModeRead, PixelFormat32bppPARGB, &data) != Ok) return false;
    for (int y = 0; y < h; ++y) {
      auto* row = static_cast<unsigned char*>(data.Scan0) + static_cast<ptrdiff_t>(y) * data.Stride;
      auto* rgb = pixels.data() + size_t(y) * w * 4;
      for (int x = 0; x < w; ++x, row += 4, rgb += 4) {
        auto* dst = writing ? row : rgb;
        const auto* src = writing ? rgb : row;
        dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0]; dst[3] = src[3];
      }
    }
    return bitmap.UnlockBits(&data) == Ok;
  }

  bool prepare(const SkinDecoration& d, Bitmap& img) {
    using namespace Gdiplus;
    frames.clear();
    source.reset();
    const float ratio = std::min(1.f, float(CAT_PHOTO_LIMIT) / std::max(img.GetWidth(), img.GetHeight()));
    width = std::max(2, int(std::lround(img.GetWidth() * ratio)));
    height = std::max(2, int(std::lround(img.GetHeight() * ratio)));
    Bitmap scaled(width, height, PixelFormat32bppPARGB);
    {
      Graphics g(&scaled);
      g.SetCompositingMode(CompositingModeSourceCopy);
      g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
      if (g.DrawImage(&img, Rect(0, 0, width, height), 0, 0, img.GetWidth(), img.GetHeight(), UnitPixel) != Ok) return false;
    }
    rgba.resize(width * height * 4);
    depth.resize(width * height);
    if (!transfer(scaled, rgba, false)) return false;
    const auto& e = d.photoEyes;
    const auto* t = d.photoTuning.get();
    cat_photo_depth_fit(rgba.data(), width, height, d.photoNose.x, d.photoNose.y,
                        e[0], e[1], e[2], e[3], t ? t->snout : 1.f, t ? t->flat : 0.f, depth.data());
    if (t && (t->mask & 56))
      cat_photo_relief(rgba.data(), width, height, e[0]<0 ? -1.f : (e[1]+e[3])*.5f,
                       t->profiles.data(), t->mask, depth.data());
    tuning = d.photoTuning;
    source = d.nativeImage;
    return true;
  }

public:
  Bitmap* view(const SkinDecoration& d, Bitmap* original, float yaw, float pitch, float& widthFactor) {
    widthFactor = 1;
    const int yawStep = int(std::lround(std::clamp(yaw, -1.f, 1.f) * 64));
    const int pitchStep = int(std::lround(std::clamp(pitch, -1.f, 1.f) * 48));
    if ((!yawStep && !pitchStep) ||
        ((source.lock()!=d.nativeImage || tuning.lock()!=d.photoTuning) && !prepare(d, *original))) return original;
    const int outWidth = width + 2 * ((width + 7) / 8);
    for (const auto& f : frames) {
      if (f.yawStep == yawStep && f.pitchStep == pitchStep) { widthFactor = float(outWidth) / width; return f.bitmap.get(); }
    }
    const float angle = yawStep * .40f / 64;
    const float elevation = pitchStep * .26f / 48;
    const auto& e = d.photoEyes;
    std::vector<unsigned char> pixels(outWidth * height * 4);
    const auto* t = d.photoTuning.get();
    cat_photo_yaw_fit(rgba.data(), depth.data(), width, height, std::sin(angle), std::cos(angle),
                      e[0] < 0 ? -1.f : (e[1] + e[3]) * .5f, std::sin(elevation), std::cos(elevation),
                      t && !t->atlas.empty() ? t->atlas.data() : nullptr, t ? t->mask : 0, pixels.data());
    auto bitmap = std::make_unique<Bitmap>(outWidth, height, PixelFormat32bppPARGB);
    if (!transfer(*bitmap, pixels, true)) return original;
    if (frames.size() == 8) frames.pop_front();
    frames.push_back({yawStep, pitchStep, std::move(bitmap)});
    widthFactor = float(outWidth) / width;
    return frames.back().bitmap.get();
  }
};
