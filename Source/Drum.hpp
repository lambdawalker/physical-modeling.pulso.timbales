// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "Controls.hpp"
#include <pm/engines/strike/aim.hpp>
#include <pm/engines/strike/excitation.hpp>
#include <pm/dsp/resonators.hpp>
#include <pm/dsp/variation.hpp>

namespace chispa {
namespace contact=pm::engines::strike::hand;
namespace model {
constexpr double pi = std::numbers::pi;

// Circular membrane. Roots of J_m set the radial nodes. Separate empirical
// pickup weights, losses and frequency ratios allow for air load and lugs.
struct Partial {
    int order;
    double root, ratio, weight, lifetime;
};
constexpr Partial head[] = {
    {0,2.405,1,1.00,1},     {1,3.832,1.546,.29,.57}, {1,3.832,1.561,.13,.48},
    {2,5.136,2.064,.74,.76},{0,5.520,2.216,.49,.58}, {3,6.380,2.56,.51,.65},
    {1,7.016,2.81,.51,.53}, {4,7.588,3.04,.48,.58},  {2,8.417,3.38,.44,.43},
    {0,8.654,3.51,.32,.36}, {3,9.761,3.94,.33,.42},  {1,10.17,4.11,.36,.32},
    {2,11.62,4.72,.33,.28}, {0,11.79,4.84,.23,.25},  {4,14.37,5.92,.26,.23},
    {1,16.47,6.89,.24,.21}, {3,19.41,8.22,.22,.17},  {0,21.21,9.19,.16,.14}
};
constexpr auto shapes = [] {
    std::array<std::array<float,65>, std::size(head)> table{};
    for (unsigned j=0; j<std::size(head); ++j) {
        auto [m,z,ratio,w,t] = head[j];
        for (int i=0; i<=64; ++i) {
            double x = z*i/128., term = 1;
            for (int k=1; k<=m; ++k) term *= x/k;
            double sum = term;
            for (int k=1; k<=44; ++k) {
                term *= -x*x/(k*(k+m));
                sum += term;
            }
            table[j][i] = float(w*sum);
        }
    }
    return table;
}();

// Inharmonic steel wall and hoop families. The smaller shell raises flexural
// frequencies independently of head tuning.
struct Steel { double hz, side, hoop, t60; };
constexpr Steel metal[] = {
    {419,.23,.09,.29}, {718,-.29,.16,.22}, {1034,.43,-.19,.19},
    {1513,.51,.27,.18},{1551,.26,.14,.154},{2079,-.29,.52,.22},
    {2681,.47,.25,.105},{3245,.28,-.45,.151},{3971,-.31,.39,.136},
    {4868,.24,.34,.092},{5937,.18,-.26,.078},{7311,.16,.29,.073},
    {8916,-.11,.17,.06},{10941,.08,.12,.041}
};
constexpr int heads = std::size(head), modes = heads + std::size(metal);

struct Contact {
    double drive[modes]{};
    double phase=0, step=0, norm=0;
    int left=0;
    pm::dsp::ContactBand noise;
    void pulse(double length) {
        left = std::clamp(int(std::round(length)),1,128);
        step = pi/left;
        phase = step*.5;
        norm = std::sin(phase); // reciprocal sum of the half-sine at sample centers
    }
    double force() {
        --left;
        double f = norm*std::sin(phase);
        phase += step;
        return f;
    }
};

struct Technique { double radius, skin, side, hoop, click; };
constexpr Technique strikes[] = {
    {.5, 1, .021,.022,.092}, {.04,.85,.016,.01,.028}, {.83,1.22,.046,.072,.05},
    {.62,1.24,.17,.69,.103}, {.96,.12,.74,.08,.26}, {.97,.16,.11,.62,.08},
    {.46,.88,.026,.015,.046}
};
static_assert(std::size(strikes) == Choke);
} // namespace model

class Drum {
    double loss[model::heads]{};
    static double angular(int i,double phi) {
        int order=model::head[i].order;
        return i==2 ? std::sin(phi) : std::cos(order*phi+.31*(i%4)*order);
    }
    pm::dsp::BoundedMembraneMode modes[model::modes]{};
    model::Contact contacts[4]{};
    unsigned next=0, remaining=0;
    uint32_t seed=1;
    double rate=48000, pitch=0, decay=0, bend=0, relax=0, damping=0, smooth=0;
    int side=0, body=-1;
    double early=0;
    bool muted=false, choked=false;

public:
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    void sympathize(double energy){
        if(choked)return;
        modes[0].y-=energy;
        modes[model::heads].y-=.34*energy;
        remaining=std::max(remaining,unsigned(rate*.55));
    }
    void separate(){
        for(auto& m:modes)m.x=m.y=0;
        for(auto& c:contacts)c.left=c.noise.remaining=0;
        early=bend=0;
    }
    contact::Location last{},rest{};
    void place(contact::Location point) {
        rest=point;
        if(!rest.face)return;
        contact::Disk disk(rest);
        double x=std::min(63.999,disk.radius()*64);
        int k=int(x);
        for(int i=0;i<model::heads;i++){
            auto& table=model::shapes[i];
            double radial=std::lerp(table[k],table[k+1],x-k)/model::head[i].weight;
            double movement=radial*angular(i,disk.angle());
            loss[i]=.15+3.5*movement*movement;
        }
    }
    void prepare(double sr, int part) {
        *this = Drum{};
        rate = sr;
        seed = part ? 0x9ae7cd : 0x538b12;
        relax = std::exp(-65/rate);
        smooth = 1-std::exp(-820/rate);
        side=part;
    }
    void tune(double hz, double seconds, int pair) {
        if (pitch==hz && decay==seconds && body==pair) return;
        const auto& shell=pairs[pair];
        if (body!=pair) for (unsigned i=0; i<std::size(model::metal); ++i) {
            auto m = model::metal[i];
            double high=m.hz*14.0/shell.diameter[1];
            if (i==3) high=shell.peaks[0];
            if (i==5) high=shell.peaks[1];
            if (i==7) high=shell.peaks[2];
            if (i==8) high=shell.peaks[2]*1.017;
            if (i==9) high=shell.peaks[3];
            double scale=shell.diameter[1]/shell.diameter[side];
            modes[model::heads+i].tune(high*scale*scale,m.t60*shell.ring,rate,38);
        }
        body=pair;
        pitch=hz; decay=seconds;
        for (int i=0; i<model::heads; ++i) {
            auto m = model::head[i];
            double ratio=m.ratio;
            if (i==3) {
                constexpr double secondary[][2]={{2.70,2.01},{1.78,2.50},{1.97,1.98},{1.95,1.92},{1.96,2.01}};
                ratio=secondary[body][side];
            }
            modes[i].tune(hz*ratio,seconds*m.lifetime,rate,65+7*m.ratio);
        }
    }
    double strike(int stroke, double v, double hardness, double position, double scatter,
                  contact::Location point={},bool mutedContact=false) {
        last=stroke==Choke?contact::Location{}:point;
        using namespace model;
        if (stroke == Choke) {
            choked=true;
            bend=0;
            for (auto& c: contacts) c.left=c.noise.remaining=0;
            return 0;
        }
        choked=false;
        if(mutedContact)muted=true;
        else if (stroke!=Cascara && stroke!=Rim) muted=stroke==Muted;
        auto s = strikes[stroke];
        seed = seed*1664525u+1013904223u;
        const double draw=seed/2147483648.-1.;
        const double offset=point.face?0:scatter*draw;
        double r=stroke==Open
            ? .04+.84*pm::dsp::varied(position,0,1,scatter*100,draw)
            : pm::dsp::varied(s.radius,0,.99,scatter*100,draw);
        double phi=0,overlap=0;
        if(point.face==contact::head){
            contact::Disk disk(point);
            r=.99*disk.radius();
            phi=disk.angle();
            overlap=pm::engines::strike::edgeOverlap(1-r,.10-.047*hardness);
            s.hoop+=overlap*.38;
            s.click+=overlap*.035;
        }else if(point.face){
            phi=contact::tau*(point.x/127.-.5);
            double y=point.y/127.;
            if(point.face==contact::rim){
                // The last fifth of the hoop rolls onto the membrane.
                overlap=pm::engines::strike::edgeOverlap(1-y,.22);
                s.skin=.16+overlap*1.08;
                s.hoop=.62+.07*overlap;
                r=.97-.35*overlap;
            }else{
                r=.96;
                s.side*=.87+.13*y;
                s.skin*=.55+.65*y;
            }
        }
        const double impulse = v*(.36+.64*v);
        const double hard = .12+.66*hardness+.22*v;
        const double steel = s.side+s.hoop;
        auto& c = contacts[next++ % std::size(contacts)];
        c.pulse(rate*(.00047-.000394*hard)*(1-(stroke==Cascara ? .85 : .57)*steel));
        c.noise.start(rate, impulse*s.click,hard,r);
        for (int i=0; i<model::modes; ++i) {
            const double band = std::clamp((.48-modes[i].hz/rate)*14,0.,1.);
            double weight;
            if (i<heads) {
                double x = r*64;
                int k = int(x);
                auto& shape = shapes[i];
                weight = s.skin*std::lerp(shape[k],shape[k+1],x-k)*
                         (1-(1-hard)*.083*(head[i].ratio-1));
                if(point.face)weight*=angular(i,phi);
            } else {
                auto m = metal[i-heads];
                weight = (s.side*m.side+s.hoop*m.hoop)*(1+.19*offset*(i%2?1:-1));
                if(point.face==contact::rim||point.face==contact::shell)
                    weight*=contact::wallMode(point,i-heads);
                else if(point.face)weight*=.84+.16*std::cos((i-heads+2)*phi);
            }
            if (i>0 && i<heads && stroke!=Edge) {
                // The close pickup on the large pair favors the lowest head mode.
                if (body==Large) weight*=side ? .61 : .42;
                if (body==Compact && (i==3 || i==8)) weight*=1.45;
                if (body==Mini && side && i==3) weight*=1.55;
            }
            if (stroke==Cascara) {
                if (i==0) weight=side ? .063 : .043; // wall motion excites the bearing edge
                if (i>=heads) weight*=std::clamp(modes[i].hz/3700.,.09,1.9);
            }
            c.drive[i] = impulse*weight*band;
        }
        early = std::min(.65,early+.49*impulse*s.skin);
        bend = std::min(.065,bend+.045*impulse*s.skin);
        remaining = unsigned(rate*3.5);
        return r;
    }

    double tick(double pressure, double shell) {
        radiation={};
        if (!remaining) return 0;
        --remaining;
        double noise=0;
        for (auto& c : contacts) {
            noise += c.noise.tick();
            if (!c.left) continue;
            double f = c.force();
            for (int i=0; i<model::modes; ++i) modes[i].y -= f*c.drive[i];
        }
        damping += smooth*((choked ? 5. : muted ? 1.6 : pressure)-damping);
        bend *= relax;
        early *= relax;
        double skin=0, metal=0;
        for(int j=0;j<model::modes;++j){
            auto& m=modes[j];responseModel.rotate(m.x,m.y,j,-m.s);
        }
        for (int i=0; i<model::heads; ++i) skin += modes[i].tick(
            (rest.face&&!choked?damping*loss[i]:damping)+early,bend);
        // One-way transfer through the bearing edge, with no feedback loop.
        modes[model::heads].y -= 23/rate*skin;
        for (int i=model::heads; i<model::modes; ++i)
            metal += modes[i].tick(choked ? 6. : .18*damping,0);
        if ((remaining&255)==0) {
            for (auto& m : modes)
                if (std::abs(m.x)+std::abs(m.y)<1e-14) m.x=m.y=0;
            if (bend<1e-12) bend=0;
            if (early<1e-12) early=0;
        }
        if (!remaining) {
            for (auto& m : modes) m.x=m.y=0;
            early=bend=damping=0;
        }
        radiation={noise,skin-.4*modes[0].x,shell*metal,.4*modes[0].x};
        return skin+shell*metal+noise;
    }
};
} // namespace chispa
