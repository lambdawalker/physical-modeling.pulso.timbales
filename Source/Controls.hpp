// SPDX-License-Identifier: MIT
#pragma once
#include <pm/play/execution.hpp>
#include <pm/dsp/performance.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace chispa {
// Editor commands never consume a playable MIDI note.
constexpr int uiStop=256;
constexpr int maxSlots = 2;
enum Stroke { Open, Center, Edge, Rimshot, Cascara, Rim, Muted, Choke, strokes };
constexpr const char* strokeNames[] = {
    "Open", "Center", "Edge", "Rimshot", "Cáscara", "Rim", "Muted", "Choke"
};
constexpr const char* parts[] = {"Hembra", "Macho"};
constexpr char keys[] = "qwertyuiasdfghjk";
constexpr int first = 36, stop = 35;
constexpr int action(int note) {
    if (note == 65) return strokes;
    if (note == 60 || note == 66) return 0;
    return note >= first && note < first + maxSlots*strokes ? note-first : -1;
}
enum ParameterId {
    LowTune, LowDecay, LowLevel, LowPan, HighTune, HighDecay, HighLevel, HighPan,
    Hardness, Position, Scatter, Pressure, Shell, Room, Master, Body, count,
    LowHit = count, HighHit,
    // Append hidden CC assignments after both original output meters.
    mapStart, pointMeter=mapStart+Body, restMeter=pointMeter+maxSlots, depthStart=restMeter+maxSlots
};
enum {TargetX=depthStart,TargetY,Velocity};
using Depths=pm::dsp::DepthBank<depthStart,1,LowTune,LowDecay,LowLevel,LowPan,HighTune,HighDecay,HighLevel,HighPan,Hardness,Pressure,Shell,TargetX,TargetY,Velocity>;
constexpr int pointShape=Depths::end;
using Executions=pm::play::Library<pm::play::Chispa,pointShape+1>;
constexpr int total=Executions::end;
constexpr bool retired(int i){return i==Position||i==Scatter||i==Pressure||i==Room;}
constexpr bool retainedDepth(int i){return i<count&&!retired(i);}
constexpr int depthId(int i){return i==Position?int(Scatter):Depths::id(i);}

// Stored IDs follow release order, independent of button order.
enum Pair { Large, Mini, Compact, Standard, Deep };
struct ShellPair {
    const char* name;
    float diameter[2], depth, ring;
    double peaks[4]; // prominent upper wall resonances on the smaller drum
};
constexpr ShellPair pairs[]={
    {"Large",{15,14},6.5f,1,{1389,2186,3202,4230}},
    {"Mini",{10.25f,9.25f},5,.73f,{1933,2570,4285,5340}},
    {"Compact",{13,12},6,.96f,{1435,1605,3550,4760}},
    {"Standard",{14,13},6.5f,.84f,{1510,2241,3540,4146}},
    {"Deep",{16,15},8,1.2f,{1560,2280,3821,5021}}
};
struct Spec {
    const char *name, *symbol, *unit;
    float lo, hi, initial;
};
constexpr Spec specs[] = {
    {"Hembra tuning", "hembra_hz", "Hz", 90, 320, 118.5},
    {"Hembra decay", "hembra_decay", "s", .18, 2, .80},
    {"Hembra level", "hembra_level", "%", 0, 150, 100},
    {"Hembra pan", "hembra_pan", "%", -100, 100, -32},
    {"Macho tuning", "macho_hz", "Hz", 130, 460, 205},
    {"Macho decay", "macho_decay", "s", .18, 2, .42},
    {"Macho level", "macho_level", "%", 0, 150, 100},
    {"Macho pan", "macho_pan", "%", -100, 100, 32},
    {"Stick hardness", "hardness", "%", 0, 100, 64},
    {"Open position", "position", "%", 0, 100, 51},
    {"Position scatter", "scatter", "%", 0, 100, 26},
    {"Hand pressure", "pressure", "%", 0, 100, 0},
    {"Shell pickup", "shell", "%", 0, 150, 100},
    {"Room send", "room", "%", 0, 100, 16},
    {"Output level", "master", "dB", -36, 6, -3},
    {"Shell pair", "pair", "", 0, 4, 0},
    {"Hembra hit", "hembra_hit", "", 0, 16777215, 0},
    {"Macho hit", "macho_hit", "", 0, 16777215, 0}
};
static_assert(std::size(specs) == mapStart);
using Routes=std::array<int,Body>; // 0 = factory, 1..120 = user CC + 1
inline int controller(const Routes& routes,int i){
    if(routes[i])return routes[i]-1;
    int cc=i==Pressure?1:i==Position?20:-1;
    if(cc>=0)for(int code:routes)if(code==cc+1)return -1;
    return cc;
}
using Patch = std::array<float, count>;
constexpr Patch defaults = [] {
    Patch p{};
    for (int i=0; i<count; ++i) p[i] = specs[i].initial;
    return p;
}();
inline float clean(int i, float v) {
    if(i>=Executions::first)return i<total?Executions::clean(i,v):0;
    if(i==pointShape)return std::isfinite(v)?std::clamp(std::round(v),0.f,1.f):0;
    if(i>=depthStart)return Depths::clean(i,v);
    if(i>=pointMeter)return std::isfinite(v)?std::clamp(std::round(v),0.f,49152.f):0;
    if(i>=mapStart)return std::isfinite(v)?std::clamp(std::round(v),0.f,120.f):0;
    const auto& s = specs[i];
    v=std::isfinite(v) ? std::clamp(v,s.lo,s.hi) : s.initial;
    return i==Body ? std::round(v) : v;
}
struct Event {
    uint32_t frame, size;
    uint8_t data[3];
};
} // namespace chispa

