#pragma once
#include "Synthesis.h"
// What happens to the strings after the bridge: a wooden, metal or skin body
// for the acoustic instruments, an amplifier and loudspeaker for the electric.
namespace live::dsp {
// A resonance with its own position in the stereo picture.
struct BodyMode {
 Band filter;double left=0,right=0;
};
struct AcousticBody {
 static constexpr int most=44;
 BodyMode modes[most];int count=0;
 double direct=1,dc=0,cut=0;
 void clear(){for(auto& m:modes){auto f=m.filter;m.filter=Band();m.filter.b=f.b;m.filter.c=f.c;m.filter.g=f.g;}dc=0;}
 void configure(const Model& m,const Params& p,double sr){
  const double size=std::exp2(.80*(.5-p[Size])),q=2.+p[Resonance]*10;
  const double low=p[Depth],high=p[Bridge];
  count=0;Random r;r.state=uint32_t(m.air*131+m.bridge*17)|1u;
  auto add=[&](double f,double quality,double gain,double spread){
   if(count==most||f*size>sr*.42)return;
   auto& a=modes[count++];a.filter.set(f*size,quality,sr);
   const double side=spread*r.next();a.left=gain*(1-side);a.right=gain*(1+side);
  };
  if(m.type==Skin){
   // A round membrane: its overtones follow the zeros of Bessel functions.
   constexpr double ratio[]={1,1.594,2.136,2.296,2.653,2.918,3.156,3.501,3.600,3.652,4.060,4.154};
   for(int i=0;i<12;i++)add(m.air*ratio[i],q*(.75+.05*i),(i%3==2?-1.:1.)*low*1.25/(1+.16*i),.12*i/3.);
  }else{
   // Air, main top and back resonances, then the first bending patterns.
   constexpr double ratio[]={1.24,1.92,2.37,2.93,3.55},level[]={.62,-.58,.52,.44,-.40};
   add(m.air,q*1.25,low*.74,0);add(m.top,q*1.15,low*.92,.04);
   for(int i=0;i<5;i++)add(m.top*ratio[i],q*1.3,low*level[i],.10+.09*i);
  }
  // Above that the plates have too many modes to tell apart. A bed of narrow
  // resonances with irregular signs gives the uneven, wide top end of wood.
  const double from=m.type==Skin?m.air*4.6:m.top*4.1,to=std::max(from*4,9000.);
  const int bed=m.type==Skin?18:28;
  double lift=m.type==Skin?.62:m.type==Gut?.84:m.type==Cone?.27:.92;
  // On small bodies the whole bed falls where the ear is most sensitive. Keep
  // it from turning shrill there.
  if(m.type==Wood||m.type==Bowl)lift*=std::pow(std::min(1.,7.6*std::log2(to/from)/(bed-1.)),1.2)*std::sqrt(std::min(1.,190/m.top));
  for(int i=0;i<bed;i++){
   const double f=from*std::pow(to/from,(i+.35*r.next())/(bed-1.));
   // Steel strung tops project the pick attack, gut strung ones soften it.
   const double tilt=1+(m.type==Gut?.9:1.5)*std::min(1.6,f/4000);
   add(f,q*(1.6+.35*r.next()),(r.next()>-.25?1:-1)*high*lift*tilt*(1+.45*r.next()),.75);
  }
  if(m.type==Cone){
   // The spun cone rings loudest around its own few modes.
   constexpr double ratio[]={.684,1,1.51,2.27,3.1},level[]={.80,1.05,.38,-.18,.08};
   for(int i=0;i<5;i++)add(m.bridge*ratio[i],q*2.2,high*level[i],.2+.1*i);
  }
  // The bridge itself radiates little bass. Its share gives way to the body.
  direct=1-.52*low;cut=1-std::exp(-twoPi*m.air*size*.80/sr);
 }
 void tick(double in,Stereo& out){
  dc+=cut*(in-dc);
  double l=direct*(in-dc)+.10*dc,r=l;
  for(int i=0;i<count;i++){const double z=modes[i].filter.tick(in);l+=z*modes[i].left;r+=z*modes[i].right;}
  out.l+=l;out.r+=r;
 }
};
struct Biquad {
 double b0=1,b1=0,b2=0,a1=0,a2=0,s1=0,s2=0;
 double tick(double x){const double y=b0*x+s1;s1=b1*x-a1*y+s2;s2=b2*x-a2*y;return y;}
 void scale(double a0){b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0;}
 void highpass(double f,double q,double sr){
  const double w=twoPi*f/sr,c=std::cos(w),a=std::sin(w)/(2*q);
  b0=b2=(1+c)/2;b1=-1-c;a1=-2*c;a2=1-a;scale(1+a);
 }
 void lowpass(double f,double q,double sr){
  const double w=twoPi*std::min(f,sr*.45)/sr,c=std::cos(w),a=std::sin(w)/(2*q);
  b0=b2=(1-c)/2;b1=1-c;a1=-2*c;a2=1-a;scale(1+a);
 }
 void peak(double f,double q,double db,double sr){
  const double w=twoPi*std::min(f,sr*.45)/sr,c=std::cos(w),a=std::sin(w)/(2*q),g=std::pow(10.,db/40);
  b0=1+a*g;b1=a1=-2*c;b2=1-a*g;a2=1-a/g;scale(1+a/g);
 }
};
// Soft clipping x / sqrt(1 + x^2) through its integral, which keeps most of
// the fold-over products of heavy distortion out of the audible range.
struct Clipper {
 double x1=0,f1=1;
 double tick(double x){
  const double f=std::sqrt(1+x*x),d=x-x1,mid=.5*(x+x1);
  const double y=std::abs(d)>1.e-5?(f-f1)/d:mid/std::sqrt(1+mid*mid);
  x1=x;f1=f;return y;
 }
};
// The drive of Cayman, in its Warm kind: every string has its own, so the notes
// of a chord do not grind against each other. The curve is levelled at its top,
// which makes a note louder and longer, never softer. It runs at twice the sample
// rate. Plucked strings fade where a synthesizer holds, so the gain goes further
// than Cayman's 41 times and rises sooner.
struct Overdrive {
 // Strings are quieter than the voices of a synthesizer.
 static constexpr double reach=6;
 float gain=1,comp=1,wet=0;double out=1,pre=1,post=1,lift=1;
 void configure(double d,double sr){
  wet=float(std::min(1.,5*d));gain=float(d>0?std::pow(90.,std::pow(d,.9)):1);comp=1/caymanflt::softClip(gain);
  // Pick noise stays out of the curve and its sharpest products out of the body.
  // A string at its usual level gains five decibels over the whole range.
  const float usual=.14f,now=usual+(caymanflt::softClip(usual*gain)*comp-usual)*wet;
  lift=std::pow(10.,(5*std::sqrt(d)+3.2*d*(1-d))/20);out=usual/now*lift/reach;
  pre=1-std::exp(-twoPi*(16000*std::pow(4500/16000.,std::min(1.,1.6*d)))/sr);post=1-std::exp(-twoPi*(18000*std::pow(6000/18000.,std::min(1.,1.6*d)))/sr);
 }
};
struct DrivenString {
 caymanflt::Oversampler over;double low=0,high=0;
 double tick(double x,const Overdrive& o){
  low+=o.pre*(x-low);
  const auto curve=[&](float v){return v+(caymanflt::softClip(v*o.gain)*o.comp-v)*o.wet;};
  float a,b;over.up(float(low*o.reach),a,b);
  high+=o.post*(over.down(curve(a),curve(b))-high);return high*o.out;
 }
};
struct Speaker {
 Biquad stage[6];
 // A driven speaker sounds rounder: "drive" takes back the upper mids.
 void configure(double size,double bite,double resonance,double drive,double full,double sr){
  const double soft=std::min(1.,drive*1.8);
  stage[0].highpass(78*size,.8,sr);stage[1].peak(118*size,1.3,.5+5*resonance,sr);
  stage[2].peak(430*size,.9,-3.5,sr);stage[3].peak(2650*size,1.1-.4*soft,-5+15*bite-3*soft-2*full,sr);
  stage[4].lowpass(4900*size*(1-.10*soft-.08*full),.95-.25*soft,sr);stage[5].lowpass(5600*size*(1-.10*soft-.08*full),.7,sr);
 }
 double tick(double x){for(auto& s:stage)x=s.tick(x);return x;}
};
// Both clipping stages in a row. Distorting a whole chord at once fills the
// gaps between its notes with sum and difference tones, which turn to noise,
// so in a driven amp every string gets a set of its own.
struct Stages {
 Biquad tight,mid;Clipper first,second;double pre=0,lp=0;
 void configure(double drive,double bias,double sr){
  tight.highpass(38+130*drive,.7,sr);mid.peak(720,.6,1+3*drive,sr);
  // Start at rest, or the bias would click on the first note.
  if(first.x1==0){first.x1=bias;first.f1=std::sqrt(1+bias*bias);}
 }
};
struct Amplifier {
 Stages common,own[6];Speaker centre,side;
 // Share of the signal that is distorted string by string.
 double apart=0;
 double gain=1,push=1,level=1,cabinet=1,smooth=0,round=1,width=1,bias=0,rest=0;
 // The amplifier takes the Drive up to the guitar's own setting. What goes beyond
 // comes from the drive on the strings.
 void configure(const Params& p,double factorySet,double sr){
  const double knob=std::min(p[Drive],factorySet);
  // Above 40 % the gain grows more slowly and the top end folds away, so heavy
  // distortion sings instead of rasping.
  const double full=std::clamp((knob-.4)/.4,0.,1.),drive=knob-.3*std::max(0.,knob-.4),size=std::exp2(.7*(.5-p[Size]));
  gain=.8+35*drive*drive;push=1+1.2*drive;smooth=1-std::exp(-twoPi*(7200-2000*full)/sr);
  // Keep pick noise and high partials out of the clipping stages, where
  // they would turn into a rasp.
  round=knob>0?1-std::exp(-twoPi*(3400-800*full+14000*std::pow(1-drive,6))/sr):1;
  bias=.22*std::min(1.,drive*3);rest=bias/std::sqrt(1+bias*bias);
  // Undo the gain for a typical strum, so Drive changes tone, not volume.
  const double total=gain*push,at=total*.055/.62;level=std::sqrt(1+at*at)/total;
  // Measured loudness of a chord against the clean amplifier. Below its own
  // setting a guitar gets a little softer, not louder.
  if(knob<factorySet){
   constexpr double each5[]={0,0,-.1,-.2,-2.4,-5.1,-6.4,-6.2,-5.8,-5.5,-5.1,-4.7,-4.3,-3.8,-3.4,-2.9,-2.5,-2.1,-1.7,-1.3,-1};
   auto db=[&](double d){const int i=std::min(19,int(d*20));return each5[i]+(each5[i+1]-each5[i])*(d*20-i);};
   level*=std::pow(10.,(db(factorySet)-db(knob)-3*(1-knob/factorySet))/20);
  }
  cabinet=p[Depth];width=std::max(0.,1-1.6*drive);
  apart=std::clamp((drive-.15)/.12,0.,1.);
  common.configure(drive,bias,sr);for(auto& a:own)a.configure(drive,bias,sr);
  centre.configure(size,p[Bridge],p[Resonance],drive,full,sr);side.configure(size,p[Bridge],p[Resonance],drive,full,sr);
 }
 double clip(Stages& a,double in){
  a.pre+=round*(a.mid.tick(a.tight.tick(in))-a.pre);
  const double x=a.first.tick(gain*a.pre+bias)-rest;
  a.lp+=smooth*(x-a.lp);return a.second.tick(a.lp*push)*level;
 }
 void tick(Stereo& z,const double* strings,int n){
  // An amplifier hears one signal. The spread of the strings goes round it.
  const double m=.5*(z.l+z.r),s=.5*(z.l-z.r)*width;
  double x=apart<1?(1-apart)*clip(common,m):0;
  if(apart>0)for(int i=0;i<n;i++)x+=apart*.5*clip(own[i],strings[i]);
  const double c=x+(1.25*centre.tick(x)-x)*cabinet,w=s+(1.25*side.tick(s)-s)*cabinet;
  z.l=c+w;z.r=c-w;
 }
};
}
