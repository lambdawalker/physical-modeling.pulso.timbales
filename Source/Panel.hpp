// SPDX-License-Identifier: MIT
#pragma once
#include "Scene.hpp"
#include "Controls.hpp"
#include <chrono>
#include <cctype>
#include <pm/ui/controls.hpp>

namespace chispa {
using Canvas=pm::ui::Canvas<1120,800>;

using pm::ui::Dial;
using Clock=std::chrono::steady_clock;


constexpr Patch presets[] = {
    {234,.38,100,-25,300,.25,98,25,73,44,30,0,96,12,-3,Mini},
    {187,.68,100,-26,253,.55,100,26,64,54,27,0,94,14,-3,Compact},
    {135,.63,100,-32,202,.51,100,32,83,51,26,0,105,11,-3,Standard},
    defaults,
    {118,.78,100,-42,155,.74,100,42,56,47,35,0,95,18,-3,Deep},
    {162,.63,100,-40,244,.49,100,40,77,48,37,0,110,22,-3,Large}
};
constexpr const char* presetNames[]={"Mini", "Compact", "Standard", "Large", "Deep", "Salsa"};
constexpr const char* codes[]={"MINI","COMP","STD","LRG","DEEP","SALSA"};
constexpr int presetOrder[]={1,4,3,0,5,2};
constexpr Rect panic{954,14,150,38},keyboard{24,646,1072,130};
constexpr Rect kit(int i){return {34+(i%3)*356,168+int(i/3)*94,340,80};}
constexpr pm::ui::Slots strip{{444,10,430,46},2,2};
constexpr Rect pad(int n){return {120+n%8*123,525+n/8*52,117,45};}
constexpr Dial control(int i){
    int row=i/4;
    int x=i<8?767+93*(i%4):716+110*(i%4);
    int y=77+row*108;
    return {{x-22,y+39,44,44},{x-44,y+83,88,21},{x-31,y+19,62,19}};
}
constexpr Rect variationSwitch{(control(Position).knob.cx()+control(Scatter).knob.cx())/2-13,
                               control(Scatter).knob.cy()-8,26,16};
inline pm::ui::Scale units(int i){
    return {specs[i].unit,(i==LowDecay||i==HighDecay)?2:i==Master?1:0};
}
constexpr bool black(int note) {
    constexpr int mask=0b010101001010;
    return (mask>>(note%12))&1;
}
constexpr int keyWidth=42;
constexpr Rect pianoKey(int note, int shift) {
    int left=keyboard.x+shift;
    for (int j=0; j<note; ++j) if (!black(j)) left+=keyWidth;
    return black(note) ? Rect{left-12,keyboard.y,24,79} : Rect{left,keyboard.y,keyWidth-1,keyboard.h};
}
struct Flash {
    unsigned data=0;
    Clock::time_point start{};
    int stroke() const { return data&7; }
    double radius() const { return ((data>>10)&255)/255.; }
    double velocity() const { return ((data>>3)&127)/127.; }
    double intensity(Clock::time_point now, double duration=.32) const {
        return data ? std::max(0.,1-std::chrono::duration<double>(now-start).count()/duration) : 0;
    }
};
class Panel {
    bool held[128]{};
    int initialY=0, initialX=0, initialShift=0, pianoNote=-1;
    pm::ui::Turn turn;
    int pressed=-1;
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { scene.update(pose); dirty=true; }
public:
    Scene scene;
    Patch values=defaults;
    Routes routes{};
    pm::ui::Entry input;
    int selected=0,preset=3;
    float recall=defaults[Scatter];
    bool picking=false;
    float get(int i)const{return i>=mapStart?float(routes[i-mapStart]):values[i];}
    void select(int d){
        selected=d;
        auto l=pianoKey(first+8*d,shift),r=pianoKey(first+8*d+7,shift);
        scroll(shift+std::min(0,keyboard.x+keyboard.w-r.x-r.w)+std::max(0,keyboard.x-l.x));
    }
    template<class Write>void type(unsigned key,Write write){
        input.key(key,[&](int i,float v){write(i,clean(i,v));},[&](int i,int cc){
            if(cc>=0)for(int j=0;j<Body;++j)if(j!=i&&routes[j]==cc+1)write(mapStart+j,0);
            write(mapStart+i,cc+1);
        });
        dirty=true;
    }
    template<class Write>void load(int id,Write write){
        for(int i=0;i<count;++i)write(i,presets[id][i]);
        preset=id;recall=presets[id][Scatter];
    }
    art::Pose pose;
    Flash flashes[2];
    int drag=-1, shift=-16*keyWidth, hover=-1;
    bool dirty=true, scrolling=false;
    bool movingCamera() const { return rotating; }
    void updatePose() {
        const auto& body=pairs[int(values[Body])];
        for (int d=0; d<2; ++d) {
            auto& drum=pose.drums[d];
            drum.radius=body.diameter[d]*8.8f;
            drum.x=(d?1:-1)*(drum.radius+10);
            drum.depth=body.depth*14.6f;
            drum.y=drum.depth*.42f;
        }
        rebuild();
    }
    Panel() { updatePose(); }
    bool animate(Clock::time_point now) {
        if (!pose.threeD) return false;
        bool moved=false;
        for (int d=0;d<2;d++) {
            auto& f=flashes[d];
            auto& h=pose.hits[d];
            float age=f.data ? std::chrono::duration<float>(now-f.start).count() : 10;
            float decay=values[4*d+1]/(1+values[Pressure]*.07f);
            if (f.stroke()==Muted) decay=.09f;
            if (age>std::max(.33f,decay*.8f) || f.stroke()==Choke) age=10;
            if (age==h.age && h.stroke==f.stroke()) continue;
            h={age,float(f.velocity()),float(f.radius()),decay,f.stroke()};
            moved=true;
        }
        if (moved) rebuild();
        return moved;
    }
    bool wheel(int x,int y,double steps) {
        if(picking)return false;
        if (keyboard.contains(x,y)) scroll(shift+int(keyWidth*steps));
        else if (pose.threeD && viewport.contains(x,y)) {
            pose.zoom=std::clamp(pose.zoom+float(.095*steps),.6f,1.8f);
            rebuild();
        } else return false;
        return true;
    }
    void feedback(unsigned i,float v) {
        if (i>=total) return;
        v=clean(i,v);
        if(i>=mapStart){
            if(routes[i-mapStart]==int(v))return;
            routes[i-mapStart]=int(v);
        }else if (i<count) {
            if (values[i]==v) return;
            values[i]=v;
            if(i==Body){
                updatePose();
                for(int k=0;k<5;++k)if(presets[k][Body]==v)preset=k;
            }
            // Salsa and Large share a shell pair. Recognize the complete patch
            // on host recall, then retain its name through individual edits.
            if(values==presets[5])preset=5;
            else if(values==presets[3])preset=3;
        } else {
            Flash& f=flashes[i-count];
            if (f.data==unsigned(v)) return;
            f={unsigned(v),Clock::now()};
            if(v)selected=int(i)-count;
        }
        dirty=true;
    }
    int letter(unsigned key,bool press) {
        if (key>=128) return -1;
        key=unsigned(std::tolower(int(key)));
        bool play=press && !held[key];
        held[key]=press;
        if (!play) return -1;
        if (key==' ') return stop;
        for (int i=0; i<16; ++i) if (unsigned(keys[i])==key) return first+i;
        return -1;
    }
    void blur() {
        input.cancel();
        for (bool& k: held) k=false;
        drag=pianoNote=pressed=-1; rotating=scrolling=false; dirty=true;
    }
    int surface(int x,int y) const {
        for (int i=0; i<16; ++i) if (pad(i).contains(x,y)) return i;
        return scene.pick(x,y,pose.threeD);
    }
    int noteAt(int x,int y) const {
        if (!keyboard.contains(x,y)) return -1;
        for (bool dark : {true,false}) {
            int left=keyboard.x+shift;
            for (int n=0; n<128; ++n) {
                if (black(n)==dark && (dark ? Rect{left-12,keyboard.y,24,79}
                        : Rect{left,keyboard.y,keyWidth,keyboard.h}).contains(x,y)) return n;
                if (!black(n)) left+=keyWidth;
            }
        }
        return -1;
    }
    void scroll(int s) {
        shift=std::clamp(s,keyboard.w-75*keyWidth,0);
        dirty=true;
    }
    template<class Write>
    void move(int x,int y, Write write) {
        if (rotating) {
            if (pressed<0 || std::abs(x-initialX)+std::abs(y-initialY)>4) {
                pressed=-1;
                pose.yaw=std::remainder(startYaw+.009f*(x-initialX),6.2831853f);
                pose.pitch=std::clamp(startPitch+.006f*(y-initialY),.16f,1.36f);
                rebuild();
            }
        } else if (drag>=0) {
            auto s=specs[drag];
            write(drag,turn.value(y,s.lo,s.hi));
        } else if (pianoNote>=0) {
            if (scrolling || std::abs(x-initialX)>4) {
                scrolling=true;
                scroll(initialShift+x-initialX);
            }
        } else {
            int n=surface(x,y);
            if (keyboard.contains(x,y)) n=action(noteAt(x,y));
            if (n!=hover) { hover=n; dirty=true; }
        }
    }
    template<class Write>
    int down(int x,int y,bool right, Write write) {
        dirty=true;
        input.cancel();
        if(picking){
            picking=false;
            for(int k=0;k<6;++k)if(kit(k).contains(x,y))load(presetOrder[k],write);
            return -1;
        }
        if(panic.contains(x,y))return stop;
        if(pm::ui::profileName.contains(x,y)){picking=true;return -1;}
        if(pm::ui::profile.contains(x,y)){
            int n=int(std::find(presetOrder,presetOrder+6,preset)-presetOrder);
            load(presetOrder[(n+(x<pm::ui::profileName.x?5:1))%6],write);return -1;
        }
        for(int j=0;j<2;++j)if(strip.cell(j).contains(x,y)){select(j);return -1;}
        for (int i=0;i<int(std::size(views));++i) {
            if (i && !pose.threeD) break;
            if (!views[i].contains(x,y)) continue;
            switch(i) {
            case 0: pose.threeD=!pose.threeD; break;
            case 1: pose.sticks=!pose.sticks; break;
            case 2: pose.vibrate=!pose.vibrate; break;
            case 3: pose.zoom=std::max(.6f,pose.zoom-.1f); break;
            case 4: pose.zoom=std::min(1.8f,pose.zoom+.1f); break;
            case 5: pose.resetView(); break;
            }
            hover=-1;
            rebuild();
            return -1;
        }
        if (pose.threeD && viewport.contains(x,y)) {
            rotating=true;
            initialX=x; initialY=y;
            startYaw=pose.yaw; startPitch=pose.pitch;
            pressed=surface(x,y);
            if (right && pressed>=0) pressed=pressed/strokes*strokes+Muted;
            return -1;
        }
        if(variationSwitch.contains(x,y)){
            if(values[Scatter]>0){recall=values[Scatter];write(Scatter,0);}
            else write(Scatter,recall);
            return -1;
        }
        for(int i=0;i<Body;++i){
            auto r=control(i);
            if(!r.contains(x,y))continue;
            if(i<8)selected=i/4;
            if(r.start(input,i,x,y,units(i)))return -1;
            if(right){write(i,defaults[i]);return -1;}
            drag=i;
            turn={y,values[i]};
            return -1;
        }
        pianoNote=noteAt(x,y);
        if (pianoNote>=0) {
            initialShift=shift; initialX=x; scrolling=false;
            return -1;
        }
        int n=surface(x,y);
        if (n<0) return -1;
        if (right && !pad(n).contains(x,y)) n=(n/strokes)*strokes+Muted;
        return first+n;
    }
    int up(int x,int y) {
        int note=(!scrolling && pianoNote==noteAt(x,y)) ? pianoNote : -1;
        if (rotating && pressed>=0 && std::abs(x-initialX)+std::abs(y-initialY)<=4)
            note=first+pressed;
        drag=pianoNote=pressed=-1; rotating=scrolling=false; dirty=true;
        return note==stop || action(note)>=0 ? note : -1;
    }
};
} // namespace chispa
