#pragma once
#include <atomic>
#include <cmath>
#include "NebulaEngine.h"
namespace live {
// The reverb of the Effects page: NebulaVerb's engine, copied into
// NebulaEngine.h, with a Plate and a Hall of its own. It belongs to the project, not to an instrument's sound.
enum ReverbControl {RvOn,RvType,RvMix,RvDecay,RvPre,RvDamp,RvLow,RvHigh,RvMod,RvEarly,reverbCount};
// The engine has eight types. These are on offer, in the order of the buttons.
inline constexpr const char* reverbTypes[]={"Plate","Hall"};
inline constexpr int engineTypes[]={1,2};
inline constexpr int reverbDefault(int i){constexpr int v[reverbCount]={0,0,22,50,8,50,45,83,35,55};return v[i];}
inline constexpr int reverbMax(int i){return i==RvOn||i==RvType?1:100;}
// What a knob from 0 to 100 stands for: seconds, milliseconds, Hz, or 0 to 1.
inline float reverbValue(int i,int v){
 const float x=.01f*float(v);
 return i==RvDecay?.3f*std::pow(40.f,x):i==RvPre?200*x:i==RvLow?20*std::pow(50.f,x):i==RvHigh?1000*std::pow(20.f,x):x;
}
struct ReverbSettings{
 std::atomic<int> value[reverbCount];
 ReverbSettings(){reset();}
 int operator[](int i)const{return value[i].load(std::memory_order_relaxed);}
 void reset(){for(int i=0;i<reverbCount;i++)value[i]=reverbDefault(i);}
 float real(int i)const{return reverbValue(i,(*this)[i]);}
 // How long it rings after the last note.
 double tail()const{return (*this)[RvOn]?1.1*real(RvDecay)+.001*real(RvPre):0.;}
 nebula::Params params(bool on)const{
  nebula::Params p;p.type=engineTypes[(*this)[RvType]];p.bypass=!on;
  p.mix=real(RvMix);p.decaySec=real(RvDecay);p.predelayMs=real(RvPre);p.damping=real(RvDamp);
  p.lowCutHz=real(RvLow);p.highCutHz=real(RvHigh);p.modulation=real(RvMod);p.earlyLate=real(RvEarly);
  return p;
 }
};
// While the reverb is off the sound does not pass through it at all. Switching
// it off fades first, so there is no click.
class ReverbUnit{
 nebula::Engine engine;double rate=48000;bool active=false;int fading=0;
public:
 void prepare(double sr,const ReverbSettings& s){
  rate=sr;active=s[RvOn]!=0;engine.setParams(s.params(active));engine.prepare(sr);
 }
 // Ends the tail at once.
 void silence(){if(active)engine.reset();}
 void process(float* l,float* r,int n,const ReverbSettings& s){
  const bool on=s[RvOn]!=0;
  if(on){active=true;fading=int(.25*rate);}
  if(!active)return;
  engine.setParams(s.params(on));engine.process(l,r,n);
  if(!on&&(fading-=n)<=0){active=false;engine.reset();}
 }
};
}
