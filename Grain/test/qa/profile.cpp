// Release-only benchmark using the plug-in shared code. No instrumentation in the shipping DLL.
#define NOMINMAX
#include "Processor.h"
#include <juce_dsp/juce_dsp.h>
#include <windows.h>
#include <psapi.h>
#include <chrono>
#include <cstdio>
using namespace juce;
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start){return std::chrono::duration<double>(Clock::now()-start).count();}
long long kb(){
    PROCESS_MEMORY_COUNTERS_EX m{};GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m);
    return m.PrivateUsage/1024;
}
double cpu(){
    FILETIME a,b,k,u;GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
    auto seconds=[](FILETIME t){return ((uint64_t(t.dwHighDateTime)<<32)+t.dwLowDateTime)*1e-7;};
    return seconds(k)+seconds(u);
}
void pump(){
    MSG message{};
    while(PeekMessage(&message,nullptr,0,0,PM_REMOVE)){ TranslateMessage(&message);DispatchMessage(&message); }
}
using EditorPtr=std::unique_ptr<AudioProcessorEditor>;
double bench(GrainProcessor& p,int sr,int size,int seconds,int mode){
    p.prepareToPlay(sr,size);
    AudioBuffer<float> in(2,size),block(2,size);MidiBuffer midi;
    for(int i=0;i<size;++i){
        in.setSample(0,i,mode==1?0.f:.3f*std::sin(.1f*i));
        in.setSample(1,i,mode==1?0.f:.2f*std::cos(.27f*i));
    }
    auto* freq=p.state.getParameter("frequency");
    auto* width=p.state.getParameter("filterWidth");
    int n=seconds*sr/size;
    double busy=0;
    for(int j=-32;j<n;++j){
        block.makeCopyOf(in,true);
        if(mode==2 || mode==3)freq->setValueNotifyingHost(.5f+.45f*std::sin(.019f*j));
        if(mode==2 || mode==4)width->setValueNotifyingHost(.5f+.45f*std::cos(.019f*j));
        auto t=Clock::now();p.processBlock(block,midi);
        if(j>=0)busy+=elapsed(t);
    }
    return busy*100*sr/(double(size)*n);
}
int main(int argc,char** argv){
    ScopedJuceInitialiser_GUI gui;
    if(argc>1){
        // Independent processes so whichever subsystem runs first pays its own cold-start cost.
        auto stage=[](const char* name,auto fn){
            auto k=kb();auto start=Clock::now();fn();
            printf("%s %.3f ms %+lld KiB\n",name,1000*elapsed(start),kb()-k);
        };
        Font font{FontOptions(18.f)};
        Image img;
        if(String(argv[1])=="font"){
            stage("font",[&]{GlyphArrangement g;g.addLineOfText(font,"by ny1u",0,16);});
            stage("bold",[&]{GlyphArrangement g;g.addLineOfText(Font(FontOptions(22.f).withStyle("Bold")),"nErosion",0,22);});
        }else{
            stage("image",[&]{img=Image(Image::ARGB,305,279,true);Graphics g(img);g.fillAll(Colours::black);});
            stage("text",[&]{Graphics g(img);g.setFont(font);g.drawText("by ny1u",0,0,120,32,Justification::centred);});
        }
        GrainProcessor p;
        EditorPtr ed;
        stage("editor",[&]{ed.reset(p.createEditor());ed->setVisible(true);});
        stage("paint",[&]{img=ed->createComponentSnapshot(ed->getLocalBounds());});
        stage("close",[&]{ed.reset();img={};pump();});
        return 0;
    }
    printf("sizeof engine %zu processor %zu\n",sizeof(grain::Engine),sizeof(GrainProcessor));
    auto mem=kb();auto first=Clock::now();
    auto instance=std::make_unique<GrainProcessor>();auto& p=*instance;
    p.prepareToPlay(48000,256);
    printf("first init %.3f ms private %+lld KiB\n",elapsed(first)*1000,kb()-mem);
    std::vector<std::unique_ptr<GrainProcessor>> bank;
    bank.reserve(32);auto warm=Clock::now();auto base=kb();
    for(int i=0;i<32;i++){
        bank.push_back(std::make_unique<GrainProcessor>());bank.back()->prepareToPlay(48000,256);
    }
    printf("warm init %.3f ms 32 additional %+lld KiB\n",1000*elapsed(warm)/32,kb()-base);
    bank.clear();
    auto idle=[](){
        auto t=Clock::now();auto c=cpu();
        while(elapsed(t)<2){pump();Sleep(4);}
        return (cpu()-c)*100/elapsed(t);
    };
    printf("idle closed %.3f pct\n",idle());
    for(int sr:{44100,48000,88200,96000,192000}){
        printf("sr %d, block 32 to 2048:",sr);
        for(int size:{32,64,128,256,512,1024,2048}){
            double v[3];for(auto& x:v)x=bench(p,sr,size,10,0);
            std::sort(v,v+3);printf(" %.3f",v[1]);
        }
        puts("");
    }
    for(int mode:{0,1,2,3,4})printf("48k/256 mode%d %.3f pct\n",mode,bench(p,48000,256,90,mode));
    p.state.getParameter("frequency")->setValueNotifyingHost(p.state.getParameter("frequency")->getDefaultValue());
    p.state.getParameter("filterWidth")->setValueNotifyingHost(.375f);
    bench(p,48000,256,10,0);
    auto start=kb();double cost=bench(p,48000,256,600,0);
    printf("600s %.3f pct private change %+lld KiB\n",cost,kb()-start);
    auto before=kb();auto t=Clock::now();
    EditorPtr ed(p.createEditor());ed->setVisible(true);
    auto construction=elapsed(t);
    auto img=ed->createComponentSnapshot(ed->getLocalBounds());
    printf("editor init %.3f ms first render %.3f ms private %+lld KiB\n",1000*construction,1000*elapsed(t),kb()-before);
    printf("idle open %.3f pct\n",idle());
    auto open=kb();
    std::vector<EditorPtr> views;
    for(int i=0;i<16;++i)views.emplace_back(bank.emplace_back(std::make_unique<GrainProcessor>())->createEditor());
    printf("16 extra processors + editors %+lld KiB\n",kb()-open);
    views.clear();bank.clear();
    for(int w:{305,624,1040}){
        ed->setSize(w,roundToInt(w*380./416));
        AudioBuffer<float> buf(2,256);MidiBuffer midi;
        double audio=0,display=0,paint=0;
        int frames=0;
        for(int block=0;block<750;++block){
            for(int i=0;i<256;++i)for(int c=0;c<2;++c)buf.setSample(c,i,.25f*std::sin(.15f*(block*256+i)));
            t=Clock::now();p.processBlock(buf,midi);audio+=elapsed(t);
            Sleep(5);
            bool fresh=p.ready.load();
            t=Clock::now();pump();display+=elapsed(t);
            if(fresh && !p.ready.load()){
                ++frames;
                t=Clock::now();img=ed->createComponentSnapshot(ed->getLocalBounds());paint+=elapsed(t);
            }
        }
        printf("width %d audio %.3f pct timer %.3f pct render %.3f ms/frame (%0.3f pct) frames %d\n",w,audio*25,display*25,paint*1000/frames,paint*25,frames);
    }
    ed.reset();pump();
    printf("after close private change %+lld KiB\n",kb()-before);
}

