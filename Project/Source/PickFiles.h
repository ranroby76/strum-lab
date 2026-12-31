#pragma once
#include "Contact.h"
#include <juce_audio_formats/juce_audio_formats.h>
namespace live {
struct PickFiles {
// Convert the first 80 ms of a trimmed WAV to the fixed internal sample rate.
// Reader, resampling, validation and publication all run outside processBlock.
static bool importContact(const juce::File& file,PickBank::Slot& slot){
 using namespace juce;
 WavAudioFormat format;
 auto stream=file.createInputStream();if(!stream)return false;
 std::unique_ptr<AudioFormatReader> r(format.createReaderFor(stream.release(),true));
 if(!r||!(r->sampleRate>=8000&&r->sampleRate<=384000)||r->numChannels<1||r->numChannels>2||r->lengthInSamples<8)return false;
 int n=int(std::min<int64>(r->lengthInSamples,int(r->sampleRate*.08)+2));
 AudioBuffer<float> data(int(r->numChannels),n);
 if(!r->read(&data,0,n,0,true,r->numChannels==2))return false;
 if(r->numChannels==2){data.addFrom(0,0,data,1,0,n);data.applyGain(0,0,n,.5f);}
 std::array<int16_t,contactFrames> result{};
 double peak=0;
 for(int j=0;j<contactFrames;j++){
  const double x=j*r->sampleRate/48000.;int k=int(x);if(k>=n)break;
  double a=data.getSample(0,k),b=k+1<n?data.getSample(0,k+1):0;
  double v=(a+(b-a)*(x-k))*std::min(1.,(n-x)/(.00075*r->sampleRate));
  if(!std::isfinite(v))return false;
  peak=std::max(peak,std::abs(v));result[j]=int16_t(roundToInt(std::clamp(v,-1.,1.)*32767));
 }
 if(peak<.0001)return false;
 slot.loaded=false;for(int j=0;j<contactFrames;j++)slot.pcm[j]=result[j];slot.loaded=true;
 return true;
}

 static void write(juce::OutputStream& out,const PickPatch& p,bool hands=false){
  out.writeByte(char(p.side.load()));
  for(auto& b:p.bank){
   for(int i=0;i<contactParams;i++)out.writeShort(short(b[i]));
   if(hands)for(int i=0;i<handCount;i++)out.writeByte(char(b.hand[i]));
   for(int j=0;j<8;j++){
    auto& s=b.slots[j];bool loaded=s.loaded;out.writeByte(char(loaded));
    if(loaded)for(auto& x:s.pcm)out.writeShort(short(x.load()));
   }
  }
 }
 // With no destination this only validates. Don't mutate live controls until
 // every slot and parameter in the incoming state has been checked.
 static bool read(juce::MemoryInputStream& in,PickPatch* p=nullptr,bool hands=false){
  if(in.getNumBytesRemaining()<1)return false;
  int side=in.readByte();if(side<0||side>1)return false;
  for(int k=0;k<2;k++){
   if(in.getNumBytesRemaining()<2*contactParams)return false;
   int disabled=0;
   for(int i=0;i<contactParams;i++){
    int x=in.readShort();if(x<contactMin(i)||x>contactMax[i])return false;
    if(i==CDisabled)disabled=x;
    if(i==CLocked&&x&&(disabled&(1<<(x-1))))return false;
    if(p)p->bank[k].value[i]=x;
   }
   if(hands&&in.getNumBytesRemaining()<handCount)return false;
   for(int i=0;i<handCount;i++){
    const int v=hands?int(uint8_t(in.readByte())):handDefaults[i];
    if(v<handMin(i)||v>handMax(i))return false;
    if(p)p->bank[k].hand.value[i]=v;
   }
   for(int j=0;j<8;j++){
    if(in.getNumBytesRemaining()<1)return false;
    int flag=in.readByte();if(flag!=0&&flag!=1)return false;
    if(flag&&in.getNumBytesRemaining()<contactFrames*2)return false;
    if(p){
     auto& s=p->bank[k].slots[j];s.loaded=false;
     if(flag){for(auto& x:s.pcm)x=in.readShort();s.loaded=true;}
    }else if(flag)in.setPosition(in.getPosition()+2*contactFrames);
   }
  }
  if(p)p->side=side;
  return true;
 }
};
}
