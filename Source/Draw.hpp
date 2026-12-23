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
namespace theme=pm::ui::theme;
class Draw {
#ifdef CHISPA_PORTABLE_UI
    Portable& c;
#else
    cairo_t* c;
#endif
    Panel& panel;
    Clock::time_point now=Clock::now();
    static constexpr double pi=std::numbers::pi;
    static constexpr unsigned bg=theme::backgroundColor, well=theme::well, edge=theme::edge, ink=theme::paper,
        muted=theme::muted, mint=theme::teal, amber=theme::amber, accents[]={amber,mint};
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
    struct Brush final : theme::Brush {
        Draw& owner;
        explicit Brush(Draw& d):owner(d){}
        void tint(Rect r,unsigned rgb,int opacity)override{
#ifdef CHISPA_PORTABLE_UI
            owner.c.tintRect(r,rgb,opacity);
#else
            owner.box(r,rgb,0,opacity/255.);
#endif
        }
        void fill(Rect r,unsigned rgb,int radius)override{
            if(r.w>0&&r.h>0)owner.box(r,rgb,std::min(radius,std::min(r.w,r.h)/2));
        }
        void line(int x,int y,int u,int v,unsigned color,double w)override{owner.line(x,y,u,v,color,w);}
        void arc(int x,int y,int r,double a,double b,unsigned rgb,double w)override{
#ifdef CHISPA_PORTABLE_UI
            owner.c.arc(x,y,r,a,b,rgb,w);
#else
            auto c=owner.c;
            owner.color(rgb);cairo_set_line_width(c,w);
            cairo_new_sub_path(c);cairo_arc(c,x,y,r,a,b);cairo_stroke(c);
#endif
        }
#ifdef CHISPA_PORTABLE_UI
        int measure(const char* s,pm::ui::Type t)override{
            auto& c=owner.c;
            return int(std::lround(c.font(pm::ui::sizes[t],t).width(s)/c.density));
        }
        void text(int x,int y,const char* s,unsigned color,pm::ui::Type t)override{
            owner.c.drawText(x,y,s,color,owner.c.font(pm::ui::sizes[t],t));
        }
#else
        void font(pm::ui::Type t){
            cairo_select_font_face(owner.c,t==pm::ui::mono?"DejaVu Sans Mono":"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                                   t==pm::ui::regular?CAIRO_FONT_WEIGHT_NORMAL:CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(owner.c,pm::ui::sizes[t]);
        }
        int measure(const char* s,pm::ui::Type t)override{
            font(t);
            cairo_text_extents_t extents{};
            cairo_text_extents(owner.c,s,&extents);
            return int(std::lround(extents.x_advance));
        }
        void text(int x,int y,const char* s,unsigned color,pm::ui::Type t)override{
            font(t);owner.color(color);cairo_move_to(owner.c,x,y);cairo_show_text(owner.c,s);
        }
#endif
    } g{*this};

    void stage() {
        g.fill({16,74,628,436},well,0);
        for(int i=-13;i<=13;++i)for(int j=-5;j<=5;++j)
            disc(stageX+21*i,stageY+21*j,1,edge,.6);
        const auto& pose=panel.pose;
        const char* names[]={"3D","Sticks","Vibration","−","+","Reset view"};
        for (int i=0;i<int(std::size(views));++i) {
            if (i && !pose.threeD) break;
            auto r=views[i];
            bool on=i==0?pose.threeD:i==1?pose.sticks:i==2 && pose.vibrate;
            g.button(r,names[i],on);
        }
        g.button(surfaceButton,"Edit key profile",panel.keyEditor.open());
        if(!panel.keyEditor.open())g.button(recordButton,panel.take.bpm?"Finish MIDI":"Record MIDI",panel.take.bpm!=0);
        if (pose.threeD) {
            panel.animate(now);
#ifdef CHISPA_PORTABLE_UI
            panel.scene.paint(c,true);
#else
            panel.scene.paint(c);
#endif
        } else {
            box({stageX-9,stageY-36,18,144},0x657278,3);
            box({stageX-6,stageY-35,4,141},0xc7d1cd,2);
            box({stageX-20,stageY-7,40,20},0x43555c,3);
            box({stageX-14,stageY+52,28,13},0x28363d,2);
            line(stageX-13,stageY+54,stageX+13,stageY+54,0xadc4c4,2);
#ifdef CHISPA_PORTABLE_UI
            panel.scene.paint(c,false);
#endif
            drum(0); drum(1);
        }
        if(pose.threeD&&panel.keyEditor.open()){
            panel.keyEditor.legend(g,panel.book(),438);
            g.text(32,471,"Drag to position   /   MMB orbit   /   Shift + MMB pan   /   Wheel zoom",muted,pm::ui::regular);
            return;
        }
        if(panel.surfaceMode){
            auto& t=panel.targets[panel.selected];
            g.button(placeButton,t.placing?"Aim strike":"Place damper",t.placing);
            g.button(recordButton,panel.take.status,panel.take.bpm!=0);
            for(int j=0;j<2;j++){
                auto dial=restDial(j);
                g.center({dial.knob.cx()-40,411,80,23},j?"Damp Y":"Damp X",ink,pm::ui::smallBold);
                dial.paint(g,panel.input,Panel::entry+4+j,t.value(4+j),0,127,{},-1,0xb492fa);
            }
            char label[80];
            snprintf(label,sizeof label,"%s    /    %s",parts[panel.selected],t.areaName(t.aim.point.face-1,false));
            g.center({341,415,290,26},label,mint,pm::ui::bold);
            g.center({341,442,290,24},t.placing?"Click the head to place the hand":
                t.aim.point.face==xy::head?"X left to right    /    Y near to far":"X around    /    Y bottom to top",ink);
            g.center({341,468,290,24},"Pressure controls damping",muted);
            return;
        }
        int d=panel.flashes[1].start>panel.flashes[0].start;
        auto f=panel.flashes[d];
        double a=f.intensity(now,1.1);
        int n=a>0 ? 8*d+f.stroke() : panel.hover;
        if (n>=0) {
            char msg[96];
            snprintf(msg,sizeof msg,"%s    /    %s    ·    MIDI %d",parts[n/8],strokeNames[n%8],first+n);
            text(stageX,449,msg,15,accents[n/8],1,true,a>0 ? std::min(1.,a*4) : 1.);
        } else text(stageX,449,"Play the head, hoop or shell",15,ink,1,true);
        text(441,482,pose.threeD ? "MMB orbit  /  Wheel zoom"
            : "Right-click to mute",13,muted,1);
    }
    void controls(){
        g.frame({660,74,444,436},theme::surface,11);
        for(int i:physicalControls){
            int var=i<mapStart?depthId(i):-1;auto dial=control(i);auto s=displaySpec(i);
            g.center({dial.knob.cx()-52,dial.knob.y-36,104,16},s.name,ink,pm::ui::smallBold);
            dial.paint(g,panel.input,i,panel.get(i),s.lo,s.hi,units(i),i<Body?controller(panel.routes,i):-1,amber);
            if(var>=0)control(i,true).paint(g,panel.input,var,panel.get(var),0,100,{"%"},panel.depthCC(var));
        }

    }
    void triggers(){
        if(!panel.nativeWorkspace){
            for(int n=0;n<16;++n){
                auto r=pad(n);
                auto f=panel.flashes[n/8];
                unsigned accent=accents[n/8];
                if(n%8==0)text(24,r.cy()+5,parts[n/8],14,accent,0,true);
                bool lit=f.intensity(now)>0&&f.stroke()==n%8;
                g.frame(r,lit?accent:panel.hover==n?theme::raised:theme::surface,6,panel.hover==n?accent:edge);
                box({r.x+7,r.cy()-12,23,24},well,4);
                char key[2]={char(std::toupper(keys[n])),0};
                text(r.x+18,r.cy()+5,key,13,accent,1,true);
                text(r.x+36,r.cy()+5,strokeNames[n%8],13,lit?bg:ink);
            }
        }
        if(panel.nativeWorkspace){
            g.frame(pm::ui::Piano::articulation,theme::surface,10);
            panel.dockPad.paint(g,panel.dockState());
        }else{
            int current=panel.padIndex();
            auto book=panel.book();auto route=book.route(first+current);
            char profile[25],shortName[15];
            if(route.assigned())book.name(route,profile);
            else std::snprintf(profile,sizeof profile,"%s",route.silent()?"Silent":"Unassigned");
            std::snprintf(shortName,sizeof shortName,"%.14s",profile);
            if(panel.surfaceMode){
                panel.padControl.paint(g,panel.targets[panel.selected]);
                panel.pointPad.paint(g,panel.input,panel.pointData(panel.selected));
                panel.gesture(g,current%8,strokes,shortName,"Key");
            }
            else panel.heading(g,parts[route.assigned()?route.part:panel.selected],shortName,first+current,char(std::toupper(keys[current])),current%8,strokes,"Key");
            if(!panel.surfaceMode){
                if(route.assigned()){
                    auto recipe=book.recipe(route.index,route.part);char summary[40];
                    if(recipe[execution::Action])std::snprintf(summary,sizeof summary,"Choke / press");
                    else std::snprintf(summary,sizeof summary,"%s %.0f / %.0f",execution::surfaces[int(recipe[execution::Face])],recipe[execution::X],recipe[execution::Y]);
                    text(110,706,summary,13,muted);
                    std::snprintf(summary,sizeof summary,"Hand %.0f%%",recipe[execution::Grip]);text(110,732,summary,13,muted);
                    if(recipe[execution::Action])std::snprintf(summary,sizeof summary,"Pressure only");
                    else if(recipe[execution::Fixed])std::snprintf(summary,sizeof summary,"Fixed velocity %.0f",recipe[execution::Velocity]);
                    else std::snprintf(summary,sizeof summary,"From MIDI");
                    text(110,758,summary,13,muted);
                }else text(110,732,profile,13,muted);
            }
        }
        panel.keyboard().paint(g,[&](int n){return panel.pianoLabel(n);},panel.book(),panel.keyEditor.note,panel.selected,false);
    }
    void header(bool multi){
        pm::ui::brand(g,"CHISPA",presetNames[panel.preset]);
        text(391,38,multi?"MULTI":"PAIR",13,theme::sand,1,true);
        for(int d=0;d<2;++d)
            strip.draw(g,d,panel.selected,2,codes[panel.preset],float(panel.flashes[d].intensity(now)),parts[d]);
        g.button(panic,"Stop   /   Space");
        if(!panel.picking)return;
        g.frame({16,74,1088,436},well,12);
        text(36,120,"TIMBALE PAIRS",14,mint,0,true);
        text(1082,120,"Click outside to close",13,theme::sand,2);
        for(int j=0;j<6;++j){
            auto r=kit(j);int i=presetOrder[j];bool selected=panel.preset==i;
            g.frame(r,selected?theme::raised:theme::surface,8,selected?mint:edge);
            text(r.x+18,r.y+31,presetNames[i],16,ink,0,true);
            char summary[64];
            snprintf(summary,sizeof summary,"Hembra %.0f Hz   /   Macho %.0f Hz",presets[i][LowTune],presets[i][HighTune]);
            text(r.x+18,r.y+58,summary,13,theme::sand);
            text(r.x+r.w-18,r.y+31,codes[i],12,mint,2,true);
        }
    }
public:
#ifdef CHISPA_PORTABLE_UI
    Draw(Portable& context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        if(pm::ui::browser::sceneOnly){panel.animate(now);panel.scene.paint(c,true);
            if(panel.keyEditor.open()&&panel.keyEditor.sceneEdit)panel.keyEditor.project(g,viewport,panel.book(),[&](auto& guide,pm::play::Kind){art::Mesh mesh;mesh.capture=true;mesh.build(panel.pose);guide.patches(mesh,pm::play::Chispa);});
            panel.dirty=true;return;}
        c.begin(view,bg);
#else
    Draw(cairo_t* context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        cairo_save(c);
        color(bg); cairo_paint(c);
        cairo_translate(c,view.x(),view.y()); cairo_scale(c,view.scale(),view.scale());
        cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
#endif
        if(!panel.picking){
            stage();
            if(panel.keyEditor.open()){
                auto& editor=panel.keyEditor;
                if(panel.pose.threeD){
                    editor.project(g,viewport,panel.book(),[&](auto& guide,pm::play::Kind){
                        art::Mesh mesh;
                        mesh.capture=true;
                        mesh.build(panel.pose);
                        guide.patches(mesh,pm::play::Chispa);
                    });
                }else editor.guide.clear();

            }
            else if(panel.surfaceMode&&panel.pointPad.open)
                panel.pointPad.paint(g,panel.input,panel.pointData(panel.selected),true);
            else controls();
        }
        triggers();header(multi);
        if(panel.keyEditor.open())panel.keyEditor.paint(g,panel.input,panel.book());
        if(panel.stripVisible())panel.studioPanel.paint(g,panel.micStrip());
#ifndef CHISPA_PORTABLE_UI
        cairo_restore(c);
#endif
        panel.dirty=panel.flashes[0].intensity(now,1.15)>0 || panel.flashes[1].intensity(now,1.15)>0 ||
                     (panel.pose.threeD && (panel.pose.hits[0].age<10 || panel.pose.hits[1].age<10));
    }
};
} // namespace chispa
