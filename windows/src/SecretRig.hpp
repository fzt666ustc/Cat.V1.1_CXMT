#pragma once
#include "CatPhysics.hpp"
#include "../../shared/Rig.hpp"
#include "../../shared/SkinSpec.hpp"
#include <optional>

// The motion clip never changes simulation springs. Only active frames get a
// short-lived copy, so interrupting an action immediately restores live input.
namespace secretrig {

inline bool active(const SecretPose& p) { return p.id >= 0 && p.gain > 0; }

inline const CatPhysics& frame(const CatPhysics& source, std::optional<CatPhysics>& scratch,
                              bool suppress = false) {
  const auto& p = source.secret;
  if (!active(p)) return source;
  auto& f = scratch.emplace(source);
  if (suppress) {
    f.secret = {};
    return f;
  }
  const float g = p.gain, turn = p.turn * g;
  f.headYaw.value += (p.yaw - f.headYaw.value) * turn;
  f.headPitch.value += (p.pitch - f.headPitch.value) * turn;
  f.headTilt.value = f.headTilt.value * (1 - turn) + p.tilt * g;
  f.headOffsetY.value += p.y * g;
  f.bodyShiftX.value += p.x * g;
  f.bodyTilt.value += p.lean * g;
  f.bodySquash.value += p.squash * g;
  f.lieIntensity.value += (1 - f.lieIntensity.value) * p.sleep * g;
  f.eyeGaze.x.value += (p.gazeX - f.eyeGaze.x.value) * p.gaze * g;
  f.eyeGaze.y.value += (p.gazeY - f.eyeGaze.y.value) * p.gaze * g;
  f.earFold.value += p.fold * g;
  f.pupilScale.value += p.pupil * g;
  f.neckPendulumAngle -= (p.lean * .56f + p.tilt * .13f) * g;
  return f;
}

inline float smooth(float x) {
  x = std::clamp(x, 0.f, 1.f);
  return x*x*(3-2*x);
}

inline float weight(const SecretPose& p, bool left) {
  if (!active(p)) return 0;
  return left ? p.leftWeight() : p.rightWeight();
}

// Use the same head projection as the face. For a photo the nose landmark is
// measured in the user's image, not in the stock face texture.
inline Pt faceAnchor(const SkinSpec& skin, const CatPhysics& f, Pt head, bool left) {
  const auto& p = f.secret;
  const float yaw = f.headYaw.value*kurorig::YawPerUnit;
  const float pitch = f.headPitch.value*kurorig::PitchPerUnit;
  const float rot = f.headTilt.value;
  auto local = [&](kurorig::Vec2 v, float scale) -> Pt {
    return {head.x+scale*(v.x*std::cos(rot)-v.y*std::sin(rot)),
            head.y+scale*(v.x*std::sin(rot)+v.y*std::cos(rot))};
  };
  const auto& shape = skin.shape;
  if (p.customArm()) {
    const auto& a = left ? p.faceL : p.faceR;
    const float cheek = std::clamp(shape.cheekFullness,.8f,1.22f);
    return local(kurorig::projectHead3D(a.x*cheek,a.y,25-std::min(13.f,std::abs(a.x)*.26f),yaw,pitch),
                 std::clamp(shape.headScale,.83f,1.18f));
  }
  if (skin.hasPhotoHead) {
    for (const auto& d : skin.decorations) {
      if (!d.photoHead || d.pixelWidth <= 0 || d.pixelHeight <= 0) continue;
      const float w = d.pixelWidth*d.scale*.5f, h = d.pixelHeight*d.scale*.5f;
      const float nx = d.offsetX+(d.photoNose.x-.5f)*w;
      const float ny = 4+d.offsetY+(d.photoNose.y-.5f)*h;
      return local({nx+5+std::clamp(w*.255f,17.f,26.f)*p.cheek+14*std::sin(yaw),
                    ny+12-5*p.cheek-21*p.wipe-2*p.lick+15*std::sin(pitch)},shape.headScale);
    }
  }
  const float x = 4+p.cheek*21*std::clamp(shape.cheekFullness,.8f,1.24f)+3*std::sin(3.14159265f*p.wipe);
  const float y = 24-4*p.lick-4*p.cheek-29*p.wipe;
  return local(kurorig::projectHead3D(x,y,28.8f-9*p.cheek,yaw,pitch),shape.headScale);
}

struct Arm {
  Pt root, control, wrist;
  float amount, curl, feather;
};

// Solve shoulder, elbow and wrist in the same 360x320 canvas as the props.
// Blend from the real paw when it is on the mouse or returning from typing.
inline Arm solve(const CatPhysics& f, const SkinSpec& skin, bool left, Pt shoulder,
                 Pt rest, Pt head, Pt physical, bool usingPaw) {
  const auto& p = f.secret;
  const float s = left ? -1.f : 1.f, g = p.gain;
  const bool custom = p.customArm(), wash = p.is("wash");
  const float amount = custom ? weight(p,left) : (left ? p.tapLeft : std::min(1.f,p.lift+p.tap))*g;
  Pt src = usingPaw ? physical : rest;
  Pt goal = rest;
  float arc = 0;
  if (custom) {
    const auto& target = left ? p.targetL : p.targetR;
    goal = {target.x,target.y};
    if (left ? p.hasFaceL : p.hasFaceR) goal = faceAnchor(skin,f,head,left);
    if (left && p.is("mouse")) {
      const Pt mouse = f.mouseOffset.point();
      goal.x += (CatPhysics::MouseBaseCenter.x+mouse.x+8-goal.x)*p.chaseMouse;
      goal.y += (CatPhysics::MouseBaseCenter.y+mouse.y-7-goal.y)*p.chaseMouse;
    }
  } else if (wash) {
    goal = faceAnchor(skin,f,head,left);
    goal.x += 1.7f*(1-p.cheek);
    arc = std::sin(3.14159265f*p.lift*g);
  } else {
    const float mix = p.tap/std::max(.001f,p.lift+p.tap);
    goal = left ? Pt{rest.x-20,rest.y+20-p.bob}
                : Pt{rest.x+21-3*mix,rest.y-28+p.breath+(48-p.bob-p.breath)*mix};
  }
  const float fold = wash ? smooth((amount-.025f)/.52f) : 0;
  Pt wrist{src.x+(goal.x-src.x)*amount-arc*6,src.y+(goal.y-src.y)*amount-arc*2};
  const float above = custom ? smooth((shoulder.y+30-goal.y)/46) : 0;
  const float outside = smooth(((goal.x-shoulder.x)*s-3)/18);
  const float joint = above*smooth((amount-.04f)/.52f);
  if (custom) {
    const float height = std::sin(3.14159265f*amount);
    wrist.x += s*(outside*2-7)*height*above;
    wrist.y -= height*(4+above*4);
  }
  const float reach = std::clamp(77*skin.shape.armLength,63.f,92.f);
  Pt root{shoulder.x+(20-10*p.cheek)*fold,shoulder.y+(18-18*p.wipe)*fold};
  if (custom) {
    root.x += s*(17-23*outside)*joint;
    root.y += std::clamp((goal.y-129)*.62f,-6.f,17.f)*joint;
    const float across = smooth(((goal.x-shoulder.x)*s-5)/14);
    const float bend = across*smooth((36-std::hypot(wrist.x-root.x,wrist.y-root.y))/24);
    root.x -= s*12*bend;
    root.y -= 7*bend;
    const float d0 = std::hypot(wrist.x-root.x,wrist.y-root.y);
    const float follow = std::clamp(d0-reach,0.f,12.f)/std::max(d0,1.f);
    root.x += (wrist.x-root.x)*follow;
    root.y += (wrist.y-root.y)*follow;
  }
  float dx = wrist.x-root.x, dy = wrist.y-root.y;
  const float dist = std::hypot(dx,dy);
  if (!usingPaw && dist > reach) {
    const float limit = std::max(reach,std::hypot(rest.x-shoulder.x,rest.y-shoulder.y));
    const float ratio = std::min(1.f,limit/dist);
    dx *= ratio; dy *= ratio;
    wrist = {root.x+dx,root.y+dy};
  }
  const float a = reach*.46f, b = reach*.54f;
  const float d = std::max(1.f,std::hypot(dx,dy));
  const float along = std::clamp((a*a-b*b+d*d)/(2*d),0.f,d);
  const float bend = std::sqrt(std::max(0.f,a*a-along*along));
  Pt elbow{root.x+(dx*along-s*dy*bend)/d,root.y+(dy*along+s*dx*bend)/d};
  Pt mid{root.x+dx/2,root.y+dy/2};
  const float curl = custom ? std::max(above*amount,.6f*smooth((38-d)/22)*amount) : (wash ? amount : 0);
  const float tuck = std::min(1.f,d/42);
  const float flare = std::min(.34f*d,8+std::max(0.f,s*(elbow.x-mid.x))*.39f*tuck);
  Pt control{mid.x+s*(1.2f+6*amount*(1-curl)+flare*curl),
             mid.y+curl*std::max(0.f,elbow.y-mid.y)*tuck*.6f-4*amount*(1-curl)};
  return {root,control,wrist,amount,curl,custom ? joint : fold};
}

} // namespace secretrig
