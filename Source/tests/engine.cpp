// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include "Panel.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <memory>

using namespace chispa;
using Score=std::vector<Event>;
using Audio=std::vector<float>;
Event hit(unsigned frame, uint8_t note, uint8_t v=108) { return {frame,3,{0x93,note,v}}; }
Event cc(unsigned frame, uint8_t key, uint8_t v=127) { return {frame,3,{0xb3,key,v}}; }

// Planar stereo, half a second per test.
Audio bounce(Score score, Patch patch=defaults, unsigned rate=48000, unsigned block=113) {
    Engine e;
    e.patch=patch;
    pm::midi::EventOrder<Event> order;
    Audio a(rate,NAN);
    unsigned pos=0;
    for (unsigned t=0; t<rate/2; t+=block) {
        unsigned frames=std::min(rate/2-t,block);
        unsigned start=pos;
        while (pos<score.size() && score[pos].frame<t+frames) score[pos++].frame-=t;
        float* out[]={a.data()+t,a.data()+rate/2+t};
        e.render(out,frames,order.prepare(score.data()+start,pos-start),pos-start,rate);
    }
    for (auto x:a) assert(std::isfinite(x) && std::abs(x)<=1);
    return a;
}
double power(const Audio& a,unsigned start,unsigned end) {
    double sum=0;
    for (unsigned i=start; i<end; ++i) sum+=a[i]*a[i];
    return sum;
}
double difference(const Audio& a,const Audio& b) {
    double num=0,den=0;
    for (unsigned i=0; i<a.size(); ++i) {
        double v=a[i]-b[i];
        num+=v*v;
        den+=a[i]*a[i]+b[i]*b[i];
    }
    return std::sqrt(2*num/den);
}
// Fraction of the first 25 ms in the 1–6 kHz stick band. The 48 kHz
// bounce has 40 Hz bins, so the band edges fall on the DFT grid.
double attackBand(const Audio& a) {
    constexpr int samples=1200;
    double energy=0;
    for(int bin=25;bin<150;++bin) {
        double x=0,y=0;
        for(int i=0;i<samples;++i) {
            double angle=2*model::pi*bin*i/samples;
            x+=a[i]*std::cos(angle);
            y+=a[i]*std::sin(angle);
        }
        energy+=x*x+y*y;
    }
    return 2*energy/(samples*power(a,0,samples));
}
// Retuning a used voice must reset the tension relaxation and the pitch
// excursion of each partial when switching to another shell pair.
void switchHeads() {
    for(int side=0;side<2;++side) {
        for(int target : {Large, Mini, Compact, Standard, Deep}) {
            Drum reused, fresh;
            reused.prepare(48000,side);
            fresh.prepare(48000,side);
            const double hz=defaults[4*side];
            const double seconds=defaults[4*side+1];
            reused.tune(hz,seconds,target==Large?Mini:Large);
            reused.tune(hz,seconds,target);
            fresh.tune(hz,seconds,target);
            reused.strike(Impact{});
            fresh.strike(Impact{});
            for(int i=0;i<14400;++i) {
                double pressure=i<8000?0.:1.;
                assert(reused.tick(pressure,1)==fresh.tick(pressure,1));
            }
        }
    }
}
void openStrokes() {
    auto fixed=defaults;
    fixed[Scatter]=0;
    for(uint8_t note:{36,44}) {
        // Check the impulse before position scatter or contact noise can
        // obscure a dip at the top of the velocity range.
        const auto& head=model::largeHeads[note==44];
        double previous=0;
        for (int v=1;v<=127;++v) {
            const double impulse=v*model::headGain(v/127.,&head);
            assert(impulse>previous);
            previous=impulse;
        }
        const auto soft=bounce({hit(0,note,29)},fixed);
        const auto accent=bounce({hit(0,note,113)},fixed);
        const double range=10*std::log10(power(accent,0,1200)/power(soft,0,1200));
        assert(range>8 && range<14);
        const double bright=attackBand(accent);
        assert(bright>.08 && bright<.4 && bright>1.5*attackBand(soft));
        const auto tap=bounce({hit(0,note,1)},fixed);
        const double quiet=power(tap,0,1200)/power(accent,0,1200);
        assert(quiet>.0005 && quiet<.02);
        if (note==36) {
            // A light hembra hit keeps more of its initial energy at 150–250 ms.
            auto tail=[](const Audio& a){return power(a,7200,12000)/power(a,0,4800);};
            assert(tail(soft)>1.4*tail(accent));
        }
    }
    Drum drum;
    drum.prepare(48000,0);
    drum.tune(defaults[LowTune],defaults[LowDecay],Large);
    drum.strike(Impact{});
    for(int i=0;i<200;++i)drum.tick(0,1);
    assert(drum.radiation.contact!=0 && drum.radiation.port!=0);
    drum.choke();
    drum.tick(0,1);
    assert(drum.radiation.contact==0 && drum.radiation.port!=0);
    drum.separate();
    assert(drum.tick(0,1)==0 && drum.radiation.port==0);
}
void sound() {
    Score score={hit(317,36),hit(755,44),hit(2501,40),hit(2523,47),hit(8000,36),cc(11397,1),cc(12176,1,0)};
    for (unsigned rate:{44100,48000,96000}) {
        auto ref=bounce(score,defaults,rate);
        assert(!power(ref,0,317) && !power(ref,rate/2,rate/2+317) && ref[317]);
        for (unsigned block:{1,64,113,256,1024}) assert(ref==bounce(score,defaults,rate,block));
    }
    auto dry=defaults;
    dry[Room]=dry[Scatter]=0;
    auto a=bounce({hit(0,36)},dry);
    assert(power(a,100,3000)>power(bounce({hit(0,36,33)},dry),100,3000)*8);
    assert(a==bounce({hit(0,66),hit(100,36,0),{200,3,{0x83,36,78}}},dry));
    assert(a==bounce({hit(0,60)},dry));
    for (auto event:{cc(2400,1),hit(2400,43)}) {
        auto damp=bounce({hit(0,36),event},dry);
        assert(std::equal(a.begin(),a.begin()+2400,damp.begin()));
        assert(power(damp,7500,12000)<.001*power(a,7500,12000));
    }
    for (auto event:{cc(2400,120),cc(2400,123),hit(2400,stop)}) {
        auto mute=bounce({hit(0,36),event});
        assert(!power(mute,2400,24000) && !power(mute,26400,48000));
    }
    auto aim=bounce({hit(0,36),cc(0,20)},dry);
    assert(aim==a&&aim==bounce({cc(0,20),hit(0,36)},dry));
    // Positions belong to the playing channel and are sampled at impact.
    auto positioned=[&](uint8_t area,uint8_t x,uint8_t y){
        return bounce({cc(0,104,area),cc(0,102,x),cc(0,103,y),hit(0,36)},dry);
    };
    for(uint8_t area:{0,64,127}){
        auto ref=positioned(area,37,53);
        assert(difference(ref,positioned(area,72,53))>.01);
        assert(difference(ref,positioned(area,37,104))>.01);
        assert(ref==bounce({hit(0,36),cc(0,104,area),cc(0,102,37),cc(0,103,53),
                            cc(111,102,100)},dry,48000,32));
    }
    assert(a==bounce({{0,3,{0xb0,104,127}},hit(0,36)},dry));
    assert(a==bounce({cc(0,104,127),cc(0,121),hit(0,36)},dry));
    assert(aim==bounce({cc(0,104,127),cc(0,20),hit(0,36)},dry));
    auto damped=[&](uint8_t x){
        return bounce({hit(0,36),{950,3,{0xb0,106,x}},cc(950,1,73)},dry);
    };
    assert(difference(damped(64),damped(120))>.01);
    Score dense(513,hit(80,36,127));
    dense.push_back(hit(911,stop));
    auto stress=bounce(dense);
    assert(power(stress,80,911)>0 && !power(stress,911,24000));
    auto base=bounce(score);
    for (int i=0; i<count; ++i) {
        auto patch=defaults;
        patch[i]=specs[i].hi;
        auto delta=difference(base,bounce(score,patch));
        printf("%s %.4f\n",specs[i].symbol,delta);
        assert((retired(i)||delta>.01) && clean(i,NAN)==defaults[i]);
    }
    for (auto patch:presets) {
        auto ref=bounce(score,patch);
        assert(ref==bounce(score,patch));
    }
    Engine e;
    float left[64],right[64],*out[]={left,right};
    auto n=hit(0,36);
    e.render(out,64,&n,1,44100);
    e.render(out,64,&n,0,96000);
    for (float x:left) assert(!x);
    e.render(out,64,&n,1,96000);
    e.activate(); e.render(out,64,&n,0,96000);
    for (float x:right) assert(!x);
}
void editor() {
    Engine engine;
    engine.set(mapStart+Hardness,44);
    auto controllerEvent=cc(0,43,127);
    float l[16],r[16],*out[]={l,r};
    engine.render(out,16,&controllerEvent,1,48000);
    assert(engine.get(Hardness)==100 && engine.changed[Hardness]);
    engine.set(mapStart+Hardness,0);
    controllerEvent=cc(0,43,0);
    engine.render(out,16,&controllerEvent,1,48000);
    assert(engine.get(Hardness)==100 && !engine.changed[Hardness]);
    for (Canvas view: {Canvas{840,600},Canvas{1120,800},Canvas{2240,1600},Canvas{1301,949}}) {
        Panel p;
        p.pose.resetView();p.cameraChanged(); // Existing camera pose and fixed hit coordinates.
        auto write=[&](int i,float v){p.feedback(i,v);};
        auto x=[&](int u){return view.localX(view.x()+std::round((u+.5)*view.scale()));};
        auto y=[&](int v){return view.localY(view.y()+std::round((v+.5)*view.scale()));};
        for (int n=0; n<16; ++n) {
            auto r=pad(n);
            assert(p.down(x(r.cx()),y(r.cy()),false,write)==36+n);
            assert(p.letter(keys[n],true)==36+n);
            assert(p.letter(keys[n],true)<0);
            p.letter(keys[n],false);
            auto k=p.keyboard().keys[36+n].rect;
            assert(p.noteAt(x(k.cx()),y(k.y+k.h-8))==36+n);
        }
        auto next=pm::ui::dockArrow(1),play=pm::ui::dockName;
        assert(p.down(x(next.cx()),y(next.cy()),false,write)<0);
        assert(p.down(x(play.cx()),y(play.cy()),false,write)==first+Center);
        auto thumb=p.keyboard().thumb();
        p.down(x(thumb.cx()),y(thumb.cy()),false,write);
        assert(p.up(x(1090),y(thumb.cy()))<0&&p.shift==p.keyboard().limit);
        p.select(0,first);
        assert(p.keyboard().keys[first].rect.x>=pm::ui::Piano::area.x);
        auto button=[&](int k) {
            auto r=views[k];
            int u=x(r.cx()),v=y(r.cy());
            assert(p.down(u,v,false,write)<0 && p.up(u,v)<0);
        };
        assert(p.pose.threeD);
        for (int d=0;d<2;d++) {
            int u=x(d?446:206),v=y(d?244:230);
            assert(p.surface(u,v)==8*d+Center);
            p.down(u,v,false,write);
            assert(p.up(u,v)==first+8*d+Center);
            p.down(u,v,true,write);
            assert(p.up(u,v)==first+8*d+Muted);
            assert(p.surface(u,y(331))==8*d+Cascara);
        }
        auto original=p.pose;
        p.down(206,230,false,write);
        p.move(300,252,write);
        assert(p.up(300,252)==-1 && p.pose.yaw!=original.yaw && p.pose.pitch!=original.pitch);
        assert(p.wheel(450,211,1) && p.pose.zoom>1);
        button(5);
        Panel fitted;
        assert(p.pose.yaw==original.yaw && p.pose.zoom==fitted.pose.zoom&&p.pose.pan.y==fitted.pose.pan.y);
        button(1); button(2);
        assert(!p.pose.sticks && !p.pose.vibrate);
        button(0);
        assert(!p.pose.threeD);
        for (unsigned k=0;k<std::size(presets);++k) {
            p.down(x(pm::ui::profileName.cx()),y(pm::ui::profileName.cy()),false,write);
            assert(p.picking);
            p.down(x(kit(k).cx()),y(kit(k).cy()),false,write);
            assert(!p.picking);
            for(int i=0;i<count;i++)assert(p.values[i]==(retired(i)?defaults[i]:presets[presetOrder[k]][i]));
            for (int d=0;d<2;++d) {
                auto drum=p.pose.drums[d];
                int u=stageX+int(drum.x),v=stageY-int(drum.y);
                assert(p.surface(x(u),y(v))==8*d+Center);
                assert(p.surface(x(u+int(.48*drum.radius)),y(v))==8*d+Open);
                assert(p.surface(x(u+int(.78*drum.radius)),y(v))==8*d+Edge);
                assert(p.surface(x(u+int(.95*drum.radius)),y(v))==8*d+Rimshot);
                assert(p.surface(x(u),y(v+int(.454*drum.radius)+6))==8*d+Rim);
                assert(p.surface(x(u),y(v+int(.454*drum.radius)+42))==8*d+Cascara);
            }
        }
        for (int i:physicalControls) {
            auto r=control(i).knob;auto spec=displaySpec(i);
            p.down(x(r.cx()),y(r.cy()),false,write);
            p.move(0,r.cy()+200,write);assert(p.get(i)==spec.lo);
            p.move(0,r.cy()-200,write);assert(p.get(i)==spec.hi);
            p.up(0,0);
            p.down(x(r.cx()),y(r.cy()),true,write);assert(p.get(i)==spec.initial);
        }
        auto enter=[&](Rect r,const char* value){
            p.down(x(r.cx()),y(r.cy()),false,write);
            assert(p.input.active());
            while(*value)p.type(*value++,write);
            p.type(13,write);assert(!p.input.active());
        };
        enter(control(Master).value,"-6.5");assert(p.values[Master]==-6.5f);
        enter(control(execution::materialStart+execution::Mass).value,"61");assert(p.get(execution::materialStart+execution::Mass)==61);
        enter(control(Hardness).cc,"20");
        assert(controller(p.routes,Hardness)==20 && controller(p.routes,Position)==-1);
        auto badge=control(Hardness).cc;
        p.down(x(badge.cx()),y(badge.cy()),false,write);p.type(127,write);
        assert(controller(p.routes,Position)==20 && controller(p.routes,Hardness)==-1);
        p.down(420,672,false,write);
        p.move(550,672,write);
        assert(p.up(550,672)<0 && !p.scrolling);
    }
}
void performance() {
    auto engines=std::make_unique<Engine[]>(4);
    float l[256],r[256],*out[]={l,r};
    auto notes=std::array{hit(0,39),hit(0,47)};
    for (int busy:{0,1}) {
        auto start=Clock::now();
        double sum=0;
        for (int b=0; b<750; ++b) for (int k=0; k<4; ++k) {
            engines[k].render(out,256,notes.data(),busy && b%4==0 ? 2:0,48000);
            sum+=l[b%256];
        }
        double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
        printf("4 engines, %s: %.2f%% core, %zu bytes/engine, checksum %g\n",
               busy?"dense":"idle",elapsed*25,sizeof(Engine),sum);
    }
}
static void executionKeys(){
    Engine e;
    pm::play::Route destination{1,0};
    int mapped=Executions::first+pm::play::Book::keys+126;
    e.set(mapped,destination.code());
    assert(e.get(mapped)==destination.code());
    std::vector<float> l(16000),r(16000);float* pair[]={l.data(),r.data()};
    auto event=hit(0,126);e.render(pair,16000,&event,1,48000);
    double energy=0;
    for(int i=0;i<16000;i++)energy+=l[i]*l[i]+r[i]*r[i];
    assert(std::isfinite(energy)&&energy>0);
    e.set(Executions::first+pm::play::Book::keys+stop,destination.code());
    e.uiCommand.store(uiStop);
    e.render(pair,16000,&event,0,48000);
    for(int i=0;i<16000;i++)assert(!l[i]&&!r[i]);
    e.set(mapped,1);e.activate();
    e.render(pair,16000,&event,1,48000);
    for(int i=0;i<16000;i++)assert(!l[i]&&!r[i]);
}
int main() {
    executionKeys();
    sound(); openStrokes(); switchHeads(); editor(); performance();
}

