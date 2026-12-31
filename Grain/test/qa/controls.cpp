#include "Processor.h"
#include "Manual.h"
#include <iostream>

using namespace juce;
#define REQUIRE(c) do { if(!(c)){ std::cerr<<"FAIL line "<<__LINE__<<" "<<#c<<"\n";return 1;} }while(false)
struct Observer final : AudioProcessorParameter::Listener {
    int depth=0, notifications=0,errors=0;
    void parameterValueChanged(int,float) override { ++notifications; if(depth!=1)++errors; }
    void parameterGestureChanged(int,bool down) override {depth+=down?1:-1; if(depth<0||depth>1)++errors;}
};
int main(int argc,char** argv){
    ScopedJuceInitialiser_GUI gui;
    GrainProcessor p;
    std::unique_ptr<AudioProcessorEditor> ui(p.createEditor());
    ui->setVisible(true);
    auto param=[&](int i){return p.state.getParameter(p.ids[i]);};
    auto raw=[&](int i){return p.state.getRawParameterValue(p.ids[i])->load();};
    auto displayed=[&](int i){auto* a=param(i);return a->getText(a->getValue(),32);};
    auto set=[&](int i,float x){auto* a=param(i);a->setValueNotifyingHost(a->convertTo0to1(x));};
    auto pt=[&](float x,float y){return Point<float>(x,y)*(ui->getWidth()/416.f);};
    auto mouse=[&](Point<float> pos,int mods,int clicks=1){
        return MouseEvent(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(mods),
                          1,0,0,0,0,ui.get(),ui.get(),Time::getCurrentTime(),pos,Time::getCurrentTime(),clicks,false);
    };
    auto wheel=[&](Point<float> pos,float steps,int mods=0){
        MouseWheelDetails w{};
       #if JUCE_MAC
        w.deltaY=steps*10.f/256;
       #else
        w.deltaY=steps*120.f/512;
       #endif
        ui->mouseWheelMove(mouse(pos,mods),w);
    };
    auto enter=[&](Point<float> pos,String s){
        ui->mouseDown(mouse(pos,ModifierKeys::rightButtonModifier));
        for(auto* c:ui->getChildren()) if(auto* field=dynamic_cast<TextEditor*>(c);field&&field->isVisible()){
            if(field->getFont().getTypefacePtr()->getName()!="Google Sans Flex")return false;
            field->setText(s,false);field->onReturnKey();return true;
        }
        return false;
    };
    constexpr int left=ModifierKeys::leftButtonModifier;
    int total=0;
    for(int width:{305,416,624}){
        ui->setSize(width,roundToInt(width*380./416));
        Point<float> points[]={pt(86,300),pt(85,201),pt(332,300),pt(208,300),pt(334,201)};
        for(int i:{0,1,2,4,3}){
            set(3,.5f);
            int steps=i==0?3400:i==1?240:190;
            auto at=points[i];
            set(i,grain::manual::fromTick(i,0));
            Observer observer;
            param(i)->addListener(&observer);
            for(int direction:{1,-1}){
                for(int j=1;j<=steps;++j){
                    int t=direction==1?j:steps-j;
                    wheel(at,float(direction));
                    auto expected=grain::manual::fromTick(i,t);
                    REQUIRE(std::abs(raw(i)-expected)<std::max(.000001f,expected*1.e-6f));
                    REQUIRE(displayed(i)==grain::manual::display(i,expected));
                    if(i==0 && t==799) REQUIRE(displayed(i)=="99.9 Hz");
                    if(i==0 && t==800) REQUIRE(displayed(i)=="100 Hz");
                    if(i==0 && t==1699) REQUIRE(displayed(i)=="999 Hz");
                    if(i==0 && t==1700) REQUIRE(displayed(i)=="1.00 kHz");
                    if(i==0 && t==1701) REQUIRE(displayed(i)=="1.01 kHz");
                    if(i>=2 && t==99) REQUIRE(displayed(i)=="9.9%");
                    if(i>=2 && t==100) REQUIRE(displayed(i)=="10%");
                    if(i>=2 && t==101) REQUIRE(displayed(i)=="11%");
                    ++total;
                }
            }
            param(i)->removeListener(&observer);
            REQUIRE(observer.notifications==2*steps && observer.errors==0 && observer.depth==0);
            wheel(at,.25f);wheel(at,.25f);wheel(at,.5f);
            REQUIRE(grain::manual::tick(i,raw(i))==1);
            ui->mouseDown(mouse(at,left));
            ui->mouseDrag(mouse(at-pt(0,39.4f),left));
            ui->mouseUp(mouse(at-pt(0,39.4f),0));
            auto snapped=grain::manual::fromTick(i,grain::manual::tick(i,raw(i)));
            REQUIRE(abs(raw(i)-snapped)<.0001f);
            if(i>=2){
                REQUIRE(enter(at,"5,31%")&&displayed(i)=="5.3%"&&abs(raw(i)-.053f)<1e-6f);
                REQUIRE(enter(at,"51.2")&&displayed(i)=="51%");
            }
        }
        REQUIRE(enter(points[0],"48.52 Hz")&&displayed(0)=="48.5 Hz");
        REQUIRE(enter(points[0],"5.249 kHz")&&displayed(0)=="5.25 kHz");
        REQUIRE(enter(points[0],"500.85")&&displayed(0)=="501 Hz");
        REQUIRE(enter(points[1],"0.854")&&displayed(1)=="0.85");
       #if JUCE_MAC
        MouseWheelDetails trackpad{};
        trackpad.isSmooth=true;trackpad.deltaY=60.f/512;
        ui->mouseWheelMove(mouse(points[1],0),trackpad);
        REQUIRE(displayed(1)=="0.85");
        ui->mouseWheelMove(mouse(points[1],0),trackpad);
        REQUIRE(displayed(1)=="0.86");
        trackpad.isInertial=true;
        ui->mouseWheelMove(mouse(points[1],0),trackpad);
        ui->mouseWheelMove(mouse(points[1],0),trackpad);
        REQUIRE(displayed(1)=="0.86");
        set(1,.85f);
       #endif
        auto xy=pt(24+368*std::log(998.8/20)/std::log(900.),166-112*.0982);
        ui->mouseDown(mouse(xy,left));ui->mouseUp(mouse(xy,0));
        REQUIRE(displayed(0)=="999 Hz"&&displayed(2)=="9.8%");
        wheel(xy,1,ModifierKeys::shiftModifier);wheel(xy,1);
        REQUIRE(displayed(0)=="1.00 kHz"&&displayed(2)=="9.9%");
        wheel(xy,1,ModifierKeys::altModifier); REQUIRE(displayed(1)=="0.86");
        ui->mouseDown(mouse(xy,left|ModifierKeys::altModifier));
        ui->mouseDrag(mouse(xy-pt(0,14),left|ModifierKeys::altModifier));ui->mouseUp(mouse(xy,0));
        REQUIRE(displayed(1)=="1.00");
        set(3,0);wheel(points[1],1);REQUIRE(displayed(1)=="1.00");
        set(3,.5f);
        for(int i=0;i<5;++i){
            param(i)->setValueNotifyingHost(.123456f);
            REQUIRE(abs(param(i)->getValue()-.123456f)<1e-6f);
            auto before=raw(i);
            REQUIRE(enter(points[i],displayed(i))&&raw(i)==before);
        }
    }
    if(argc==2){
        File file=File::getCurrentWorkingDirectory().getChildFile(argv[1]);
        MemoryBlock data; REQUIRE(file.loadFileAsData(data));
        p.setStateInformation(data.getData(),int(data.getSize()));
        REQUIRE(abs(raw(0)-1234)<.01f&&abs(raw(4)-.99f)<1e-6f);
    }
    std::cout<<total<<" steps OK, boundaries, gestures, drag, text, wheel, XY, host precision and state OK\n";
}

