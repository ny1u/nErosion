#include "Processor.h"
#include "Manual.h"
#include <BinaryData.h>
#include <juce_dsp/juce_dsp.h>

namespace {
using namespace juce;
using Box=Rectangle<float>;
const Colour accent(0xffc43b87), ink(0xff1c171b), labels(0xffe6dae2), panel(0xff372f36);
constexpr float W=416,H=380;
const Box plot(10,40,396,140);
const Box blendIcons(178,186,60,31);
const Box controls[]={{28,237,116,123},{12,181,152,42},{274,237,116,123},
                      {145,230,126,139},{252,181,152,42}};
float logPos(float hz){return std::log(hz/20)/std::log(900.f);}
struct InterfaceTypeface {
    Typeface::Ptr face=Typeface::createSystemTypefaceFor(BinaryData::Interface_ttf, BinaryData::Interface_ttfSize);
    Font font(float height) const { return Font(FontOptions(face).withHeight(height)); }
};
class Credit final : public Button {
    Font font;
public:
    explicit Credit(Font initial):Button("by ny1u"),font(initial){
        setMouseCursor(MouseCursor::PointingHandCursor);
        onClick=[] { URL("https://t.me/ny1u2007").launchInDefaultBrowser(); };
    }
    void place(float factor){
        font=font.withHeight(18.f*factor);
        int w=int(std::ceil(GlyphArrangement::getStringWidth(font,getButtonText())));
        int h=int(std::ceil(font.getHeight()));
        setBounds(roundToInt(402*factor)-w,roundToInt(16*factor-h*.5f),w,h);
    }
    void paintButton(Graphics& g,bool over,bool pressed) override {
        g.setFont(font);
        g.setColour(Colour(over||pressed?0xffffe0f0:0xffefb8d7));
        g.drawText(getButtonText(),getLocalBounds(),Justification::centred,false);
    }
};
class Editor final : public AudioProcessorEditor, private Timer {
    GrainProcessor& fx;
    dsp::FFT fft{11};
    std::array<float,4096> work{};
    std::array<float,198> levels{};
    std::array<int,199> bins{};
    float binRate=0;
    bool spectrumVisible=false;
    static const auto& hannWindow(){
        static const auto table=[]{
            std::array<float,GrainProcessor::frameSize> data{};
            dsp::WindowingFunction<float>::fillWindowingTables(data.data(),data.size(),dsp::WindowingFunction<float>::hann,false);
            return data;
        }();
        return table;
    }
    TextEditor field;
    SharedResourcePointer<InterfaceTypeface> type;
    Credit credit{type->font(18.f)};
    void label(Graphics& g,Box b,const String& s,float size,Colour c) const {
        g.setColour(c);
        g.setFont(type->font(size));
        g.drawText(s,b,Justification::centred,false);
    }
    int hover=-1,drag=-1,editing=-1;
    bool alt=false;
    int appliedWidth=0;
    bool restoring=false;
    void restoreWidth(){
        const ScopedValueSetter<bool> guard(restoring,true);
        appliedWidth=fx.editorWidth.load();
        setSize(appliedWidth,roundToInt(appliedWidth*H/W));
    }
    float continuous=0,lastY=0,wheelRemainder=0;
    int wheelTarget=-1;
    String initialText;
    grain::Params prev;
    RangedAudioParameter& param(int i) const {return *fx.state.getParameter(GrainProcessor::ids[i]);}
    String value(int i) const {auto& p=param(i); return p.getText(p.getValue(),32);}
    float scale() const {return getWidth()/W;}
    int hit(Point<float> pt) const {
        if(plot.contains(pt))return 5;
        for(int i=0;i<5;++i)if(controls[i].contains(pt) && (i!=1||fx.values().blend>0))return i;
        return -1;
    }
    static Box controlArea(int i){
        if(i==5)return plot;
        // Keep text repaints inside the strip, away from its antialiased edge.
        if(i==1)return {18,186,136,31};
        if(i==4)return {254,186,141,31};
        return controls[i].expanded(7,2);
    }
    void invalidateArea(Box area){
        repaint(area.transformedBy(AffineTransform::scale(scale())).getSmallestIntegerContainer().expanded(1));
    }
    void setHover(int i){
        if(i==hover)return;
        if(hover>=0)invalidateArea(controlArea(hover));
        hover=i;
        if(hover>=0)invalidateArea(controlArea(hover));
    }
    void refreshParameters(bool spectrumChanged=false){
        const auto p=fx.values();
        if(spectrumChanged || p.hz!=prev.hz || p.amount!=prev.amount || p.width!=prev.width || p.blend!=prev.blend)
            invalidateArea(plot);
        if(prev==p)return;
        if(p.hz!=prev.hz)invalidateArea(controlArea(0));
        if(p.width!=prev.width || (p.blend==0)!=(prev.blend==0))invalidateArea(controlArea(1));
        if(p.amount!=prev.amount)invalidateArea(controlArea(2));
        if(p.blend!=prev.blend){
            invalidateArea(controlArea(3));
            invalidateArea(blendIcons);
        }
        if(p.stereo!=prev.stereo)invalidateArea(controlArea(4));
        prev=p;
    }
    void timerCallback() override {
        // State can arrive on another thread after the host has attached the view.
        if(appliedWidth!=fx.editorWidth.load())restoreWidth();
        bool changed=false;
        bool fresh=fx.ready.load(std::memory_order_acquire);
        if(!fresh && !spectrumVisible){
            refreshParameters();
            return;
        }
        spectrumVisible=false;
        if(fresh){
            std::copy(fx.frame.begin(),fx.frame.end(),work.begin());
            fx.ready.store(false,std::memory_order_release);
            const auto& window=hannWindow();
            for(int i=0;i<2048;++i) work[i]*=window[i];
            fft.performFrequencyOnlyForwardTransform(work.data(),true);
            const float sr=std::max(8000.f,fx.rate.load());
            if(sr!=binRate){
                for(int j=0;j<=198;++j)
                    bins[j]=jlimit(1,1024,int(20*std::pow(900.f,j/198.f)*2048/sr));
                binRate=sr;
            }
        }
        for(int i=0;i<198;++i){
            float level=0;
            if(fresh){
                for(int k=bins[i];k<=bins[i+1];++k)level=std::max(level,work[k]);
                level=jlimit(0.f,1.f,1+Decibels::gainToDecibels(level/512.f)/84.f);
            }
            float next=std::max(level,levels[i]-.033f);
            spectrumVisible|=next>0.f;
            changed|=levels[i]!=next;levels[i]=next;
        }
        refreshParameters(changed);
    }
    void drawPlot(Graphics& g,grain::Params p){
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(plot.toNearestInt());
        for(float f:{100.f,1000.f,10000.f}){
            g.setColour(Colour(0xff493944));
            g.drawVerticalLine(int(plot.getX()+plot.getWidth()*logPos(f)),40,180);
        }
        Path fill;fill.startNewSubPath(10,180);
        for(int i=0;i<198;++i)fill.lineTo(11.f+2*i,180-137*levels[i]);
        fill.lineTo(406,180);fill.closeSubPath();
        g.setColour(Colour(0xff855b72));g.fillPath(fill);
        float x=24+368*logPos(p.hz),y=166-112*p.amount;
        float half=184*std::log(2.f)*p.width/std::log(900.f);
        g.setColour(accent.withAlpha(.82f*(1-p.blend)));
        g.drawLine(x,180,x,y,2);
        g.setColour(accent.withAlpha(p.blend*.85f));
        for(float row=177;row>=y;row-=6)
            for(float col=x-half;col<=x+half;col+=6)g.fillRect(col,row,2.f,2.f);
        g.setColour(ink);g.fillEllipse(x-11,y-11,22,22);
        g.setColour(hover==5?Colours::white:accent);g.drawEllipse(x-11,y-11,22,22,3.8f);
    }
    void knob(Graphics& g,int i,String name){
        auto x=controls[i].getCentreX();
        bool big=i==3;
        float y=big?298:301,r=big?35:25;
        float a=2.38f,theta=a*(2*param(i).getValue()-1);
        auto arc=[&](float end,Colour col){
            Path path;path.addCentredArc(x,y,r,r,0,-a,end,true);
            g.setColour(col);g.strokePath(path,PathStrokeType(3.6f,PathStrokeType::curved,PathStrokeType::rounded));
        };
        arc(a,ink);arc(theta,hover==i?Colours::white:accent);
        g.setColour(ink);
        g.drawLine(x+std::sin(theta)*6,y-std::cos(theta)*6,
                   x+std::sin(theta)*(r+4),y-std::cos(theta)*(r+4),3.6f);
        label(g,{x-64,y-r-25,128,23},name,21,labels);
        label(g,{x-61,y+r-3,122,26},value(i),20,hover==i?accent:labels);
    }
    void setTick(int i,int tick){
        auto& p=param(i);
        auto next=p.convertTo0to1(grain::manual::fromTick(i,tick));
        if(next!=p.getValue())p.setValueNotifyingHost(next);
    }
    void set(int i,float v){
        if(!std::isfinite(v))return;
        auto value=param(i).convertFrom0to1(jlimit(0.f,1.f,v));
        setTick(i,grain::manual::tick(i,value));
    }
    void apply(Point<float> point,bool fine){
        if(drag<0)return;
        if(drag==5 && !alt){
            set(0,(point.x-24)/368);set(2,(166-point.y)/112);
        }else {
            continuous=jlimit(0.f,1.f,continuous+(lastY-point.y)/(fine?1800.f:240.f));
            lastY=point.y;
            set(drag==5?1:drag,continuous);
        }
        refreshParameters();
    }
    void finish(){
        if(drag<0)return;
        if(drag==5 && !alt){param(0).endChangeGesture();param(2).endChangeGesture();}
        else param(drag==5?1:drag).endChangeGesture();
        drag=-1;
    }
    void closeField(bool accept){
        if(editing<0)return;
        int i=editing;editing=-1;
        auto text=field.getText().trim();
        if(accept && text!=initialText && text.containsAnyOf("0123456789")){
            auto& p=param(i);auto v=p.getValueForText(text);
            if(std::isfinite(v)){p.beginChangeGesture();set(i,v);p.endChangeGesture();}
        }
        field.setVisible(false);refreshParameters();
    }
    void openField(int i){
        editing=i;
        field.setBounds(controls[i].withSizeKeepingCentre(116,34).withCentre({controls[i].getCentreX(),(i==1||i==4)?202.f:343.f}).transformedBy(AffineTransform::scale(scale())).toNearestInt());
        field.setFont(type->font(20*scale()));
        initialText=value(i);
        field.setText(initialText,false);field.setVisible(true);field.grabKeyboardFocus();field.selectAll();
    }
public:
    explicit Editor(GrainProcessor& p):AudioProcessorEditor(p),fx(p){
        setOpaque(true);
        addAndMakeVisible(credit);
        addChildComponent(field);
        field.setJustification(Justification::centred);
        field.setColour(TextEditor::backgroundColourId,ink);
        field.setColour(TextEditor::focusedOutlineColourId,accent);
        field.setColour(TextEditor::textColourId,accent);
        field.onReturnKey=[this]{closeField(true);};
        field.onEscapeKey=[this]{closeField(false);};
        field.onFocusLost=[this]{closeField(true);};
        setResizable(true,true);setResizeLimits(fx.minWidth,238,fx.maxWidth,950);
        if(auto* c=getConstrainer())c->setFixedAspectRatio(W/H);
        restoreWidth();
        fx.visible.store(true);startTimerHz(30);
    }
    ~Editor() override {stopTimer();finish();fx.visible.store(false);field.onFocusLost=nullptr;}
    void resized() override {
        closeField(false);
        credit.place(scale());
        const auto w=getWidth();
        if(restoring || !appliedWidth || w==appliedWidth || !isVisible()
           || w<fx.minWidth || w>fx.maxWidth || std::abs(getHeight()-w*H/W)>1.5f)return;
        if(auto* peer=getPeer();peer && peer->isMinimised())return;
        // Do not overwrite a pending state restore with a host resize.
        int previous=appliedWidth;
        if(fx.editorWidth.compare_exchange_strong(previous,w)){
            appliedWidth=w;
            fx.updateHostDisplay(AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
        }
    }
    void visibilityChanged() override {
        if(isVisible() && appliedWidth && !restoring && getWidth()!=fx.editorWidth.load())
            restoreWidth();
    }
    void paint(Graphics& g) override {
        g.fillAll(panel);g.addTransform(AffineTransform::scale(scale()));
        auto p=fx.values();
        auto touches=[&g](Box area){return g.clipRegionIntersects(area.getSmallestIntegerContainer());};
        if(touches({12,0,184,34})){
            g.setFont(type->font(22.f).boldened());
            g.setColour(Colours::white);g.drawText("nErosion",14,0,180,32,Justification::centredLeft);
        }
        if(touches({10,40,396,182})){
            g.setColour(ink);g.fillRoundedRectangle(10,40,396,182,4);
            if(touches(plot))drawPlot(g,p);
            g.setColour(panel);g.drawHorizontalLine(180,10,406);
        }
        if(touches(controlArea(1))){
            label(g,{18,181,76,41},"Width",20,p.blend==0?labels.darker():labels);
            label(g,{92,181,62,41},value(1),20,p.blend==0?labels.darker():hover==1?Colours::white:Colour(0xffeb81bb));
        }
        if(touches(controlArea(4))){
            label(g,{254,181,72,41},"Stereo",20,labels);
            label(g,{326,181,69,41},value(4),20,hover==4?Colours::white:Colour(0xffeb81bb));
        }
        if(touches(blendIcons)){
            g.setColour(accent.withAlpha(.2f+.8f*(1-p.blend)));
            Path sine;sine.startNewSubPath(182,202);sine.cubicTo(188,185,196,219,202,202);
            g.strokePath(sine,PathStrokeType(2.f));
            g.setColour(accent.withAlpha(.2f+.8f*p.blend));
            for(int j=0;j<3;++j)for(int k=0;k<4;++k)g.fillRect(214+5*k+2*(j%2),196+j*5,2,2);
        }
        if(touches(controlArea(0)))knob(g,0,"Freq");
        if(touches(controlArea(3)))knob(g,3,"Noise Blend");
        if(touches(controlArea(2)))knob(g,2,"Amount");
    }
    void mouseMove(const MouseEvent& e) override {setHover(hit(e.position/scale()));}
    void mouseExit(const MouseEvent&) override {setHover(-1);}
    void mouseDown(const MouseEvent& e) override {
        closeField(true);finish();
        auto pt=e.position/scale();int i=hit(pt);if(i<0)return;
        if(e.mods.isRightButtonDown()&&i<5){openField(i);return;}
        if(!e.mods.isLeftButtonDown())return;
        if(e.getNumberOfClicks()==2){
            for(int j:{0,1,2,3,4})if(i==j || (i==5 && (j==0||j==2))){
                auto& p=param(j);p.beginChangeGesture();set(j,p.getDefaultValue());p.endChangeGesture();
            }
            return;
        }
        alt=i==5&&e.mods.isAltDown();
        if(alt&&fx.values().blend==0)return;
        drag=i;lastY=pt.y;
        if(i==5&&!alt){param(0).beginChangeGesture();param(2).beginChangeGesture();apply(pt,false);}
        else {auto& p=param(i==5?1:i);continuous=p.getValue();p.beginChangeGesture();}
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel) override {
        int i=hit(e.position/scale());
        if(i<0 || editing>=0 || drag>=0 || wheel.isInertial)return;
        const bool horizontal=std::abs(wheel.deltaX)>std::abs(wheel.deltaY);
        if(i==5)i=e.mods.isAltDown()?1:(horizontal||e.mods.isShiftDown()?0:2);
        if(i==1 && fx.values().blend==0)return;
        float delta=horizontal?wheel.deltaX:wheel.deltaY;
        if(!std::isfinite(delta)||delta==0)return;
        if(i!=wheelTarget || wheelRemainder*delta<0)wheelRemainder=0;
        wheelTarget=i;
       #if JUCE_MAC
        // JUCE 9 NSEvent uses 10/256 for a line and 1/512 per precise pixel.
        wheelRemainder+=delta*(wheel.isSmooth ? 512.f/120.f : 256.f/10.f);
       #else
        wheelRemainder+=delta*(512.f/120.f);
       #endif
        int steps=int(wheelRemainder);
        if(!steps)return;
        wheelRemainder-=steps;
        auto& p=param(i);
        int current=grain::manual::tick(i,p.convertFrom0to1(p.getValue()));
        p.beginChangeGesture();setTick(i,current+steps);p.endChangeGesture();
        refreshParameters();
    }
    void mouseDrag(const MouseEvent& e) override {apply(e.position/scale(),e.mods.isShiftDown());}
    void mouseUp(const MouseEvent& e) override {
        auto i=drag;finish();
        if(i>=0&&i<5&&!e.mouseWasDraggedSinceMouseDown()&&e.position.y/scale()>=321)openField(i);
    }
};
}
juce::AudioProcessorEditor* GrainProcessor::createEditor(){return new Editor(*this);}


