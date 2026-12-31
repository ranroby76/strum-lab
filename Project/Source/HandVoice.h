#pragma once
#include "Hand.h"
namespace live::dsp {
// Short damped modes driven once per hand movement. No sample buffers, heap
// allocation or shared random stream. Frequency follows the selected body.
struct HandVoice {
 struct Mode{
  double a=0,b=0,x=0,y=0;
  void set(double hz,double rate,double sr){
   const double w=twoPi*std::min(.41*sr,hz)/sr,r=std::exp(-rate/sr);
   a=2*r*std::cos(w);b=r*r;x=0;y=-std::sin(w)/r;
  }
  double tick(){const double t=a*x-b*y;y=x;x=t;return t;}
 };
 Mode air,board,edge;
 Random noise;
 int left=0,age=0,kind=0,spacing=0,n=1;
 double wood=0,slap=0,nail=0,flesh=0,gain=0,feed=0;
 double smooth=0,old=0,lp=0,rough=0,env=0,fast=0,fall=0,fade=0,back=0,up=0,soft=0;
 // The contact noise is made at 48 kHz at most and joined by straight lines above
 // that. Made at 96 or 192 kHz, much of it would lie beyond hearing and the
 // attacks would get weaker.
 double step=1,clock=1,was[3]{};
 void rub(){const double prev=old;old+=soft*(noise.next()-old);lp+=smooth*(old-lp);rough=old-prev;}
 void start(const Hand& h,const Model& m,const Params& p,double sr,double velocity,double weight,uint32_t seed){
  kind=h[HKind];noise.state=scramble(seed^0x51e41cadu)|1u;
  const double var=h[HVariation]*.01;
  const double seconds=.001*h[HLength]*(1+.14*var*noise.next());
  age=0;left=std::max(1,int(sr*seconds));fade=1./std::max(1.,.15*left);
  const double size=std::exp2(.80*(.5-p[Size]))*(1+.09*var*noise.next());
  const double tone[]={1.14,.88,1.04,.72,1.19,.91,1.04,1.27};
  const double f=size*tone[kind];
  air.set(m.air*f,4.6/seconds,sr);
  board.set(m.top*f,6.8/seconds,sr);
  edge.set((m.bridge*1.36+900)*f,10./seconds,sr);
  wood=h[HWood]*.01;slap=h[HSlap]*.01;nail=h[HNail]*.01;flesh=h[HFlesh]*.01;
  feed=h[HFeed]*.01;
  gain=.21*weight*(1.+.21*var*noise.next())*(1.+(velocity-1.)*.01*h[HVelocity]);
  // A rake crosses the courses in succession. A snap returns against the fret.
  n=kind==6?std::min(5,m.count()):kind==7?2:1;
  spacing=std::max(1,int(left*(kind==7?.19:.56/n)));
  const double rate=std::min(sr,48000.);step=rate/sr;clock=1;for(double& x:was)x=0;
  smooth=1.-std::exp(-twoPi*1000./rate);soft=1.-std::exp(-twoPi*7800./rate);
  const double duration=seconds*(kind==6?.44:1.);
  fall=std::exp(-6.5/(sr*duration));back=std::exp(-15./(sr*duration));
  up=1./std::max(1.,sr*(kind==1||kind==3?.0012:.00017));
  lp=old=rough=env=fast=0;
 }
 double tick(){
  if(!left)return 0;
  if(age%spacing==0&&age/spacing<n)fast=env=1.-.09*(age/spacing);
  double crisp,dull,edgy;
  if(step>=1){rub();crisp=old;dull=lp;edgy=rough;}
  else{
   if(clock>=1){clock-=1;was[0]=old;was[1]=lp;was[2]=rough;rub();}
   crisp=was[0]+clock*(old-was[0]);dull=was[1]+clock*(lp-was[1]);edgy=was[2]+clock*(rough-was[2]);clock+=step;
  }
  const double tap=wood*(.52*air.tick()+.31*board.tick());
  const double click=nail*(.95*fast*edgy+.26*edge.tick());
  const double skin=flesh*(.93*dull*env+.25*fast);
  const double wire=slap*(crisp-dull)*env*(kind==2?1.48:1.);
  const double scale=gain*std::min({1.,left*fade,age*up});
  ++age;--left;env*=fall;fast*=back;
  return scale*(tap+click+skin+wire);
 }
};
struct HandVoices {
 HandVoice voices[12];int head=0,remaining=0;
 void start(const Hand& h,const Model& m,const Params& p,double sr,double velocity,double weight,uint32_t seed){
  auto& v=voices[head];head=(head+1)%12;
  v.start(h,m,p,sr,velocity,weight,seed);remaining=std::max(remaining,v.left);
 }
 void tick(Stereo& sound,Stereo& dry,double* courses){
  if(!remaining)return;
  --remaining;
  for(auto& v:voices)if(v.left){
   const double a=v.tick(),wet=a*v.feed;
   sound.l+=wet;sound.r+=wet;courses[0]+=wet;
   dry.l+=a-wet;dry.r+=a-wet;
  }
 }
};
}
