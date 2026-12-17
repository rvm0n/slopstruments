#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pit {
constexpr float pi = 3.14159265359f;
using Controls = std::array<float, 6>;
struct Model { const char* name; Controls controls; };
inline constexpr Model models[] = {
    {"01   Hamburg D (flood damage)", {.72f,.85f,.72f,.69f,.55f,.52f}},
    {"02   Yamaha PSR found in a lake", {.36f,.25f,.87f,.98f,.38f,.52f}},
    {"03   B\xC3\xB6sendorfer Imperial  .exe", {.25f,.99f,.29f,.42f,1.f,.52f}},
    {"04   School assembly, 1997", {.92f,.65f,.14f,.22f,.13f,.52f}},
    {"05   One owner. No lowballs.", {1.f,1.f,1.f,.89f,.92f,.52f}},
    {"06   Felt (asbestos)", {.11f,.05f,.06f,.05f,.17f,.52f}}
};
constexpr int modelCount = sizeof(models)/sizeof(Model);
inline float squash(float x) { return x/(1.f+std::abs(x)); }

// A lossy, dispersive travelling wave loop. The delay changes as the
// string loses tension. The two strings share a very cheap bridge.
struct StringLoop {
    std::vector<float> line;
    int pos=0, filled=0;
    float last=0, ap=0, delay=1, feedback=.99f, stiffness=.2f;
    void tune(float rate, float hz, float stiff, float decay) {
        filled=0; pos=0; last=ap=0; stiffness=stiff;
        delay = std::clamp(rate/hz - .23f - (1+stiff)/(1-stiff),2.f,float(line.size()-3));
        feedback=std::exp(-6.91f/(hz*decay));
    }
    float tick(float excitation, float tension, float damping) {
        float lag=std::min(delay*tension,float(line.size()-2));
        int whole=int(lag), a=pos-whole;
        if(a<0) a+=int(line.size());
        int b=a? a-1:int(line.size()-1);
        float wave=filled<whole?0.f:line[a];
        wave+= (lag-whole)*((filled<=whole?0.f:line[b])-wave);
        float lp=.77f*wave+.23f*last;
        last=wave;
        float scatter=ap-stiffness*lp;
        ap=lp+stiffness*scatter;
        line[pos]=excitation+scatter*feedback*damping;
        if(++pos==int(line.size())) pos=0;
        if(filled<int(line.size())) ++filled;
        return wave;
    }
};
struct Mode {
    float a=0,b=0,y=0,z=0;
    void set(float rate, float hz, float duration) {
        float r=std::exp(-6.91f/(duration*rate));
        a=2*r*std::cos(2*pi*hz/rate); b=-r*r; y=z=0;
    }
    float tick(float hit) { float s=hit+a*y+b*z; z=y; y=s; return s; }
};
struct Voice {
    StringLoop left,right;
    Mode tin,leg;
    int key=-1, source=0, age=0, off=-1, width=0;
    bool held=false;
    float force=0, drop=0, pan=0, hammer=0, phase=0, omega=0, bend=0, fall=0, mute=0;
    uint32_t seed=1;
    float noise() { seed=1664525u*seed+1013904223u; return (seed>>8)*(1.f/8388608)-1; }
    void strike(int note,float v,int src,float rate,const Controls& p) {
        key=note; source=src; age=0; off=-1; held=true;
        seed=uint32_t(note+1)*193731u;
        float w=p[0], err=w*w*(noise()*1.27f+.18f);
        float hz=440*std::exp2((note-69+err)/12.f);
        left.tune(rate,hz,.12f+.21f*p[1],3.7f);
        right.tune(rate,hz*std::exp2((.035f+w*(.36f+1.42f*noise()))/12.f),.27f+.17f*w,2.4f);
        tin.set(rate, std::min(rate*.38f, 910.f+hz*1.413f+noise()*90),.093f+.39f*p[1]);
        leg.set(rate, 95+18*noise(),.107f);
        hammer=p[1]; force=(.24f+.76f*v)*std::min(1.25f, .8f+note*.005f);
        width=std::max(3,int(rate*std::min(.34f/hz,.00023f+.0017f*(1-hammer))));
        drop=p[2]; bend=drop*(.095f+.21f*v); fall=std::exp(-34/rate);
        mute=std::exp(-58/rate); phase=0; omega=2*pi*(4.3f+noise()*1.9f)/rate;
        pan=std::clamp((note-64)*.009f,-.35f,.35f);
    }
    void tick(float rate,float& l,float& r) {
        if(key<0) return;
        float hit=0, impact=0;
        if(age<width) {
            float x=float(age+1)/(width+1);
            hit=4*x*(1-x)*(1+hammer*.53f*noise());
        }
        if(age==0) impact=1;
        if(off==0) impact=-.6f;
        float thud=leg.tick(impact)*650.f/rate;
        float ping=tin.tick(impact)*hammer*.34f;
        float clack=(age<rate*.009f || (off>=0 && off<rate*.006f))?noise()*hammer*.19f:0;
        phase+=omega;
        float tension=1-bend+.036f*drop*std::sin(phase);
        bend*=fall;
        float a=left.tick(hit,tension,off<0?1.f:.64f);
        float b=right.tick(hit*.88f,1.f+.65f*(tension-1.f),off<0?1.f:.58f);
        float box=thud*.59f+ping+clack+.18f*hit;
        float env=force;
        if(off>=0) { force*=mute; ++off; }
        l+=(a+.56f*b+box)*env*(1-pan);
        r+=(b+.56f*a+box)*env*(1+pan);
        if(++age>rate*6 || off>rate*.16f) key=-1;
    }
};
struct Tank {
    std::vector<float> ring;
    int head=0;
    void setup(int size) { ring.assign(size,0); head=0; }
    float tick(float x) {
        float v=ring[head]; ring[head]=x+v*.74f;
        if(++head==int(ring.size())) head=0;
        return v;
    }
};
struct Channel {
    float dc=0, sample=0;
    Tank wall,bowl;
    float tick(float x,bool refresh,float levels,float grit,float room,float hp) {
        dc+=hp*(x-dc);
        float dry=squash((x-dc)*(.76f+grit*3.1f));
        if(refresh) sample=std::round(dry*levels)/levels;
        float wet=wall.tick(sample)+bowl.tick(sample);
        return .72f*sample+.32f*room*wet;
    }
};
struct Engine {
    float rate=48000, gain=0, hp=0;
    int step=0;
    std::array<Voice,24> voices;
    Channel l,r;
    Controls p=models[0].controls;
    bool pedal[3]={};
    void prepare(float sr) {
        rate=sr; gain=p[5]*p[5]; hp=1-std::exp(-2*pi*42/sr);
        for(auto& v:voices) {
            v.left.line.resize(int(rate/6)+4); v.right.line.resize(int(rate/6)+4);
        }
        l.wall.setup(int(.037f*sr)); l.bowl.setup(int(.0933f*sr));
        r.wall.setup(int(.0411f*sr)); r.bowl.setup(int(.0823f*sr));
        panic();
    }
    void panic() {
        for(auto& v:voices) v.key=-1;
        for(auto& s:pedal) s=false;
        for(auto c:{&l,&r}) {
            c->dc=c->sample=0;
            for(auto t:{&c->wall,&c->bowl}) std::fill(t->ring.begin(),t->ring.end(),0);
        }
        step=0;
    }
    void stop(int src) { for(auto& v:voices) if(v.source==src && v.off<0) { v.held=false; v.off=0; } }
    void sustain(int src,bool down) {
        pedal[src]=down;
        if(!down) for(auto& v:voices) if(v.source==src && !v.held && v.off<0) v.off=0;
    }
    void note(int n,float velocity,int src) {
        if(n<0 || n>127) return;
        for(auto& v:voices) if(v.key==n && v.source==src && v.held) {
            v.held=false; if(!pedal[src]) v.off=0;
        }
        if(velocity<=0) return;
        auto priority=[](const Voice& v){ return v.key<0?1e9f:v.off>=0?1e8f+v.off:float(v.age); };
        auto& v=*std::max_element(voices.begin(),voices.end(),[&](auto& a,auto& b){return priority(a)<priority(b);});
        v.strike(n,velocity,src,rate,p);
    }
    void tick(float& a,float& b) {
        float x=0,y=0;
        for(auto& v:voices) if(v.key>=0) v.tick(rate,x,y);
        float dirt=p[3], levels=float(1<<int(3+(1-dirt)*10));
        if(x==0 && y==0 && l.dc==0 && r.dc==0)step=0;
        bool refresh=--step<=0;
        if(refresh) step=1+int(rate*.00029f*dirt*dirt);
        gain+=(p[5]*p[5]-gain)*.002f;
        a=.78f*squash(gain*1.49f*l.tick(x,refresh,levels,dirt,p[4],hp));
        b=.78f*squash(gain*1.49f*r.tick(y,refresh,levels,dirt,p[4],hp));
    }
};

// The first two phrases of Beethoven's bagatelle WoO 59.
struct Demo {
    struct Event {int time, key, duration, vel;};
    static constexpr Event score[]={
        {0,76,1,79},{1,75,1,66},{2,76,1,83},{3,75,1,64},{4,76,1,84},{5,71,1,69},{6,74,1,78},{7,72,1,69},
        {8,69,4,91},{8,45,5,83},{9,52,4,68},{10,57,3,69},{11,60,1,70},{12,64,1,78},{13,69,1,81},
        {14,71,4,94},{14,40,5,86},{15,52,4,73},{16,56,3,63},{17,64,1,66},{18,68,1,72},{19,71,1,74},
        {20,72,4,89},{20,45,5,83},{21,52,4,64},{22,57,3,69},{23,64,1,72},{24,76,1,84},{25,75,1,71},
        {26,76,1,89},{27,75,1,72},{28,76,1,89},{29,71,1,65},{30,74,1,82},{31,72,1,72},
        {32,69,4,91},{32,45,5,89},{33,52,4,69},{34,57,3,64},{35,60,1,68},{36,64,1,74},{37,69,1,81},
        {38,71,4,95},{38,40,5,91},{39,52,4,68},{40,56,3,73},{41,64,1,64},{42,72,1,85},{43,71,1,75},
        {44,69,9,92},{44,45,9,88},{45,52,8,66},{46,57,7,67},{47,60,6,69},{48,64,5,72},{49,69,4,88},
        {52,33,6,124},{52,45,6,114},{52,52,6,111},{52,60,6,109},{52,64,6,116},{52,69,6,120},{52,76,6,120},{52,81,6,125}
    };
    int pulse=-1,remaining=0;
    void start(Engine& e) { e.stop(2); pulse=remaining=0; }
    void stop(Engine& e) { e.stop(2); pulse=-1; }
    void tick(Engine& e) {
        if(pulse<0 || remaining-->0) return;
        if(pulse>=60){stop(e);return;}
        for(auto ev:score) if(ev.time+ev.duration==pulse) e.note(ev.key,0,2);
        for(auto ev:score) if(ev.time==pulse) e.note(ev.key,ev.vel/127.f,2);
        remaining=int(e.rate*(pulse==51?.42f:pulse>=47?.219f:.164f))-1;
        ++pulse;
    }
};
}
