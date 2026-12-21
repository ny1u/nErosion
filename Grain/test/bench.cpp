#include "Engine.h"
#include <vector>
#include <iostream>
#include <fstream>
#include <random>
#include <limits>
#include <chrono>
#include <string>
using namespace grain;
int main(int argc,char** argv){
    Engine e;
    if(argc==10){
        int sr=std::stoi(argv[3]);
        e.prepare(sr,std::stoul(argv[9]));
        Params p{std::stof(argv[4]),std::stof(argv[5]),std::stof(argv[6]),std::stof(argv[7]),std::stof(argv[8])};
        std::ifstream in(argv[1],std::ios::binary);
        std::ofstream out(argv[2],std::ios::binary);
        if(!in || !out) return 1;
        float a[1024]{},l[512],r[512];
        do {
            in.read(reinterpret_cast<char*>(a),sizeof a);
            int n=int(in.gcount()/8);
            for(int i=0;i<n;++i){l[i]=a[2*i]; r[i]=a[2*i+1];}
            e.process(l,r,n,p);
            for(int i=0;i<n;++i){a[2*i]=l[i];a[2*i+1]=r[i];}
            out.write(reinterpret_cast<char*>(a),8*n);
        }while(in);
        return out?0:1;
    }
    std::mt19937 gen(913);
    auto start=std::chrono::steady_clock::now();
    uint64_t count=0;
    for(int rate:{44100,48000,88200,96000,176400,192000}){
        e.prepare(rate);
        if(e.latency()!=int(rate*.002))return 2;
        for(int ch:{1,2}){
            e.reset();
            float l[2048]{},r[2048]{};
            e.process(l,ch==2?r:nullptr,2048,{});
            for(int i=0;i<2048;++i)if(l[i]!=0||r[i]!=0)return 3;
            e.reset();
            l[0]=r[0]=1;
            e.process(l,r,2048,{500,1,0});
            if(int(std::max_element(l,l+2048)-l)!=int(std::round(rate*.002)))return 4;
            e.reset();
            for(int block=0;block<5000;++block){
                int n=std::array{0,1,7,31,64,127,256,512,1024,2048}[block%10];
                for(int i=0;i<n;++i) l[i]=r[i]=float(gen())/gen.max()-.5f;
                
                if(block==21){l[0]=NAN;if(ch==2)r[0]=INFINITY;}
                float t=block<1000 ? block/1000.f : block<2000 ? float(block%2) : float(gen())/gen.max();
                Params p{20+17980*t,.1f+2.4f*t,t,1-t,t};
                if(block==42)p={NAN,INFINITY,-INFINITY,NAN,NAN};
                e.process(l,ch==2?r:nullptr,n,p);
                for(int i=0;i<n;++i) if(!std::isfinite(l[i]+r[i])||std::abs(l[i])+std::abs(r[i])>2) return 5;
                count+=n;
            }
        }
        std::cout<<rate<<" Hz mono/stereo OK\n";
    }
    std::vector<float> a(44100*600,.125f);
    e.prepare(44100);
    e.process(a.data(),nullptr,int(a.size()),{20,.1f,1,1,1});
    for(size_t i=1024;i<a.size();i++) if(a[i]!=.125f)return 6;
    std::cout<<count+a.size()<<" frames, "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" seconds\n";
}
