// SPDX-License-Identifier: MIT
#define CHISPA_PORTABLE_UI
#include "Draw.hpp"
#include <cassert>
#include <fstream>

using namespace chispa;

// Run the SDL and portable VST3 painter without a GPU, display or audio device.
int main(int argc,char** argv) {
    Portable output;
    {
        Panel editor;
        auto write=[&](int i,float v){editor.feedback(i,v);};
        editor.keyEditor.choose(36,0);
        auto book=editor.book();
        editor.keyEditor.assign(book,{0,0},write);
        Draw(output,editor,{1120,800});
        auto& guide=editor.keyEditor.guide;
        assert(guide.visible&&guide.part==0);
        int x=guide.anchorX,y=guide.anchorY;
        assert(editor.down(x,y,false,write)<0);
        editor.move(x+16,y,write);
        assert(editor.up(x+16,y)<0&&editor.keyEditor.open());
        assert(book.read(book.route(36))[pm::play::X]>64);
        Draw(output,editor,{1344,960});
        assert(guide.visible&&std::abs(guide.anchorX-x-16)<3);
    }
    Panel panel;
    assert(panel.letter(' ',true)==uiStop);
    panel.letter(' ',false);
    for (Canvas view : {Canvas{840,600}, Canvas{1120,800}, Canvas{1451,861}, Canvas{2240,1600}}) {
        Draw(output,panel,view);
        auto& image=output.screen;
        auto& shortcut=output.font(pm::ui::sizes[pm::ui::mono],pm::ui::mono);
        assert(shortcut.width("I")==shortcut.width("W"));
        assert(image.w==output.pixel(Canvas::width) && image.h==output.pixel(Canvas::height));
        assert(image.w<=view.w && image.h<=view.h);
        assert(panel.surface(206,230)==Center && panel.surface(446,244)==8+Center);
        const auto pixel=[&](int x,int y) {return image[output.pixel(y)][output.pixel(x)]&0xffffffu;};
        assert(pixel(206,230)!=pixel(30,230));
        assert(pixel(446,244)!=pixel(30,230));
        auto& label=output.font(14,pm::ui::regular);
        for (unsigned i=0;i<std::size(label.extra);++i) {
            std::string_view text=label.extra[i];
            const auto& glyph=label.next(text);
            assert(text.empty() && glyph.w>0 && glyph.h>0 && glyph.advance>0);
            assert(&glyph==&label.glyphs[95+i]);
            assert(stbtt_FindGlyphIndex(&label.info,label.codes[i])>0);
        }
        if (argc==2 && view.w==1120) {
            std::ofstream file(argv[1],std::ios::binary);
            file<<"P6\n"<<image.w<<" "<<image.h<<"\n255\n";
            for (auto rgb:image.data) for (int shift:{16,8,0}) file.put(char(rgb>>shift));
            assert(file.good());
        }
    }
    // The negative octave has the longest note labels. Require visible
    // ink for both the pitch and the octave on all five black keys.
    panel.shift=0;
    for (Canvas view : {Canvas{840,600},Canvas{1120,800},Canvas{2240,1600}}) {
        Draw(output,panel,view);
        for (int note : {1,3,6,8,10}) {
            auto r=panel.keyboard().keys[note].rect;
            for (int y : {r.y+3,r.y+15}) {
                bool ink=false;
                for(int v=output.pixel(y);v<output.pixel(y+11);++v)
                    for(int u=output.pixel(r.x+2);u<output.pixel(r.x+r.w-2);++u)
                        ink|=(output.screen[v][u]&255u)>75;
                assert(ink);
            }
        }
    }
    auto edit=[](int,float){};
    panel.down(206,230,false,edit);
    assert(panel.up(206,230)==first+Center);
    assert(panel.surfaceMode && panel.sendTouch && panel.pending.aim.point.face==xy::head);
    panel.sendTouch=false;
    panel.down(placeButton.cx(),placeButton.cy(),false,edit);
    panel.down(206,230,false,edit);
    assert(panel.up(206,230)<0 && panel.sendTouch && !panel.pending.velocity);
    panel.record();
    auto& events=panel.take.events;
    assert(events.size()==3&&events[0].number==1&&events[1].number==106&&events[2].number==107);
    panel.feedback(Pressure,100);
    assert(events.back().number==1&&events.back().value==127);
    for(int i=0;i<3;i++){
        panel.sendTouch=false;
        panel.down(Pad::area(i).cx(),Pad::area(i).cy(),false,edit);
        panel.down(Pad::fire.cx(),Pad::fire.cy(),false,edit);
        assert(panel.sendTouch && panel.pending.aim.point.face==i+1);
        panel.feedback(pointMeter,panel.pending.aim.point.pack());
        assert(panel.targets[0].last==panel.pending.aim.point);
        Draw(output,panel,{1120,800});
    }
    assert(events.size()==19&&events[14].number==104&&events[14].value==127);
    assert(events[15].number==102&&events[16].number==103&&events[17].number==first);
    assert(!pm::midi::encodeTrack(events,panel.take.bpm).empty());
    panel.down(views[0].cx(),views[0].cy(),false,edit);
    assert(!panel.pose.threeD);
    Draw(output,panel,{1120,800},true);
    assert(panel.surface(206,230)>=0);
    std::puts("Portable editor, glyphs, picking, resize and 2D fallback passed");
}
