#pragma once
#include "Models.h"
#include <cstdint>
namespace live::dsp {
constexpr double pi=3.141592653589793, twoPi=2*pi;
inline double hz(double note){return 440.*std::exp2((note-69.)/12.);}
struct Random {
 uint32_t state=5829091;
 double next(){state^=state<<13;state^=state>>17;state^=state<<5;return state/2147483648.-1.;}
};
struct Stereo{double l=0,r=0;};
// Common render contract. The editor enumerates instrument profiles, never these engines.
enum class Engine { Plucked, Subtractive, FM, Modal, Noise };
struct Start {double frequency,velocity,seconds,colour,modulation,pan;};
struct Mode {
 double b=0,c=0,x=0,y=0,w=0,r=0;
 void tune(double ratio){b=2*r*std::cos(std::min(3.,w*ratio));}
 void set(double f,double amp,double phase,double tau,double sr){
  r=std::exp(-1./(sr*tau));w=twoPi*f/sr;
  b=2*r*std::cos(w);c=-r*r;x=amp*std::sin(phase);y=amp*std::sin(phase-w)/r;
 }
 double tick(){double z=x;x=b*x+c*y;y=z;return z;}
};
struct Band {
 double b=0,c=0,g=0,x=0,y=0,u=0,v=0;
 void set(double f,double q,double sr){
  double w=twoPi*std::min(.43*sr,f)/sr,a=std::sin(w)/(2*q);
  b=2*std::cos(w)/(1+a);c=(a-1)/(1+a);g=a/(1+a);
 }
 double tick(double z){
  double t=b*x+c*y+g*(z-v);v=u;u=z;y=x;x=t;return t;
 }
};
// Reusable voice for future layers. Deliberately absent from instrument menus.
template<Engine Kind> struct Layer {
 static_assert(Kind!=Engine::Plucked);
 double step=0,phase=0,env=0,decay=0,index=0,lp=0,cut=0,pan=0;
 Mode modes[8]; Random rand;
 void start(Start n,double sr){
  phase=lp=0;step=std::clamp(n.frequency/sr,.00001,.24);pan=n.pan;
  env=n.velocity;index=n.modulation;cut=.01+.97*n.colour;
  decay=std::exp(-6./(std::max(.001,n.seconds)*sr));
  if constexpr(Kind==Engine::Modal)for(int i=0;i<8;i++){
   double f=n.frequency*(1+i+i*i*index*.16);
   modes[i].set(f,f<sr*.44?1./(i+1.):0.,0.,n.seconds/(1+.5*i),sr);
  }
 }
 void tick(Stereo& out){
  if(env<1.e-7)return;
  phase+=step;if(phase>=1.)phase-=1.;
  double z=0;
  if constexpr(Kind==Engine::Modal)for(auto& m:modes)z+=m.tick();
  if constexpr(Kind==Engine::FM)z=std::sin(twoPi*phase+6*index*env*std::sin(twoPi*phase*2));
  if constexpr(Kind==Engine::Noise)z=rand.next();
  if constexpr(Kind==Engine::Subtractive){
   z=2*phase-1;
   if(phase<step)z+=std::pow(phase/step-1,2);
   if(phase>1-step)z-=std::pow((phase-1)/step+1,2);
  }
  lp+=cut*(z-lp);out.l+=lp*env*(1-pan);out.r+=lp*env*(1+pan);env*=decay;
 }
};
// A closed fractional delay loop. Excite with a tapered displacement plus
// contact roughness. Reserve storage once, even for strings
// tuned down by octaves at 192 kHz.
struct Guide {
 static constexpr int cap=16384;
 float mem[cap]{};
 // "spare" samples behind the loop leave room to lengthen it for bends.
 int index=0,n=1,spare=0,size=1;
 double period=1,shift=0;
 void tune(double ratio){shift=std::max(-double(spare-1),period*(1-1/ratio));}
 double loss=0,damp=0,frac=0,last=0,prev=0,offset=0,relax=0;
 void set(double f,double sr,double pos,double bite,double tau,double bend,Random& r){
  damp=.48-.37*bite;
  period=std::clamp(sr/f-damp,4.,cap*.88);
  n=int(period);frac=period-n;index=0;spare=std::min(n*3/10+2,cap-n);size=n+spare;shift=0;
  loss=std::exp(-1./(f*tau));offset=period*bend;relax=std::exp(-1./(.035*sr));
  for(int i=0;i<n;++i){
   double t=i/double(n);
   mem[spare+i]=float(2*std::min(t/pos,(1-t)/(1-pos))-1+.30*bite*r.next());
  }
  prev=last=mem[size-1];
 }
 double tick(){
  const double move=spare+offset+shift;
  int j=int(move);double a=move-j;
  int k=index+j;if(k>=size)k-=size;
  const int next=k+1==size?0:k+1;
  double now=mem[k]+a*(mem[next]-mem[k]);
  double lp=now+damp*(prev-now);prev=now;
  mem[index]=float(loss*(lp+frac*(last-lp)));last=lp;
  if(++index==size)index=0;offset*=relax;return now;
 }
};
struct Pluck {
 int string=0,note=0,role=0,delay=0,life=0,release=0;
 double amp=0,pan=0,attack=0,detune=0,force=0,hold=0;
 // Palm on the strings from 0 to 1, and a slide into the note in semitones.
 double palm=0,slide=0;
 // What the note balance does to the upper overtones, in dB.
 double tilt=0;
 uint32_t seed=1;
 // Samples to ring on for, when the keys are already up as the string is struck.
 int ring=0;
};
// The note balance turns the overtones above this frequency up or down.
inline double tiltShelf(double f){const double x=f/1300,y=x*x*x;return y/(1+y);}
// The lower strings get the full range. A short instrument still has a
// gentle treble end. Read this once at contact, never during a ringing note.
inline double strikeEdge(const Params& p,const Model& m,int course){
 return p[Aggression]*(1.-.28*course/std::max(1,m.count()-1));
}
struct StringVoice {
 double edge=0,edgeLow=0,edgeRate=0,edgeFall=0;
 Guide guide;
 Mode modes[54];int count=0,age=0,end=0,release=0;
 double gain=0,pan=0,attack=0,mix=0,noise=0,noiseFall=0,lp=0,pluck=0;
 Random rand;
 double fade=1,drop=0,tuned=1,slide=0,slideStep=0;
 double lasting=0;bool open=false;
 // While it rings on, the fade makes up for what the string loses by itself.
 // "even" is the release shape, below 0 while the string does not ring on.
 double lift=1,lifting=1,even=-1;
 void retune(double ratio){
  if(slide!=0){ratio*=std::exp2(slide/12);slide=std::abs(slide)<=std::abs(slideStep)?0:slide-slideStep;}
  if(std::abs(ratio-tuned)<1.e-6)return;
  tuned=ratio;for(int i=0;i<count;i++)modes[i].tune(ratio);guide.tune(ratio);
 }
 void cut(int samples){drop=std::max(drop,1./std::max(1,samples));}
 // The gate of the stroke, or the fade of a string that rings on.
 double faded()const{const double x=(end-age)/double(release);return even<0?std::min(1.,x):(1-even)*std::min(1.,2*x)+even*std::min(1.,x*lift);}
 // Let an open string ring on for "n" more samples. Its slow overtones die later, so the
 // sound itself lasts and not just its gate. They keep their order, so the treble still
 // goes first. The short ones stay short, which keeps the attack as it is.
 // With a "shape" of 0 the string dies by itself and fades over the second half. With 1
 // fade and string together come to a straight line down to silence, like the release of a
 // synthesizer: 6 dB at half time.
 void ringOn(int n,double sr,double shape){
  if(!open||drop>0||age>=end||end-age>=n)return;
  gain*=faded();end=age+n;release=n;even=shape;
  // Most of what is heard are overtones that die about twice as fast as the string as a
  // whole. The straight line is made for them. The fade (1-t)*exp(b*t) never rises for a
  // b up to 1.
  const double time=n/sr,heard=.5*lasting,more=1/((1-even)/std::clamp(time/3.5/lasting,1.,6.)+even/std::clamp(time/heard,1.,24.));
  lift=1;lifting=std::exp(std::min(1.,time/(heard*more))/n);if(more<=1)return;
  lasting*=more;
  for(int i=0;i<count;i++){auto& m=modes[i];if(m.r>std::exp(-1/(.1*sr))){m.r=std::pow(m.r,1/more);m.c=-m.r*m.r;m.tune(tuned);}}
  guide.loss=std::pow(guide.loss,1/more);
 }
 struct Struck{double f,bite,pos,tau,pluck;};
 // The overtones of a struck string, one by one: add(frequency, strength, phase, seconds).
 // The strings play them, and the note balance reads them with a "rand" that is always 0.
 template<class Chance,class Add> static Struck overtones(const Pluck& h,const Params& p,const Model& m,double sr,Chance& rand,Add&& add){
  int s=h.string;
  bool wound=s<m.count()/2,nylon=m.type==Gut||m.noise<.55&&m.type==Bowl;
  double force=h.force;
  double f=std::min(sr*.21,hz(h.note+(p.course(s,Fine)+h.detune)*.01));
  double bite=std::clamp(.12+p[Hardness]*.64+.28*force,.05,1.);
  double pos=std::clamp(m.pluck*(.60+2.0*p[Position])*(1.+.13*rand.next()),.035,.46);
  double stiff=(nylon?.000011:wound?.000045:.000019)*(.04+4*p[Stiffness]*p[Stiffness]);
  // Heavy distortion turns the stretched overtones of a stiff string into grit
  // between the notes. Driven strings are more flexible.
  stiff*=1-.92*heavy(p);
  const Voicing* real=voicingOf(m);
  const double reach=real?real->reach:nylon?845.:1370.;
  double tau=std::clamp((.48+1.5*p[Ring])*m.sustain*(real?real->ring:1.)*(1.27-.009*p.course(s,Loss))*
     (wound?1.12:.93)*std::pow(220./f,.19)*h.hold,.016,5.);
  double bright=m.bright*(.30+1.56*p[Brightness])*(.47+.82*bite);
  double mixMag=p[Pickup],tap=.045+.31*p[Tap];
  double norm=0;
  for(int k=1;k<=30;k++){
   double freq=k*f*std::sqrt(1+stiff*(k*k-1));
   if(freq>=.445*sr)break;
   double mag=std::sin(pi*k*pos)*std::pow(double(k),-.97+.32*bite)
       *(1+.155*rand.next())/(1+std::pow(freq/bright,2.2));
   mag*=1+mixMag*(std::sin(pi*k*tap)-.86);
   if(k==1)mag*=wound?1.65:1.20;
   // The palm swallows high partials first and leaves a short, dark note.
   mag/=1+h.palm*std::pow(freq/1300.,1.4);
   double t=tau/(1+(real?real->slope:.035)*(k-1)+std::pow(freq/reach,1.35));
   t/=1+t*h.palm*(5+freq/95.);
   double phase=.11*k+.28*rand.next();
   const double tone=real?mag*real->lift(freq):mag;
   add(freq,tone*.79,phase,t*.68);
   if(k<=8){const double turn=rand.next(),off=rand.next();add(freq*(1+.003*p[Drift]*off),tone*.34,phase+turn,t*1.61);}
   // A fresh pick creates an initially sharp, short-lived component.
   if(k<=16){
    double biteAmp=.59*std::pow(freq/2400.,.78)*bite*(nylon?.58:1.)*(1-.75*h.palm);
    const double longer=rand.next(),turn=rand.next();
    add(freq*(1+.018*p[Bend]*force),mag*biteAmp,phase+.32*turn,.049+.015*longer);
   }
   norm+=mag*mag;
  }
  return {f,bite,pos,tau,1.33/std::sqrt(.04+norm)};
 }
 void start(const Pluck& h,const Params& p,const Model& m,double sr){
  rand.state=h.seed|1u;
  age=0;end=h.life;release=h.release;pan=h.pan;attack=h.attack;
  fade=1;drop=0;lp=0;tuned=1;lift=lifting=1;even=-1;slide=h.slide;slideStep=h.slide*tuneEvery/(.085*sr);
  count=0;const double force=h.force;
  const auto [f,bite,pos,tau,level]=overtones(h,p,m,sr,rand,[&](double freq,double amp,double phase,double t){
   if(h.tilt!=0)amp*=std::exp2(h.tilt/6.0206*tiltShelf(freq));
   modes[count++].set(freq,amp,phase,t,sr);
  });
  lasting=tau;open=h.role==0||h.role==1||h.role==2||h.role==4;
  mix=p[Wave];gain=h.amp;pluck=level;
  guide.set(f,sr,pos,bite*(1-.8*h.palm),tau*.87/(1+tau*h.palm*8),p[Bend]*.019*force,rand);
  noise=m.noise*p[Noise]*(.55+1.8*bite)*(h.role==3?2.6:h.role==5?4.:1.)*(h.tilt!=0?std::exp2(h.tilt/6.0206):1.);
  noiseFall=std::exp(-1./(sr*(.004+.009*(1-bite))));
  edge=strikeEdge(p,m,h.string);
  if(edge!=0){
   // Let the low frequencies through. The shelf and the scrape only affect
   // the pick transient. No boost of the fundamental or change to the tail.
   edgeLow=0;edgeRate=1.-std::exp(-twoPi*1120./sr);
   edgeFall=std::exp(-1./(.065*sr));
   noise*=1.+.38*edge;
   if(edge<0)attack=std::min(.4*end,attack-.005*sr*edge);
   else attack=std::max(1.,attack*(1.-.45*edge));
   edge*=edge<0?.97:1.12;
  }
  if(h.ring>0)ringOn(h.ring,sr,p[RingShape]);
 }
 static constexpr int tuneEvery=32;
 void tick(Stereo& out,double ratio=1){
  if(age>=end||fade<=0)return;
  if(age%tuneEvery==0)retune(ratio);
  double sum=0;
  if(mix<1)for(int i=0;i<count;i++)sum+=modes[i].tick();
  double value=sum*pluck*(1-mix)+guide.tick()*mix*1.56;
  if(noise>1.e-6){double x=rand.next();lp+=.53*(x-lp);value+=noise*(x-lp);noise*=noiseFall;}
  if(edge!=0){
   edgeLow+=edgeRate*(value-edgeLow);
   value+=edge*(value-edgeLow);
   edge*=edgeFall;if(std::abs(edge)<.0001)edge=0;
  }
  double env=std::min({1.,age/attack,faded()});
  value*=gain*env*fade;lift*=lifting;
  out.l+=value*(1-pan);out.r+=value*(1+pan);
  age++;fade-=drop;
 }
};
}

