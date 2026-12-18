// SPDX-License-Identifier: MIT
#pragma once
#include "Scene.hpp"
#include "Controls.hpp"
#include <chrono>
#include <cctype>

namespace chispa {
using Canvas=pm::ui::Canvas<1040,720>;

using pm::ui::Track;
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
constexpr Rect panic{874,18,146,36}, keyboard{20,645,1000,59};
constexpr Rect kit(int i) { return {332+88*i,18,83,36}; }
constexpr Rect control(int i) {
    return i<8 ? Rect{36+(i/4)*814,144+(i%4)*61,154,51} :
                 Rect{21+143*(i-8),415,140,111};
}
constexpr Rect pad(int n) { return {127+n%8*112,544+n/8*44,107,38}; }
constexpr int stageX=520, stageY=217;
constexpr bool black(int note) {
    constexpr int mask=0b010101001010;
    return (mask>>(note%12))&1;
}
constexpr int keyWidth=42;
constexpr Rect pianoKey(int note, int shift) {
    int left=keyboard.x+shift;
    for (int j=0; j<note; ++j) if (!black(j)) left+=keyWidth;
    return black(note) ? Rect{left-12,keyboard.y,24,33} : Rect{left,keyboard.y,keyWidth-1,keyboard.h};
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
    double initialValue=0;
    int pressed=-1;
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { scene.update(pose); dirty=true; }
public:
    Scene scene;
    Patch values=defaults;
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
        if (i<count) {
            if (values[i]==v) return;
            values[i]=v;
            if (i==Body) updatePose();
        } else {
            Flash& f=flashes[i-count];
            if (f.data==unsigned(v)) return;
            f={unsigned(v),Clock::now()};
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
                if (black(n)==dark && (dark ? Rect{left-12,keyboard.y,24,33}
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
            auto r=control(drag);
            double v=drag<8 ? Track{r.x,r.x+r.w-1}.fraction(x) :
                std::clamp(initialValue+(initialY-y)*.006,0.,1.);
            write(drag,float(s.lo+(s.hi-s.lo)*v));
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
        if (panic.contains(x,y)) return stop;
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
        for (int i=0; i<int(std::size(presets)); ++i) if (kit(i).contains(x,y)) {
            for (int j=0; j<count; ++j) write(j,presets[i][j]);
            return -1;
        }
        for (int i=0; i<Body; ++i) if (control(i).contains(x,y)) {
            if (right) { write(i,defaults[i]); return -1; }
            drag=i;
            initialY=y;
            initialValue=(values[i]-specs[i].lo)/(specs[i].hi-specs[i].lo);
            move(x,y,write);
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
