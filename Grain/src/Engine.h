#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace grain {
struct Params {
    float hz=500, width=1, amount=.2f, blend=.5f, stereo=.25f;
    Params clean() const noexcept {
        auto limit=[](float v,float lo,float hi,float fallback){
            return std::isfinite(v) ? std::clamp(v,lo,hi) : fallback;
        };
        return {limit(hz,20,18000,500),limit(width,.1f,2.5f,1),
                limit(amount,0,1,.2f),limit(blend,0,1,.5f),limit(stereo,0,1,.25f)};
    }
    bool operator==(const Params&) const = default;
};
struct Delay {
    static constexpr unsigned mask=4095;
    std::array<float,mask+1> data{};
    unsigned head=0;
    float tick(float x,float samples) noexcept {
        data[head]=std::isfinite(x) ? std::clamp(x,-1.e12f,1.e12f) : 0;
        samples=std::clamp(samples,1.f,float(mask-2));
        unsigned whole=static_cast<unsigned>(samples), k=head-whole;
        head=(head+1)&mask;
        float t=samples-whole, a=data[(k+1)&mask], b=data[k&mask],
              c=data[(k-1)&mask], d=data[(k-2)&mask];
        return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
    }
};
struct White {
    uint32_t state;
    float tick() noexcept {
        state^=state<<13; state^=state>>17; state^=state<<5;
        return float(state>>8)*(1.f/8388608.f)-1.f;
    }
};
// Topology-preserving state-variable form of the measured bandpass.
// With fixed parameters the numerator is alpha*(1-z^-2), alpha=k*sin(w)/2.
struct Coeff {
    double g=0,k=0,r=0,normal=0,step=0;
    void set(Params p,double sr) noexcept {
        step=std::min(double(p.hz)/sr,.49);
        g=std::tan(std::numbers::pi*step);
        k=2*std::sinh(.5*std::numbers::ln2*p.width);
        r=1/(1+g*(g+k));
        normal=std::sqrt((5./6)/step);
    }
};
struct Bandpass {
    double a=0,b=0;
    double tick(double input,const Coeff& c) noexcept {
        double v=(a+c.g*(input-b))*c.r;
        double low=b+c.g*v;
        a=2*v-a; b=2*low-b;
        return v*c.k*c.normal;
    }
};
struct Modulator {
    White white[2]{};
    Bandpass filter[2];
    double phase=0;
    void tick(const Params& p,const Coeff& c,float (&m)[2]) noexcept {
        double sine=std::sin(phase*(2*std::numbers::pi));
        phase+=c.step;
        if(phase>=1) phase-=1;
        double l=filter[0].tick(white[0].tick(),c);
        double r=filter[1].tick(white[1].tick(),c);
        m[0]=float(sine+(l-sine)*p.blend);
        double other=-sine+(r+sine)*p.blend;
        m[1]=float(m[0]+(other-m[0])*p.stereo);
    }
};
class Engine {
    Delay delay[2];
    Modulator mod;
    Coeff coeff;
    double sr=44100;
    uint32_t seed=1;
    Params current,target;
    int remaining=0;
    bool initial=true;
    void advance() noexcept {
        if(!remaining) return;
        auto move=[this](float& x,float y){x+=(y-x)/remaining;};
        auto f=current.hz,w=current.width;
        move(current.hz,target.hz);move(current.width,target.width);
        move(current.amount,target.amount);move(current.blend,target.blend);
        move(current.stereo,target.stereo);
        if(!--remaining) current=target;
        if(f!=current.hz || w!=current.width) coeff.set(current,sr);
    }
public:
    void prepare(double rate,uint32_t id=1) noexcept {
        sr=std::isfinite(rate)?std::clamp(rate,8000.,768000.):44100.;
        seed=id?id:1;
        reset();
    }
    void reset() noexcept {
        for(auto& d:delay) d={};
        mod={}; mod.white[0].state=seed;
        mod.white[1].state=seed^0xad71f237u;
        if(!mod.white[1].state) mod.white[1].state=1;
        initial=true; remaining=0;
    }
    int latency() const noexcept {return int(sr*.002);}
    void process(float* left,float* right,int count,Params p) noexcept {
        if(count<=0 || !left) return;
        p=p.clean();
        if(initial) {
            target=current=p; initial=false; coeff.set(p,sr);
        } else if(!(target==p)) {
            target=p;
            remaining=std::max(1,int(.005*sr));
        }
        const float base=float(sr)*.002f, excursion=float(sr)*.00016f;
        for(int i=0;i<count;++i) {
            advance();
            float m[2];mod.tick(current,coeff,m);
            const float scale=excursion*current.amount;
            left[i]=delay[0].tick(left[i],base+scale*m[0]);
            if(right) right[i]=delay[1].tick(right[i],base+scale*m[1]);
        }
    }
};
}

