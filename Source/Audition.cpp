#include "Engine.h"
#include <cstdio>
#include <cstdlib>
int main(int argc,char** argv){
    pit::Engine e;
    if(argc>1) e.p=pit::models[std::clamp(atoi(argv[1]),0,pit::modelCount-1)].controls;
    e.prepare(48000);
    pit::Demo d; d.start(e);
    for(int i=0;i<48000*13;++i) {
        float stereo[2];
        d.tick(e); e.tick(stereo[0],stereo[1]);
        fwrite(stereo,sizeof(float),2,stdout);
    }
    for(float sr:{22050.f,44100.f,48000.f,96000.f,192000.f}){
        e.prepare(sr);
        for(auto& m:pit::models){
            e.p=m.controls; e.sustain(0,true);
            for(int i=0;i<int(sr*.55f);++i){
                if(i%80==0) e.note((i/80)%128,1.f,0);
                if(i%80==79) e.note((i/80)%128,0,0);
                float a,b; e.tick(a,b);
                if(!(std::abs(a)<.79f&&std::abs(b)<.79f)) return 1;
            }
            e.panic();
            float a,b; e.tick(a,b); if(a!=0||b!=0) return 2;
        }
    }
    fprintf(stderr,"Stress passed\n");
}
