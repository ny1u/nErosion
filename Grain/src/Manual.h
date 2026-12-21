#pragma once
#include <algorithm>
#include <cmath>
#include <juce_core/juce_core.h>

namespace grain::manual {
// Consecutive ticks share a single boundary point, so one wheel step is reversible.
// The host's NormalisableRange stays continuous.
inline int tick(int id, float value) noexcept {
    if(id==0){
        const auto hz=std::clamp(value,20.f,18000.f);
        if(hz<100) return juce::roundToInt(hz*10)-200;
        if(hz<1000) return 800+juce::roundToInt(hz-100);
        return 1700+juce::roundToInt((hz-1000)/10);
    }
    if(id==1) return juce::roundToInt(std::clamp(value,.1f,2.5f)*100)-10;
    const auto fraction=std::clamp(value,0.f,1.f);
    return fraction<.1f ? juce::roundToInt(fraction*1000)
                        : 90+juce::roundToInt(fraction*100);
}
inline float fromTick(int id,int index) noexcept {
    int t=std::clamp(index,0,id==0?3400:id==1?240:190);
    if(id==0){
        if(t<800) return (200+t)/10.f;
        if(t<1700) return float(100+t-800);
        return float(1000+(t-1700)*10);
    }
    if(id==1) return (10+t)/100.f;
    return t<100 ? t/1000.f : (t-90)/100.f;
}
inline juce::String display(int id,float value){
    if(!std::isfinite(value))return {};
    const int t=tick(id,value);
    const auto x=fromTick(id,t);
    using juce::String;
    if(id==0){
        if(t<800) return String(x,1)+" Hz";
        if(t<1700) return String(int(x))+" Hz";
        return String(x/1000.,2)+" kHz";
    }
    if(id==1) return String(x,2);
    return (t<100 ? String(t/10.,1) : String(t-90))+"%";
}
}
