// Process-local Audio Unit registration. No installation or writes to user plug-in folders.
#include <AudioToolbox/AudioToolbox.h>
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <cstdlib>
static void check(OSStatus result) {
    if(result!=noErr) { std::fprintf(stderr,"AudioUnit error %d\n",int(result)); std::exit(2); }
}
int main(int argc,char** argv){
    if(argc!=2) return 1;
    auto handle=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!handle){std::fprintf(stderr,"%s\n",dlerror());return 2;}
    auto factory=reinterpret_cast<AudioComponentFactoryFunction>(dlsym(handle,"Shitway_and_SonsAUFactory"));
    if(!factory)return 3;
    AudioComponentDescription desc{'aumu','Shit','Brwn',0,0};
    auto component=AudioComponentRegister(&desc,CFSTR("Brown Note Audio: Shitway & Sons"),65536,factory);
    if(!component)return 4;
    for(double sampleRate:{44100.,48000.,96000.}){
        AudioUnit au=nullptr;
        check(AudioComponentInstanceNew(component,&au));
        AudioStreamBasicDescription fmt{sampleRate,kAudioFormatLinearPCM,kAudioFormatFlagsNativeFloatPacked|kAudioFormatFlagIsNonInterleaved,4,1,4,2,32,0};
        check(AudioUnitSetProperty(au,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Output,0,&fmt,sizeof(fmt)));
        check(AudioUnitInitialize(au));
        float a[256]={},b[256]={};
        struct Stereo {UInt32 n; AudioBuffer data[2];} buffers{2,{{1,sizeof(a),a},{1,sizeof(b),b}}};
        AudioTimeStamp ts{};
        ts.mFlags=kAudioTimeStampSampleTimeValid;
        float peak=0;
        for(int i=0;i<80;i++){
            if(i==0)check(MusicDeviceMIDIEvent(au,0x90,60,98,5));
            if(i==20)check(MusicDeviceMIDIEvent(au,0x80,60,0,50));
            AudioUnitRenderActionFlags flags=0;
            check(AudioUnitRender(au,&flags,&ts,0,256,reinterpret_cast<AudioBufferList*>(&buffers)));
            for(float* samples:{a,b})for(int j=0;j<256;j++){
                if(!std::isfinite(samples[j]))return 5;
                peak=std::max(peak,std::abs(samples[j]));
            }
            ts.mSampleTime+=256;
        }
        std::printf("AU %g Hz peak %.4f\n",sampleRate,peak);
        if(peak<.001f || peak>.8f)return 6;
        check(AudioUnitUninitialize(au));
        check(AudioComponentInstanceDispose(au));
    }
}
