// SPDX-License-Identifier: MIT
#define CHISPA_PORTABLE_UI
#include "Draw.hpp"
#include <cassert>
#include <fstream>

using namespace chispa;

// Run the SDL and portable VST3 painter without a GPU, display or audio device.
int main(int argc,char** argv) {
    for(unsigned background:{0u,0xffffffu,0x152329u,0x2a786fu}){
        assert(pm::ui::compositeRGB(0,background)==background);
        assert(pm::ui::compositeRGB(0xff123456,background)==0x123456);
        const auto layer=pm::ui::blendPattern(0,0xffff0000),overlap=pm::ui::blendPattern(layer,0xff00ff00);
        assert((layer>>24)==48&&(overlap>>24)>48&&(overlap>>24)<255);
        for(auto pixel:{layer,overlap})for(unsigned k=0;k<24;k+=8){
            unsigned expected=((pixel>>k)&255)+(((background>>k)&255)*(255-(pixel>>24))+127)/255;
            assert(((pm::ui::compositeRGB(pixel,background)>>k)&255)==expected);
        }
    }
    Portable output;
    {
        Panel editor;
        auto write=[&](int i,float v){editor.feedback(i,v);};
        auto keyboard=editor.keyboard();auto oldEdit=keyboard.configure(36),key=keyboard.keys[36].rect;
        editor.down(oldEdit.cx(),oldEdit.cy(),false,write);editor.up(oldEdit.cx(),oldEdit.cy());
        assert(!editor.keyEditor.open());
        int writes=0;auto oldQuick=pm::ui::dockDial(1).knob;
        editor.down(oldQuick.cx(),oldQuick.cy(),false,[&](int,float){writes++;});editor.up(oldQuick.cx(),oldQuick.cy());
        assert(writes==0&&editor.drag<0&&!editor.input.active());
        assert(!editor.editKey(key.cx(),key.y+key.h-4,false));
        assert(editor.editKey(key.cx(),key.y+key.h-4,true)&&editor.keyEditor.note==36);
        auto book=editor.book();
        editor.keyEditor.ensure(book);editor.keyEditor.sceneEdit=true;
        Draw(output,editor,{1120,800});
        auto& guide=editor.keyEditor.guide;
        assert(guide.visible&&guide.part==0);
        int x=guide.anchorX,y=guide.anchorY;
        assert(editor.down(x,y,false,write)<0);
        assert(editor.keyEditor.audition&&!editor.sendTouch);
        editor.keyEditor.audition=false; // The native host consumes one audition on mouse-down.
        editor.move(x+16,y,write);
        assert(editor.up(x+16,y)<0&&editor.keyEditor.open());
        assert(!editor.keyEditor.audition&&!editor.sendTouch); // Dragging does not repeat a strike.
        assert(editor.keyEditor.draft.recipe[execution::X]>64);
        assert(book.recipe(0)[execution::X]==64);
        Draw(output,editor,{1344,960});
        assert(guide.visible&&std::abs(guide.anchorX-x-16)<3);
        assert(editor.down(guide.anchorX,guide.anchorY,true,write)<0&&editor.keyEditor.audition);
        assert(editor.up(guide.anchorX,guide.anchorY)<0&&!editor.sendTouch);
        editor.keyEditor.audition=false;
        assert(editor.down(viewport.x+2,viewport.y+2,false,write)<0);
        assert(editor.up(viewport.x+2,viewport.y+2)<0&&!editor.keyEditor.audition);
        auto draft=editor.keyEditor.draft.recipe;
        auto zoom=editor.pose.zoom;
        assert(editor.scroll(x,y,1)&&editor.pose.zoom>zoom);
        auto yaw=editor.pose.yaw;
        assert(editor.studioPanel.mouse(editor.micStrip(),editor.stripVisible(),true,x,y,true,true,false,false,write));
        assert(editor.studioPanel.move(editor.pose,x+30,y+10,write));
        assert(editor.pose.yaw!=yaw);
        assert(editor.studioPanel.mouse(editor.micStrip(),editor.stripVisible(),true,x+30,y+10,false,true,false,false,write));
        assert(!editor.keyEditor.audition&&!editor.sendTouch);
        for(int f=0;f<execution::Fields;f++)assert(editor.keyEditor.draft.recipe[f]==draft[f]);
        assert(book.recipe(0)[execution::X]==64);
    }
    Panel panel;
    if(argc==2){
        Draw(output,panel,{1120,800});auto& image=output.screen;
        std::ofstream file(argv[1],std::ios::binary);file<<"P6\n"<<image.w<<" "<<image.h<<"\n255\n";
        for(auto rgb:image.data)for(int shift:{16,8,0})file.put(char(rgb>>shift));
        assert(file.good());
    }
    // Retained camera poses keep the original fixed-coordinate picking fixture.
    panel.pose.resetView();panel.cameraChanged();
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
    assert(!panel.surfaceMode && panel.sendTouch && panel.pending.aim.point.face==xy::head);
    panel.sendTouch=false;
    panel.record();auto& events=panel.take.events;
    for(int i=0;i<3;i++){
        panel.targets[0].aim.point={xy::Area(i+1),64,64};
        panel.strike(0,Open);assert(panel.sendTouch&&panel.pending.aim.point.face==i+1);
        panel.feedback(pointMeter,panel.pending.aim.point.pack());
        assert(panel.targets[0].last==panel.pending.aim.point);
        Draw(output,panel,{1120,800});
    }
    assert(!events.empty()&&!pm::midi::encodeTrack(events,panel.take.bpm).empty());
    panel.down(views[0].cx(),views[0].cy(),false,edit);
    assert(!panel.pose.threeD);
    Draw(output,panel,{1120,800},true);
    assert(panel.surface(206,230)>=0);
    std::puts("Portable editor, glyphs, picking, resize and 2D fallback passed");
}

