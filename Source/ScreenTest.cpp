#include <juce_audio_utils/juce_audio_utils.h>
using namespace juce;
int main(int argc,char** argv){
    ScopedJuceInitialiser_GUI gui;
    if(argc<2)return 1;
    auto file=File::getCurrentWorkingDirectory().getChildFile(String::fromUTF8(argv[1]));
    VST3PluginFormat fmt;
    OwnedArray<PluginDescription> list;
    fmt.findAllTypesForFile(list,file.getFullPathName());
    if(list.isEmpty())return 2;
    String err;
    auto plug=fmt.createInstanceFromDescription(*list[0],48000,400,err);
    if(!plug){std::cerr<<err;return 3;}
    plug->setRateAndBufferSizeDetails(48000,400); plug->prepareToPlay(48000,400);
    std::cerr<<plug->getName()<<" programs="<<plug->getNumPrograms()<<" channels="<<plug->getTotalNumOutputChannels()<<"\n";
    AudioBuffer<float> data(2,400); MidiBuffer midi;
    auto process=[&](){data.clear(); plug->processBlock(data,midi); midi.clear();return data.getMagnitude(0,400);};
    midi.addEvent(MidiMessage::noteOn(1,60,.75f),10);
    if(process()<.001f)return 4;
    midi.addEvent(MidiMessage::controllerEvent(1,64,127),0);
    midi.addEvent(MidiMessage::noteOff(1,60),20);
    for(int i=0;i<30;++i)process();
    if(process()<.0001f)return 5;
    midi.addEvent(MidiMessage::controllerEvent(1,64,0),0);
    midi.addEvent(MidiMessage::allSoundOff(1),5);
    process();
    for(int i=0;i<120;++i)process();
    MemoryBlock original;plug->getStateInformation(original);
    auto* param=plug->getParameters()[0];
    float val=param->getValue();param->setValueNotifyingHost(.045f);process();
    plug->setStateInformation(original.getData(),int(original.getSize()));process();
    if(std::abs(param->getValue()-val)>.002)return 6;
    std::cerr<<"MIDI, pedal and state passed\n";
    std::unique_ptr<AudioProcessorEditor> editor(plug->createEditorAndMakeActive());
    if(!editor)return 7;
    std::cerr<<editor->getWidth()<<"x"<<editor->getHeight()<<"\n";
    editor.reset();plug->releaseResources();
}
