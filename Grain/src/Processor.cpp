#include "Processor.h"
#include "Manual.h"

namespace {
auto makeLayout(){
    using namespace juce;
    using Range=NormalisableRange<float>;
    GrainProcessor::State::ParameterLayout result;
    grain::Params defaults;
    float init[]={defaults.hz,defaults.width,defaults.amount,defaults.blend,defaults.stereo};
    const char* names[]={"Frequency","Filter Width","Amount","Noise Blend","Stereo Width"};
    for(int i=0;i<5;++i){
        Range range(0.f,1.f);
        if(i==0)
            range=Range(20.f,18000.f,
                [](float lo,float hi,float x){return lo*std::pow(hi/lo,x);},
                [](float lo,float hi,float y){return std::log(y/lo)/std::log(hi/lo);});
        if(i==1) range=Range(.1f,2.5f);
        auto attr=AudioParameterFloatAttributes()
            .withStringFromValueFunction([i](float x,int){
                return grain::manual::display(i,x);
            }).withValueFromStringFunction([i](const String& s){
                float x=s.trim().replaceCharacter(',','.').getFloatValue();
                if(i==0 && s.containsIgnoreCase("k")) x*=1000;
                return i>=2 ? x*.01f : x;
            });
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{GrainProcessor::ids[i],1},
                   names[i],range,init[i],attr));
    }
    return result;
}
}
GrainProcessor::GrainProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                  .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   state(*this,nullptr,"GrainState",makeLayout()){
    static std::atomic<uint32_t> next{0x76254f83u};
    seed=next.fetch_add(0x9e3779b9u);
    for(int i=0;i<5;++i) raw[i]=state.getRawParameterValue(ids[i]);
}
void GrainProcessor::prepareToPlay(double sr,int){
    rate.store(float(sr));
    engine.prepare(sr,seed);
    setLatencySamples(engine.latency());
    pos=0;
}
bool GrainProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto c=l.getMainInputChannelSet();
    return c==l.getMainOutputChannelSet() && (c==juce::AudioChannelSet::mono()||c==juce::AudioChannelSet::stereo());
}
grain::Params GrainProcessor::values() const noexcept {
    auto read=[this](int i){return raw[i]->load(std::memory_order_relaxed);};
    return grain::Params{read(0),read(1),read(2),read(3),read(4)}.clean();
}
void GrainProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&){
    juce::ScopedNoDenormals noDenormals;
    int n=buffer.getNumSamples();
    if(n<=0 || !buffer.getNumChannels())return;
    float* l=buffer.getWritePointer(0);
    float* r=buffer.getNumChannels()>1?buffer.getWritePointer(1):nullptr;
    if(visible.load(std::memory_order_relaxed)&&!ready.load(std::memory_order_acquire)){
        auto count=std::min(n,frameSize-pos);
        for(int i=0;i<count;++i){
            float sample=r?.5f*(l[i]+r[i]):l[i];
            frame[pos++]=std::isfinite(sample)?sample:0.f;
        }
        if(pos==frameSize){ pos=0;ready.store(true,std::memory_order_release); }
    }
    engine.process(l,r,n,values());
}
void GrainProcessor::getStateInformation(juce::MemoryBlock& data){
    if(auto xml=state.copyState().createXml()){
        xml->setAttribute("editorWidth",editorWidth.load());
        copyXmlToBinary(*xml,data);
    }
}
void GrainProcessor::setStateInformation(const void* data,int bytes){
    if(!data || bytes<=0 || bytes>1048576)return;
    if(auto xml=getXmlFromBinary(data,bytes);xml && xml->hasTagName(state.state.getType())){
        const int width=xml->getIntAttribute("editorWidth",0);
        xml->removeAttribute("editorWidth");
        auto tree=juce::ValueTree::fromXml(*xml);
        for(auto id:ids){
            auto node=tree.getChildWithProperty("id",id);
            if(!node.hasProperty("value") || !std::isfinite(float(node["value"])))return;
        }
        state.replaceState(tree);
        if(width>=minWidth && width<=maxWidth)editorWidth.store(width);
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new GrainProcessor();}

