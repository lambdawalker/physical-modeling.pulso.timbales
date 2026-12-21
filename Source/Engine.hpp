// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <atomic>
#include "Drum.hpp"
#include "Execution.hpp"
#include "MicGeometry.hpp"
#include <pm/audio/event_queue.hpp>
#include <pm/audio/outputs.hpp>
#include <pm/dsp/room.hpp>
#include <pm/midi/order.hpp>

namespace chispa {
using Buses = pm::audio::Outputs<maxSlots>;
class Engine {
    int shape=0;
    std::array<float,total> executionData{};
    pm::play::Controls displacement;
    execution::Book book()const{return execution::book(executionData.data(),canonical.data(),patch.data());}
    std::array<float,execution::size> canonical{};
    execution::Envelope hands[maxSlots];
    float material[execution::Materials]{45,14,20,30,45};
    pm::dsp::LiveDepths<Depths> depths;
    pm::dsp::Offsets<Depths,count> offset[2];
    double live(int d,int field)const{return offset[d].read(field,current[field],specs);}

    Drum drums[maxSlots];

    std::array<double,count> current{};
    Patch target{};
    double rate=0, smoothing=0;
    unsigned clock=0, serial=0;
    float hits[maxSlots]{};

    void resetSound() {
        studio.clear();studio.prepareAll(rate);
        for(int d=0;d<2;++d)offset[d].reset(d);
        for (int d=0; d<maxSlots; ++d) {
            drums[d].prepare(rate,d);
            hits[d]=0;hands[d]={};
        }

        clock=0;
    }
    void execute(int d,execution::Recipe q,int value,int channel=-1,int visual=0) {
        using namespace execution;
        auto& offsets=offset[d];
        for(int field:Depths::fields)if(retainedDepth(field)){
            auto& s=chispa::specs[field];
            offsets.delta[field]=offsets.rng.apply(patch[field],s.lo,s.hi,depths.active[Depths::id(field)])-patch[field];
        }
        if(channel>=0){displacement.select(book().mode());q.set(X,q[X]+displacement.delta(channel,0));q.set(Y,q[Y]+displacement.delta(channel,1));}
        q.project();q.samplePosition(offsets.rng);
        if(q[Fixed])value=int(q[execution::Velocity]);
        value=offsets.rng.midi(value,q[VelocityVar],1);
        q.set(Grip,offsets.rng.apply(q[Grip],0,100,q[GripVar]));
        q.set(Angle,offsets.rng.apply(q[Angle],0,75,q[AngleVar]));
        auto& response=drums[d].responseModel;
        if(!q[Action]&&studio.options.kind!=pm::model::legacy){
            auto g=studio.perform(d,true);response=studio.emitters[d].response;
            if(response.restart)drums[d].separate();
            g.power*=response.drive;value=g.velocity(value);
            q.set(X,g.shift(q[X],g.dx));q.set(Y,g.shift(q[Y],g.dy));q.project();
            offsets.delta[Hardness]-=response.soft*55+g.tilt*15;
            if(studio.options.linked())drums[1-d].sympathize(.009*value/127.);
        }
        hands[d].start(q);
        contact::Location resting{contact::head,static_cast<unsigned char>(q[HandX]),static_cast<unsigned char>(q[HandY])};
        drums[d].place(resting,q[HandArea]*.01);
        Impact hit;
        hit.point={contact::Area(1+int(q[Face])),static_cast<unsigned char>(q[X]),static_cast<unsigned char>(q[Y])};
        hit.velocity=value/127.;hit.hardness=offsets.read(Hardness,patch[Hardness],chispa::specs)*.01;
        hit.mass=material[Mass];hit.diameter=material[Diameter];hit.flex=material[Flex];
        hit.friction=material[Friction]*.01;hit.restitution=material[Restitution]*.01;
        hit.angle=q[Angle];hit.contactPoint=q[ContactPoint];hit.speed=q[Speed];hit.direction=q[Direction];hit.follow=q[Follow];
        hit.withdraw=q[WithdrawOn];hit.withdrawAfter=q[WithdrawAfter];hit.withdrawal=q[Withdraw];
        double r=0;
        if(q[Action]){drums[d].choke();visual=Choke;}else r=drums[d].strike(hit);
        studio.emit(d,microphones::source(int(patch[Body]),d,hit.point.face,hit.point.x/127.,hit.point.y/127.));
        hits[d]=float(((++serial&63)<<18)|(unsigned(r*255)<<10)|(value<<3)|visual);
    }
    void strike(int d,int stroke,int value,contact::Location point={}) {
        auto q=book().recipe(stroke,d);
        if(point.face){q.set(execution::Face,point.face-1);q.set(execution::X,point.x);q.set(execution::Y,point.y);}
        execute(d,q,value,-1,stroke);
    }
    void message(const uint8_t* data) {
        int ch=data[0]&15;
        int status=data[0]&240, key=data[1], value=data[2];
        if (key>127 || value>127) return;
        if (status==0xb0) {
            displacement.receive(book().mode(),ch,key,value);
            if(key==121)depths.reset();
            for(int id=Depths::first;id<Depths::route;id++)if(retainedDepth(Depths::source(id))&&key<120&&depths.active[Depths::map(id)]==key+1){
                depths.active[id]=100.f*value/127;return;
            }
            if(key<120){
                for(int j=0;j<Body;++j)if(!retired(j)&&routes[j]==key+1){
                    auto s=specs[j];
                    set(j,s.lo+(s.hi-s.lo)*value/127.f);
                    target[j]=j==Master?float(std::pow(10.,patch[j]*.05)):patch[j];
                    changed[j]=true;
                    return;
                }
            }
            if(input.control(ch,key,value))return;
            if(ch<maxSlots){
                if(key==121)drums[ch].place({});
                if(key==106||key==107){
                    auto point=drums[ch].rest;
                    point.face=contact::head;
                    if(key==106)point.x=value;else point.y=value;
                    drums[ch].place(point);
                    return;
                }
            }
            switch (key) {
            case 1: for(auto& h:hands)h.takeover(value/127.); break;
            case 121: for(auto& h:hands)h.takeover(0);break;
            case 120: case 123: resetSound(); break;
            }
        }
        if (status!=0x90 || !value) return;
        auto route=book().route(key);
        if(route.silent())return;
        if(route.assigned()){
            execute(route.part,book().recipe(route.index,route.part),value,ch,route.index%8);return;
        }
        if (key==stop) { resetSound(); return; }
        int n=action(key);
        if (n<0) return;
        strike(n/strokes,n%strokes,value,input.channels[ch].point);
    }
    static float limit(double x) {
        double a=std::abs(x);
        return float(a<=.75 ? x : std::copysign(1-.25/(1+4*(a-.75)),x));
    }
public:
    pm::dsp::studio::Rack<2> studio{.91,1.02,.78};
    Engine(){studio.options.instrumentOwned=true;microphones::defaults(studio);}
    pm::engines::strike::StickInput input;
    pm::audio::EventQueue<execution::Audition,16> drafts;
    Patch patch=defaults;
    Routes routes{};
    std::array<bool,Body> changed{};
    float get(unsigned i) const {
        if(i>=execution::materialStart&&i<execution::end)return material[i-execution::materialStart];
        if(i>=execution::first&&i<execution::materialStart)return canonical[i-execution::first];
        if(i>=Executions::first)return i<total?executionData[i]:0;
        if(i==pointShape)return float(shape);
        if(i>=depthStart)return i<Depths::end?depths.patch[i]:0;
        if(i>=total)return 0;
        if(i>=restMeter)return float(drums[i-restMeter].rest.pack());
        if(i>=pointMeter)return float(drums[i-pointMeter].last.pack());
        if(i>=mapStart)return routes[i-mapStart];
        return i<count ? patch[i] : hits[i-count];
    }
    void set(unsigned i, float value) {
        if(i>=execution::materialStart&&i<execution::end){material[i-execution::materialStart]=execution::clean(i,value);return;}
        if(i>=execution::first&&i<execution::materialStart){canonical[i-execution::first]=execution::clean(i,value);return;}
        if(i>=Executions::first){if(i<total)executionData[i]=Executions::clean(i,value);return;}
        if(i==pointShape){shape=int(clean(i,value));return;}
        if(i>=depthStart){depths.set(i,value);return;}
        if(i>=mapStart && i<pointMeter){
            int code=int(clean(i,value));
            if(routes[i-mapStart]!=code){
                routes[i-mapStart]=code;
            }
            return;
        }
        if (i>=count) return;
        patch[i]=clean(i,value);
    }
    std::atomic<unsigned> uiCommand{0};
    void activate() {displacement.reset(); depths.reset();rate=0; }
    template<class Midi>
    void render(float** outputs, unsigned frames, const Midi* events, unsigned size,
                double sr, bool multi=false) {
        changed.fill(false);
        Buses::Block buses{{outputs,multi ? Buses::channels : 2}};
        if (multi && !buses.valid()) return;
        target=patch;
        target[Master]=float(std::pow(10.,patch[Master]*.05));
        if (rate!=sr) {
            rate=sr;
            smoothing=1-std::exp(-200/rate);
            std::copy(target.begin(),target.end(),current.begin());
            serial=0;input.reset();
            resetSound();
        }
        if(uiCommand.exchange(0)==uiStop)resetSound();
        studio.prepareAll(rate);
        for(int d=0;d<2;d++)drums[d].responseModel.update(studio.options,d,rate);
        unsigned e=0;
        for (unsigned i=0; i<frames; ++i) {
            // Tune before excitement, including the first hit of a session.
            auto tune=[&] {
                for (int d=0; d<maxSlots; ++d)
                    drums[d].tune(live(d,4*d),live(d,4*d+1),int(patch[Body]));
            };
            if ((clock++&15)==0) tune();
            if(!i)drafts.drain([&](const execution::Audition& a){if(a.part>=0&&a.part<maxSlots)execute(a.part,a.recipe,a.velocity);});
            if(!i)input.auditions.drain([&](const contact::Touch& tap){
                if(tap.velocity)strike(tap.part,tap.art,tap.velocity,tap.aim.point);
                else drums[tap.part].place(tap.aim.point);
            });
            while (e<size && events[e].frame<=i) {
                const auto& event=events[e++];
                if (event.size==3) message(event.data);
                if (!clock) { tune(); ++clock; }
            }
            for (int j=0; j<Body; ++j) {
                double diff=target[j]-current[j];
                current[j]=std::abs(diff)<.001 ? target[j] : current[j]+smoothing*diff;
            }
            double l=0,r=0,send=0;
            for (int d=0; d<maxSlots; ++d) {
                double x=drums[d].tick(hands[d].tick(rate),live(d,Shell)*.01)
                         *live(d,4*d+2)*.0046;
                double pan=live(d,4*d+3)*.01;
                x=studio.process(d,x,drums[d].radiation.scaled(live(d,4*d+2)*.0046));
                double a=x*std::sqrt(.5-.5*pan), b=x*std::sqrt(.5+.5*pan);
                send+=x;
                if(multi&&studio.options.split()){
                    auto write=[&](int lane,double sample){
                        double u=sample*current[Master]*std::sqrt(.5-.5*pan);
                        double vout=sample*current[Master]*std::sqrt(.5+.5*pan);
                        studio.limit(u,vout,lane);outputs[2*lane][i]=limit(u);outputs[2*lane+1][i]=limit(vout);
                    };
                    write(d,studio.capsuleA[d]);write(3+d,studio.capsuleB[d]);
                }else if(multi) {
                    auto pair=buses.voice(d);
                    a*=current[Master];b*=current[Master];studio.limit(a,b,d);
                    pair.left[i]=limit(a);
                    pair.right[i]=limit(b);
                } else { l+=a; r+=b; }
            }
            double wl=0,wr=0;
            studio.returns(send,wl,wr);
            studio.monitor((send+.5*(wl+wr))*current[Master]);
            auto pair=multi ? buses.wet() : buses.voice(0);
            l=(l+wl)*current[Master];r=(r+wr)*current[Master];studio.limit(l,r);
            pair.left[i]=limit(l);pair.right[i]=limit(r);
        }
    }
};
} // namespace chispa

