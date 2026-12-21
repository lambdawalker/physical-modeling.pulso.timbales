// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include <pm/dsp/recording.hpp>
#include <pm/dsp/modelling.hpp>
#include <pm/dsp/radiation.hpp>

namespace chispa::microphones {
constexpr float defaultElevation=65;
// Art uses diameter*8.8/132 and depth*14.6/116, with body centres at Y=.1.
constexpr double radialCm=19.05,verticalCm=2.54*116/14.6,originY=.1;
struct Geometry {
    double radius[2],center[2],height;
    pm::acoustic::Vec half;
    explicit Geometry(int body){
        const auto& pair=pairs[std::clamp(body,0,int(std::size(pairs))-1)];
        height=pair.depth*2.54;
        for(int d=0;d<2;d++){
            radius[d]=pair.diameter[d]*1.27;
            center[d]=(d?1:-1)*(radius[d]+.115*radialCm);
        }
        half={std::max(radius[0]+std::abs(center[0]),radius[1]+std::abs(center[1])),height*.5,std::max(radius[0],radius[1])};
    }
};
inline pm::acoustic::Scene source(int body,int part,int face,double x,double y){
    Geometry g(body);part=std::clamp(part,0,1);
    auto scene=pm::acoustic::drum(g.radius[part],g.height,face,x,y,g.center[part]);
    scene.half=g.half; // One pair microphone must have one position for both drums.
    return scene;
}
inline void defaults(pm::dsp::studio::Recording& recording){recording.slot[0][pm::dsp::studio::elA]=defaultElevation;}
template<class Rig>
void place(Rig& rig,const pm::dsp::studio::Recording& recording,const pm::model::Options& options,
           int body,double primaryAngle,double distance,int model){
    namespace fx=pm::dsp::studio;
    Geometry geometry(body);const auto& s=recording.slot[0];
    for(int j=0;j<2;j++){
        auto p=recording.place(0,j!=0);auto& proxy=rig.pickup[j];
        proxy.active=p.type()!=0||(!j&&options.enabled(pm::model::sources));
        proxy.pattern=proxy.active?std::max(1,p.type()):0;
        if(!proxy.active)continue;
        pm::acoustic::Capsule capsule(p,j?s[fx::angleB]:primaryAngle);
        auto point=capsule.radial*(capsule.surface(geometry.half)+(j?s[fx::cmB]:distance));
        auto convert=[](pm::acoustic::Vec v){return decltype(proxy.axis){float(v.x/radialCm),float(v.y/verticalCm),float(v.z/radialCm)};};
        proxy.position=convert(point);proxy.position.y+=originY;
        proxy.axis=convert(capsule.back).unit();proxy.across=convert(capsule.across).unit();
        proxy.model=j?int(s[fx::modelB]):model;
    }
}
}
