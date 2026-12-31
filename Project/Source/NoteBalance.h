#pragma once
#include "Tone.h"
#include <complex>
// Every note of a guitar has a loudness and a brightness of its own: it depends on the
// string, the fret and on what the body or the amplifier does at its overtones. Both are
// worked out from the overtones a string starts with, so nothing has to be recorded, and
// the notes that stand out are struck a little softer or duller, the weak ones the other way.
namespace live::dsp {
using Phasor=std::complex<double>;
inline Phasor through(const Band& a,Phasor z){return a.g*(1.-z*z)/(1.-a.b*z-a.c*z*z);}
inline Phasor through(const Biquad& a,Phasor z){return (a.b0+z*(a.b1+z*a.b2))/(1.+z*(a.a1+z*a.a2));}
inline Phasor lowpassed(double k,Phasor z){return k/(1.-(1-k)*z);}
inline Phasor through(const AcousticBody& a,Phasor z){
 const Phasor dc=lowpassed(a.cut,z);Phasor out=a.direct*(1.-dc)+.10*dc;
 for(int i=0;i<a.count;i++)out+=through(a.modes[i].filter,z)*(.5*(a.modes[i].left+a.modes[i].right));
 return out;
}
// The amplifier as it treats a quiet sound.
inline Phasor through(const Amplifier& a,Phasor z){
 const double slope=std::pow(1+a.bias*a.bias,-1.5);const Phasor average=.5*(1.+z);
 const Phasor x=through(a.common.tight,z)*through(a.common.mid,z)*lowpassed(a.round,z)*a.gain*slope*average*lowpassed(a.smooth,z)*a.push*average*a.level;
 Phasor box=1.25;for(auto& s:a.centre.stage)box*=through(s,z);
 return x*(1.+(box-1.)*a.cabinet);
}
struct NoteBalance {
 // What a note gets: a factor for its level, and dB for its upper overtones.
 struct Fix{double level=1,tilt=0;};
 // How loud a note is, and the share of the range in which the ear finds it harsh, in dB.
 struct Look{double loud=0,harsh=0;};
 static constexpr int points=128;static constexpr double lowest=50,octaves=8;
 double power[points]{};
 struct Entry{Look look;int made=0;};
 Entry entries[6][128];int made=0;Look usual;bool stale=true;
 double through(double f)const{
  const double at=std::clamp(std::log2(f/lowest)*(points-1)/octaves,0.,points-1.001);const int i=int(at);
  return power[i]+(at-i)*(power[i+1]-power[i]);
 }
 struct Middle{double next(){return 0;}};
 Look measure(const Model& m,const Params& p,int string,int note)const{
  Pluck h;h.string=string;h.note=note;h.hold=p[Length];h.force=.55*(.38+.0096*p.course(string,Force));h.palm=p[Palm]*p[Palm];
  double all=0,heard=0,sharp=0;const char pair=m.pair(string);
  // The first quarter of a second is what makes a stroke sound harsh or dull.
  constexpr double window=.25,rate=48000;
  for(int wire=0;wire<((pair=='o'||pair=='x')?2:1);wire++){
   if(wire)h.note+=12;
   double sum=0,loud=0,high=0;Middle rand;
   const auto o=StringVoice::overtones(h,p,m,rate,rand,[&](double f,double amp,double,double tau){
    const double e=amp*amp*tau*(1-std::exp(-2*window/tau))*through(f),a=std::pow(f/1700,4),b=std::pow(2000/f,8),c=std::pow(f/5000,8);
    sum+=e;loud+=e*(1+1.5*a/(1+a));high+=e/((1+b)*(1+c));
   });
   const double gain=o.pluck*o.pluck*(wire?.53:1.);all+=sum*gain;heard+=loud*gain;sharp+=high*gain;
  }
  return {10*std::log10(heard+1.e-15),10*std::log10((sharp+1.e-15)/(all+1.e-15))};
 }
 const Look& at(const Model& m,const Params& p,int string,int note){
  auto& e=entries[string][std::clamp(note,0,127)];
  if(e.made!=made){e.look=measure(m,p,string,note);e.made=made;}
  return e.look;
 }
 // Everything is worked out again after a knob was moved, with the first stroke that needs it.
 template<class Behind> void refresh(const Model& m,const Params& p,const Behind& body,double sr){
  if(!stale)return;
  stale=false;++made;
  for(int i=0;i<points;i++)power[i]=body.powerAt(lowest*std::exp2(octaves*i/(points-1)),m,p,sr);
  // The guitar's own average is the aim, so a dark guitar stays dark.
  usual={};int n=0;
  for(int s=0;s<m.count();s++)if(!p.course(s,Mute))for(int fret:{0,3,6}){
   const auto& l=at(m,p,s,m.tuning[s]+p.course(s,Tune)+12*p.course(s,Octave)+fret);usual.loud+=l.loud;usual.harsh+=l.harsh;++n;
  }
  if(n){usual.loud/=n;usual.harsh/=n;}
 }
 // Set by comparing all styles over eight chords. The level is only evened by half, as a
 // chord on more or heavier strings should stay the bigger one. The tilt aims beyond the
 // difference, because a part of the harsh range comes from the pick and stays.
 static constexpr double mostLevel=4,mostTilt=10,levelShare=.5,tiltShare=1.35;
 // "amount" is 0 to 1.
 Fix fix(const Model& m,const Params& p,int string,int note,double amount){
  const auto& l=at(m,p,string,note);
  return {std::pow(10.,std::clamp(amount*levelShare*(usual.loud-l.loud),-mostLevel,mostLevel)/20),std::clamp(amount*tiltShare*(usual.harsh-l.harsh),-mostTilt,mostTilt)};
 }
};
}
