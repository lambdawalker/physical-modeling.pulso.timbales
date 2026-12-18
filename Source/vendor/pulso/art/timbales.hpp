// SPDX-License-Identifier: MIT
#pragma once
#include "hand_drum.hpp"

namespace pulso::art::timbales {
// Orthographic player view. The outer lip is a joint head/hoop contact,
// the narrow hoop face is metal only. Both shells share one stand.
struct Drum {
    float x, y, radius, depth;
    static constexpr float tilt=.454f;
    Vertex point(float r, float angle, float drop, uint32_t abgr, float z) const {
        return {x+radius*r*std::cos(angle),y+tilt*radius*r*std::sin(angle)-drop,z,abgr};
    }
};
struct Impact {
    float age=10, velocity=0, radius=.5f, decay=.6f;
    int stroke=0;
};
struct Pose {
    bool threeD=true, sticks=true, vibrate=true;
    float yaw=-.09f, pitch=.53f, zoom=1;
    Impact hits[2];
    void resetView() { yaw=-.09f; pitch=.53f; zoom=1; }
    Drum drums[2]={{-142,41,134,99},{144,41,125,99}};
};
struct Mesh : detail::HandDrumMesh {
    void flat(const Pose& pose) {
        auto quad=[this](int id,Vertex a,Vertex b,Vertex c,Vertex d) {
            triangles.insert(triangles.end(),{a,b,c,a,c,d});
            ids.insert(ids.end(),2,static_cast<signed char>(id));
        };
        constexpr int steps=96;
        for (int part=0; part<2; ++part) {
            auto drum=pose.drums[part];
            for (int j=0; j<steps; ++j) {
                float a=j*(6.2831853f/steps), b=(j+1)*(6.2831853f/steps);
                auto ring=[&](int id,float inner,float outer,uint32_t color) {
                    quad(8*part+id,drum.point(inner,a,0,color,.1f),drum.point(outer,a,0,color,.1f),
                         drum.point(outer,b,0,color,.1f),drum.point(inner,b,0,color,.1f));
                };
                ring(1,0,.24f,0xffc6d7e1);
                ring(0,.24f,.69f,0xffcbdce5);
                ring(2,.69f,.91f,0xffb8c7d2);
                ring(3,.91f,1,0xffdce8ea);
                if (j<steps/2) continue;
                auto side=[&](int id,float top,float bottom,uint32_t color) {
                    quad(8*part+id,drum.point(1,a,top,color,.2f),drum.point(1,a,bottom,color,.2f),
                         drum.point(1,b,bottom,color,.2f),drum.point(1,b,top,color,.2f));
                };
                side(5,0,13,0xff64727e);
                side(4,13,drum.depth,0xff9d9183);
            }
        }
    }
    // Vertical sweeps use a studio reflection strip. Its brightest bands
    // move relative to the lugs when the camera circles the stand.
    void sweep(float lower,float upper,float r0,float r1,unsigned rgb,float a=1,float b=1) {
        constexpr int sectors=112;
        auto sample=[&](int i,float radius,float y,float gain) {
            float angle=tau*i/sectors;
            float t=angle-atan2f(sa,ca);
            float broad=.5f+.5f*sinf(5*t+.23f);
            float soft=.5f+.5f*cosf(9*t-1.f);
            float strip=powf(.5f+.5f*cosf(13*t+.34f),9);
            float shine=powf(.5f+.5f*cosf(6*t-1.2f),16);
            float v=.12f+.65f*broad+.28f*soft+.14f*sinf(t);
            return point(polar(radius,angle,y),color(rgb,v*gain,(strip*86+shine*64)*gain));
        };
        for (int i=0;i<sectors;++i)
            quad(sample(i,r0,lower,a),sample(i+1,r0,lower,a),
                 sample(i+1,r1,upper,b),sample(i,r1,upper,b));
    }

    void hardware(float radius,float height,int part) {
        const float r=radius;
        constexpr unsigned chrome=0xc2d3db,steel=0xa2b2bf,rubber=0x25323b;
        tag=8*part+4;
        sweep(-height,-height+.027f,r,r+.012f,chrome,.39f,1.3f);
        sweep(-height+.027f,-height+.05f,r+.012f,r,chrome,1.4f,.45f);
        sweep(-height+.05f,-height+.10f,r,r,steel,.63f,1.1f);
        sweep(-height+.10f,-.22f,r,r,steel,1.17f,.97f);
        sweep(-.22f,-.13f,r,r,steel,.97f,.34f);
        sweep(-.13f,0,r,r,rubber);
        // Cross-section of a rolled hoop, retaining both the top lip and
        // vertical face so a player can choose between rimshot and rim.
        tag=8*part+5;
        sweep(-.13f,-.105f,r+.035f,r+.046f,chrome,.5f,1.5f);
        sweep(-.105f,-.03f,r+.046f,r+.044f,chrome,.85f,.65f);
        sweep(-.03f,.018f,r+.044f,r+.048f,chrome,1.2f,.7f);
        tag=8*part+3;
        sweep(.018f,.038f,r+.048f,r+.036f,chrome,.85f,1.5f);
        sweep(.038f,.038f,r+.036f,r-.021f,chrome,1.45f,1.16f);
        sweep(.038f,.027f,r-.021f,r-.038f,chrome,1.4f,.38f);
        sweep(.027f,-.006f,r-.038f,r-.038f,rubber);
        for (int i=0;i<8;++i) {
            float a=(i+.5f)*tau/8;
            V dir=polar(1,a,0);
            auto screw=[&](float y) { return dir*(r+.074f)+V{0,y,0}; };
            float h=-height*.68f;
            tag=8*part+4;
            tube(screw(h),screw(h+.22f),.063f,.058f,0x32434a,10);
            tube(screw(h),screw(h-.01f),.062f,.001f,rubber,10);
            tube(screw(h+.012f),screw(h+.21f),.062f,.061f,chrome,12);
            tube(screw(h+.21f),screw(h+.24f),.061f,.034f,chrome,12);
            tube(screw(h+.22f),screw(-.085f),.022f,.022f,0x65717a,8);
            tube(screw(h+.24f),screw(h+.25f),.038f,.021f,rubber,10);
            for (float y:{h+.032f,h+.17f})
                {
                    tube(screw(y)-dir*.085f,screw(y)+dir*.067f,.043f,.03f,steel,8);
                    tube(screw(y)+dir*.067f,screw(y)+dir*.07f,.03f,.001f,0x697478,8);
                }
            tag=8*part+5;
            tube(screw(-.084f)-dir*.067f,screw(-.084f)+dir*.045f,.055f,.038f,chrome,8);
            tube(screw(-.05f),screw(.053f),.035f,.035f,chrome,8);
            tube(screw(.039f),screw(.064f),.052f,.052f,chrome,6);
            tube(screw(.064f),screw(.067f),.052f,.001f,0xe4e4dc,6);
        }
        // Enamel badge and three raised inlays on the front shell.
        tag=8*part+4;
        V center{0,-height*.51f,r+.006f};
        auto badge=[&](V pos,float w,float h,unsigned rgb) {
            auto p=[&](float x,float y){return point(pos+V{x,y,0},color(rgb,1));};
            quad(p(-w,-h),p(w,-h),p(w,h),p(-w,h));
        };
        badge(center,.166f,.079f,0xdac89f);
        badge(center+V{0,0,.004f},.155f,.068f,0x172529);
        for (int i=-2;i<=2;i++)
            badge(center+V{.036f*i,0,.009f},.01f,.052f-.013f*std::abs(i),part?0x69dfc8:0xffb574);
    }

    void head(const Pose& p,int part,float r,V hit,V tip,V handle) {
        auto& impact=p.hits[part];
        const float wave=p.vibrate && impact.stroke!=7 ?
            impact.velocity*std::exp(-6*impact.age/std::max(.12f,impact.decay)):0;
        const float t=impact.age;
        const V shaft=handle-tip;
        constexpr int sectors=80;
        constexpr float levels[]={0,.12f,.24f,.34f,.44f,.54f,.63f,.69f,.77f,.84f,.9f,.95f,.98f,1};
        std::array<Vertex,sectors+1> last{},next{};
        for (float q:levels) {
            for (int i=0;i<=sectors;++i) {
                float a=tau*i/sectors;
                V pos=polar(q*r,a,0);
                float dx=pos.x-hit.x,dz=pos.z-hit.z;
                float distance=std::sqrt(dx*dx+dz*dz);
                float ripple=0;
                if (wave>.001f) {
                    float travel=distance-4.1f*t;
                    ripple=wave*std::exp(-8*travel*travel)*cosf(24*travel);
                    pos.y=.056f*ripple*(1-q*q);
                }
                float shadow=0;
                if (p.sticks) {
                    V delta=pos-tip;
                    float u=std::clamp((delta.x*shaft.x+delta.z*shaft.z)/
                                      (shaft.x*shaft.x+shaft.z*shaft.z+.001f),0.f,1.f);
                    V diff=delta-shaft*u;
                    shadow=.24f*std::exp(-60*(diff.x*diff.x+diff.z*diff.z)-2*std::abs(diff.y));
                }
                float light=1.02f-.06f*pos.z-.035f*pos.x-.05f*q-.20f*powf(q,17)-shadow;
                float mark=wave*std::exp(-36*distance*distance);
                auto shade=color(0xffefd4,light+.18f*ripple-.16f*mark,5*mark);
                next[i]=point(pos,shade);
            }
            if (q>0) {
                tag=part*8+(q<=.24f?1:q<=.69f?0:2);
                for (int i=0;i<sectors;++i) quad(last[i],last[i+1],next[i+1],next[i]);
            }
            last.swap(next);
        }
    }

    void instrument(const Pose& p,int part,float r,float height) {
        float side=part?1.f:-1.f;
        offset={side*(r+.115f),height*.5f+.10f,0};
        hardware(r,height,part);
        const auto& f=p.hits[part];
        const float age=f.age;
        const bool wall=f.stroke==4 || f.stroke==5;
        float angle=1.57f-side*.58f;
        V hit=polar(f.radius*(r-.038f),angle,0);
        if (wall) hit=polar(r+(f.stroke==5?.052f:.012f),angle,f.stroke==5?-.058f:-height*.47f);
        float time=std::clamp(age/.32f,0.f,1.f);
        float lift=time*time*(3-2*time);
        float bounce=f.velocity*std::sin(time*tau*.5f)*.36f;
        if (f.stroke==7) { lift=1; bounce=0; }
        V rest={.14f*side,.49f,-.19f};
        V tip=hit*(1-lift)+rest*lift+V{0,.033f+bounce,0};
        if (wall) {
            // Lift clear of the lip before returning over the membrane.
            float in=std::clamp((time-.45f)/.55f,0.f,1.f);
            float up=std::clamp(time/.44f,0.f,1.f);
            tip=hit*(1-in)+rest*in+polar(.2f*sinf(time*tau*.5f),angle,0);
            tip.y=hit.y+.033f+(.49f-hit.y)*up+.55f*bounce;
        }
        V handle=V{side*.86f,.46f,1.59f};
        // Keep the shaft length fixed during recovery, including a side strike.
        if (wall) handle=handle+V{side*.4f,-height*.84f,.66f}*(1-lift);
        if (f.stroke==3) handle.y=.07f+.39f*lift;
        V dir=(handle-tip).unit();
        handle=tip+dir*1.92f;
        head(p,part,r-.038f,hit,tip,handle);
        if (p.sticks) {
            tag=8*part+(f.stroke==7 || time>=1 ? 0 : f.stroke);
            tube(tip-dir*.024f,tip,.003f,.024f,0xf9d99c,12,.24f);
            tube(tip,handle,.024f,.029f,0xe6ad68,12,.24f);
            tube(handle,handle+dir*.014f,.029f,.001f,0xbd8043,12);
            for (float u:{.07f,.12f,.15f})
                tube(handle-dir*u,handle-dir*(u+.021f),.03f,.03f,0x774026,12,.2f);
        }
    }
    void build(const Pose& p) {
        triangles.clear();
        ids.clear();
        if (!p.threeD) { flat(p); return; }
        ca=cosf(p.yaw); sa=sinf(p.yaw); cp=cosf(p.pitch); sp=sinf(p.pitch); fit=1;
        float height=p.drums[0].depth/116.f;
        float r=p.drums[0].radius/132.f;
        float halfWidth=r*2+.24f;
        float halfHeight=cp*(height*.5f+.09f)+sp*(r+.10f+std::abs(sa)*(r+.115f));
        scale=p.zoom*std::min(279.f/halfWidth,116.f/halfHeight);
        offset={0,0,0}; tag=-1;
        tube({0,-1.7f,0},{0,.19f,0},.055f,.055f,0xa8bdc5,16);
        tube({0,-.52f,0},{0,-.38f,0},.094f,.094f,0x40535c,12);
        tube({-.28f,.095f,0},{.28f,.095f,0},.077f,.077f,0x879da3,12);
        tube({0,.16f,0},{0,.225f,0},.09f,.026f,0xbcc8cc,12);
        for (int d=0;d<2;++d) instrument(p,d,p.drums[d].radius/132.f,height);
    }
};
} // namespace pulso::art::timbales
