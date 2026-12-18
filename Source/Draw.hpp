// SPDX-License-Identifier: MIT
#pragma once
#include "Panel.hpp"
#ifdef CHISPA_PORTABLE_UI
#include "Portable.hpp"
#else
#include <cairo.h>
#endif
#include <cstdio>
#include <numbers>

namespace chispa {
class Draw {
#ifdef CHISPA_PORTABLE_UI
    Portable& c;
#else
    cairo_t* c;
#endif
    Panel& panel;
    Clock::time_point now=Clock::now();
    static constexpr double pi=std::numbers::pi;
    static constexpr unsigned bg=0x101b20, well=0x19282e, edge=0x32444b, ink=0xf6efdf,
        muted=0xa2b7bc, mint=0x68dec4, amber=0xffb46a, accents[]={amber,mint};
#ifdef CHISPA_PORTABLE_UI
    void text(double x,double y,const char* s,int size,unsigned rgb,int align=0,bool bold=false,double alpha=1) {
        c.label(x,y,s,size,rgb,align,bold,alpha);
    }
    void box(Rect r,unsigned rgb,double radius=0) { c.fillRect(r,rgb,int(radius)); }
    void line(double x,double y,double u,double v,unsigned rgb,double w=1,double a=1) {
        c.stroke(x,y,u,v,rgb,w,a);
    }
    void disc(double x,double y,double r,unsigned rgb,double alpha=1) {
        c.stroke(x,y,x,y,rgb,2*r,alpha);
    }
    void drum(int d) {
        const auto& part=panel.pose.drums[d];
        double x=stageX+part.x,y=stageY-part.y;
        double r=part.radius,h=r*part.tilt;
        for (double side:{-.86,-.31,.31,.86}) {
            double u=x+r*side,v=y+h*std::sqrt(1-side*side);
            line(u,v+2,u,v+36,0x34434c,8);
            line(u-1,v+3,u-1,v+35,0xe2e8ec,4);
        }
        box({int(x)-26,int(y+h)+33,52,25},0x1a282b,4);
        text(x,y+h+50,d?"HI":"LO",12,accents[d],1,true);
        auto f=panel.flashes[d];
        double a=f.intensity(now);
        if (a>0 && f.stroke()!=Choke) {
            int s=f.stroke();
            double rad=s==Rim || s==Rimshot || s==Cascara ? .973 : f.radius();
            x+=(d?1:-1)*r*rad*.51; y+=h*rad*.86+(s==Cascara?52:s==Rim?9:0);
            disc(x,y,6+(1-a)*31*f.velocity(),accents[d],.35*a);
            disc(x,y,6,bg,a); disc(x,y,4,accents[d],a);
        }
    }
#else
    void color(unsigned rgb,double a=1) {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);
    }
    void text(double x,double y,const char* s,int size,unsigned rgb,int align=0,bool bold=false,double alpha=1) {
        cairo_select_font_face(c,"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                              bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(c,size);
        cairo_text_extents_t e{};
        cairo_text_extents(c,s,&e);
        color(rgb,alpha);
        cairo_move_to(c,x-e.x_advance*align*.5,y);
        cairo_show_text(c,s);
    }
    void box(Rect r,unsigned rgb,double radius=0,double alpha=1) {
        color(rgb,alpha);
        double x=r.x,y=r.y,b=y+r.h,z=x+r.w,t=radius;
        if (t>0) {
            cairo_new_sub_path(c);
            cairo_arc(c,z-t,y+t,t,-pi/2,0);
            cairo_arc(c,z-t,b-t,t,0,pi/2);
            cairo_arc(c,x+t,b-t,t,pi/2,pi);
            cairo_arc(c,x+t,y+t,t,pi,1.5*pi);
            cairo_close_path(c);
        } else cairo_rectangle(c,x,y,r.w,r.h);
        cairo_fill(c);
    }
    void line(double x,double y,double u,double v,unsigned rgb,double w=1,double a=1) {
        color(rgb,a); cairo_set_line_width(c,w);
        cairo_move_to(c,x,y); cairo_line_to(c,u,v); cairo_stroke(c);
    }
    void ellipse(double x,double y,double rx,double ry) {
        cairo_save(c);
        cairo_translate(c,x,y); cairo_scale(c,rx,ry);
        cairo_arc(c,0,0,1,0,2*pi); cairo_restore(c);
    }
    void disc(double x,double y,double r,unsigned rgb,double alpha=1) {
        color(rgb,alpha); ellipse(x,y,r,r); cairo_fill(c);
    }
    void gradient(double x,double y,double u,double v,std::initializer_list<unsigned> colors) {
        auto g=cairo_pattern_create_linear(x,y,u,v);
        int i=0;
        for (unsigned rgb:colors)
            cairo_pattern_add_color_stop_rgb(g,double(i++)/(colors.size()-1),
                (rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
        cairo_set_source(c,g); cairo_pattern_destroy(g);
    }
    void steel(double r) {
        gradient(-r,0,r,0,{0x36444a,0xd3dae0,0x819397,0x354049,0x6b8087,0xf8ece0,
            0xb0b5af,0x647175,0x495860,0x28363c,0x718489,0xa0bbb9,0x34424d});
    }
    void drum(int d) {
        auto part=panel.pose.drums[d];
        double r=part.radius, h=r*part.tilt;
        auto flash=panel.flashes[d];
        unsigned accent=accents[d];
        double active=flash.intensity(now);
        cairo_save(c);
        cairo_translate(c,stageX+part.x,stageY-part.y);
        color(0x040d10,.62); ellipse(1,part.depth+11,r+3,h*.97); cairo_fill(c);
        auto band=[&](double top,double bottom) {
            cairo_save(c);
            cairo_scale(c,1,part.tilt);
            cairo_arc(c,0,bottom/part.tilt,r,0,pi);
            cairo_arc_negative(c,0,top/part.tilt,r,pi,0);
            cairo_close_path(c);
            cairo_restore(c);
            cairo_fill(c);
        };
        steel(r); band(0,part.depth);
        color(0x09191e,.55); band(9,22);
        color(0x0c1b20,.85); band(part.depth-7,part.depth);
        color(ink,.68); band(part.depth-6,part.depth-4);
        color(0xa6b9ae,.55); band(part.depth-11,part.depth-10);
        for (double t:{.12,.31,.69,.88}) {
            int x=int(std::round(r*std::cos(t*pi))),y=int(std::round(h*std::sin(t*pi)));
            box({x-9,y+28,22,44},0x08171f,6,.52);
            box({x-9,y+28,18,38},0x313e41,5);
            box({x-7,y+30,14,33},0x84989c,4);
            box({x-5,y+31,4,30},0xe2e0d5,2);
            line(x,y+5,x,y+42,0x252f34,9);
            line(x-1,y+5,x-1,y+41,0xd4d4c9,4);
            line(x-2,y+6,x-2,y+40,0xf9f8f3,1);
            box({x-7,y+29,14,7},0x4d5a62,2);
            box({x-6,y+29,12,2},ink);
        }
        color(0x243238); band(0,14);
        steel(r); band(1,11);
        color(ink,.64); band(10,11.5);
        steel(r); ellipse(0,0,r,h); cairo_fill(c);
        color(ink,.76); ellipse(0,0,r-1,h-1); cairo_set_line_width(c,1.6); cairo_stroke(c);
        color(0x31373a); ellipse(0,0,r*.935,h*.935); cairo_fill(c);
        gradient(-r*.45,-h,r*.33,h,{0xb3b0a6,0xe8e0cb,0xfaf5dd,0xd3c9b5});
        ellipse(0,0,r*.909,h*.909); cairo_fill(c);
        for (double a:{.24,.69,.87}) {
            color(0x675637,.28);
            ellipse(0,0,r*a,h*a); cairo_set_line_width(c,1); cairo_stroke(c);
        }
        for (int i=0; i<8; ++i) {
            double a=(i+.5)*pi/4,x=r*.977*std::cos(a),y=h*.977*std::sin(a);
            disc(x,y,4.1,0x313d43); disc(x-1,y-1,3.3,0xf9f3e3);
            line(x-2,y-2,x+1,y,0x4d575d,1.6);
        }
        box({-26,int(h)+33,52,25},0x1a282b,4);
        text(0,h+50,d?"HI":"LO",12,accent,1,true);
        if (active>0 && flash.stroke()!=Choke) {
            int s=flash.stroke();
            double rad=s==Rim || s==Rimshot || s==Cascara ? .973 : flash.radius();
            double x=(d?1:-1)*r*rad*.51, y=h*rad*.86+(s==Cascara?52:s==Rim?9:0);
            double size=6+(1-active)*31*flash.velocity();
            color(accent,active); ellipse(x,y,size,size*(s==Cascara?1:.55));
            cairo_set_line_width(c,3); cairo_stroke(c);
            disc(x,y,6,bg,active); disc(x,y,4,accent,active);
        }
        cairo_restore(c);
    }
#endif
    void stage() {
        for (int i=-13;i<=13;++i) for (int j=-5;j<=5;++j)
            disc(stageX+21*i,stageY+21*j,1,edge,.6);
        const auto& pose=panel.pose;
        const char* names[]={"3D","Sticks","Vibration","−","+","Reset view"};
        for (int i=0;i<int(std::size(views));++i) {
            if (i && !pose.threeD) break;
            auto r=views[i];
            bool on=i==0?pose.threeD:i==1?pose.sticks:i==2 && pose.vibrate;
            box(r,on?0x23413f:well,5);
            text(r.cx(),r.cy()+5,names[i],13,on?mint:muted,1,true);
        }
        if (pose.threeD) {
            panel.animate(now);
#ifdef CHISPA_PORTABLE_UI
            panel.scene.paint(c,true);
#else
            panel.scene.paint(c);
#endif
        } else {
            box({511,181,18,144},0x657278,3);
            box({514,182,4,141},0xc7d1cd,2);
            box({500,210,40,20},0x43555c,3);
            box({506,269,28,13},0x28363d,2);
            line(507,271,533,271,0xadc4c4,2);
#ifdef CHISPA_PORTABLE_UI
            panel.scene.paint(c,false);
#endif
            drum(0); drum(1);
        }
        int d=panel.flashes[1].start>panel.flashes[0].start;
        auto f=panel.flashes[d];
        double a=f.intensity(now,1.1);
        int n=a>0 ? 8*d+f.stroke() : panel.hover;
        if (n>=0) {
            char msg[96];
            snprintf(msg,sizeof msg,"%s    /    %s    ·    MIDI %d",parts[n/8],strokeNames[n%8],first+n);
            text(520,364,msg,15,accents[n/8],1,true,a>0 ? std::min(1.,a*4) : 1.);
        } else text(520,364,"Play the head, hoop or shell",15,ink,1,true);
        text(520,385,pose.threeD ? "Drag to rotate    ·    Wheel to zoom    ·    Right-click to mute"
            : "Right-click a drum to mute    ·    Drag piano to scroll",13,muted,1);
    }
    void controls() {
        constexpr const char* names[]={"Tuning","Decay","Level","Pan","Stick hardness","Open position",
                                       "Scatter","Pressure","Shell pickup","Room send","Output"};
        for (int d=0; d<2; ++d) {
            int x=20+d*814;
            box({x,87,186,307},well,9);
            text(x+16,121,parts[d],20,accents[d],0,true);
            char size[24];
            snprintf(size,sizeof size,"%g″",pairs[int(panel.values[Body])].diameter[d]);
            text(x+170,120,size,15,muted,2);
            line(x+16,134,x+170,134,edge);
        }
        box({20,410,1000,119},well,9);
        for (int i=0; i<Body; ++i) {
            Rect r=control(i);
            auto s=specs[i];
            double v=panel.values[i], u=(v-s.lo)/(s.hi-s.lo);
            char label[40];
            snprintf(label,sizeof label,i==LowDecay || i==HighDecay ? "%.2f %s" :
                i==Master ? "%.1f %s" : "%.0f %s",v,s.unit);
            if (i<8) {
                if (i%4==3) {
                    if (std::abs(v)<.5) snprintf(label,sizeof label,"C");
                    else snprintf(label,sizeof label,"%c %.0f",v<0?'L':'R',std::abs(v));
                }
                text(r.x,r.y+17,names[i%4],14,ink);
                text(r.x+r.w,r.y+17,label,14,accents[i/4],2,true);
                int y=r.y+36,x=Track{r.x,r.x+r.w-1}.pixel(u);
                line(r.x,y,r.x+r.w-1,y,bg,6);
                line(i%4==3?r.cx():r.x,y,x,y,accents[i/4],4);
                disc(x,y,6,ink);
            } else {
                int x=r.cx(), y=469;
                unsigned accent=i<=Scatter?amber:mint;
                if (i==Pressure || i==Master) line(r.x,427,r.x,512,edge);
                text(x,435,names[i-4],14,ink,1,true);
                double start=.76*pi, end=start+1.48*pi*u;
#ifdef CHISPA_PORTABLE_UI
                c.arc(x,y,25,start,2.24*pi,bg,4);
                if (end>start) c.arc(x,y,25,start,end,accent,4);
                disc(x,y+2,20,0x0b1519);
                disc(x,y,19,0x354950);
#else
                color(bg); cairo_new_sub_path(c); cairo_set_line_width(c,4);
                cairo_arc(c,x,y,25,start,2.24*pi); cairo_stroke(c);
                color(accent); cairo_arc(c,x,y,25,start,end); cairo_stroke(c);
                disc(x,y+2,20,0x0b1519);
                gradient(x,y-19,x,y+19,{0x536970,0x26383e});
                ellipse(x,y,19,19); cairo_fill(c);
#endif
                line(x+8*std::cos(end),y+8*std::sin(end),x+17*std::cos(end),y+17*std::sin(end),ink,3);
                text(x,516,label,14,accent,1,true);
            }
        }
    }
    void triggers() {
        for (int n=0; n<16; ++n) {
            Rect r=pad(n);
            auto f=panel.flashes[n/8];
            unsigned accent=accents[n/8];
            if (n%8==0) text(21,r.cy()+5,parts[n/8],15,accent,0,true);
            bool lit=f.intensity(now)>0 && f.stroke()==n%8;
            box(r,lit?accent:panel.hover==n?edge:well,5);
            box({r.x+7,r.y+7,23,24},bg,4);
            char key[2]={char(std::toupper(keys[n])),0};
            text(r.x+18,r.cy()+5,key,13,accent,1,true);
            text(r.x+36,r.cy()+5,strokeNames[n%8],14,lit?bg:ink);
        }
#ifndef CHISPA_PORTABLE_UI
        cairo_save(c);
        cairo_rectangle(c,keyboard.x,keyboard.y,keyboard.w,keyboard.h); cairo_clip(c);
#endif
        for (bool dark:{false,true}) for (int n=0; n<128; ++n) if (black(n)==dark) {
            auto r=pianoKey(n,panel.shift);
            if (r.x+r.w<keyboard.x || r.x>=keyboard.x+keyboard.w) continue;
            int k=action(n);
            bool lit=k>=0 && panel.flashes[k/8].intensity(now)>0 && panel.flashes[k/8].stroke()==k%8;
            unsigned rgb=k>=0 ? accents[k/8] : 0x63757a;
            box(r,dark?0x0c161c:k>=0?ink:0x8e9c9d,3);
            if (k>=0 || n==stop) {
                box({r.x+2,r.y+r.h-6,r.w-4,4},n==stop?0xed826a:rgb,1);
                if (lit) box(r,rgb,3);
                char number[8];
                snprintf(number,sizeof number,"%d",n);
                text(r.cx(),r.y+r.h-10,number,11,dark && !lit?ink:bg,1,true);
            }
        }
#ifdef CHISPA_PORTABLE_UI
        box({0,keyboard.y,keyboard.x,keyboard.h},bg);
        box({keyboard.x+keyboard.w,keyboard.y,Canvas::width-keyboard.x-keyboard.w,keyboard.h},bg);
#else
        cairo_restore(c);
#endif
    }
public:
#ifdef CHISPA_PORTABLE_UI
    Draw(Portable& context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        c.begin(view,bg);
#else
    Draw(cairo_t* context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        cairo_save(c);
        color(bg); cairo_paint(c);
        cairo_translate(c,view.x(),view.y()); cairo_scale(c,view.scale(),view.scale());
        cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
#endif
        box({0,0,1040,72},well);
        for (int i=0; i<5; ++i) {
            double h=7+(i%3)*5;
            line(24+i*7,36+h,29+i*7,36-h,i<3?amber:mint,4);
        }
        text(75,45,"Chispa",29,ink,0,true);
        text(207,44,multi?"MULTI":"P U L S O",13,muted,0,true);
        for (int i=0; i<int(std::size(presets)); ++i) {
            Rect r=kit(i);
            bool chosen=true;
            for (int j=0; j<count; ++j) chosen &= std::abs(presets[i][j]-panel.values[j])<.001;
            box(r,chosen?ink:edge,5);
            text(r.cx(),r.cy()+5,presetNames[i],13,chosen?bg:ink,1,true);
        }
        box(panic,0x493439,5);
        box({890,31,10,10},0xff9b84,1);
        text(911,41,"Stop",14,0xffad95,0,true);
        text(1008,41,"Space",13,ink,2);
        stage(); controls(); triggers();
#ifndef CHISPA_PORTABLE_UI
        cairo_restore(c);
#endif
        panel.dirty=panel.flashes[0].intensity(now,1.15)>0 || panel.flashes[1].intensity(now,1.15)>0 ||
                     (panel.pose.threeD && (panel.pose.hits[0].age<10 || panel.pose.hits[1].age<10));
    }
};
} // namespace chispa
