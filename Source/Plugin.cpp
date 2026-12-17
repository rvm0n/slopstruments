#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace juce;

constexpr const char* labels[]={"Tuning","Hammer","Sag","Fidelity","Room","Volume"};
struct Shitway final : AudioProcessor {
    pit::Engine engine;
    pit::Demo demo;
    AudioParameterFloat* knobs[6];
    std::atomic<int> selected{0};
    std::atomic<bool> playing{false}, keys[128]{}, pedal{false}, emergency{false};
    std::atomic<float> level[2]{};
    struct Msg { int key; float vel; };
    Msg messages[512];
    AbstractFifo events{512};
    enum { Play=128, Panic, Pedal, QuitKeys };
    void send(int key,float vel=0) {
        auto slot=events.write(1);
        if(slot.blockSize1) messages[slot.startIndex1]={key,vel};
        else emergency=true;
    }
    Shitway(): AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)) {
        for(int i=0;i<6;++i) {
            addParameter(knobs[i]=new AudioParameterFloat(ParameterID{labels[i],1},labels[i],0.f,1.f,pit::models[0].controls[i]));
        }
    }
    const String getName()const override{return "Shitway & Sons";}
    bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
    bool acceptsMidi()const override{return true;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 8;}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    int getNumPrograms()override{return pit::modelCount;}
    int getCurrentProgram()override{return selected.load();}
    const String getProgramName(int i)override{return String::fromUTF8(pit::models[jlimit(0,pit::modelCount-1,i)].name);}
    void changeProgramName(int,const String&)override{}
    void setCurrentProgram(int i)override{
        if(!isPositiveAndBelow(i,pit::modelCount))return;
        selected=i;
        for(int k=0;k<5;++k) knobs[k]->setValueNotifyingHost(pit::models[i].controls[k]);
    }
    void getStateInformation(MemoryBlock& data)override{
        MemoryOutputStream out(data,false); out.writeInt(selected);
        for(auto* k:knobs)out.writeFloat(k->get());
    }
    void setStateInformation(const void* data,int bytes)override{
        if(bytes!=28)return;
        MemoryInputStream in(data,size_t(bytes),false);
        selected=jlimit(0,pit::modelCount-1,in.readInt());
        for(auto* k:knobs) { float x=in.readFloat(); if(x>=0&&x<=1)k->setValueNotifyingHost(x); }
    }
    void prepareToPlay(double sr,int)override{engine.prepare(float(sr));midiPedal=false;demo.pulse=-1;}
    void releaseResources()override{}
    void silence(){midiPedal=false;demo.stop(engine);engine.panic();level[0]=level[1]=0;}
    void command(Msg m) {
        if(m.key==Play){if(demo.pulse<0)demo.start(engine);else demo.stop(engine);}
        else if(m.key==Panic)silence();
        else if(m.key==Pedal){engine.sustain(1,m.vel>0);engine.sustain(0,m.vel>0 || midiPedal);}
        else if(m.key==QuitKeys){engine.stop(1);}
        else engine.note(m.key,m.vel,1);
    }
    bool midiPedal=false;
    void processBlock(AudioBuffer<float>& out,MidiBuffer& midi)override{
        ScopedNoDenormals noDenormals;
        for(int i=0;i<6;++i) engine.p[i]=knobs[i]->get();
        {auto read=events.read(events.getNumReady());read.forEach([&](int i){command(messages[i]);});}
        if(emergency.exchange(false))silence();
        auto it=midi.begin();
        float peak[2]={};
        auto* l=out.getWritePointer(0); auto* r=out.getWritePointer(1);
        for(int i=0;i<out.getNumSamples();++i){
            while(it!=midi.end() && (*it).samplePosition<=i) {
                auto meta=*it; ++it;
                if(meta.numBytes>3)continue;
                auto m=meta.getMessage();
                if(m.isNoteOnOrOff()) engine.note(m.getNoteNumber(),m.isNoteOn()?m.getFloatVelocity():0,0);
                if(m.isControllerOfType(64)){midiPedal=m.isSustainPedalOn();engine.sustain(0,midiPedal||engine.pedal[1]);}
                if(m.isAllNotesOff())engine.stop(0);
                if(m.isAllSoundOff())silence();
            }
            demo.tick(engine);
            engine.tick(l[i],r[i]);peak[0]=std::max(peak[0],std::abs(l[i]));peak[1]=std::max(peak[1],std::abs(r[i]));
        }
        midi.clear();
        bool down[128]={};
        for(auto& v:engine.voices)if(v.key>=0 && v.held)down[v.key]=true;
        for(int i=0;i<128;++i) keys[i].store(down[i],std::memory_order_relaxed);
        pedal=engine.pedal[0]||engine.pedal[1];
        playing=demo.pulse>=0;
        for(int i=0;i<2;++i)level[i]=std::max(peak[i],level[i].load()*std::exp(-11.f*out.getNumSamples()/engine.rate));
    }
};
#include "Panel.h"
AudioProcessorEditor* Shitway::createEditor(){return new Panel(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Shitway();}
