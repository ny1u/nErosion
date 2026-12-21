#include "Processor.h"
#if JUCE_MAC
#include <CoreFoundation/CoreFoundation.h>
#include <mach/mach.h>
#else
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
#include <cstdio>
#include <random>
#include <chrono>
#include <atomic>
#include <cstdlib>
static thread_local bool track=false;
static std::atomic<int> allocations{};
void* operator new(size_t n){if(track)++allocations;if(auto p=std::malloc(n))return p;throw std::bad_alloc();}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,size_t) noexcept {std::free(p);}
size_t mem(){
#if JUCE_MAC
 mach_task_basic_info_data_t info{};
 mach_msg_type_number_t count=MACH_TASK_BASIC_INFO_COUNT;
 if(task_info(mach_task_self(),MACH_TASK_BASIC_INFO,reinterpret_cast<task_info_t>(&info),&count)!=KERN_SUCCESS)
     std::abort();
 return info.resident_size;
#else
 PROCESS_MEMORY_COUNTERS_EX m{};GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m);return m.PrivateUsage;
#endif
}
#define CHECK(x) if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}
int main(){
 using namespace juce;
 ScopedJuceInitialiser_GUI gui;
 {
    GrainProcessor one,two;
    auto open=[](GrainProcessor& instance){
        std::unique_ptr<AudioProcessorEditor> view(instance.createEditor());
        view->setVisible(true);
        return view;
    };
    auto a=open(one),b=open(two);
    CHECK(a->getWidth()==305 && a->getHeight()==279 && b->getWidth()==305);
    CHECK(a->isResizable() && a->getConstrainer()!=nullptr);
    a->setBoundsConstrained({0,0,624,570});
    b->setSize(416,380);
    CHECK(one.editorWidth==624 && two.editorWidth==416);
    for(float dpi:{1.25f,1.5f,2.f,1.f}){
        a->setScaleFactor(dpi);
        CHECK(a->getWidth()==624 && one.editorWidth==624);
    }
    a->setVisible(false);a->setSize(260,238);a->setVisible(true);
    CHECK(a->getWidth()==624);
    MemoryBlock first,second;
    one.getStateInformation(first);two.getStateInformation(second);
    a.reset();b.reset();
    for(int i=0;i<20;++i){
        auto recreated=open(one);
        CHECK(recreated->getWidth()==624 && recreated->getHeight()==570);
    }
    GrainProcessor loaded,other;
    loaded.setStateInformation(first.getData(),int(first.getSize()));
    auto restored=open(loaded),late=open(other);
    CHECK(restored->getWidth()==624 && late->getWidth()==305);
    other.setStateInformation(second.getData(),int(second.getSize()));
    for(int i=0;i<50 && late->getWidth()!=416;++i){
       #if JUCE_MAC
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,.005,false);
       #else
        MSG message{};
        while(PeekMessage(&message,nullptr,0,0,PM_REMOVE)){
            TranslateMessage(&message);DispatchMessage(&message);
        }
        Thread::sleep(5);
       #endif
    }
    printf("state %d late %d restored %d\n",other.editorWidth.load(),late->getWidth(),restored->getWidth());
    CHECK(late->getWidth()==416 && restored->getWidth()==624);
    printf("editor lifecycle, DPI, separate instances, early/late restore OK\n");
 }
 GrainProcessor p;
 MidiBuffer midi;
 std::mt19937 rng(761);
 int cases=0;
 float peak=0;
 auto set=[&](grain::Params v){
    float vals[]={v.hz,v.width,v.amount,v.blend,v.stereo};
    for(int i=0;i<5;i++){auto& param=*p.state.getParameter(p.ids[i]);param.setValueNotifyingHost(param.convertTo0to1(vals[i]));}
 };
 for(int channels:{1,2}){
    auto layout=p.getBusesLayout();
    layout.inputBuses.getReference(0)=layout.outputBuses.getReference(0)=AudioChannelSet::canonicalChannelSet(channels);
    CHECK(p.setBusesLayout(layout));
    for(int sr:{44100,48000,88200,96000,192000}){
     int i=0;
     for(int size:{32,64,128,256,512,1024,2048}){
        p.prepareToPlay(sr,size);
        AudioBuffer<float> buf(channels,size);
        for(int variant=0;variant<6;variant++,i++){
            float freq[]={20,100,500,1000,5000,18000},v[]={0,.25f,.5f,.75f,1},amt[]={0,.2f,.5f,.75f,1},width[]={.1f,1,1.3f,2.5f};
            set({freq[i%6],width[i%4],amt[i%5],v[(i/5)%5],v[(i*3+i/7)%5]});
            p.reset();
            float pink=0,level=variant%2?.6f:.03f;
            int mode=(variant+size/32+i/6)%6;
            for(int j=0;j<8192;j+=size){
                for(int k=0;k<size;k++){
                    double t=double(j+k)/sr;
                    float white=float(rng())/rng.max()*2-1;
                    pink=.96f*pink+.04f*white;
                    float wave[]={0,float(j+k==0),float(sin(6283*t)),float(sin(6.283*t*(20+9000*t*sr/8192))),white,pink};
                    buf.setSample(0,k,wave[mode]*level);
                    if(channels==2)buf.setSample(1,k,-wave[mode]*level*.5f);
                }
                track=true;p.processBlock(buf,midi);track=false;
                for(int k=0;k<size;k++)for(int c=0;c<channels;c++){
                    float y=buf.getSample(c,k);
                    CHECK(std::isfinite(y)&&abs(y)<=level*1.251f);
                    if(mode==0) {CHECK(y==0);}
                    if(channels==2&&p.values().stereo==0&&c==1){CHECK(abs(y+.5f*buf.getSample(0,k))<1e-6f);}
                    peak=std::max(peak,abs(y));
                }
            }
            cases++;
        }
        p.releaseResources();
     }
    }
 }
 printf("matrix %d peak %.6f C++ new %d\n",cases,peak,int(allocations));
 CHECK(!allocations);
 #if JUCE_MAC
 // Render the same automated stream offline and in realtime on one seeded instance.
 for(int channels:{1,2}){
    auto layout=p.getBusesLayout();
    layout.inputBuses.getReference(0)=layout.outputBuses.getReference(0)=AudioChannelSet::canonicalChannelSet(channels);
    CHECK(p.setBusesLayout(layout));
    for(int sr:{44100,48000,96000}){
        std::vector<float> output;
        for(bool offline:{false,true}){
            p.setNonRealtime(offline);
            p.prepareToPlay(sr,512);
            AudioBuffer<float> block(channels,512);
            size_t pos=0;
            for(int j=0;j<96;++j){
                const float f=float(j%13)/12;
                set({20+17980*f,.1f+2.4f*f,f,1-f,f});
                for(int c=0;c<channels;++c)for(int n=0;n<512;++n)
                    block.setSample(c,n,float(.3*std::sin((j*512+n)*.07+c)));
                p.processBlock(block,midi);
                for(int c=0;c<channels;++c)for(int n=0;n<512;++n){
                    const auto y=block.getSample(c,n);
                    if(offline){CHECK(y==output.at(pos++));}
                    else output.push_back(y);
                }
            }
            p.releaseResources();
        }
    }
 }
 p.setNonRealtime(false);
 printf("offline and realtime automated streams identical\n");
 #endif
 set({1234,.87f,.88f,.11f,.99f});auto saved=p.values();MemoryBlock state;p.getStateInformation(state);
 File preset=File::getCurrentWorkingDirectory().getChildFile("test.preset");
 CHECK(preset.replaceWithData(state.getData(),state.getSize()));
 set({});MemoryBlock load;CHECK(preset.loadFileAsData(load));p.setStateInformation(load.getData(),int(load.getSize()));
 auto restored=p.values(); CHECK(abs(restored.hz-saved.hz)<.01&&abs(restored.stereo-saved.stereo)<1e-5&&abs(restored.blend-saved.blend)<1e-5&&abs(restored.amount-saved.amount)<1e-5&&abs(restored.width-saved.width)<1e-5);
 set({});p.prepareToPlay(48000,256);
 for(int width:{260,305,416,624,1040}){
    std::unique_ptr<AudioProcessorEditor> ui(p.createEditor());
    ui->setVisible(true);ui->setSize(width,roundToInt(width*380./416));
    auto pic=ui->createComponentSnapshot(ui->getLocalBounds());
   #if JUCE_MAC
    auto retina=ui->createComponentSnapshot(ui->getLocalBounds(),true,2.f);
    CHECK(retina.getWidth()==2*width && retina.getHeight()==2*ui->getHeight());
    FileOutputStream high(File::getCurrentWorkingDirectory().getChildFile(String(width)+"@2x.png"));
    high.setPosition(0);high.truncate();CHECK(PNGImageFormat().writeImageToStream(retina,high));
   #endif
    CHECK(pic.getPixelAt(1,1)==pic.getPixelAt(1,ui->getHeight()-3));
    auto credit=ui->getComponentAt(roundToInt(width*.92),roundToInt(width*16./416));
    CHECK(credit&&credit->getName()=="by ny1u"&&credit->getMouseCursor()==MouseCursor::PointingHandCursor);
    CHECK(ui->getComponentAt(width/2,10)==ui.get());
    auto* button=dynamic_cast<Button*>(credit);
    CHECK(button && button->onClick);
    auto normal=pic;
    button->setState(Button::buttonOver);
    auto light=ui->createComponentSnapshot(ui->getLocalBounds());
    int changed=0;
    for(int x=0;x<normal.getWidth();++x)for(int y=0;y<normal.getHeight();++y){
        auto before=normal.getPixelAt(x,y),after=light.getPixelAt(x,y);
        if(before!=after){CHECK(credit->getBounds().contains(x,y)); CHECK(after.getBrightness()>=before.getBrightness()-.01f);}
        changed+=before!=after;
    }
    CHECK(changed>0);
    FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile(String(width)+".png"));
    stream.setPosition(0);stream.truncate();CHECK(PNGImageFormat().writeImageToStream(pic,stream));
 }
 for(int i=0;i<55;++i){std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());}
 auto mem0=mem();
 for(int i=0;i<100;++i){std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());}
 printf("100 editor cycles memory delta %lld KiB\n",((long long)mem()-(long long)mem0)/1024);
 printf("preset and 5 GUI sizes OK\n");
 AudioBuffer<float> buf(2,256);
 std::vector<std::unique_ptr<GrainProcessor>> bank;
 auto base=mem();
 for(int i=0;i<16;++i){bank.emplace_back(new GrainProcessor());bank.back()->prepareToPlay(48000,256);}
 auto start=mem();
 auto begin=std::chrono::steady_clock::now();
 for(int j=0;j<4000;++j)for(auto& inst:bank){
    buf.clear();buf.setSample(0,0,.4f);
    track=true;inst->processBlock(buf,midi);track=false;
 }
 auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
 printf("16 instances KiB %lld growth KiB %lld single core realtime pct per instance %.3f new %d\n",((long long)start-base)/1024,((long long)mem()-start)/1024,elapsed*100*48000/(16.*4000*256),int(allocations));
 CHECK(!allocations);
 for(int i=0;i<2000;++i){
    float q=float(i%2);
    set({20+17980*q,.1f+2.4f*q,q,1-q,q});
    for(int c=0;c<2;++c)std::fill_n(buf.getWritePointer(c),256,.25f);
    p.processBlock(buf,midi);
    if(i>0){for(int c=0;c<2;++c)for(int j=0;j<256;++j){CHECK(buf.getSample(c,j)==.25f);}}
 }
 printf("constant signal automation OK\n");
}






