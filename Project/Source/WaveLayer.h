#pragma once
#include "Synthesis.h"
#include <vector>
namespace live::dsp {
// The tables as sound. Each holds four periods of the note, which gives the quarter
// partials whole numbers of turns, once for every octave of pitch: level "l" keeps
// what lies below "top" halved l times, so that high notes do not fold back.
class WaveBank {
public:
 static constexpr int size=8192,levels=8,top=640;
 WaveBank(){
  data.assign(size_t(tableCount)*levels*(size+1),0.f);
  std::vector<double> turn(size);for(int i=0;i<size;i++)turn[size_t(i)]=std::sin(twoPi*i/size);
  for(int t=0;t<tableCount;t++)for(int l=0;l<levels;l++){
   float* to=data.data()+place(t,l);
   for(int n=0;n<waveTables[t].count;n++){
    const auto part=waveTables[t].parts[n];if(part.quarter>limit(l))continue;
    for(int i=0;i<size;i++)to[i]+=float(part.amp*turn[size_t((i*part.quarter)&(size-1))]);
   }
   to[size]=to[0];
  }
 }
 static constexpr int limit(int l){return std::max(4,top>>l);}
 // The richest level for a frequency. What folds lands above 18 kHz.
 static int levelFor(double f,double sr){
  const double room=4*std::max(.5*sr,sr-18000.)/std::max(1.,f);
  int l=0;while(l<levels-1&&limit(l)>room)++l;return l;
 }
 const float* table(int t,int l)const{return data.data()+place(std::clamp(t,0,tableCount-1),l);}
private:
 std::vector<float> data;
 static size_t place(int t,int l){return (size_t(t)*levels+size_t(l))*(size+1);}
};
// Built once for all instances, the first time one is prepared or shown.
inline const WaveBank& waveBank(){static const WaveBank bank;return bank;}
// Cayman's envelope: the attack rounds into the top, the decay drops fast and trails off
// like a bell. The release starts where the note stands and is anything between such a bell
// and a straight line, which is only 6 dB down at half its time. All of them end in exactly
// the time that was set.
struct WaveEnvelope {
 enum Stage{Idle,Attack,Decay,Sustain,Release};
 Stage stage=Idle;double level=0,from=0,to=0,q=1,mul=1,rise=1,step=0,left=0,even=0;
 static constexpr double bend=6,last=.00247875217666636;
 void fall(double target,double seconds,double sr){from=level;to=target;q=1;mul=std::exp(-bend/std::max(1.,seconds*sr));}
 // One step of a fall. True at its end.
 bool drop(){q*=mul;if(q<=last){level=to;return true;}level=to+(from-to)*(q-last)/(1-last);return false;}
 void on(double seconds,double sr){stage=Attack;level=0;rise=1-std::exp(-1.0986/std::max(1.,seconds*sr));}
 // What is left after a part "t" of the release. "even" goes from 0, the bell, to 1.
 static double shape(double t,double even){return even*(1-t)+(1-even)*std::max(0.,(std::exp(-bend*t)-last)/(1-last));}
 void letGo(double samples,double straight){
  if(level<=0){clear();return;}
  samples=std::max(1.,samples);stage=Release;from=level;q=left=1;step=1/samples;mul=std::exp(-bend/samples);even=straight;
 }
 void off(double seconds,double sr,double straight){if(stage!=Idle&&stage!=Release)letGo(seconds*sr,straight);}
 // Another chord takes over. What still rings falls like a bell in the time it has left,
 // or a long release would hold the old notes against the new ones.
 void leave(double seconds,double sr){
  if(stage==Idle||(stage==Release&&even<=0))return;
  letGo(stage==Release?left/step:seconds*sr,0);
 }
 void clear(){stage=Idle;level=0;}
 double next(double decay,double sustain,double sr){
  switch(stage){
   case Idle:break;
   case Attack:level+=(1.5-level)*rise;if(level>=.999){level=1;stage=Decay;fall(sustain,decay,sr);}break;
   case Decay:if(drop())stage=Sustain;break;
   case Sustain:level+=.0005*(sustain-level);if(sustain<=0&&level<1.e-5)clear();break;
   case Release:left-=step;q*=mul;if(left<=1.e-9)clear();else level=from*(even*left+(1-even)*std::max(0.,(q-last)/(1-last)));break;
  }
  return level;
 }
};
struct WaveVoice {
 bool live=false;int wait=0,gate=0,note=-1,level=0,clock=0;
 double phase=0,step=0,power=0,pan=0,slide=0,slideStep=0,fade=1,drop=0,shape=1,brief=0;
 // What a voice that is taken over still had to say, let go within a few samples.
 double out=0,rest=0;
 double mix=0,mixStep=0;const float* a=nullptr;const float* b=nullptr;
 WaveEnvelope amp,sweep;caymanflt::Filter filter;
 void cut(int samples){if(live&&wait<=0)drop=std::max(drop,1./std::max(1,samples));}
};
// One oscillator per string that moves from table A to table B, with a filter. Every
// stroke that plays a string also plays it, at the pitch the string is heard at.
class WaveLayer {
public:
 static constexpr int perString=4;
 // Called ahead of the audio: the comb filters need memory.
 void allocate(double rate){
  if(sr==rate)return;
  sr=rate;waveBank();for(auto& string:voices)for(auto& v:string)v.filter.prepare(rate);clear();
 }
 void clear(){for(auto& string:voices)for(auto& v:string){v.live=false;v.wait=0;v.out=v.rest=0;v.amp.clear();v.sweep.clear();}playing=false;gain=-1;}
 bool busy()const{return playing;}
 // Longest time a note can last once its keys are up.
 static double tail(const Patch& p){return p[layerAt+WvOn]?.001*layerTime(WvRelease,p[layerAt+WvRelease])+.05:0;}
 // "gate" samples after the stroke the note is let go. A brief one, from a muted
 // stroke, dies at once instead of taking its release.
 void start(int s,int note,int delay,int gate,double power,double pan,double slide,bool brief,const Params& p){
  if(!p.v[layerAt+WvOn]||sr<=0)return;
  auto& string=voices[s];for(auto& v:string)if(v.live&&v.wait>0)v.live=false;
  WaveVoice* v=&string[0];
  for(auto& x:string){if(!x.live){v=&x;break;}if(x.amp.level*x.power*x.fade<v->amp.level*v->power*v->fade)v=&x;}
  v->rest=v->live?v->rest+v->out:0;v->out=0;
  v->live=true;v->wait=std::max(1,delay);v->gate=std::max(1,gate);v->note=note;v->power=power;v->pan=pan;v->brief=brief?.05:0;
  v->slide=slide;v->slideStep=slide*every/(.085*sr);v->fade=1;v->drop=0;v->amp.clear();v->sweep.clear();
  playing=true;
 }
 // The string is damped, a note that has not begun is dropped.
 void damp(int s,int samples){for(auto& v:voices[s])if(v.live){if(v.wait>0)v.live=false;else v.cut(samples);}}
 // The finger leaves the string or moves on: other notes than this one take their release.
 void change(int s,int note,const Params& p){
  for(auto& v:voices[s])if(v.live&&v.note!=note){if(v.wait>0)v.live=false;else letGo(v,p,true);}
 }
 // The keys are up. A stroke that has just begun still gets a moment.
 void release(){for(auto& string:voices)for(auto& v:string)if(v.live)v.gate=v.gate>0?std::min(v.gate,int(.03*sr)):0;}
 Stereo tick(double ratio,const Params& p){
  Stereo z;if(!playing)return z;
  const int* c=p.v+layerAt;const double loud=unity*square(c[WvGain]/50.);
  gain=gain<0?loud:gain+.002*(loud-gain);
  bool any=false;
  for(int s=0;s<6;s++)for(auto& v:voices[s])if(v.live){
   any=true;double x=0;
   if(v.wait>0&&--v.wait==0)begin(s,v,p);
   if(v.wait<=0){x=sound(s,v,ratio,p);v.out=x;}
   if(v.rest!=0){x+=v.rest;v.rest*=1-std::min(.5,500/sr);if(std::abs(v.rest)<1.e-7)v.rest=0;}
   z.l+=x*(1-v.pan);z.r+=x*(1+v.pan);
  }
  playing=any;z.l*=gain;z.r*=gain;return z;
 }
private:
 static constexpr int every=16;
 // At 0 dB the layer is about as loud as the strings it plays with.
 static constexpr double unity=1.54;
 WaveVoice voices[6][perString];double sr=0,gain=-1;bool playing=false;
 static double square(double x){return x*x;}
 // Peaks and shelves can add 18 dB. Loud ones round off.
 static double ceiling(double x){const double a=std::abs(x);return a<=1.5?x:std::copysign(1.5+.5*std::tanh((a-1.5)*2),x);}
 static double seconds(const Params& p,int i){return .001*layerTime(i,p.v[layerAt+i]);}
 void letGo(WaveVoice& v,const Params& p,bool left=false)const{
  const double loud=v.brief>0?v.brief:seconds(p,WvRelease),open=seconds(p,WvFRelease);v.gate=0;
  if(left){v.amp.leave(loud,sr);v.sweep.leave(open,sr);}else{v.amp.off(loud,sr,p[RingShape]);v.sweep.off(open,sr,p[RingShape]);}
 }
 double pitch(int s,const WaveVoice& v,const Params& p)const{
  return std::min(.4*sr,hz(v.note+12*p.v[layerAt+WvOctave]+.01*p.course(s,Fine)));
 }
 void begin(int s,WaveVoice& v,const Params& p){
  // The same note played again takes the place of the old one.
  for(auto& x:voices[s])if(&x!=&v)if(x.note==v.note||v.brief>0)x.cut(int(.009*sr));
  v.phase=0;v.clock=0;v.shape=1;v.out=0;
  // With room for bends of the wheel and the pitch line together.
  v.level=WaveBank::levelFor(1.35*pitch(s,v,p),sr);
  v.amp.on(seconds(p,WvAttack),sr);v.sweep.on(seconds(p,WvFAttack),sr);
  v.mix=p.v[layerAt+WvFall]?0:.01*p.v[layerAt+WvMorph];
  if(p.v[layerAt+WvFilter])v.filter.reset();
 }
 // Everything that may move while the note sounds, every few samples.
 void steer(int s,WaveVoice& v,double ratio,const Params& p){
  const int* c=p.v+layerAt;v.clock=every;
  if(!c[WvOn])v.cut(int(.005*sr));
  if(v.slide!=0){ratio*=std::exp2(v.slide/12);v.slide=std::abs(v.slide)<=std::abs(v.slideStep)?0:v.slide-v.slideStep;}
  v.step=std::min(.45*sr,pitch(s,v,p)*ratio)*.25/sr*WaveBank::size;
  v.a=waveBank().table(c[WvA],v.level);v.b=waveBank().table(c[WvB],v.level);
  // The morph falls from A to where its knob is, on the curve of the envelopes.
  if(c[WvFall])v.shape*=std::exp(-WaveEnvelope::bend*every/(seconds(p,WvFall)*sr));else v.shape=0;
  const double gone=1-std::max(0.,v.shape-WaveEnvelope::last)/(1-WaveEnvelope::last);
  v.mixStep=(.01*c[WvMorph]*gone-v.mix)/every;
  if(c[WvFilter]){
   const double f=cutoffHz(c[WvCutoff])*std::exp2(.05*c[WvAmount]*v.sweep.level);
   v.filter.setType(c[WvFilter]-1);v.filter.setParams(float(std::clamp(f,20.,.45*sr)),float(.01*c[WvPeak]));
  }
 }
 double sound(int s,WaveVoice& v,double ratio,const Params& p){
  if(v.clock--<=0){steer(s,v,ratio,p);--v.clock;}
  if(v.gate>0&&--v.gate==0)letGo(v,p);
  const int* c=p.v+layerAt;
  const double loud=v.amp.next(decay(c[WvDecay],ampKnob,ampTime),.01*c[WvSustain],sr);
  v.sweep.next(decay(c[WvFDecay],sweepKnob,sweepTime),.01*c[WvFSustain],sr);
  if(v.amp.stage==WaveEnvelope::Idle||v.fade<=0){v.live=false;return 0;}
  const int i=int(v.phase);const double f=v.phase-i;
  const double one=v.a[i]+f*(v.a[i+1]-v.a[i]),two=v.b[i]+f*(v.b[i+1]-v.b[i]);
  double x=one+v.mix*(two-one);v.mix+=v.mixStep;
  v.phase+=v.step;if(v.phase>=WaveBank::size)v.phase-=WaveBank::size;
  if(c[WvFilter])x=ceiling(v.filter.process(float(x)));
  x*=loud*v.power*v.fade;v.fade-=v.drop;return x;
 }
 // A knob position is only turned into a time again when it has moved.
 int ampKnob=-1,sweepKnob=-1;double ampTime=1,sweepTime=1;
 static double decay(int knob,int& shown,double& time){if(knob!=shown){shown=knob;time=.001*layerTime(WvDecay,knob);}return time;}
};
}
