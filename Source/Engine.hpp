// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <atomic>
#include "Drum.hpp"
#include <pm/audio/outputs.hpp>
#include <pm/dsp/room.hpp>
#include <pm/midi/order.hpp>

namespace chispa {
using Buses = pm::audio::Outputs<maxSlots>;
class Engine {
    int shape=0;
    std::array<float,total> executionData{};
    pm::play::Controls displacement;
    pm::play::Book book()const{return Executions::book(executionData.data(),2);}
    pm::dsp::LiveDepths<Depths> depths;
    pm::dsp::Offsets<Depths,count> offset[2];
    double live(int d,int field)const{return offset[d].read(field,current[field],specs);}

    Drum drums[maxSlots];
    pm::dsp::Room room;
    std::array<double,count> current{};
    Patch target{};
    double rate=0, smoothing=0, wheel=0, aim=-1;
    unsigned clock=0, serial=0;
    float hits[maxSlots]{};

    void resetSound() {
        studio.clear();studio.prepareAll(rate);
        for(int d=0;d<2;++d)offset[d].reset(d);
        for (int d=0; d<maxSlots; ++d) {
            drums[d].prepare(rate,d);
            hits[d]=0;
        }
        room = {};
        room.setup(rate,1);
        clock=0;
    }
    void strike(int d,int stroke,int value,contact::Location point={},const pm::play::Profile* execution=nullptr) {
        auto& offsets=offset[d];
        if(stroke!=Choke){
            offsets.begin(patch,specs,depths.active);
            value=offsets.rng.midi(value,depths.active[depthId(Velocity)],1);
            if(execution)offsets.delta[Pressure]=(*execution)[pm::play::Pressure]-patch[Pressure];
            else if(point.face){
                offsets.rng.point(point.x,point.y,depths.active[depthId(TargetX)],
                                  depths.active[depthId(TargetY)],shape);
            }
        }
        auto& response=drums[d].responseModel;
        if(stroke!=Choke&&studio.options.kind!=pm::model::legacy){
            auto g=studio.perform(d);
            response=studio.emitters[d].response;
            if(response.restart)drums[d].separate();
            g.power*=response.drive;value=g.velocity(value);
            if(point.face){point.x=g.shift(point.x,g.dx);point.y=g.shift(point.y,g.dy);}
            else offsets.delta[Position]+=g.dy;
            offsets.delta[Hardness]-=response.soft*55+g.tilt*15;
            if(studio.options.linked())drums[1-d].sympathize(.009*value/127.);
        }
        const bool mutedContact=stroke==Muted&&point.face;
        if(stroke!=Choke&&point.face){
            if(point.face==contact::shell)stroke=Cascara;
            else if(point.face==contact::rim)stroke=point.y>=102?Rimshot:Rim;
            else if(stroke==Rim||stroke==Cascara)stroke=Open;
        }
        double r=drums[d].strike(stroke,value/127.,offsets.read(Hardness,patch[Hardness],specs)*.01,
            aim<0 ? offsets.read(Position,patch[Position],specs)*.01 : aim,patch[Scatter]*.01,point,mutedContact);
        studio.emit(d,pm::acoustic::drum(d?17.78:16.51,16,point.face,
            point.face?point.x/127.:.5,point.face?point.y/127.:.5-.5*r,d?18:-18));
        hits[d]=float(((++serial&63)<<18)|(unsigned(r*255)<<10)|(value<<3)|stroke);
    }
    void message(const uint8_t* data) {
        int ch=data[0]&15;
        int status=data[0]&240, key=data[1], value=data[2];
        if (key>127 || value>127) return;
        if (status==0xb0) {
            displacement.receive(book().mode(),ch,key,value);
            if(depths.control(key,value))return;
            if(key<120){
                for(int j=0;j<Body;++j)if(routes[j]==key+1){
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
            case 1: if(!routes[Pressure])wheel=value/127.; break;
            case 20: if(!routes[Position])aim=value/127.; break;
            case 121: wheel=0; aim=-1; break;
            case 120: case 123: resetSound(); break;
            }
        }
        if (status!=0x90 || !value) return;
        auto route=book().route(key);
        if(route.silent())return;
        if(route.assigned()){
            auto p=displacement.strike(book(),route,ch,offset[route.part].rng);
            contact::Location location{contact::Area(1+p[pm::play::Face]),(unsigned char)p[pm::play::X],(unsigned char)p[pm::play::Y]};
            strike(route.part,p[pm::play::Gesture],value,location,&p);return;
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
    pm::engines::strike::StickInput input;
    Patch patch=defaults;
    Routes routes{};
    std::array<bool,Body> changed{};
    float get(unsigned i) const {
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
        if(i>=Executions::first){if(i<total)executionData[i]=Executions::clean(i,value);return;}
        if(i==pointShape){shape=int(clean(i,value));return;}
        if(i>=depthStart){depths.set(i,value);return;}
        if(i>=mapStart && i<pointMeter){
            int code=int(clean(i,value));
            if(routes[i-mapStart]!=code){
                routes[i-mapStart]=code;
                if(controller(routes,Pressure)!=1||routes[Pressure])wheel=0;
                if(controller(routes,Position)!=20||routes[Position])aim=-1;
            }
            return;
        }
        if (i>=count) return;
        patch[i]=clean(i,value);
        if (i==Position) aim=-1;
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
            serial=0; wheel=0; aim=-1;input.reset();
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
                double x=drums[d].tick(std::max(wheel,live(d,Pressure)*.01), live(d,Shell)*.01)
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
            double wl,wr;
            room.tick(float(send*current[Room]*.006),wl,wr,rate);
            studio.returns(send,wl,wr);
            studio.monitor((send+.5*(wl+wr))*current[Master]);
            auto pair=multi ? buses.wet() : buses.voice(0);
            l=(l+wl)*current[Master];r=(r+wr)*current[Master];studio.limit(l,r);
            pair.left[i]=limit(l);pair.right[i]=limit(r);
        }
    }
};
} // namespace chispa
