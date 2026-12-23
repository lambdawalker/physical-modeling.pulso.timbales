// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "Scene.hpp"
#include "Controls.hpp"
#include "Execution.hpp"
#include "MicGeometry.hpp"
#include <pm/ui/execution_editor.hpp>
#include <chrono>
#include <cctype>
#include <pm/ui/piano.hpp>
#include <pm/ui/surface_pad.hpp>
#include <pm/ui/strike_pad.hpp>
#include <pm/ui/storage.hpp>

namespace chispa {
using Canvas=pm::ui::Canvas<1120,800>;

using pm::ui::Dial;
using Pad=pm::ui::StrikePad;
using Surface=pm::ui::HandSurface;
namespace xy=pm::engines::strike::hand;
constexpr Rect surfaceButton{292,89,127,30},placeButton{29,421,134,32},
               recordButton{29,462,134,32};
constexpr Dial velocityDial(bool depth=false){
    auto d=pm::ui::concentric(936,462,108,depth);
    if(!depth)d.cc={};
    return d;
}
constexpr Dial restDial(int i){
    int x=210+85*i;
    return {{x-19,435,38,38},{x-31,473,62,22},{}};
}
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
constexpr Rect panic{954,14,150,38};
constexpr Rect kit(int i){return {34+(i%3)*356,168+int(i/3)*94,340,80};}
constexpr pm::ui::Slots strip{{444,10,430,46},2,2};
constexpr Rect pad(int n){return {120+n%8*123,525+n/8*52,117,45};}
constexpr int physicalControls[]={LowTune,LowDecay,LowLevel,LowPan,HighTune,HighDecay,HighLevel,HighPan,
 Hardness,execution::materialStart+execution::Mass,execution::materialStart+execution::Diameter,
 execution::materialStart+execution::Flex,execution::materialStart+execution::Friction,execution::materialStart+execution::Restitution,
 Shell,Master};
constexpr Dial control(int i,bool depth=false){
 int cell=0;for(int id:physicalControls){if(id==i)break;cell++;}
 int x=716+108*(cell%4),y=82+(cell/4)*105;
 auto dial=pm::ui::concentric(x,y+61,106,depth);
 if(i>=execution::materialStart){dial.cc={};dial.ring=0;dial.value={x-50,y+86,100,19};}
 else if(depthId(i)<0)dial.value={x-50,y+86,100,19};
 return dial;
}
inline Spec displaySpec(int i){if(i<mapStart)return specs[i];auto& s=execution::materialSpecs[i-execution::materialStart];return {s.name,s.symbol,s.unit,float(s.lo),float(s.hi),float(s.initial)};}
inline pm::ui::Scale units(int i){return {displaySpec(i).unit,(i==LowDecay||i==HighDecay)?2:i==Master?1:0};}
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
class Panel:public pm::ui::PairPiano {
    bool held[128]{};
    int initialY=0, initialX=0;
    pm::ui::Turn turn;
    int pressed=-1;
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() {
        for(int d=0;d<2;d++){
            auto& t=targets[d];
            auto decode=[](xy::Location p){
                if(p.face==xy::head){
                    xy::Disk point(p);
                    return pulso::art::detail::ContactPoint{1,float(point.x),float(point.y)};
                }
                return pulso::art::detail::ContactPoint{int(p.face),p.x/127.f,p.y/127.f};
            };
            pose.preview[d]=decode(!keyEditor.open()&&(surfaceMode||nativeWorkspace)&&d==selected?t.aim.point:xy::Location{});
            if(keyEditor.open()&&keyEditor.sceneEdit){keyEditor.ensure(book());auto& draft=keyEditor.draft;if(draft.part==d)pose.preview[d]=decode({xy::Area(1+int(draft.recipe[execution::Face])),uint8_t(draft.recipe[execution::X]),uint8_t(draft.recipe[execution::Y])});}
            pose.rest[d]=decode(t.rest);
            pose.strike[d]=decode(pose.hits[d].age<.42f?t.last:xy::Location{});
        }
        auto m=studioPanel.pair();
        microphones::place(pose,studioPanel.values,studioPanel.options,int(values[Body]),m.angle,m.distance,int(m.type));
        scene.update(pose);dirty=true;
    }
public:
    bool nativeWorkspace=false;
    pm::ui::StudioPanel studioPanel{total,viewport,true,.6f,1.8f,pm::model::steel,total+int(pm::dsp::studio::count)+int(pm::dsp::studio::extension(1))};
    bool stripVisible()const{return !picking&&!(surfaceMode&&pointPad.open)&&!keyEditor.open();}
    pm::ui::MicStrip micStrip()const{
        return studioPanel.pair();
    }
    void cameraChanged(){rebuild();}

    Scene scene;
    Surface targets[2];
    Pad padControl;
    static constexpr int entry=total;
    bool surfaceMode=false,sendTouch=false;
    xy::Touch pending{};
    struct Workshop {double spreadX=0,spreadY=0,rotation=0;int shape=0;};
    Workshop workshop[maxSlots];
    pm::ui::SurfacePad dockPad{{22,644,248,134}};
    pm::ui::SurfacePad::State dockState()const{
        const auto& p=targets[selected].aim.point;
        const auto& q=workshop[selected];
        const int face=std::clamp(int(p.face)-1,0,2);
        return {book().surface(selected,face),face,3,double(p.x),double(p.y),q.spreadX,q.spreadY,q.rotation,bool(q.shape)};
    }
    void dockEdit(pm::ui::SurfacePad::Event event,double x,double y){
        using Map=pm::ui::SurfacePad;
        auto& p=targets[selected].aim.point;
        auto& q=workshop[selected];
        if(event==Map::Face){p.face=xy::Area(1+int(x));dockEdit(Map::Position,p.x,p.y);return;}
        if(event==Map::Position){
            execution::Recipe r;
            r.set(execution::Face,int(p.face)-1);r.set(execution::X,x);r.set(execution::Y,y);r.project();
            p.x=uint8_t(r[execution::X]);p.y=uint8_t(r[execution::Y]);
        }else if(event==Map::Variation){q.spreadX=x;q.spreadY=y;}
        else if(event==Map::Rotation)q.rotation=x;
        else if(event==Map::Shape)q.shape=int(x);
        else if(event==Map::Audition)strike(selected,stroke[selected]);
        dirty=true;rebuild();
    }
    execution::Audition preview()const{
        const auto& t=pending;auto q=book().recipe(t.art,t.part);const auto& area=workshop[t.part];
        q.set(execution::Face,t.aim.point.face-1);q.set(execution::X,t.aim.point.x);q.set(execution::Y,t.aim.point.y);
        q.set(execution::XVar,area.spreadX);q.set(execution::YVar,area.spreadY);
        q.set(execution::Rotation,area.rotation);q.set(execution::Shape,area.shape);q.project();
        return {t.part,t.velocity,q};
    }
    xy::Location picked{};
    pm::ui::HandTake take;
    void record(){
        if(!take.bpm){
            take.begin(120);
            take.pressure(0,values[Pressure]);
            for(int d=0;d<maxSlots;d++)if(targets[d].rest.face)
                take.add({{targets[d].rest},d,0,0},0,false);
            return;
        }
#ifdef _WIN32
        auto home=std::getenv("USERPROFILE");
#else
        auto home=std::getenv("HOME");
#endif
        char path[2200];
        if(!home||std::strlen(home)>2000){take.finish(nullptr);return;}
        snprintf(path,sizeof path,"%s/.chispa",home);
#ifdef _WIN32
        _mkdir(path);
#else
        mkdir(path,0700);
#endif
        snprintf(path,sizeof path,"%s/.chispa/surface.mid",home);
        take.finish(path);
    }
    void place(int d){
        pending={{targets[d].rest},d,0,0};sendTouch=true;
        take.add(pending,0,false);
        // Clearing the hand sends CC121, which also resets global pressure.
        if(!pending.aim.point.face)take.pressure(0,values[Pressure]);
        rebuild();
    }
    void strike(int d,int art){
        auto& target=targets[d];
        pending={target.aim,d,art,target.velocity};sendTouch=true;
        take.add(pending,first+8*d+art,false);
        rebuild();
    }
    void aim(int d,int j,float v){
        targets[d].set(j,v);
        if(j>=4)place(d);else rebuild();
    }
    int locate(int x,int y){
        picked={};
        art::Mesh mesh;
        mesh.capture=true;mesh.build(pose);
        pm::ui::Hit hit{0,1,0,0};
        auto& v=mesh.triangles;
        for(size_t i=0;i+2<v.size();i+=3)
            pm::ui::hitTriangle(v[i],v[i+1],v[i+2],x-viewport.cx(),viewport.cy()-y,i,hit);
        pulso::art::detail::ContactPoint p;
        int part=hit.depth<1?mesh.locate(hit.first,hit.u,hit.v,p):-1;
        if(part<0)return -1;
        auto encode=[&](float q){return xy::byte(p.area==1?64+q*(q<0?64:63):127*q);};
        picked={xy::Area(p.area),encode(p.x),encode(p.y)};
        return mesh.articulation(hit.first);
    }
    Patch values=defaults;
    pm::ui::PointPad pointPad{.shortView=true};
    pm::ui::PointPad::Data pointData(int d)const{
        auto axis=[&](int j){
            int var=depthId(TargetX)+j;
            return pm::ui::PointPad::Axis{entry+j,var,float(targets[d].value(j)),get(var),102+j,depthCC(var)};
        };
        return {d,pointShape,int(get(pointShape)),axis(0),axis(1)};
    }
    template<class Write>bool editPoint(int x,int y,bool start,bool right,Write write){
        int d=start?selected:pointPad.part;
        auto change=[&](int i,float v){if(i>=entry)aim(d,i-entry,v);else write(i,v);};
        if(!start)return pointPad.move(x,y,pointData(d),change);
        if(!pointPad.down(x,y,right,pointData(d),input,change))return false;
        padControl.part=d;
        return true;
    }
    pm::ui::PianoLabel pianoLabel(int n)const{
        auto now=Clock::now();
        constexpr const char* symbols[]={"O","C","E","RS","Ca","R","M","X"};
        int k=action(n);
        if(n==stop)return {n,'!',"X"};
        if(k<0)return {n,0,nullptr,false,true};
        const auto& f=flashes[k/8];
        char key=n==first+k?char(std::toupper(keys[k])):0;
        return {n,key,symbols[k%8],false,false,f.intensity(now)>0&&f.stroke()==k%8,k/8==selected,k/8};
    }
    pm::ui::ExecutionEditor<execution::Book,execution::Draft> keyEditor;
    execution::Book book()const{return execution::book(depths,canonical,values.data());}
    float canonical[execution::size]{};
    float material[execution::Materials]{45,14,20,30,45};
    float depths[total]{};
    int depthCC(int id)const{
        return Depths::depth(id)?int(depths[Depths::map(id)])-1:controller(routes,id);
    }
    Routes routes{};
    pm::ui::Entry input;
    int preset=3;
    bool picking=false;
    float get(int i)const{if(i>=execution::materialStart&&i<execution::end)return material[i-execution::materialStart];if(i>=execution::first&&i<execution::materialStart)return canonical[i-execution::first];return i>=depthStart?depths[i]:i>=mapStart?float(routes[i-mapStart]):values[i];}
    template<class Write>void type(unsigned key,Write write){
        if(keyEditor.type(key,input,book(),write)){dirty=true;return;}
        input.key(key,[&](int i,float v){
            if(i>=entry&&i<entry+6)aim(padControl.part,i-entry,v);
            else write(i,i>=execution::first?execution::clean(i,v):clean(i,v));
        },[&](int i,int cc){
            Depths::clear(depths,cc,write);
            if(cc>=0)for(int j=0;j<Body;++j)if(j!=i&&routes[j]==cc+1)write(mapStart+j,0);
            write(Depths::depth(i)?Depths::map(i):mapStart+i,cc+1);
        });
        dirty=true;
    }
    template<class Write>void load(int id,Write write){
        for(int i=0;i<count;++i)if(!retired(i))write(i,presets[id][i]);
        for(int i=depthStart;i<Depths::route;++i)if(retainedDepth(Depths::source(i)))write(i,0);
        preset=id;
    }
    art::Pose pose;
    Flash flashes[2];
    int drag=-1, hover=-1;
    bool dirty=true;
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
    void resetView(){
        pose.resetView();art::Mesh mesh;mesh.build(pose);
        float left=0,right=0,bottom=0,top=0;
        auto bound=[&](auto v){left=std::min(left,v.x);right=std::max(right,v.x);bottom=std::min(bottom,v.y);top=std::max(top,v.y);};
        for(size_t i=0;i<mesh.triangles.size();i++)if(mesh.ids[i/3]>=0)bound(mesh.triangles[i]);
        mesh.offset={};
        for(const auto& mic:pose.pickup)if(mic.active){
            for(float along:{-.11f,.46f})for(float x:{-.11f,.11f})for(float y:{-.11f,.11f})for(float z:{-.11f,.11f})
                bound(mesh.point(mic.position+mic.axis*along+pulso::art::Vec3{x,y,z},0));
        }
        const float fit=std::min({1.f,(viewport.w-20)/std::max(1.f,right-left),(viewport.h-20)/std::max(1.f,top-bottom)});
        pose.zoom=std::clamp(fit,.6f,1.f);
        pose.pan={-pose.zoom*(left+right)*.5f,-pose.zoom*(bottom+top)*.5f};
        rebuild();
    }
    Panel() {studioPanel.options.instrumentOwned=true;microphones::defaults(studioPanel.values);updatePose();resetView();}
    bool animate(Clock::time_point now) {
        if (!pose.threeD) return false;
        bool moved=false;
        for (int d=0;d<2;d++) {
            auto& f=flashes[d];
            auto& h=pose.hits[d];
            float age=f.data ? std::chrono::duration<float>(now-f.start).count() : 10;
            float decay=values[4*d+1];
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
        if (pm::ui::Piano::frame.contains(x,y)) {shift=keyboard().wheel(steps);dirty=true;}
        else if (pose.threeD && viewport.contains(x,y)) {
            pose.zoom=std::clamp(pose.zoom+float(.095*steps),.6f,1.8f);
            rebuild();
        } else return false;
        return true;
    }
    bool scroll(int x,int y,double steps,bool ctrl=false,bool shift=false) {
        if(nativeWorkspace&&!keyEditor.open()&&dockPad.scroll(x,y,steps,dockState(),[&](auto e,double a,double b){dockEdit(e,a,b);}))return true;
        if(keyEditor.scroll(x,y,steps,ctrl,shift,book())){dirty=true;return true;}
        return wheel(x,y,steps);
    }
    bool editKey(int x,int y,bool ctrl){
        int note=noteAt(x,y);
        if(!ctrl||note<0||note>127)return false;
        keyEditor.choose(note,selected);dirty=true;return true;
    }
    void feedback(unsigned i,float v) {
        if(i>=execution::materialStart&&i<execution::end){material[i-execution::materialStart]=execution::clean(i,v);dirty=true;return;}
        if(i>=execution::first&&i<execution::materialStart){canonical[i-execution::first]=execution::clean(i,v);dirty=true;return;}
        if (i>=total) return;
        v=clean(i,v);
        if(i>=depthStart){depths[i]=v;dirty=true;return;}
        if(i>=pointMeter){
            auto point=xy::Location::unpack(unsigned(v));
            auto& field=i>=restMeter?targets[i-restMeter].rest:targets[i-pointMeter].last;
            if(field!=point){field=point;rebuild();}
            return;
        }
        if(i>=mapStart){
            if(routes[i-mapStart]==int(v))return;
            routes[i-mapStart]=int(v);
        }else if (i<count) {
            if (values[i]==v) return;
            values[i]=v;
            if(i==Pressure)take.pressure(0,v);
            if(i==Body){
                updatePose();
                for(int k=0;k<5;++k)if(presets[k][Body]==v)preset=k;
            }
            // Salsa and Large share a shell pair. Recognize the complete patch
            // on host recall, then retain its name through individual edits.
            auto matches=[&](int p){for(int j=0;j<count;j++)if(!retired(j)&&values[j]!=presets[p][j])return false;return true;};
            if(matches(5))preset=5;
            else if(matches(3))preset=3;
        } else {
            Flash& f=flashes[i-count];
            if (f.data==unsigned(v)) return;
            f={unsigned(v),Clock::now()};
            if(v){selected=int(i)-count;stroke[selected]=f.stroke();}
        }
        dirty=true;
    }
    int letter(unsigned key,bool press) {
        if (key>=128) return -1;
        key=unsigned(std::tolower(int(key)));
        bool play=press && !held[key];
        held[key]=press;
        if (!play) return -1;
        if (key==' ') return uiStop;
        for (int i=0; i<16; ++i) if (unsigned(keys[i])==key) return first+i;
        return -1;
    }
    void blur() {
        input.cancel();
        for (bool& k: held) k=false;
        keyEditor.drag=-1;dockPad.up();cancelPiano();padControl.drag=drag=pressed=-1; rotating=false; dirty=true;
    }
    int surface(int x,int y) const {
        if(!nativeWorkspace)for (int i=0; i<16; ++i) if (pad(i).contains(x,y)) return i;
        return scene.pick(x,y,pose.threeD);
    }
    template<class Write>
    void move(int x,int y, Write write) {
        if(dockPad.move(x,y,dockState(),[&](auto e,double a,double b){dockEdit(e,a,b);}))return;
        if(keyEditor.move(x,y,book(),write)){if(keyEditor.sceneEdit)rebuild();dirty=true;return;}
        if(drag==-3){
            editPoint(x,y,false,false,write);
            dirty=true;return;
        }
        if(padControl.drag>=0){
            int j=padControl.drag;
            aim(padControl.part,j,padControl.turn.value(y,Surface::low(j),127));
        }else if (rotating) {
            if (pressed<0 || std::abs(x-initialX)+std::abs(y-initialY)>4) {
                pressed=-1;
                pose.yaw=std::remainder(startYaw+.009f*(x-initialX),6.2831853f);
                pose.pitch=std::clamp(startPitch+.006f*(y-initialY),.16f,1.36f);
                rebuild();
            }
        } else if (drag==-2) {
            stroke[selected]=int(std::lround(turn.value(y,0,strokes-1)));
            dirty=true;
        } else if (drag>=0) {
            if(Depths::depth(drag)){write(drag,turn.value(y,0,100));return;}
            auto s=displaySpec(drag);
            write(drag,turn.value(y,s.lo,s.hi));
        } else if (movePiano(x)) {
            dirty=true;
        } else {
            int n=surface(x,y);
            if (pm::ui::Piano::area.contains(x,y)) n=action(noteAt(x,y));
            if (n!=hover) { hover=n; dirty=true; }
        }
    }
    template<class Write>
    int down(int x,int y,bool right, Write write) {
        dirty=true;
        input.cancel();
        if(!picking){
            bool editing=keyEditor.open();
            bool viewControl=std::any_of(std::begin(views),std::end(views),[&](Rect r){return r.contains(x,y);});
            bool handled=keyEditor.down(x,y,right,input,book(),write,viewControl);
            if(editing&&!keyEditor.open())rebuild();
            if(handled){if(keyEditor.sceneEdit)rebuild();return -1;}
        }
        if(picking){
            picking=false;
            for(int k=0;k<6;++k)if(kit(k).contains(x,y))load(presetOrder[k],write);
            return -1;
        }
        if(panic.contains(x,y))return uiStop;
        if(pm::ui::profileName.contains(x,y)){picking=true;return -1;}
        if(pm::ui::profile.contains(x,y)){
            int n=int(std::find(presetOrder,presetOrder+6,preset)-presetOrder);
            load(presetOrder[(n+(x<pm::ui::profileName.x?5:1))%6],write);return -1;
        }
        for(int j=0;j<2;++j)if(strip.cell(j).contains(x,y)){select(j,first);rebuild();return -1;}
        if(surfaceButton.contains(x,y)){
            keyEditor.choose(first+padIndex(),selected);pointPad.open=false;surfaceMode=false;
            rebuild();return -1;
        }
        if(recordButton.contains(x,y)){record();return -1;}
        if(surfaceMode&&editPoint(x,y,true,right,write)){
            if(pointPad.drag>=0)drag=-3;
            return -1;
        }
        if(nativeWorkspace&&pm::ui::Piano::articulation.contains(x,y)){
            dockPad.down(x,y,right,dockState(),[&](auto e,double a,double b){dockEdit(e,a,b);},pm::ui::shiftDialDrag);
            return -1;
        }
        if(gestureDial().contains(x,y)){
            if(right)stroke[selected]=0;
            else{drag=-2;turn={y,float(stroke[selected])};}
            return -1;
        }
        if(surfaceMode){
            auto& t=targets[selected];
            if(Pad::frame.contains(x,y)){
                for(int j=0;j<3;j++)if(Pad::area(j).contains(x,y)){
                    t.aim.point.face=xy::Area(j+1);t.placing=false;
                    pose.pitch=j==0?1.13f:j==1?.48f:.17f;pose.yaw=0;pose.zoom=1;pose.pan={};
                    rebuild();
                }
                if(Pad::fire.contains(x,y))strike(selected,right?Muted:stroke[selected]);
                return -1;
            }
            if(recordButton.contains(x,y)){record();return -1;}
            if(placeButton.contains(x,y)){
                if(right){t.placing=false;t.rest={};place(selected);}
                else t.placing=!t.placing;
                return -1;
            }
            for(int j=0;j<2;j++){
                auto dial=restDial(j);
                if(!dial.contains(x,y))continue;
                padControl.part=selected;
                if(!dial.start(input,entry+4+j,x,y)){
                    if(right)aim(selected,4+j,64);
                    else{padControl.drag=4+j;padControl.turn={y,float(t.value(4+j))};}
                }
                return -1;
            }
        }
        for (int i=0;i<int(std::size(views));++i) {
            if (i && !pose.threeD) break;
            if (!views[i].contains(x,y)) continue;
            switch(i) {
            case 0: pose.threeD=!pose.threeD;surfaceMode=false;break;
            case 1: pose.sticks=!pose.sticks; break;
            case 2: pose.vibrate=!pose.vibrate; break;
            case 3: pose.zoom=std::max(.6f,pose.zoom-.1f); break;
            case 4: pose.zoom=std::min(1.8f,pose.zoom+.1f); break;
            case 5: resetView(); break;
            }
            hover=-1;
            rebuild();
            return -1;
        }
        if (pose.threeD && viewport.contains(x,y)) {
            rotating=true;
            initialX=x; initialY=y;
            startYaw=pose.yaw; startPitch=pose.pitch;
            pressed=locate(x,y);
            if (right && pressed>=0) pressed=pressed/strokes*strokes+Muted;
            return -1;
        }
        for(int i:physicalControls){
            int var=depthId(i);
            if(var>=0){
                auto outer=control(i,true);
                if(outer.contains(x,y)){
                    if(!outer.start(input,var,x,y,{"%"})){
                        if(right)write(var,0);
                        else {drag=var;turn={y,get(var)};}
                    }
                    return -1;
                }
            }
            auto r=control(i);
            if(!r.contains(x,y))continue;
            if(i<8){selected=i/4;rebuild();}
            if(r.start(input,i,x,y,units(i)))return -1;
            if(right){write(i,displaySpec(i).initial);return -1;}
            drag=i;
            turn={y,get(i)};
            return -1;
        }
        if(!surfaceMode&&stepStroke(x,y))return -1;
        if(beginPiano(x,y)){
            return -1;
        }
        int n=pm::ui::dockName.contains(x,y)?padIndex():surface(x,y);
        if (n<0) return -1;
        if (right && !pad(n).contains(x,y)) n=(n/strokes)*strokes+Muted;
        return first+n;
    }
    int up(int x,int y) {
        dockPad.up();
        keyEditor.drag=-1;
        int note=endPiano(x,y);
        if (rotating && pressed>=0 && std::abs(x-initialX)+std::abs(y-initialY)<=4)
        {
            int d=pressed/strokes;
            if(surfaceMode&&targets[selected].placing){
                if(picked.face==xy::head){
                    selected=d;targets[d].rest=picked;place(d);
                }
            }else{
                selected=d;surfaceMode=false;
                targets[d].aim.point=picked;
                strike(d,pressed%strokes);
                note=first+pressed;
            }
        }
        padControl.drag=drag=pressed=-1; rotating=false; dirty=true;
        return note==stop || action(note)>=0 || book().route(note).assigned() ? note : -1;
    }
};
} // namespace chispa
