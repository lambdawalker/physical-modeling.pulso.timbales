// SPDX-License-Identifier: MIT
#pragma once
#include "Drum.hpp"
#include <pm/audio/outputs.hpp>
#include <pm/dsp/room.hpp>
#include <pm/midi/order.hpp>

namespace chispa {
using Buses = pm::audio::Outputs<maxSlots>;
class Engine {
    Drum drums[maxSlots];
    pm::dsp::Room room;
    std::array<double,count> current{};
    Patch target{};
    double rate=0, smoothing=0, wheel=0, aim=-1;
    unsigned clock=0, serial=0;
    float hits[maxSlots]{};

    void resetSound() {
        for (int d=0; d<maxSlots; ++d) {
            drums[d].prepare(rate,d);
            hits[d]=0;
        }
        room = {};
        room.setup(rate,1);
        clock=0;
    }
    void message(const uint8_t* data) {
        int status=data[0]&240, key=data[1], value=data[2];
        if (key>127 || value>127) return;
        if (status==0xb0) {
            switch (key) {
            case 1: wheel=value/127.; break;
            case 20: aim=value/127.; break;
            case 121: wheel=0; aim=-1; break;
            case 120: case 123: resetSound(); break;
            }
        }
        if (status!=0x90 || !value) return;
        if (key==stop) { resetSound(); return; }
        int n=action(key);
        if (n<0) return;
        int d=n/strokes;
        double r=drums[d].strike(n%strokes,value/127.,patch[Hardness]*.01,
            aim<0 ? patch[Position]*.01 : aim,patch[Scatter]*.01);
        // 6-bit sequence, radius, velocity and stroke fit exactly in a float.
        hits[d]=float(((++serial&63)<<18)|(unsigned(r*255)<<10)|(value<<3)|(n%strokes));
    }
    static float limit(double x) {
        double a=std::abs(x);
        return float(a<=.75 ? x : std::copysign(1-.25/(1+4*(a-.75)),x));
    }
public:
    Patch patch=defaults;
    float get(unsigned i) const {
        return i<count ? patch[i] : i<total ? hits[i-count] : 0;
    }
    void set(unsigned i, float value) {
        if (i>=count) return;
        patch[i]=clean(i,value);
        if (i==Position) aim=-1;
    }
    void activate() { rate=0; }
    template<class Midi>
    void render(float** outputs, unsigned frames, const Midi* events, unsigned size,
                double sr, bool multi=false) {
        Buses::Block buses{{outputs,multi ? Buses::channels : 2}};
        if (multi && !buses.valid()) return;
        target=patch;
        target[Master]=float(std::pow(10.,patch[Master]*.05));
        if (rate!=sr) {
            rate=sr;
            smoothing=1-std::exp(-200/rate);
            std::copy(target.begin(),target.end(),current.begin());
            serial=0; wheel=0; aim=-1;
            resetSound();
        }
        unsigned e=0;
        for (unsigned i=0; i<frames; ++i) {
            // Tune before excitement, including the first hit of a session.
            auto tune=[&] {
                for (int d=0; d<maxSlots; ++d)
                    drums[d].tune(current[4*d],current[4*d+1],int(patch[Body]));
            };
            if ((clock++&15)==0) tune();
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
                double x=drums[d].tick(std::max(wheel,current[Pressure]*.01), current[Shell]*.01)
                         *current[4*d+2]*.0046;
                double pan=current[4*d+3]*.01;
                double a=x*std::sqrt(.5-.5*pan), b=x*std::sqrt(.5+.5*pan);
                send+=x;
                if (multi) {
                    auto pair=buses.voice(d);
                    pair.left[i]=limit(a*current[Master]);
                    pair.right[i]=limit(b*current[Master]);
                } else { l+=a; r+=b; }
            }
            double wl,wr;
            room.tick(float(send*current[Room]*.006),wl,wr,rate);
            auto pair=multi ? buses.wet() : buses.voice(0);
            pair.left[i]=limit((l+wl)*current[Master]);
            pair.right[i]=limit((r+wr)*current[Master]);
        }
    }
};
} // namespace chispa
