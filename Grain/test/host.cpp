// Offline integration test for the Windows VST3 bundle. Uses only public SDK interfaces.
#define NOMINMAX
#include <windows.h>
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <cstring>
#include <algorithm>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed: "<<#x<<" at "<<__LINE__<<"\n";return 1;} }while(false)
#define LOCAL_OBJECT \
    tresult PLUGIN_API queryInterface(const TUID,void** out) override { *out=nullptr;return kNoInterface;} \
    uint32 PLUGIN_API addRef() override {return 1;} \
    uint32 PLUGIN_API release() override {return 1;}
struct Value : IParamValueQueue {
    LOCAL_OBJECT
    ParamID id=0;
    ParamValue v=0;
    ParamID PLUGIN_API getParameterId() override{return id;}
    int32 PLUGIN_API getPointCount() override{return 1;}
    tresult PLUGIN_API getPoint(int32 index,int32& offset,ParamValue& value) override{
        offset=0;value=v;return index==0?kResultOk:kResultFalse;
    }
    tresult PLUGIN_API addPoint(int32,ParamValue,int32&) override{return kNotImplemented;}
};
struct Changes : IParameterChanges {
    LOCAL_OBJECT
    Value q[6];
    int32 PLUGIN_API getParameterCount() override{return 6;}
    IParamValueQueue* PLUGIN_API getParameterData(int32 i) override{return i>=0&&i<6?q+i:nullptr;}
    IParamValueQueue* PLUGIN_API addParameterData(const ParamID&,int32&) override{return nullptr;}
};
int wmain(int argc,wchar_t**argv){
    CHECK(argc==4||argc==9||argc==10);
    const int renderRate=argc==10?_wtoi(argv[9]):44100;
    auto dll=LoadLibraryW(argv[1]);CHECK(dll);
    auto init=(bool(PLUGIN_API*)())GetProcAddress(dll,"InitDll");
    auto stop=(bool(PLUGIN_API*)())GetProcAddress(dll,"ExitDll");
    auto get=(IPluginFactory*(PLUGIN_API*)())GetProcAddress(dll,"GetPluginFactory");
    CHECK(init&&stop&&get&&init());
    auto factory=get();CHECK(factory);
    PClassInfo ci{};
    CHECK(factory->getClassInfo(0,&ci)==kResultOk);
    CHECK(std::strcmp(ci.name,"nErosion")==0 || std::strcmp(ci.name,"Grain Erosion")==0);
    IComponent* component=nullptr;
    CHECK(factory->createInstance(ci.cid,IComponent_iid,(void**)&component)==kResultOk);
    CHECK(component->initialize(nullptr)==kResultOk);
    IAudioProcessor* proc=nullptr;
    CHECK(component->queryInterface(IAudioProcessor_iid,(void**)&proc)==kResultOk);
    TUID cid{};
    CHECK(component->getControllerClassId(cid)==kResultOk);
    IEditController* ctrl=nullptr;
    CHECK(factory->createInstance(cid,IEditController_iid,(void**)&ctrl)==kResultOk);
    CHECK(ctrl->initialize(nullptr)==kResultOk);
    IConnectionPoint *a=nullptr,*b=nullptr;
    CHECK(component->queryInterface(IConnectionPoint_iid,(void**)&a)==kResultOk);
    CHECK(ctrl->queryInterface(IConnectionPoint_iid,(void**)&b)==kResultOk);
    a->connect(b);b->connect(a);
    Changes changes;
    ParameterInfo bypass{};
    CHECK(ctrl->getParameterInfo(5,bypass)==kResultOk && (bypass.flags&ParameterInfo::kIsBypass));
    changes.q[5].id=bypass.id;
    for(int i=0;i<5;++i){
        ParameterInfo info{};
        CHECK(ctrl->getParameterInfo(i,info)==kResultOk);
        for(auto c:info.title){if(!c)break; std::cout<<char(c);} std::cout<<" ";
        changes.q[i].id=info.id;
        double v=argc>=9?_wtof(argv[i+4]):info.defaultNormalizedValue;
        if(argc>=9 && i==0)v=std::log(v/20)/std::log(900.);
        if(argc>=9 && i==1)v=(v-.1)/2.4;
        changes.q[i].v=std::clamp(v,0.,1.);
        std::cout<<changes.q[i].v<<"\n";
    }
    std::ifstream in(argv[2],std::ios::binary);
    std::ofstream out(argv[3],std::ios::binary);
    CHECK(in&&out);
    for(int sr:{48000,88200,96000,176400,192000,44100}){
        double saved[5];
        for(int i=0;i<5;++i)saved[i]=changes.q[i].v;
        SpeakerArrangement arr=SpeakerArr::kStereo;
        CHECK(proc->setBusArrangements(&arr,1,&arr,1)==kResultOk);
        ProcessSetup setup{kOffline,kSample32,1024,double(sr)};
        CHECK(proc->setupProcessing(setup)==kResultOk);
        component->activateBus(kAudio,kInput,0,true);component->activateBus(kAudio,kOutput,0,true);
        CHECK(component->setActive(true)==kResultOk);
        CHECK(proc->setProcessing(true)==kResultOk);
        std::cout<<sr<<" Hz latency "<<proc->getLatencySamples()<<std::endl;
        CHECK(proc->getLatencySamples()==int(.002*sr));
        float packet[2048]{},l[1024]{},r[1024]{};
        float* channels[2]={l,r};
        AudioBusBuffers bus;bus.numChannels=2;bus.channelBuffers32=channels;
        ProcessData data;data.numInputs=data.numOutputs=1;data.inputs=data.outputs=&bus;
        data.processMode=kOffline;data.inputParameterChanges=&changes;
        for(int block=0;;block++){
            int n=(block%3==0)?1024:(block%3==1?127:64);
            if(sr==renderRate){
                in.read((char*)packet,8*n);n=int(in.gcount()/8);
                if(!n)break;
            }else {
                if(block==250)break;
                for(int i=0;i<n;++i){
                    packet[2*i]=.25f*std::sin(float(i)*.27f);
                    packet[2*i+1]=.19f*std::cos(float(i)*.133f);
                }
            }
            for(int i=0;i<n;++i){l[i]=packet[i*2];r[i]=packet[i*2+1];}
            bus.silenceFlags=0;data.numSamples=n;
            changes.q[5].v=(sr!=renderRate && block>=75 && block<120)?1.:0.;
            if(sr!=renderRate && block>=150)
                for(int i=0;i<5;++i)changes.q[i].v=((block+i*17)%100)/99.;
            CHECK(proc->process(data)==kResultOk);
            if(sr!=renderRate && block==99){
                for(int i=0;i<n;++i){CHECK(l[i]==packet[2*i] && r[i]==packet[2*i+1]);}
            }
            if(sr!=renderRate && block==144){CHECK(std::abs(l[50]-packet[100])>.00001f);}
            float peak=0;
            for(int i=0;i<n;++i){
                CHECK(std::isfinite(l[i]+r[i]));
                peak=std::max(peak,std::abs(l[i])+std::abs(r[i]));
                packet[2*i]=l[i];packet[2*i+1]=r[i];
            }
            if(sr!=renderRate) CHECK(peak>.01f && peak<1.f);
            if(sr==renderRate)out.write((char*)packet,8*n);
        }
        proc->setProcessing(false);component->setActive(false);
        for(int i=0;i<5;++i)changes.q[i].v=saved[i];
    }
    a->disconnect(b);b->disconnect(a);a->release();b->release();
    ctrl->terminate();ctrl->release();proc->release();component->terminate();component->release();
    factory->release();stop();FreeLibrary(dll);
}


