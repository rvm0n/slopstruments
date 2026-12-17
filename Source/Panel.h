#pragma once
#include "Art.h"
using namespace art;
struct Panel final : AudioProcessorEditor, Timer {
    Shitway& synth;
    Image face;
    int drag=-1, mouseNote=-1;
    float start=0;
    bool typing[13]={}, space=false;
    static constexpr const char* mapping="AWSEDFTGYHUJK";
    const R preset{15,221,349,38}, play{372,221,189,38}, hold{569,221,115,38}, help{692,221,108,38};
    R ivories[128];
    static bool sharp(int key){return MidiMessage::isMidiNoteBlack(key);}
    Panel(Shitway& s): AudioProcessorEditor(s),synth(s){
        setSize(1000,620);setOpaque(true);setWantsKeyboardFocus(true);
        int column=0;
        for(int k=48;k<=84;++k){
            float x=16+44*column;
            if(sharp(k))ivories[k]={x-13,466,26,78};
            else {ivories[k]={x,466,44,124};++column;}
        }
        face=Image(Image::RGB,2000,1240,false);
        Graphics g(face);g.addTransform(AffineTransform::scale(2));
        bevel(g,{0,0,1000,620});
        grad(g,{5,5,990,24},0x00007f,0x0981cc,true);
        for(int i=0;i<7;i++){
            box(g,{11.f+i*5,9,4,16},white);
            if(i!=2&&i!=6)box(g,{14.f+i*5,9,3,10},black);
        }
        txt(g,"Brown Note Audio    -    Shitway & Sons    -    Concert Grand Simulator  v1.0 FINAL_final2",{54,5,828,24},16,white,"Arial",Font::bold,Justification::centredLeft);
        txt(g,"64 BIT",{904,5,77,24},17,0xffff00,"Courier New");
        scene(g);
        bevel(g,{6,212,988,56});
        bevel(g,{6,268,988,188},0x702307,true);wood(g);
        const char* names[]={"TUNING","HAMMER","SAG","FIDELITY","ROOM","VOLUME"};
        for(int i=0;i<6;++i){
            float x=centre(i);
            txt(g,names[i],{x-72+2,277,144,26},21,black,"Arial Black");
            txt(g,names[i],{x-72,275,144,26},21,0xffffdb,"Arial Black");
            if(i){line(g,x-81,279,x-81,444,0x522101,2);line(g,x-79,279,x-79,444,0xeb9933,1);}
        }
        for(float x:{22,978})for(float y:{284,440}){
            oval(g,{x-8,y-7,16,16},0x331600);
            g.setGradientFill(ColourGradient(c(white),x,y-6,c(0x39303a),x,y+6,false));
            g.fillEllipse(x-7,y-7,14,14);line(g,x-4,y+4,x+4,y-4,black,2);
        }
        grad(g,{7,456,986,137},0x560706,0x000000);box(g,{16,460,968,6},0xf00003);
        bevel(g,{6,594,988,22},silver,true);
        txt(g,"MIDI IN     |     A W S E D F T G Y H U J K   =   C4 - C5     |     SPACE   =   Sustain     |     ESC   =   Panic",{12,594,798,22},14,black,"Courier New",1,Justification::centredLeft);
        txt(g,"100% CPU FREE*",{815,594,166,22},14,0x00008d,"Comic Sans MS",1,Justification::centredRight);
        startTimerHz(30);
    }
    ~Panel()override {release();if(drag>=0)synth.knobs[drag]->endChangeGesture();}
    static float centre(int i){return 95+162*i;}
    std::array<int,139> previous{};
    void timerCallback()override{
        std::array<int,139> state{};
        for(int i=0;i<128;++i)state[i]=synth.keys[i].load(std::memory_order_relaxed);
        for(int i=0;i<6;++i)state[128+i]=roundToInt(synth.knobs[i]->get()*10000);
        for(int i=0;i<2;++i)state[134+i]=int(std::ceil(std::sqrt(synth.level[i].load()*3.8f)*20));
        state[136]=synth.playing;state[137]=synth.pedal;state[138]=synth.selected;
        if(previous!=state){previous=state;repaint();}
    }
    void paint(Graphics& g)override{
        g.drawImage(face,getLocalBounds().toFloat());
        bevel(g,preset,0x020206,true);
        txt(g,synth.getProgramName(synth.selected),preset.reduced(9,0).withTrimmedRight(25),20,0x5eff00,"Courier New",1,Justification::centredLeft);
        bevel(g,{331,225,29,30});poly(g,{{339,237},{352,237},{345,244}},black);
        bool demo=synth.playing.load();
        bevel(g,play,demo?0xff9f19:0xc2ff00,demo);
        if(demo)box(g,{387,234,13,13},black);
        else poly(g,{{387,231},{387,249},{402,240}},black);
        txt(g,demo?String("STOP IT"):String::fromUTF8("PLAY FÜR ELISE"),play.withTrimmedLeft(19),18,black,"Arial Black");
        bevel(g,hold,synth.pedal?0x00ffca:silver,synth.pedal);
        txt(g,"SUSTAIN",hold,17,black,"Arial Black");
        bevel(g,help,0xd20000);txt(g,"PANIC!",help,19,white,"Arial Black");
        bevel(g,{808,221,176,38},black,true);
        float v[2];
        for(int i=0;i<2;i++)v[i]=std::min(1.f,std::sqrt(synth.level[i].load()*3.8f));
        for(int i=0;i<20;i++)for(int j=0;j<2;j++){
            bool active=v[j]*20>i;
            box(g,{816.f+i*8,229.f+j*12,6,10},active?(i<13?0x00ff00:i<17?0xffdf00:0xff2000):0x24352a);
        }
        for(int i=0;i<6;++i)dial(g,i,centre(i),synth.knobs[i]->get());
        for(bool blk:{false,true})for(int k=48;k<=84;++k)if(sharp(k)==blk){
            R key=ivories[k];
            bool down=synth.keys[k].load();
            if(blk){
                box(g,key.translated(3,3),0x55452d);
                box(g,key,black);grad(g,key.reduced(3,3).withTrimmedBottom(8),down?0xff00f5:0x101010,down?0x7d0082:0x484248);
                box(g,key.reduced(3,0).removeFromBottom(10),down?0xff40fd:0x232124);
                line(g,key.getX()+3,469,key.getX()+3,532,0x938887);
            }else{
                box(g,key,0x1e1218);
                grad(g,key.reduced(1,0).withTrimmedBottom(3),down?0x23ff00:0x998365,down?0xccff20:0xfffddc);
                grad(g,key.reduced(2,0).removeFromBottom(down?3:9),down?0x76bd10:0xdbc689,0x83715e);
                if(k%12==0)txt(g,"C"+String(k/12-1),key.withTrimmedTop(93).withHeight(17),13,0x4a301a,"Comic Sans MS");
            }
            if(k>=60&&k<=72)txt(g,String::charToString(mapping[k-60]),key.withTrimmedTop(blk?43:75).withHeight(22),16,blk?white:0x39245a,"Arial Black");
        }
    }
    int hit(P p)const{
        for(bool b:{true,false})for(int k=48;k<=84;++k)if(sharp(k)==b&&ivories[k].contains(p))return k;
        return -1;
    }
    int knob(P p)const{
        if(p.y<272||p.y>=452)return -1;
        for(int i=0;i<6;++i)if(std::abs(p.x-centre(i))<72)return i;
        return -1;
    }
    void touch(int k,float y){
        if(mouseNote==k)return;
        if(mouseNote>=0)synth.send(mouseNote,0);
        mouseNote=k;
        if(k>=0)synth.send(k,std::clamp(.42f+(y-466)/180.f,.35f,1.f));
    }
    void mouseDown(const MouseEvent& e)override{
        auto p=e.position;
        if(preset.contains(p)){
            PopupMenu menu;
            for(int i=0;i<pit::modelCount;i++)menu.addItem(i+1,synth.getProgramName(i),true,synth.selected==i);
            menu.showMenuAsync(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(preset.toNearestInt())).withMinimumWidth(349),[safe=SafePointer<Panel>(this)](int i){if(safe&&i)safe->synth.setCurrentProgram(i-1);});
        }else if(play.contains(p))synth.send(Shitway::Play);
        else if(hold.contains(p))synth.send(Shitway::Pedal,synth.pedal?0:1);
        else if(help.contains(p))synth.send(Shitway::Panic);
        else if((drag=knob(p))>=0){
            auto* k=synth.knobs[drag];start=k->get();k->beginChangeGesture();
            if(e.getNumberOfClicks()>1)k->setValueNotifyingHost(pit::models[synth.selected].controls[drag]);
        }else touch(hit(p),p.y);
    }
    void mouseDrag(const MouseEvent& e)override{
        if(drag>=0)synth.knobs[drag]->setValueNotifyingHost(jlimit(0.f,1.f,start-e.getDistanceFromDragStartY()*.006f));
        else if(hit(e.mouseDownPosition)>=0)touch(hit(e.position),e.position.y);
    }
    void mouseUp(const MouseEvent&)override{
        if(drag>=0)synth.knobs[drag]->endChangeGesture();
        drag=-1;touch(-1,0);
    }
    void release(){
        for(int i=0;i<13;i++)typing[i]=false;
        if(space)synth.send(Shitway::Pedal,0);
        space=false;mouseNote=-1;synth.send(Shitway::QuitKeys);
    }
    void focusLost(FocusChangeType)override{release();}
    bool keyPressed(const KeyPress& p)override{
        if(p==KeyPress::escapeKey){synth.send(Shitway::Panic);return true;}
        return p==KeyPress::spaceKey||String(mapping).containsChar(juce_wchar(p.getKeyCode()));
    }
    bool keyStateChanged(bool)override{
        bool handled=false;
        for(int i=0;i<13;i++){
            bool down=KeyPress::isKeyCurrentlyDown(mapping[i]);
            if(typing[i]!=down){typing[i]=down;synth.send(60+i,down?.79f:0);handled=true;}
        }
        bool s=KeyPress::isKeyCurrentlyDown(KeyPress::spaceKey);
        if(s!=space){space=s;synth.send(Shitway::Pedal,s?1:0);handled=true;}
        return handled;
    }
};
