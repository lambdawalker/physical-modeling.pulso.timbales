// SPDX-License-Identifier: MIT
#define CHISPA_PORTABLE_UI
#include "Draw.hpp"
#include <cassert>
#include <fstream>

using namespace chispa;

// Run the SDL and portable VST3 painter without a GPU, display or audio device.
int main(int argc,char** argv) {
    Portable output;
    Panel panel;
    for (Canvas view : {Canvas{780,540}, Canvas{1040,720}, Canvas{1451,861}, Canvas{2080,1440}}) {
        Draw(output,panel,view);
        auto& image=output.screen;
        assert(image.w==output.pixel(Canvas::width) && image.h==output.pixel(Canvas::height));
        assert(image.w<=view.w && image.h<=view.h);
        assert(panel.surface(396,182)==Center && panel.surface(636,196)==8+Center);
        const auto pixel=[&](int x,int y) {return image[output.pixel(y)][output.pixel(x)]&0xffffffu;};
        assert(pixel(396,182)!=pixel(220,182));
        assert(pixel(636,196)!=pixel(220,182));
        auto& label=output.fonts.at({14,false});
        for (unsigned i=0;i<std::size(label.extra);++i) {
            std::string_view text=label.extra[i];
            const auto& glyph=label.next(text);
            assert(text.empty() && glyph.w>0 && glyph.h>0 && glyph.advance>0);
            assert(&glyph==&label.glyphs[95+i]);
            assert(stbtt_FindGlyphIndex(&label.info,label.codes[i])>0);
        }
        if (argc==2 && view.w==1040) {
            std::ofstream file(argv[1],std::ios::binary);
            file<<"P6\n"<<image.w<<" "<<image.h<<"\n255\n";
            for (auto rgb:image.data) for (int shift:{16,8,0}) file.put(char(rgb>>shift));
            assert(file.good());
        }
    }
    auto edit=[](int,float){};
    panel.down(views[0].cx(),views[0].cy(),false,edit);
    assert(!panel.pose.threeD);
    Draw(output,panel,{1040,720},true);
    assert(panel.surface(396,182)>=0);
    std::puts("Portable editor, glyphs, picking, resize and 2D fallback passed");
}
