#pragma once
#include <atomic>
#include <cmath>
#include "SpaceEcho.h"
namespace live {
// The delay of the Effects page. Its time is a note value and follows the tempo
// in use, the DAW's or our own. The dry sound always stays as it is.
enum DelayControl {DlOn,DlStyle,DlMode,DlMix,DlTime,DlFeedback,DlGroove,DlDrive,DlMod,DlLow,DlHigh,delayCount};
inline constexpr const char* delayStyles[]={"Tape","Analog","Oil can","Clean","Vintage"};
inline constexpr const char* delayModes[]={"Single","Ping-pong","Dual"};
struct NoteTime{const char* name;double beats;};
inline constexpr NoteTime delayTimes[]={{"1/16T",1/6.},{"1/16",.25},{"1/8T",1/3.},{"1/16.",.375},{"1/8",.5},{"1/4T",2/3.},
 {"1/8.",.75},{"1/4",1},{"1/2T",4/3.},{"1/4.",1.5},{"1/2",2}};
inline constexpr int delayTimeCount=int(sizeof(delayTimes)/sizeof(delayTimes[0]));
inline constexpr int delayDefault(int i){constexpr int v[delayCount]={0,0,0,25,6,35,0,30,25,45,70};return v[i];}
inline constexpr int delayMin(int i){return i==DlGroove?-50:0;}
inline constexpr int delayMax(int i){return i==DlOn?1:i==DlStyle?4:i==DlMode?2:i==DlTime?delayTimeCount-1:i==DlGroove?50:100;}
inline float delayLowCut(int v){return 20*std::pow(50.f,.01f*float(v));}
inline float delayHighCut(int v){return 1000*std::pow(20.f,.01f*float(v));}
struct DelaySettings{
 std::atomic<int> value[delayCount];
 DelaySettings(){reset();}
 int operator[](int i)const{return value[i].load(std::memory_order_relaxed);}
 void reset(){for(int i=0;i<delayCount;i++)value[i]=delayDefault(i);}
 // At very slow tempos half the time still falls on the beat.
 double seconds(double bpm)const{double t=delayTimes[(*this)[DlTime]].beats*60/std::max(1.,bpm);while(t>3.2)t*=.5;return t;}
 double feedback()const{return .0095*(*this)[DlFeedback];}
 // Until the echoes are 60 dB down, but no more than half a minute.
 double tail(double bpm)const{
  if(!(*this)[DlOn])return 0;
  const double f=feedback(),n=f<.01?2:2+std::log(.001)/std::log(f);return std::min(30.,n*seconds(bpm));
 }
 SonifySpace::EchoSettings echo(double bpm)const{
  using namespace SonifySpace;constexpr EchoMode modes[]={EchoMode::single,EchoMode::pingPong,EchoMode::dual};
  EchoSettings e;e.style=EchoStyle((*this)[DlStyle]);e.mode=modes[(*this)[DlMode]];e.timeMs=float(1000*seconds(bpm));
  e.feedback=float(feedback());e.groove=.01f*float((*this)[DlGroove]);e.drive=.01f*float((*this)[DlDrive]);e.mod=.01f*float((*this)[DlMod]);
  return e;
 }
};
// Like the reverb, the delay is left out completely while it is off, and its
// echoes fade when it is switched off.
class DelayUnit{
 SonifySpace::Echo engine;SonifySpace::Biquad low,high;
 float rate=48000,wet=0,glide=.001f;bool active=false;int fading=0,known[delayCount]{};double tempo=0;
 void update(const DelaySettings& s,double bpm,bool jump){
  int now[delayCount];bool same=!jump&&std::abs(bpm-tempo)<1.e-6;
  for(int i=0;i<delayCount;i++){now[i]=s[i];same&=now[i]==known[i];}
  if(same)return;
  if(jump||now[DlLow]!=known[DlLow])low.highpass(delayLowCut(now[DlLow]),.707f,rate);
  if(jump||now[DlHigh]!=known[DlHigh])high.lowpass(delayHighCut(now[DlHigh]),.707f,rate);
  std::copy(now,now+delayCount,known);tempo=bpm;engine.set(s.echo(bpm),jump);
 }
 void clear(){engine.reset();low.reset();high.reset();}
public:
 void prepare(double sr){
  rate=float(sr);glide=1-std::exp(-1/(.02f*rate));wet=0;active=false;engine.prepare(sr);clear();
 }
 // Ends the echoes at once.
 void silence(){if(active)clear();}
 void process(float* l,float* r,int n,const DelaySettings& s,double bpm){
  const bool on=s[DlOn]!=0;
  if(on)fading=int(.25f*rate);
  if(!active){if(!on)return;active=true;wet=0;update(s,bpm,true);}
  else update(s,bpm,false);
  const float goal=on?.01f*float(s[DlMix]):0.f;
  for(int i=0;i<n;i++){
   float a=0,b=0;engine.read(a,b);engine.write(high.process(low.process(.5f*(l[i]+r[i]))));
   wet+=glide*(goal-wet);l[i]+=wet*a;r[i]+=wet*b;
  }
  if(!on&&(fading-=n)<=0){active=false;clear();}
 }
};
}
