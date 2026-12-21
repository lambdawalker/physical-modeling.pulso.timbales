// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "vendor/pulso/common/include/pm/vst3/identity.hpp"
#include "Engine.hpp"
#include <cstring>
#include <sstream>

START_NAMESPACE_DISTRHO
using namespace chispa;
class Chispa final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::count;
    static constexpr unsigned fxStart=total;
    static constexpr unsigned modelStart=total+int(pm::dsp::studio::count)+int(pm::dsp::studio::extension(1));
    Engine engine;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    Chispa(): Plugin(execution::end,0,1) {
        engine.studio.options.setup(pm::model::steel,modelStart,DISTRHO_PLUGIN_NUM_OUTPUTS>2);
    }
    void initState(uint32_t,State& state) override{
        state.key="pulsoIR";state.label="Room impulse WAV";state.hints=kStateIsFilenamePath;
    }
    void setState(const char* key,const char* value) override {
        if(!std::strcmp(key,"pulsoIR")){engine.studio.measured.load(value,getSampleRate());return;}
        if(std::strcmp(key,"stopPlayback")==0){engine.uiCommand.store(uiStop);return;}
        if(!std::strcmp(key,"executionPreview")){
            execution::Audition d;std::istringstream in(value);
            if(!(in>>d.part>>d.velocity)||d.part<0||d.part>=maxSlots||d.velocity<1||d.velocity>127)return;
            for(int f=0;f<execution::Fields;f++){double x;if(!(in>>x)||!std::isfinite(x)||x<execution::specs[f].lo||x>execution::specs[f].hi)return;d.recipe.set(f,x);}
            std::string trailing;if(in>>trailing)return;d.recipe.project();engine.drafts.push(d);return;
        }
        engine.input.submit(key,value,maxSlots,strokes);
    }
    const char* getLabel() const override { return DISTRHO_PLUGIN_NAME; }
    const char* getMaker() const override { return "Pulso"; }
    const char* getLicense() const override { return "MIT"; }
#ifdef DISTRHO_PLUGIN_TARGET_VST3
    const char* getName() const override {
        static const auto name = pm::vst3::display(DISTRHO_PLUGIN_NAME, getVersion());
        return name.data();
    }
    int64_t getUniqueId() const override {
        return pm::vst3::id(getVersion(), DISTRHO_PLUGIN_NUM_OUTPUTS > 2);
    }
#endif
    uint32_t getVersion() const override { return d_version(1,3,0); }
#ifdef CHISPA_MULTI
    void initPortGroup(uint32_t i, PortGroup& g) override {
        const char* names[]={"Hembra","Macho","Room","Mic_B_1","Mic_B_2"};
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
        if(i>=execution::first){
            if(i>=execution::materialStart){auto s=execution::materialSpecs[i-execution::materialStart];p.name=s.name;p.symbol=s.symbol;p.unit=s.unit;p.ranges.min=s.lo;p.ranges.max=s.hi;p.ranges.def=s.initial;p.hints=kParameterIsAutomatable;}
            else{char name[48];std::snprintf(name,sizeof name,"Physical execution %u",unsigned(i-execution::first));p.name=name;std::snprintf(name,sizeof name,"physical_execution_%u",unsigned(i-execution::first));p.symbol=name;p.hints=kParameterIsHidden|kParameterIsInteger;p.ranges.min=p.ranges.def=0;p.ranges.max=execution::clean(i,16777215);}
            return;
        }
        if(i>=modelStart){
            auto& control=p;
#include "vendor/pulso/common/include/pm/dsp/model_parameter.inc"
        }
        if(i>=fxStart){
            auto& control=p;
            unsigned field=i-fxStart;
            [&]{
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            }();
            if(field==fxCount+pm::dsp::studio::globalCount+pm::dsp::studio::elA)
                control.ranges.def=microphones::defaultElevation;
            return;
            return;
        }
        auto& executionParam=p;
#include <pm/play/parameter.inc>
        if(i==pointShape){
            p.name="Point shape";p.symbol="point_shape";
            p.hints=kParameterIsHidden|kParameterIsInteger;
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
            if(retired(field)||field==TargetX||field==TargetY||field==Velocity)p.hints|=kParameterIsHidden;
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
        if(retired(i))p.hints|=kParameterIsHidden;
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
        if(i>=execution::first)return engine.get(i);
        if(i>=modelStart)return engine.studio.options.v[i-modelStart];
        if(i>=fxStart)return engine.studio.get(i-fxStart,fxCount);
        return engine.get(i); }
    void setParameterValue(uint32_t i, float v) override {
        if(i>=execution::first){engine.set(i,v);return;}
        if(i>=modelStart){if(i<modelStart+pm::model::fields)engine.studio.options.set(i-modelStart,v);return;}
        if(i>=fxStart){engine.studio.set(i-fxStart,v,fxCount);return;}
        engine.set(i,v); }
    void activate() override { engine.activate(); }
    void run(const float**, float** out, uint32_t frames, const MidiEvent* events, uint32_t size) override {
        // Preserve the original A/room pair indices. In one-mix mode all
        // additional buses, including the newly appended B pairs, are silent.
        for(unsigned ch=2;ch<DISTRHO_PLUGIN_NUM_OUTPUTS;++ch)std::fill_n(out[ch],frames,0.f);
        const auto& b=getTimePosition().bbt;
        engine.studio.bpm=b.valid?b.beatsPerMinute:120;
        engine.render(out,frames,midi.prepare(events,size),size,getSampleRate(),engine.studio.options.grouped());
        for(int i=0;i<Body;++i)if(engine.changed[i])requestParameterValueChange(i,engine.get(i));
    }
};
Plugin* createPlugin() { return new Chispa; }
END_NAMESPACE_DISTRHO

