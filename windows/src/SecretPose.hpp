#pragma once
#include <cstring>
#include <cstdint>
#include "SecretSamples.hpp"
#include "../../shared/CatSecrets.h"

// Joints in the same 360 x 320 canvas as the Mac renderer.
struct SecretPose {
    static constexpr int notePose=71;
    struct Point {float x,y;};
    int id=-1;
    float elapsed=0, gain=0, dreamClock=-1;
    float gaze=0; float gazeX=0; float gazeY=0; float turn=0; float yaw=0; float pitch=0; float tilt=0; float x=0; float y=0; float lean=0; float squash=0; float pupil=0; float closure=0; float breath=0; float earL=0; float earR=0; float fold=0; float tailX=0; float tailY=0; float lift=0; float wipe=0; float cheek=0; float lick=0; float tap=0; float tapLeft=0; float bob=0; float sleep=0; float dreamL=0; float dreamR=0; float pawL=0; float pawR=0; float exposePad=0; float curlTail=0; float chaseMouse=0;
    Point targetL{169,238},targetR{199,238},faceL{},faceR{};
    bool hasFaceL=false, hasFaceR=false, smile=false;
    bool is(const char* tag) const {
        static const char *const tags[] = {"tuna","minnow","milk","prawn","moon","yarn","goldfish","parcel","butterfly","feather","laser","bubble","paper","leaf","firefly","ball","stretch","beans","ear","sneeze","peek","groom","shake","knead","chin","doze","under","proud","mouse","tail","caught","wash","rocket","whale","train","planet","submarine","balloon","tent","bakery","surf","crane","sakura","sprout","ladybug","pinwheel","snail","snowcat","icicle","stamp","toast","timer","mug","memo","pendulum","lamp","confetti","highfive","heart","fog","letter","hug","cream","flower","snapshot","satchel","musicbox","visitor","starlight","origami"};
        return id>=0 && id<70 && std::strcmp(tags[id],tag)==0;
    }
    bool isSleep() const { return cs_sleep(id)!=0; }
    bool customArm() const {return id>=0 && !isSleep() && id!=30 && id!=31;}
    float rightWeight() const {return gain*(pawR>lift&&pawR>tap?pawR:(lift>tap?lift:tap));}
    float leftWeight() const {return gain*(pawL>tapLeft?pawL:tapLeft);}
};

namespace secret_joints {
struct Track { uint16_t offset, count, channel; };
struct Key { uint16_t tick; int16_t value; };
#include "SecretTracks.inc"
static_assert(sizeof(ranges)/sizeof(*ranges) == 71 && sizeof(scales)/sizeof(*scales) == 45);

// Expand once, on first use. Preserve the original key order, binary search,
// floating-point interpolation and joint scales. No per-frame prediction.
struct KeyTable {
    Key keys[KeyCount];
    bool ok = false;

    KeyTable() {
        secret_samples::Numbers times{TickGaps, TickGaps + sizeof(TickGaps)};
        secret_samples::Numbers residuals{Residuals, Residuals + sizeof(Residuals)};
        unsigned count = 0;
        for (const auto& t : tracks) {
            if (t.offset != count || !t.count || count+t.count > KeyCount || t.channel >= 45) return;
            int tick = 0, last = 0, speed = 0, gap = 1;
            for (unsigned j=0; j<t.count; ++j) {
                int dt = int(times.next());
                tick += dt;
                if (tick > 65535 || (j && !dt)) return;
                // Round the preceding slope to nearest with ties away from zero.
                int64_t step = (int64_t(speed)*dt + (speed < 0 ? -gap/2 : gap/2)) / gap;
                uint16_t bits = uint16_t(last + step + residuals.difference());
                int value = bits < 32768 ? int(bits) : int(bits)-65536;
                keys[count++] = {uint16_t(tick), int16_t(value)};
                speed = j ? value-last : 0;
                last = value;
                gap = dt ? dt : 1;
            }
        }
        ok = count == KeyCount && times.done() && residuals.done();
    }
};
} // namespace secret_joints

// Sample the same motion curves on the desktop clock, independent of frame rate.
inline SecretPose sampleSecretPose(int id,float elapsed,float gain,float side=1.0f){
    SecretPose p;
    if (id<0 || id>=70) return p;
    using namespace secret_joints;
    static const KeyTable table;
    if (!table.ok) return p;
    const Key* keys = table.keys;
    float v[sizeof(scales)/sizeof(*scales)]={};
    const float frame=elapsed*60.0f;
    for(int i=ranges[id];i<ranges[id+1];++i){
        const Track& t=tracks[i];
        const Key* a=keys+t.offset;
        const Key* b=a+t.count-1;
        while(b-a>1){
            const Key* mid=a+(b-a)/2;
            if(mid->tick<=frame) a=mid; else b=mid;
        }
        const float val=frame<=a->tick ? a->value : frame>=b->tick ? b->value :
            a->value+(b->value-a->value)*(frame-a->tick)/(b->tick-a->tick);
        v[t.channel]=val/scales[t.channel];
    }
    p.id=id; p.elapsed=elapsed; p.gain=gain;
    p.gaze=v[0];
    p.gazeX=v[1];
    p.gazeY=v[2];
    p.turn=v[3];
    p.yaw=v[4];
    p.pitch=v[5];
    p.tilt=v[6];
    p.x=v[7];
    p.y=v[8];
    p.lean=v[9];
    p.squash=v[10];
    p.pupil=v[11];
    p.closure=v[12];
    p.breath=v[13];
    p.earL=v[14];
    p.earR=v[15];
    p.fold=v[16];
    p.tailX=v[17];
    p.tailY=v[18];
    p.lift=v[19];
    p.wipe=v[20];
    p.cheek=v[21];
    p.lick=v[22];
    p.tap=v[23];
    p.tapLeft=v[24];
    p.bob=v[25];
    p.sleep=v[26];
    p.dreamL=v[27];
    p.dreamR=v[28];
    p.pawL=v[29];
    p.pawR=v[30];
    p.exposePad=v[31];
    p.curlTail=v[32];
    p.chaseMouse=v[33];
    p.targetL.x=v[34];
    p.targetL.y=v[35];
    p.targetR.x=v[36];
    p.targetR.y=v[37];
    p.faceL.x=v[38];
    p.faceL.y=v[39];
    p.faceR.x=v[40];
    p.faceR.y=v[41];
    p.hasFaceL=v[42]>0.5f;
    p.hasFaceR=v[43]>0.5f;
    p.smile=v[44]>0.5f;
    if(id==30){p.gazeX*=side;p.yaw*=side;p.tilt*=side;p.x*=side;p.lean*=side;}
    return p;
}
