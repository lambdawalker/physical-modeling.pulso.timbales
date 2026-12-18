// SPDX-License-Identifier: MIT
#ifndef PULSO_ART_HAND_DRUM_HPP
#define PULSO_ART_HAND_DRUM_HPP
#include "geometry.hpp"

namespace pulso::art::detail {
// Both hand drums tag each triangle with its playable region. The camera
// and the drum-specific layout are set by each derived model at build time.
struct HandDrumMesh {
    std::vector<Vertex> triangles;
    std::vector<signed char> ids;
    int articulation(std::size_t i)const{return ids[i/3];}
    using V = Vec3;
    static constexpr float tau=6.2831853f;
    static V polar(float r,float a,float y){return {r*cosf(a),y,r*sinf(a)};}
    int tag=0;
    float ca,sa,cp,sp,scale,fit;
    V offset;
    static unsigned color(unsigned rgb,float l,float shine=0){
        auto channel=[&](unsigned v){return unsigned(std::clamp((v&255)*l+shine,0.f,255.f));};
        return 0xff000000u|channel(rgb>>16)|(channel(rgb>>8)<<8)|(channel(rgb)<<16);
    }
    Vertex point(V p,unsigned rgb){
        p=p+offset;
        float u=ca*p.x+sa*p.z,v=ca*p.z-sa*p.x;
        float y=p.y*cp-v*sp,z=p.y*sp+v*cp;
        float s=scale/(1-.037f*z*fit);
        return {u*s,(y-.10f)*s,.5f-.081f*z*fit,rgb};
    }
    void quad(Vertex a,Vertex b,Vertex c,Vertex d){
        triangles.insert(triangles.end(),{a,b,c,a,c,d});ids.push_back(tag);ids.push_back(tag);
    }
    float light(float angle){return .56f+.32f*sinf(angle-1.f*atan2f(sa,ca)-.59f)+.16f*cosf(3*angle+.4f);}
    float shine(float angle){return powf(std::max(0.f,sinf(angle-.38f)),26);}
    void band(float y,float end,float r,float top,unsigned rgb,float bright=1,int slices=48){
        auto node=[&](int i,float radius,float h,float l){
            float a=tau*i/slices;
            return point(polar(radius,a,h),color(rgb,l*light(a),bright*(35+96*shine(a)+39*sinf(6*a))));
        };
        for(int i=0;i<slices;i++)
            quad(node(i,r,y,.59),node(i+1,r,y,.59),node(i+1,top,end,1.17),node(i,top,end,1.17));
    }
    void tube(V a,V b,float r,float r2,unsigned rgb,int n=8,float glint=1){
        V dir=(b-a).unit();
        V u=dir.cross(fabsf(dir.y)<.85f?V{0,1,0}:V{1,0,0}).unit(),v=dir.cross(u);
        auto end=[&](V p,float radius,float t){
            V normal=u*cosf(t)+v*sinf(t);
            float l=.68f+.28f*normal.y-.21f*normal.x+.22f*normal.z;
            return point(p+normal*radius,color(rgb,l,glint*std::max(0.f,l-.9f)*245));
        };
        for(int i=0;i<n;i++){
            float x=tau*i/n,y=tau*(i+1)/n;
            quad(end(a,r,x),end(a,r,y),end(b,r2,y),end(b,r2,x));
        }
    }
    enum class Reach { Conga, Bongo };
    template<class Instrument>
    void hand(const Instrument& d,V impact,float t,Reach approach){
        const bool bongo = approach == Reach::Bongo;
        // A palm with four independently flexing fingers and an opposed thumb.
        float side=d.left?-1:1,swipe=d.art==14?.25f*sinf(t*32):0;
        float length=d.art==9?.38f:d.art==5?.29f:.14f;
        float lift=t<.029f?.57f*(1-t/.029f):std::min(1.f,std::max(0.f,(t-length*.47f)*6));
        float bend=d.cup*.14f+lift*.16f;
        V dir = bongo ? V{.72f*side,.05f+d.tilt*.35f,.69f} : V{-.33f*side,.06f+d.tilt*.35f,.94f};
        V across = bongo ? V{.69f,0,-.72f*side} : V{.94f,0,.33f*side};
        V tip=impact+V{swipe,.066f+lift*.61f,0},knuckle=tip+dir*.49f+V{0,bend,0};
        float width=bongo ? .165f+.08f*d.span : .185f+.10f*d.span;
        unsigned skin=0xc98258;
        V palm=knuckle+dir*.39f;
        tube(knuckle,palm,width,width*.89f,skin,12,.09f);
        tube(palm,palm+dir*.19f,width*.89f,.14f,skin,12,.07f);
        tube(palm+dir*.19f,palm+dir*.43f,.144f,.171f,0x47352e,12,.2f);
        if(bongo)tube(palm+dir*.43f,palm+dir*.45f,.171f,.001f,0x372722,12,.1f);
        for(int j=0;j<4;j++){
            float x=(j-1.5f)*width*.47f,reach=j==0?.085f:j==3?.062f:0;
            V a=knuckle+across*x,b=tip+across*(1.12f*x)+dir*reach;
            V mid=(a+b)*.5f+V{0,.031f+d.cup*.06f,0};
            tube(a,mid,.068f,.057f,skin,8,.08f);tube(mid,b,.057f,.047f,skin,8,.08f);
            tube(b,b-dir*.05f,.047f,.012f,0xd79469,8,.05f);
        }
        V thumb=palm-across*(width*.79f*side);
        V kn=thumb-dir*.22f-across*(.14f*side);
        tube(thumb,kn,.089f,.08f,skin,8,.08f);tube(kn,kn-dir*.21f,.08f,.045f,skin,8,.08f);
    }
};
} // namespace pulso::art::detail

#endif // PULSO_ART_HAND_DRUM_HPP
