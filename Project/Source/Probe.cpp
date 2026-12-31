#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
#include <fstream>
using namespace juce;
struct Clock final : AudioPlayHead {
    PositionInfo position;
    Optional<PositionInfo> getPosition() const override {return position;}
};
int main(int argc,char** argv){
    ScopedJuceInitialiser_GUI init;
    if(argc<2) return 2;
    AudioPluginFormatManager manager;
    addDefaultFormatsToManager(manager);
    OwnedArray<PluginDescription> plugins;
    for(auto* f:manager.getFormats())
        if(f->getName()=="VST3") f->findAllTypesForFile(plugins,File::getCurrentWorkingDirectory().getChildFile(argv[1]).getFullPathName());
    if(plugins.isEmpty()){std::cerr<<"No plugin found";return 3;}
    String error;
    auto instance=manager.createPluginInstance(*plugins[0],48000,256,error);
    if(!instance){std::cerr<<error;return 4;}
    auto& plugin=*instance;
    std::cout<<plugin.getName()<<" MIDI "<<plugin.acceptsMidi()<<" outputs "<<plugin.getTotalNumOutputChannels()<<std::endl;
    if(!plugin.acceptsMidi()||plugin.getTotalNumOutputChannels()!=2)return 5;
    Clock clock;
    plugin.setPlayHead(&clock);
    MemoryBlock state;
    plugin.getStateInformation(state);
    if(!state.getSize()) return 6;
    plugin.setStateInformation(state.getData(),(int)state.getSize());
    if(argc>5)File::getCurrentWorkingDirectory().getChildFile(argv[5]).replaceWithData(state.getData(),state.getSize());
    std::cout<<"State bytes "<<state.getSize()<<std::endl;
    {
        std::unique_ptr<AudioProcessorEditor> ui(plugin.createEditorIfNeeded());
        if(!ui)return 7;
        if(ui->getWidth()<1||ui->getHeight()<1)return 8;
    }
    const bool loop=argc>4; const double bpm=loop?104.:120.;
    for(int sr:{44100,48000}){
        int bs=sr==44100?257:512;
        plugin.setRateAndBufferSizeDetails(sr,bs);plugin.prepareToPlay(sr,bs);
        std::ofstream raw;
        if(argc>2&&sr==48000)raw.open(argv[2],std::ios::binary);
        MidiFile file;
        if(argc<4)return 12;
        FileInputStream stream(File::getCurrentWorkingDirectory().getChildFile(argv[3]));
        if(!file.readFrom(stream)||file.getNumTracks()!=2)return 13;
        file.convertTimestampTicksToSeconds();
        float peak=0;double energy[8]={};
        for(int i=0;i<sr*17;i+=bs){
            const int n=std::min(bs,17*sr-i);
            AudioBuffer<float> buffer(2,n);buffer.clear();MidiBuffer midi;
            clock.position.setTimeInSamples(i);clock.position.setBpm(bpm);
            clock.position.setPpqPosition(bpm/60.*i/sr);clock.position.setIsPlaying(true);
            if(loop){
               if(i==0){for(int k:{36,57,61,64,67})midi.addEvent(MidiMessage::noteOn(1,k,uint8(108)),0);}
            }else for(int tr=0;tr<2;tr++){
              auto* seq=file.getTrack(tr);
              for(int k=0;k<seq->getNumEvents();k++){
                 auto m=seq->getEventPointer(k)->message;
                 int pos=int(std::round(m.getTimeStamp()*sr))-i;
                 if(m.isNoteOnOrOff()&&pos>=0&&pos<n)midi.addEvent(m,pos);
              }
            }
            if(i<=sr*16&&i+n>sr*16)midi.addEvent(MidiMessage::allSoundOff(1),sr*16-i);
            plugin.processBlock(buffer,midi);
            for(int j=0;j<n;j++){
                float x=buffer.getSample(0,j);
                if(!std::isfinite(x)||std::abs(x)>1.0f||!std::isfinite(buffer.getSample(1,j)))return 9;
                peak=std::max(peak,std::abs(x));
                if(i+j<sr*16) energy[(i+j)/(sr*2)]+=x*x;
                
            }
            if(raw.is_open())for(int j=0;j<n;j++)for(int k=0;k<2;k++)raw.write((char*)(buffer.getReadPointer(k)+j),sizeof(float));
        }
        std::cout<<sr<<" Hz peak "<<peak<<", energies";
        for(auto v:energy){std::cout<<" "<<v;if(v<1)return 11;}
        std::cout<<std::endl;plugin.releaseResources();
    }
    plugin.setPlayHead(nullptr);
    return 0;
}


