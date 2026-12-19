// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "Engine.hpp"
#include <cstring>

START_NAMESPACE_DISTRHO
using namespace chispa;
class Chispa final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::count;
    static constexpr unsigned fxStart=total;
    Engine engine;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    Chispa(): Plugin(fxStart+fxCount+pm::dsp::studio::extension(1),0,0) {}
    void setState(const char* key,const char* value) override {
        if(std::strcmp(key,"stopPlayback")==0){engine.uiCommand.store(uiStop);return;}
        engine.input.submit(key,value,maxSlots,strokes);
    }
    const char* getLabel() const override { return DISTRHO_PLUGIN_NAME; }
    const char* getMaker() const override { return "Pulso"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(1,1,0); }
#ifdef CHISPA_MULTI
    void initPortGroup(uint32_t i, PortGroup& g) override {
        const char* names[]={"Hembra","Macho","Room"};
        g.name=g.symbol=names[i];
    }
    void initAudioPort(bool, uint32_t i, AudioPort& p) override {
        char name[32];
        snprintf(name,sizeof name,"Output_%u",i+1);
        p.groupId=i/2;
        p.name=p.symbol=name;
    }
#endif
    void initParameter(uint32_t i, Parameter& p) override {
        if(i>=fxStart){
            auto& control=p;
            unsigned field=i-fxStart;
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            return;
        }
        auto& executionParam=p;
#include <pm/play/parameter.inc>
        if(i==pointShape){
            p.name="Point shape";p.symbol="point_shape";
            p.hints=kParameterIsAutomatable|kParameterIsInteger;
            p.ranges.min=p.ranges.def=0;p.ranges.max=1;
            return;
        }
        if(i>=depthStart){
            int field=Depths::source(i);
            bool map=Depths::mapping(i);
            char name[80],symbol[64];
            const char* label=field==TargetX?"Strike X":field==TargetY?"Strike Y":field==Velocity?"Velocity":specs[field].name;
            snprintf(name,sizeof name,"%s variation%s",label,map?" CC":"");
            snprintf(symbol,sizeof symbol,"depth_%d%s",field,map?"_cc":"");
            p.name=name;p.symbol=symbol;p.unit=map?"":"%";
            p.hints=kParameterIsAutomatable;
            if(map)p.hints|=kParameterIsHidden|kParameterIsInteger;
            p.ranges.min=p.ranges.def=0;p.ranges.max=map?120:100;
            return;
        }
        if(i>=pointMeter){
            char label[48];
            snprintf(label,sizeof label,"%s_%u",i<restMeter?"target":"damper",i);
            p.name=p.symbol=label;
            p.hints=kParameterIsOutput|kParameterIsHidden;
            p.ranges.min=p.ranges.def=0;p.ranges.max=49152;
            return;
        }
        if(i>=mapStart){
            const auto& target=specs[i-mapStart];
            char name[64],symbol[64];
            snprintf(name,sizeof name,"%s CC",target.name);
            snprintf(symbol,sizeof symbol,"%s_cc",target.symbol);
            p.name=name;p.symbol=symbol;
            p.hints=kParameterIsInteger|kParameterIsHidden|kParameterIsAutomatable;
            p.ranges.min=p.ranges.def=0;p.ranges.max=120;
            return;
        }
        const auto& s=specs[i];
        p.name=s.name; p.symbol=s.symbol; p.unit=s.unit;
        p.hints=i>=count ? kParameterIsOutput|kParameterIsHidden : kParameterIsAutomatable;
        if (i==Body) {
            p.hints|=kParameterIsInteger;
            auto* items=new ParameterEnumerationValue[std::size(pairs)];
            p.enumValues.values=items;
            p.enumValues.count=std::size(pairs);
            p.enumValues.restrictedMode=true;
            for (unsigned k=0; k<std::size(pairs); ++k) {
                items[k].value=float(k); items[k].label=pairs[k].name;
            }
        }
        p.ranges.min=s.lo; p.ranges.max=s.hi; p.ranges.def=s.initial;
    }
    float getParameterValue(uint32_t i) const override {
        if(i>=fxStart)return engine.studio.get(i-fxStart,fxCount);
        return engine.get(i); }
    void setParameterValue(uint32_t i, float v) override {
        if(i>=fxStart){engine.studio.set(i-fxStart,v,fxCount);return;}
        engine.set(i,v); }
    void activate() override { engine.activate(); }
    void run(const float**, float** out, uint32_t frames, const MidiEvent* events, uint32_t size) override {
        const auto& b=getTimePosition().bbt;
        engine.studio.bpm=b.valid?b.beatsPerMinute:120;
        engine.render(out,frames,midi.prepare(events,size),size,getSampleRate(),DISTRHO_PLUGIN_NUM_OUTPUTS==6);
        for(int i=0;i<Body;++i)if(engine.changed[i])requestParameterValueChange(i,engine.get(i));
    }
};
Plugin* createPlugin() { return new Chispa; }
END_NAMESPACE_DISTRHO
