// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "Controls.hpp"
#include "Impact.hpp"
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
    {1,7.016,2.81,.51,.53}, {4,7.588,3.04,.48,.58},  {2,8.417,3.38,.44,.50},
    {0,8.654,3.51,.32,.50}, {3,9.761,3.94,.33,.48},  {1,10.17,4.11,.36,.48},
    {2,11.62,4.72,.33,.45}, {0,11.79,4.84,.23,.45},  {4,14.37,5.92,.26,.41},
    {1,16.47,6.89,.24,.38}, {3,19.41,8.22,.22,.33},  {0,21.21,9.19,.16,.30}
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

// The two open heads share nodal positions. The deeper air load changes
// which modes radiate, how long they persist and how far their pitch bends.
// Ratios follow the player's tuning. Lifetimes scale with the decay knob.
// The radial and angular factors still come from the same Bessel modes,
// so moving the strike or the damper across a node changes its contribution.
struct HeadResponse {
    double ratio, lifetime, pickup;
};
struct StickResponse {
    double knock, flex, shoulder, tip, flexSeconds;
};
struct OpenHead {
    // Steel lifetime multipliers. Recovery and air coupling are rates in 1/s.
    double wallLife, trebleLife;
    double stretch, recovery, port, coupling;
    // Excitation shared between the stick, membrane and bearing edge.
    StickResponse stick;
    double texture, hoop, shell, diffuseMid, diffuseHigh;
    double drive, impactLoss, contactLength, secondBend, upperBend;
    double energyLoss, velocityCurve;
    std::array<HeadResponse, heads> response;
};
constexpr OpenHead largeHeads[maxSlots] = {
    {   // Hembra, 15 inches
        1.88, 1.72, 0.076, 22, 0.56, 250,
        {-0.29, 0.29, 0.25, -0.25, 0.0046},
        0.54, 0.35, 0.20, 0.73, 0.58,
        1.88, 0.065, 0.67, 0.45, 0.35, 0.108, 4.5,
        {{
            {1, 1.22, 1}, {1.54, 0.44, 0.176}, {1.57, 0.5, 0.176},
            {1.91, 1.4, 0.155}, {2.2, 0.7, 0.21}, {2.67, 1.06, 0.20},
            {2.8, 0.88, 0.16}, {3.07, 0.9, 0.23}, {3.80, 1.05, 0.14},
            {3.51, 0.76, 0.17}, {3.93, 0.68, 0.19}, {4.14, 1.05, 0.19},
            {4.74, 1.07, 0.26}, {4.87, 1, 0.27}, {5.45, 0.87, 0.315},
            {6.90, 0.91, 0.40}, {8.10, 0.75, 0.38}, {9.19, 0.67, 0.34}
        }}
    },
    {   // Macho, 14 inches
        2.92, 2.67, 0.014, 29, 0.29, 215,
        {-0.63, 0.81, 0.49, -0.34, 0.0037},
        0.56, 0.65, 0.29, 1.10, 0.86,
        1.69, 0.065, 0.63, 0.4, 0.2, 0, 0,
        {{
            {1, 1.20, 1}, {1.54, 0.55, 0.12}, {1.57, 0.5, 0.12},
            {1.97, 1.49, 0.545}, {2.2, 0.7, 0.52}, {2.689, 0.82, 0.30},
            {2.8, 0.8, 0.30}, {3.09, 0.76, 0.275}, {3.16, 0.92, 0.39},
            {3.51, 0.68, 0.255}, {3.94, 0.65, 0.28}, {4.48, 0.89, 0.28},
            {4.72, 0.775, 0.29}, {4.84, 0.73, 0.29}, {5.92, 0.74, 0.29},
            {6.89, 0.64, 0.29}, {8.22, 0.54, 0.29}, {9.19, 0.45, 0.29}
        }}
    },
};

// Fit the soft end of the open-stroke velocity curve while preserving
// zero impulse at rest. Scale rebounds by the same gain as the first hit.
constexpr double headGain(double velocity, const OpenHead* open) {
    const double soft=1-velocity, fourth=soft*soft*soft*soft;
    // Saturate smoothly without making a full-force stroke weaker than an accent.
    const double lift=open ? soft-fourth*(1+open->velocityCurve*velocity) : .8*velocity*soft;
    return 1+lift+.12*fourth*fourth/(.01+velocity);
}

inline pm::dsp::Resonator noiseMode(double rate, double hz, double widthHz) {
    const double loss=std::exp(-2*pi*widthHz/rate);
    const double angle=2*pi*std::min(.35,hz/rate);
    return {0,0,loss*std::cos(angle),loss*std::sin(angle),std::sqrt(6*(1-loss*loss))};
}

// A head strike spreads energy over many weak steel modes at the bearing
// edge. Approximate the unresolved modes with two damped bands. Direct hoop
// and shell strikes still drive the individual metal resonances.
struct BearingEdge {
    pm::dsp::ContactBand mid, high;
    void excite(double rate, const OpenHead& open, double strength, uint32_t seed) {
        auto add=[&](pm::dsp::ContactBand& b,double hz,double width,double seconds,double gain,uint32_t salt) {
            if (!b.remaining) {
                b.mode=noiseMode(rate,hz,width);
                b.seed=seed^salt;
                b.decay=std::exp(-1/(rate*seconds));
                b.level=0;
            }
            // Add uncorrelated energies during a roll without restarting the filters.
            b.level=std::hypot(b.level,strength*gain);
            b.remaining=unsigned(rate*.5);
        };
        add(mid,1480,690,.052,open.diffuseMid,0x7b4a27u);
        add(high,3850,1570,.031,open.diffuseHigh,0x54a397u);
    }
    double tick(double damping,double rate) {
        if (!mid.remaining) return 0;
        mid.level*=std::max(0.,1-80*damping/rate);
        high.level*=std::max(0.,1-48*damping/rate);
        return mid.tick()+high.tick();
    }
};

struct Contact {
    double drive[modes]{};
    double phase=0, step=0, norm=0;
    int left=0;
    pm::dsp::ContactBand noise;
    // Short stick/head resonances share the contact pulse. They
    // decay inside the noise window and restart when this slot is reused.
    pm::dsp::Resonator knock, flex, shoulder, tip;
    void stick(double rate, const Impact& hit, double strength, double hard, double pitch,
               const StickResponse* response) {
        knock={};
        if (!strength) {
            flex=shoulder=tip={};
            return;
        }
        const double hz=620*std::sqrt(45./hit.mass)*(hit.diameter/14.)*1.12/(1+.006*hit.flex);
        auto mode=[&](double frequency,double seconds,double drive) {
            const double loss=std::exp(-1/(rate*seconds));
            const double angle=2*pi*std::min(.48,frequency/rate);
            const double band=std::clamp((.48-frequency/rate)*14,0.,1.);
            return pm::dsp::Resonator{0,0,loss*std::cos(angle),loss*std::sin(angle),strength*drive*band};
        };
        if (response) {
            knock=mode(.73*hz,.0032,response->knock);
            flex=mode(hz,response->flexSeconds,response->flex);
            shoulder=mode(1.72*hz,.0032,response->shoulder*hard);
            tip=mode(4.8*hz,.0021,response->tip*hard);
            return;
        }
        const double load=std::min(1.,pitch/225.);
        flex=mode(hz,.0038,.31+.54*load);
        shoulder=mode(2.05*hz,.0034,-.55*hard*load);
        tip=mode(5.4*hz,.0023,.82*hard);
    }
    double sound(double force) {
        if (!noise.remaining) return 0;
        return noise.tick()+knock.step(force,1)+flex.step(force,1)+shoulder.step(force,1)+tip.step(force,1);
    }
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

} // namespace model

class Drum {
    double loss[model::heads]{}, pitchResponse[model::heads]{};
    static double angular(int i,double phi) {
        int order=model::head[i].order;
        return i==2 ? std::sin(phi) : std::cos(order*phi+.31*(i%4)*order);
    }
    pm::dsp::BoundedMembraneMode modes[model::modes]{};
    pm::dsp::BoundedMembraneMode air;
    model::Contact contacts[4]{};
    model::BearingEdge edge;
    unsigned next=0, remaining=0;
    Impact impact;
    pm::engines::strike::ContactSequence sequence;
    unsigned eventIndex=0,eventAge=0;
    double contactTime=.0003;
    double rate=48000, pitch=0, decay=0, bend=0, relax=0, damping=0, smooth=0;
    int side=0, body=-1;
    double early=0, tensionRelax=0, compliance=0, airCoupling=0, portShare=.4;


public:
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    void sympathize(double energy){

        modes[0].y-=energy;
        modes[model::heads].y-=.34*energy;
        remaining=std::max(remaining,unsigned(rate*.55));
    }
    void separate(){
        for(auto& m:modes)m.x=m.y=0;
        air.x=air.y=0;
        edge={};
        for(auto& c:contacts)c.left=c.noise.remaining=0;
        early=bend=0;sequence={};eventIndex=eventAge=0;
    }
    contact::Location last{},rest{};
    void place(contact::Location point,double area=.5) {
        rest=point;
        if(!rest.face)return;
        contact::Disk disk(rest);
        double x=std::min(63.999,disk.radius()*64);
        int k=int(x);
        for(int i=0;i<model::heads;i++){
            auto& table=model::shapes[i];
            double radial=std::lerp(table[k],table[k+1],x-k)/model::head[i].weight;
            double movement=radial*angular(i,disk.angle());
            // Finite hand area increasingly couples spatially adjacent nodes.
            loss[i]=.08+3.5*((1-area)*movement*movement+area*.35);
        }
    }
    void prepare(double sr, int part) {
        *this = Drum{};
        rate = sr;
        relax = std::exp(-65/rate);
        smooth = 1-std::exp(-820/rate);
        side=part;
    }
    void tune(double hz, double seconds, int pair) {
        if (pitch==hz && decay==seconds && body==pair) return;
        const auto& shell=pairs[pair];
        const auto& open=model::largeHeads[side];
        const bool large=pair==Large;
        if (body!=pair) for (unsigned i=0; i<std::size(model::metal); ++i) {
            auto m = model::metal[i];
            double high=m.hz*14.0/shell.diameter[1];
            if (i==3) high=shell.peaks[0];
            if (i==5) high=shell.peaks[1];
            if (i==7) high=shell.peaks[2];
            if (i==8) high=shell.peaks[2]*1.017;
            if (i==9) high=shell.peaks[3];
            double scale=shell.diameter[1]/shell.diameter[side];
            // Low wall modes transfer more energy to the mount. The
            // shorter-wavelength steel modes can ring past the stick noise.
            double life=m.t60*shell.ring;
            if (large) life*=open.wallLife+open.trebleLife*std::min(1.,m.hz/6000.);
            modes[model::heads+i].tune(high*scale*scale,life,rate,38);
        }
        body=pair;
        pitch=hz; decay=seconds;
        // A slack head stretches further under the same impulse. Estimate
        // relative tension from wave speed (fundamental times diameter).
        const double speed=hz*shell.diameter[side]/(125*15);
        // The wide head stretches further at the same stick speed. The
        // deeper air column follows the membrane with a finite build-up.
        compliance=std::min(large?.26:.16,(large?open.stretch:.12)/(speed*speed));
        tensionRelax=std::exp(-(large?open.recovery:36.)/rate);
        portShare=large?open.port:.40;
        airCoupling=1-std::exp(-(large?open.coupling:60.)/rate);
        air.tune(hz,seconds,rate,72);
        for (int i=0; i<model::heads; ++i) {
            auto m = model::head[i];
            double ratio=m.ratio;
            pitchResponse[i]=1;
            if (large) {
                const auto& response=open.response[i];
                ratio=response.ratio;
                m.lifetime=response.lifetime;
                // Air loading makes the fundamental glide further than
                // the upper modes during the initial tension transient.
                if (i>0) pitchResponse[i]=i==3?open.secondBend:open.upperBend;
            } else if (i==3) {
                constexpr double secondary[][2]={{1.78,2.50},{1.97,1.98},{1.95,1.92},{1.96,2.01}};
                ratio=secondary[body-Mini][side];
            }
            modes[i].tune(hz*ratio,seconds*m.lifetime,rate,65+7*m.ratio);
        }
    }
    void choke() {
        // A press stops future stick contacts. Loss comes from the same hand
        // pressure envelope as any other recipe, never an articulation flag.
        sequence={};eventIndex=0;
        for(auto& c:contacts)c.left=c.noise.remaining=0;
    }
    double deposit(const pm::engines::strike::ContactEvent& event) {
        using namespace model;
        auto point=impact.point;
        const auto& shell=pairs[std::max(0,body)];
        const double width=shell.diameter[side]*.0254;
        const double height=point.face==contact::head?width:shell.depth*.0254;
        const double x=point.x+127*event.x/width,y=point.y+127*event.y/height;
        if(x<0||x>127||y<0||y>127){eventIndex=sequence.count;return 0;}
        point.x=static_cast<unsigned char>(std::lround(x));point.y=static_cast<unsigned char>(std::lround(y));
        if(point.face==contact::head&&contact::Disk(point).radius()>1){eventIndex=sequence.count;return 0;}
        last=point;
        const double angle=impact.angle*pi/180.;
        const double normal=std::cos(angle),tangent=std::sin(angle);
        const double hard=std::clamp(.12+.66*impact.hardness+.22*impact.velocity,0.,1.);
        const double footprint=(impact.diameter*.001/width)*(1+.65*impact.contactPoint)/std::max(.25,normal);
        double r=.97,phi=0,skin=0,wall=0,hoop=0;
        if(point.face==contact::head){
            contact::Disk disk(point);r=.999*disk.radius();phi=disk.angle();
            double overlap=pm::engines::strike::edgeOverlap(1-r,footprint);
            skin=normal*(1-.35*overlap);hoop=normal*overlap;wall=.025*normal;
        }else{
            phi=contact::tau*(point.x/127.-.5);
            const double y=point.y/127.;
            if(point.face==contact::rim){
                // Moving the contact toward the bearing edge continuously
                // brings the membrane into the finite stick footprint.
                double overlap=pm::engines::strike::edgeOverlap(1-y,footprint+.12);
                skin=normal*overlap;hoop=normal;wall=.08*normal;
                r=.99-overlap*.35;
            }else{
                wall=normal;skin=.08*normal*y;hoop=.08*normal*y;
            }
        }
        const double v=std::clamp(event.normalSpeed*.5,0.,1.);
        const bool onHead=point.face==contact::head;
        // Membrane displacement follows stick momentum even on quiet taps.
        // The stiff wall and hoop keep their more accent-sensitive response.
        const auto& open=largeHeads[side];
        const bool large=body==Large;
        double gain=.36+.64*v;
        if(onHead) {
            gain=headGain(impact.velocity,large?&open:nullptr);
            if(large) gain*=open.drive;
        }
        const double impulse=v*gain*std::sqrt(impact.mass/45.);
        const double transfer=onHead ? skin*(.55+.9*r)*hard*(.40+.10*v) : 0;
        const double slide=std::tanh(event.tangentSpeed/(event.normalSpeed+.05));
        auto& c=contacts[next++ % std::size(contacts)];
        c.pulse(rate*contactTime*(large&&onHead?open.contactLength:1.));
        const double transferToStick=large ? .63+.29*v : .54+.42*v;
        c.stick(rate,impact,onHead ? skin*impulse*transferToStick : 0,hard,pitch,large?&open.stick:nullptr);
        const double texture=.035+.12*(wall+hoop)+.12*impact.friction*(slide+tangent)+(large?open.texture:.20)*transfer;
        c.noise.start(rate,impulse*texture,hard,r);
        if (large && onHead) {
            c.noise.mode=noiseMode(rate,4650,2600);
            edge.excite(rate,open,impulse*transfer,c.noise.seed);
        }
        for(int i=0;i<model::modes;++i){
            const double band=std::clamp((.48-modes[i].hz/rate)*14,0.,1.);
            double weight;
            if(i<heads){
                double x=r*64;int k=int(x);auto& shape=shapes[i];
                weight=skin*std::lerp(shape[k],shape[k+1],x-k)*angular(i,phi)*
                    (1-(1-hard)*(large?.06:.083)*(head[i].ratio-1));
                if(i>0){
                    if(large)weight*=open.response[i].pickup;
                    if(body==Compact&&(i==3||i==8))weight*=1.45;
                    if(body==Mini&&side&&i==3)weight*=1.55;
                    if(onHead)weight*=1+std::min(2.6,.48*(head[i].ratio-1));
                }
                // Bearing edge transfer from the struck wall follows its
                // displacement rather than selecting a named shell technique.
                if(i==0)weight+=wall*.05;
            }else{
                auto m=metal[i-heads];
                weight=wall*m.side+hoop*m.hoop;
                if(point.face==contact::rim||point.face==contact::shell)weight*=contact::wallMode(point,i-heads);
                else {
                    // The head also drives the bearing edge. Couple it to
                    // the existing steel modes without a second impact.
                    double coupling=transfer*(m.hoop+.35*m.side)*std::clamp(m.hz/1800.,1.25,2.8);
                    if(large) coupling*=(i-heads<3?open.hoop:open.shell);
                    weight+=coupling;
                    weight*=.84+.16*std::cos((i-heads+2)*phi);
                }
                weight*=1+wall*(std::clamp(modes[i].hz/3700.,.09,1.9)-1);
            }
            // Friction excites the signed local tangential direction.
            weight*=1+impact.friction*(slide+tangent)*.25*std::sin((i+1)*impact.direction*pi/180.);
            c.drive[i]=impulse*weight*band;
        }
        early=std::min(.65,early+(large?open.impactLoss:.13)*impulse*skin);
        bend=std::min(large?.22:.16,bend+compliance*impulse*skin);
        remaining=unsigned(rate*3.5);
        return r;
    }
    double strike(const Impact& value) {
        impact=value;
        impact.velocity=std::clamp(impact.velocity,0.,1.);
        impact.hardness=std::clamp(impact.hardness,0.,1.);
        const double hard=.12+.66*impact.hardness+.22*impact.velocity;
        contactTime=(.00047-.000394*hard)*std::sqrt(impact.mass/45.)*
            std::sqrt(impact.diameter/14.)*(1+.006*impact.flex)*(1+.2*impact.contactPoint);
        pm::engines::strike::ContactMotion motion;
        motion.normalSpeed=2*impact.velocity;motion.tangentialSpeed=impact.speed*.01;
        motion.direction=impact.direction*model::pi/180.;motion.followThrough=impact.follow;
        motion.restitution=impact.restitution;motion.friction=impact.friction;motion.contactTime=contactTime;
        if(impact.withdraw){motion.withdrawAfter=impact.withdrawAfter*.001;motion.withdrawal=impact.withdrawal;}
        sequence=pm::engines::strike::resolveContacts(motion);eventIndex=eventAge=0;
        if(!sequence.count)return 0;
        eventIndex=1;return deposit(sequence.contacts[0]);
    }

    double tick(double pressure, double shell) {
        radiation={};
        if(eventIndex<sequence.count&&eventAge>=sequence.contacts[eventIndex].time*rate)deposit(sequence.contacts[eventIndex++]);
        ++eventAge;
        if (!remaining) return 0;
        --remaining;
        double attack=0;
        for (auto& c : contacts) {
            const double f=c.left ? c.force() : 0;
            attack+=c.sound(f);
            if (f) for (int i=0; i<model::modes; ++i) modes[i].y -= f*c.drive[i];
        }
        damping += smooth*(5*pressure-damping);
        bend *= tensionRelax;
        early *= relax;
        double skin=0, metal=edge.tick(damping,rate);
        for(int j=0;j<model::modes;++j){
            auto& m=modes[j];responseModel.rotate(m.x,m.y,j,-m.s);
        }
        auto headLoss=[&](int i){return (rest.face?damping*loss[i]:damping)+early;};
        // Loud hembra strokes shed energy faster than quiet taps. Use the
        // current vibration, so a new contact need not reset a ringing head.
        const auto& low=modes[0];
        const double extra=body==Large ? model::largeHeads[side].energyLoss*std::min(4.,low.x*low.x+low.y*low.y) : 0;
        const double fundamentalLoss=headLoss(0)+extra;
        skin=modes[0].tick(fundamentalLoss,bend);
        for (int i=1; i<model::heads; ++i) skin+=modes[i].tick(headLoss(i),bend*pitchResponse[i]);
        // Let the air column build over the first few cycles. Track both
        // quadratures so a new stroke never gates a ringing fundamental.
        responseModel.rotate(air.x,air.y,0,-air.s);
        air.tick(fundamentalLoss,bend);
        air.x+=airCoupling*(modes[0].x-air.x);
        air.y+=airCoupling*(modes[0].y-air.y);
        // One-way transfer through the bearing edge, with no feedback loop.
        modes[model::heads].y -= 23/rate*skin;
        for (int i=model::heads; i<model::modes; ++i)
            metal += modes[i].tick(.18*damping,0);
        if ((remaining&255)==0) {
            if (std::abs(air.x)+std::abs(air.y)<1e-14) air.x=air.y=0;
            for (auto& m : modes)
                if (std::abs(m.x)+std::abs(m.y)<1e-14) m.x=m.y=0;
            if (bend<1e-12) bend=0;
            if (early<1e-12) early=0;
        }
        if (!remaining) {
            for (auto& m : modes) m.x=m.y=0;
            air.x=air.y=0;
            early=bend=damping=0;
        }
        radiation={attack,skin-portShare*modes[0].x,shell*metal,portShare*air.x};
        return radiation.sum();
    }
};
} // namespace chispa
