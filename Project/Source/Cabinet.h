#pragma once
#include <atomic>
#include <cstring>
#include "Tone.h"
#include "Modulation.h"
namespace live {
// The cabinet of the Effects page: a metal amplifier and its loudspeakers.
// Written for Strum Live after three ideas of GrindAmp and FireAmp by Chris
// Johnson (Airwindows, MIT licence): the lows are saturated on a way of their
// own, every stage gets duller the louder it is, and a loudspeaker that is hit
// hard gives more low end. The code is ours, the loudspeakers are filters fitted
// to the measured response of theirs.
enum CabControl {CbOn,CbType,CbPower,CbGain,CbLow,CbMid,CbHigh,CbThump,CbGate,CbWidth,CbLevel,cabCount};
inline constexpr const char* cabTypes[]={"Heavy","Bright"};
inline constexpr int cabDefault(int i){constexpr int v[cabCount]={0,0,1,45,50,50,50,50,15,60,50};return v[i];}
inline constexpr int cabMax(int i){return i<=CbPower?1:100;}
// What the knobs in decibels stand for.
inline double cabDecibels(int i,double v){return (v-50)*(i==CbLevel?.24:.18);}
struct CabSettings{
 std::atomic<int> value[cabCount];
 CabSettings(){reset();}
 int operator[](int i)const{return value[i].load(std::memory_order_relaxed);}
 void reset(){for(int i=0;i<cabCount;i++)value[i]=cabDefault(i);}
 bool power()const{return (*this)[CbOn]&&(*this)[CbPower];}
};
namespace metal {
using dsp::Biquad;using dsp::Clipper;using dsp::twoPi;
inline double pole(double f,double sr){return 1-std::exp(-twoPi*f/sr);}
struct Shape{char kind;double hz,q,db;};
inline constexpr Shape shapesOf[2][9]={
 {{'h',29,.40,0},{'p',304,1.03,2.9},{'p',631,3.06,-13.2},{'p',1111,.79,8.3},{'p',1418,4.17,-10},{'p',2540,.99,9.5},{'p',4692,5,8.7},{'l',4998,.5,0},{'l',9500,.5,0}},
 {{'h',25,.61,0},{'p',227,1.44,1.6},{'p',560,1.34,-5.3},{'p',1250,.60,7.1},{'p',1599,6,-6.6},{'p',2302,3.29,10},{'p',4830,3.63,6.3},{'l',5602,.5,0},{'l',8243,.5,0}}};
struct Cone{
 Biquad stage[9];double low=0,heat=0,push=0;
 void prepare(int type,double sr){
  for(int i=0;i<9;i++){const auto& s=shapesOf[type][i];auto& b=stage[i];b={};
   if(s.kind=='h')b.highpass(s.hz,s.q,sr);else if(s.kind=='l')b.lowpass(s.hz,s.q,sr);else b.peak(s.hz,s.q,s.db,sr);}
  low=heat=push=0;
 }
 void clear(){for(auto& b:stage)b.s1=b.s2=0;low=heat=push=0;}
 // The louder it plays, the more the lows swell.
 double tick(double x,double thump,double fast,double slow,double follow,double under){
  double y=x;for(auto& b:stage)y=b.tick(y);
  const double a=std::abs(x);heat+=(a>heat?fast:slow)*(a-heat);push+=follow*(std::min(1.,1.4*heat)-push);
  low+=under*(y-low);return y+2.2*thump*push*low;
 }
};
// One guitar track: the amplifier at twice the sample rate, then the speaker.
struct Track{
 static constexpr int stages=3;
 caymanflt::Oversampler over;
 Biquad tight,body,rumble,floor[2],tone[3];Clipper lead[stages],bass[2];Cone cone[2];
 double round[2]{},dull[stages]{},soft=0,softer=0,open[stages]{},shut[stages]{};
 double fast=0,slow=0,follow=0,under=0;
 void prepare(int track,double sr){
  const double r=2*sr;
  tight={};body={};rumble={};for(auto& b:floor)b={};for(auto& b:tone)b={};
  // The second track is played through a slightly different amplifier.
  tight.highpass(track?132:120,.7,r);body.peak(track?770:850,.6,4,r);rumble.highpass(55,.7,r);
  floor[0].lowpass(track?400:420,.6,r);floor[1].lowpass(520,.6,r);
  soft=pole(track?2650:2800,r);softer=pole(4500,r);
  constexpr double bright[]={6300,5250,4550},dark[]={4200,3150,2660};
  for(int k=0;k<stages;k++){open[k]=pole(bright[k],r);shut[k]=pole(dark[k],r);}
  for(int t=0;t<2;t++)cone[t].prepare(t,sr);
  fast=1/(.004*sr);slow=1/(.12*sr);follow=1/(.01*sr);under=pole(130,sr);clear();
 }
 void clear(){
  over={};for(auto* b:{&tight,&body,&rumble,&floor[0],&floor[1],&tone[0],&tone[1],&tone[2]})b->s1=b->s2=0;
  for(auto& c:lead)c={};for(auto& c:bass)c={};for(auto& c:cone)c.clear();
  round[0]=round[1]=0;for(auto& d:dull)d=0;
 }
 void colour(double lows,double mids,double highs,double sr){tone[0].peak(105,.6,lows,sr);tone[1].peak(650,.7,mids,sr);tone[2].peak(3400,.5,highs-3,sr);}
 double drive(double x,double gain){
  round[0]+=soft*(body.tick(tight.tick(x))-round[0]);round[1]+=softer*(round[0]-round[1]);
  constexpr double each[]={1,1.8,1.6};double y=round[1]*gain;
  for(int k=0;k<stages;k++){
   y=lead[k].tick(y*each[k]);
   dull[k]+=(open[k]+(shut[k]-open[k])*std::min(1.,std::abs(y)))*(y-dull[k]);y=dull[k];
  }
  const double b=bass[0].tick(floor[0].tick(rumble.tick(x)*gain*.4));
  return .6*y+.8*bass[1].tick(1.4*floor[1].tick(b));
 }
 // "type" runs from 0, all of the first speaker, to 1, all of the second.
 double tick(double x,double gain,double gate,double thump,double type){
  float a,b;over.up(float(x),a,b);
  double y=over.down(float(drive(a,gain)),float(drive(b,gain)))*gate;
  for(auto& t:tone)y=t.tick(y);
  double z=0;
  if(type<1)z+=(1-type)*cone[0].tick(y,thump,fast,slow,follow,under);
  if(type>0)z+=type*cone[1].tick(y,thump,fast,slow,follow,under);
  return z;
 }
};
}
// It works sample by sample behind the wah and before the volume. An electric
// guitar hands it the bare strings, so their own amplifier is not in the way.
class CabUnit{
 static constexpr int chunk=32,span=2048,controls=cabCount-CbGain;
 metal::Track track[2];modfx::Fade fade;
 float line[span]{};int at=0,clock=0;bool on=false,second=false;
 double rate=48000,glide=1,now[controls]{},shown[3]{-99,-99,-99},gain=1,level=1,shut=0,type=0,typeStep=.002;
 double env=0,rise=0,fall=0,gate=1,opening=0,closing=0,time=0,late[2]{},lateStep[2]{},left=1,right=0;
 double part(int i)const{return .01*now[i-CbGain];}
 void clear(){for(auto& t:track)t.clear();std::fill(line,line+span,0.f);env=0;gate=1;}
 void update(const CabSettings& s){
  on=s[CbOn]!=0;bool jump=false;
  if(!fade.active){if(!on)return;fade.active=true;fade.amount=0;clear();jump=true;type=s[CbType];}
  else if(!on&&fade.gone()){fade.active=false;return;}
  for(int i=0;i<controls;i++)now[i]+=(jump?1:glide)*(s[CbGain+i]-now[i]);
  // Filters are only worked out again when a control has moved.
  double tone[3];bool moved=false;for(int i=0;i<3;i++){tone[i]=cabDecibels(CbLow+i,now[CbLow+i-CbGain]);moved|=std::abs(tone[i]-shown[i])>.01;}
  if(moved){for(auto& t:track)t.colour(tone[0],tone[1],tone[2],rate);std::copy(tone,tone+3,shown);}
  gain=2.7*std::pow(50.,part(CbGain));level=.13*std::pow(10.,cabDecibels(CbLevel,now[CbLevel-CbGain])/20);
  shut=now[CbGate-CbGain]<.5?0:std::pow(10.,(-75+45*part(CbGate))/20);
  typeStep=(s[CbType]?1:-1)/(.015*rate);
  // Two takes of the same part, never quite together: each drifts by a few
  // milliseconds in its own time.
  const double wide=part(CbWidth),far=std::min(1.,4*wide);left=std::cos(wide*dsp::pi/2);right=std::sin(wide*dsp::pi/2);
  const bool two=wide>.002;if(two&&!second)track[1].clear();second=two;
  time+=chunk/rate;if(time>1000)time-=1000;
  auto wave=[&](double hz,double from){return std::sin(dsp::twoPi*(hz*time+from));};
  const double goal[]={4.5+2.2*wave(.11,0)+1.8*wave(.29,.15),4.5+2.2*wave(.17,.35)+1.8*wave(.23,.65)};
  for(int k=0;k<2;k++){const double to=goal[k]*far*.001*rate;if(jump)late[k]=to;lateStep[k]=(to-late[k])/chunk;}
 }
 double read(double delay)const{
  const int whole=int(delay);const double f=delay-whole;
  return line[(at-whole)&(span-1)]*(1-f)+line[(at-whole-1)&(span-1)]*f;
 }
public:
 void prepare(double sr){
  rate=sr;fade.prepare(float(sr));glide=1-std::exp(-chunk/(.02*sr));clock=0;on=false;at=0;time=0;
  for(int k=0;k<2;k++)track[k].prepare(k,sr);for(auto& x:shown)x=-99;
  rise=1-std::exp(-1/(.001*sr));fall=1-std::exp(-1/(.04*sr));opening=1-std::exp(-1/(.001*sr));closing=1-std::exp(-1/(.02*sr));clear();
 }
 void silence(){if(fade.active)clear();}
 // How far the sound comes from here, 0 to 1.
 double share()const{return !fade.active?0:fade.amount>.999f?1:double(fade.amount);}
 void tick(double* io,const CabSettings& s){
  if(--clock<0){clock=chunk-1;update(s);}
  if(!fade.active)return;
  const double in=.5*(io[0]+io[1]),a=std::abs(in);
  at=(at+1)&(span-1);line[at]=float(in);
  // The gate closes at half the level that opens it.
  env+=(a>env?rise:fall)*(a-env);
  const double goal=env>=shut?1:env<.5*shut?0:gate>.5?1:0;gate+=(goal>gate?opening:closing)*(goal-gate);
  type=std::clamp(type+typeStep,0.,1.);
  for(int k=0;k<2;k++)late[k]=std::max(0.,late[k]+lateStep[k]);
  const double thump=part(CbThump),one=track[0].tick(read(late[0]),gain,gate,thump,type);
  const double two=second?track[1].tick(read(late[1]),gain,gate,thump,type):one;
  fade.amount+=fade.speed*((on?1.f:0.f)-fade.amount);
  io[0]+=fade.amount*(level*one-io[0]);io[1]+=fade.amount*(level*(left*one+right*two)-io[1]);
 }
};
}
