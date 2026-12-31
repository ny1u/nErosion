// Measure a Release VST3 in a small standalone Windows test host. No audio device.
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/gui/iplugview.h"
#include <chrono>
#include <thread>
#include <atomic>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
using namespace Steinberg;
using namespace Steinberg::Vst;
using Clock=std::chrono::steady_clock;
#define MUST(test) do{if(!(test)){printf("failed line %d\n",__LINE__);std::exit(1);}}while(false)
struct Frame : IPlugFrame {
    HWND h{};
    tresult PLUGIN_API queryInterface(const TUID id,void** out) override {
        if(!memcmp(id,IPlugFrame_iid,16)||!memcmp(id,FUnknown_iid,16)){*out=this;return kResultOk;}
        *out=nullptr;return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override {return 1;}
    uint32 PLUGIN_API release() override{return 1;}
    tresult PLUGIN_API resizeView(IPlugView* view,ViewRect* r) override {
        SetWindowPos(h,nullptr,0,0,r->getWidth(),r->getHeight(),SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER);
        return view->onSize(r);
    }
};
static double elapsed(Clock::time_point t){return std::chrono::duration<double>(Clock::now()-t).count();}
static double cpu(){
    FILETIME a,b,k,u;GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
    auto seconds=[](FILETIME t){return ((uint64_t(t.dwHighDateTime)<<32)+t.dwLowDateTime)*1e-7;};
    return seconds(k)+seconds(u);
}
static void memory(const char* label){
    PROCESS_MEMORY_COUNTERS_EX m{};GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m);
    printf("%s private %zu KiB working %zu KiB\n",label,m.PrivateUsage/1024,m.WorkingSetSize/1024);
}
void pump(double seconds){
    auto start=Clock::now();
    do{
        MSG msg{};
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);}
        MsgWaitForMultipleObjects(0,nullptr,FALSE,10,QS_ALLINPUT);
    }while(elapsed(start)<seconds);
}
struct Instance {
    IComponent* c{};IAudioProcessor* proc{};IEditController* ctrl{};IConnectionPoint *a{},*b{};
    void init(IPluginFactory* f,PClassInfo& ci){
        MUST(f->createInstance(ci.cid,IComponent_iid,(void**)&c)==kResultOk);
        MUST(c->initialize(nullptr)==kResultOk);
        MUST(c->queryInterface(IAudioProcessor_iid,(void**)&proc)==kResultOk);
        TUID id{};MUST(c->getControllerClassId(id)==kResultOk);
        MUST(f->createInstance(id,IEditController_iid,(void**)&ctrl)==kResultOk);
        MUST(ctrl->initialize(nullptr)==kResultOk);
        MUST(c->queryInterface(IConnectionPoint_iid,(void**)&a)==kResultOk);
        MUST(ctrl->queryInterface(IConnectionPoint_iid,(void**)&b)==kResultOk);
        a->connect(b);b->connect(a);
        SpeakerArrangement arr=SpeakerArr::kStereo;
        ProcessSetup setup{kRealtime,kSample32,256,48000};
        MUST(proc->setBusArrangements(&arr,1,&arr,1)==kResultOk);
        MUST(proc->setupProcessing(setup)==kResultOk);
        c->activateBus(kAudio,kInput,0,true);c->activateBus(kAudio,kOutput,0,true);
        MUST(c->setActive(true)==kResultOk);
    }
    void close(){
        c->setActive(false);a->disconnect(b);b->disconnect(a);a->release();b->release();
        ctrl->terminate();ctrl->release();proc->release();c->terminate();c->release();
    }
};
int wmain(int argc,wchar_t**argv){
    MUST(argc==2);setvbuf(stdout,nullptr,_IONBF,0);
    Frame frame;
    frame.h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"nErosion QA",WS_POPUP|WS_CLIPCHILDREN,20,40,305,279,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
    MUST(frame.h);
    memory("empty");
    auto t=Clock::now();
    auto dll=LoadLibraryW(argv[1]);MUST(dll);
    auto init=(bool(PLUGIN_API*)())GetProcAddress(dll,"InitDll");
    auto stop=(bool(PLUGIN_API*)())GetProcAddress(dll,"ExitDll");
    auto get=(IPluginFactory*(PLUGIN_API*)())GetProcAddress(dll,"GetPluginFactory");
    MUST(init&&stop&&get&&init());auto f=get();PClassInfo ci{};
    MUST(f->getClassInfo(0,&ci)==kResultOk&&!strcmp(ci.name,"nErosion"));
    printf("load %.3f ms\n",1000*elapsed(t));memory("DLL");
    Instance p,others[15];
    t=Clock::now();p.init(f,ci);
    printf("init %.3f ms\n",1000*elapsed(t));memory("1 instance");
    auto run=[&](const char* name,bool audio,double seconds){
        std::atomic<bool> done=false;
        int blocks=0;double callback=0;
        std::thread worker;
        if(audio){
            p.proc->setProcessing(true);
            worker=std::thread([&]{
                float l[256],r[256];float* ptrs[]={l,r};
                AudioBusBuffers bus;bus.numChannels=2;bus.channelBuffers32=ptrs;
                ProcessData data;data.numInputs=data.numOutputs=1;data.inputs=data.outputs=&bus;
                data.numSamples=256;data.processMode=kRealtime;
                auto start=Clock::now();
                while(!done){
                    for(int i=0;i<256;++i)l[i]=r[i]=.4f*std::sin(.1f*(blocks*256+i));
                    auto now=Clock::now();
                    MUST(p.proc->process(data)==kResultOk);
                    callback+=elapsed(now);++blocks;
                    std::this_thread::sleep_until(start+std::chrono::microseconds(1000000LL*blocks*256/48000));
                }
            });
        }
        auto begin=Clock::now();double c=cpu();
        pump(seconds);done=true;
        if(audio){worker.join();p.proc->setProcessing(false);}
        auto dt=elapsed(begin);
        printf("%s process CPU %.3f pct callback wall %.3f pct blocks %d\n",name,(cpu()-c)*100/dt,callback*100/dt,blocks);
        memory(name);
    };
    run("idle",false,3);
    run("audio",true,6);
    t=Clock::now();
    for(auto& inst:others)inst.init(f,ci);
    printf("next avg %.3f ms\n",1000*elapsed(t)/15);memory("16 instances");
    for(auto& inst:others)inst.close();
    pump(.2);memory("back to 1");
    auto show=[&]{
        auto* v=p.ctrl->createView(ViewType::kEditor);MUST(v);
        v->setFrame(&frame);
        ViewRect bounds{};MUST(v->getSize(&bounds)==kResultOk);
        MUST(v->attached(frame.h,kPlatformTypeHWND)==kResultOk);
        ShowWindow(frame.h,SW_SHOWNOACTIVATE);
        frame.resizeView(v,&bounds);
        return v;
    };
    auto hide=[&](IPlugView* v){
        v->removed();v->setFrame(nullptr);v->release();ShowWindow(frame.h,SW_HIDE);
    };
    t=Clock::now();auto* v=show();
    printf("attach %.3f ms\n",1000*elapsed(t));
    pump(1);run("open idle",false,4);run("open audio",true,7);
    hide(v);pump(.4);memory("closed");
    // Include actual paints so the test exercises the embedded font and glyph caches.
    for(int i=1;i<=100;++i){
        auto* next=show();
        pump(.10);
        hide(next);
        pump(.04);
        if(i%20==0){
            printf("%d ",i);
            memory("cycles");
        }
    }
    run("closed audio",true,4);
    p.close();f->release();stop();FreeLibrary(dll);DestroyWindow(frame.h);
}
