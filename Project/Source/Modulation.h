#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>
namespace live {
// Chorus, phaser and wah of the Effects page, from Jay: its two choruses and its
// own wah (CaymanFx.h, GrexFx.h) and Grex's phaser. The sound is theirs. New are
// the knobs that glide and the fades of the switches.
enum ModControl {ChOn,ChType,ChMix,ChRate,ChDepth,ChVoices,ChSpread,PhOn,PhMix,PhRate,PhDepth,PhFeedback,
 WaOn,WaMix,WaSense,WaFreq,WaQ,WaRate,WaDepth,modCount};
inline constexpr const char* chorusTypes[]={"Classic","Super"};
inline constexpr int modDefault(int i){constexpr int v[modCount]={0,0,50,25,60,6,80, 0,50,53,80,50, 0,100,70,55,60,59,0};return v[i];}
inline constexpr int modMin(int i){return i==ChVoices?2:0;}
inline constexpr int modMax(int i){return i==ChOn||i==ChType||i==PhOn||i==WaOn?1:i==ChVoices?8:i==PhFeedback?90:100;}
// The super chorus only drifts slowly, so its rates are lower.
inline float chorusRate(bool super,float v){return super?.08f+.012f*v:.15f+.0285f*v;}
inline float phaserRate(float v){return .05f*std::pow(80.f,.01f*v);}
inline float wahRate(float v){return .05f*std::pow(160.f,.01f*v);}
inline float wahFreq(float v){return 80*std::pow(18.75f,.01f*v);}
struct ModSettings{
 std::atomic<int> value[modCount];
 ModSettings(){reset();}
 int operator[](int i)const{return value[i].load(std::memory_order_relaxed);}
 void reset(){for(int i=0;i<modCount;i++)value[i]=modDefault(i);}
};
namespace modfx {
inline constexpr float pi=3.14159265358979f;
inline constexpr int chunk=32;
// The knobs of one effect, gliding to where they are set.
template<int count> struct Knobs{
 float now[count]{};
 void move(const ModSettings& s,int first,float amount){for(int i=0;i<count;i++)now[i]+=amount*(float(s[first+i])-now[i]);}
 float part(int i)const{return .01f*now[i];}
};
// Juno style: two short delays swept against each other by a triangle, with the
// top of the echoes rolled off as in a bucket brigade.
class Classic{
 std::vector<float> line[2];int mask=0,at=0;float phase=0,rate=48000,damp=0,low[2]{};
 float read(int c,float delay)const{
  const float x=float(at)-delay,floor=std::floor(x),f=x-floor;const int i=int(floor);const auto& b=line[c];
  auto p=[&](int k){return b[size_t((i+k)&mask)];};
  const float a=p(-1),y=p(0),z=p(1),d=p(2);
  return ((.5f*(d-a)+1.5f*(y-z))*f+a-2.5f*y+2*z-.5f*d)*f*f+.5f*(z-a)*f+y;
 }
public:
 void prepare(float sr){
  rate=sr;int size=1;while(size<int(sr*.02f)+4)size<<=1;mask=size-1;for(auto& b:line)b.assign(size_t(size),0.f);
  damp=std::exp(-2*pi*8000/sr);reset();
 }
 void reset(){for(auto& b:line)std::fill(b.begin(),b.end(),0.f);at=0;phase=low[0]=low[1]=0;}
 void process(float* l,float* r,int n,float hz,float depth,float mix){
  const float base=.003f*rate,swing=.0024f*rate*depth,norm=1/(1+mix);float* io[2]={l,r};
  for(int i=0;i<n;i++){
   const float m=4*std::abs(phase-.5f)-1;phase+=hz/rate;if(phase>=1)phase-=1;
   for(int c=0;c<2;c++){
    low[c]=(1-damp)*read(c,base+(c?-m:m)*swing)+damp*low[c];
    line[c][size_t(at)]=io[c][i];io[c][i]=(io[c][i]+low[c]*mix)*norm;
   }
   at=(at+1)&mask;
  }
 }
};
// A supersaw made of any sound: up to eight copies held a few cents apart, each
// a small pitch shifter, spread from left to right. The lows stay out of them.
class Super{
 static constexpr int most=8;
 std::vector<float> line;int mask=0,at=0;float rate=48000,bottom=0,low[2]{},phase[most]{};double drift[most]{};
 float tap(float delay)const{
  const float x=float(at)-delay,floor=std::floor(x),f=x-floor;const int i=int(floor);
  const float a=line[size_t(i&mask)],b=line[size_t((i+1)&mask)];return a+f*(b-a);
 }
public:
 void prepare(float sr){
  rate=sr;int size=1;while(size<int(sr*.06f)+4)size<<=1;mask=size-1;line.assign(size_t(size),0.f);reset();
 }
 void reset(){
  std::fill(line.begin(),line.end(),0.f);at=0;bottom=low[0]=low[1]=0;
  for(int v=0;v<most;v++){phase[v]=float(v)/most;drift[v]=.37*v-std::floor(.37*v);}
 }
 void process(float* l,float* r,int n,float hz,float depth,int voices,float spread,float mix){
  const float cents=3+37*depth,window=.025f*rate,nearest=.004f*rate,dry=1-.35f*mix,wet=mix*1.15f/std::sqrt(float(voices));
  auto pole=[&](float f){const float g=std::tan(pi*f/rate);return g/(1+g);};
  const float under=pole(140),over=pole(std::min(11000.f,.45f*rate));
  // Closer in the middle, wider at the edges.
  float away[most],left[most],right[most];
  for(int v=0;v<voices;v++){
   const float p=-1+2*float(v)/float(voices-1),wide=std::abs(p),side=(v%2?1.f:-1.f)*spread*(.45f+.55f*wide),angle=(side+1)*pi*.25f;
   away[v]=(p<0?-1.f:1.f)*(.12f+.88f*std::pow(wide,1.4f));left[v]=std::cos(angle)*1.41421356f;right[v]=std::sin(angle)*1.41421356f;
  }
  for(int i=0;i<n;i++){
   const float x=.5f*(l[i]+r[i]),step=(x-bottom)*under,down=step+bottom;bottom=down+step;
   line[size_t(at)]=x-down;float a=0,b=0;
   for(int v=0;v<voices;v++){
    drift[v]+=hz/rate*(.71+.13*v);if(drift[v]>=1)drift[v]-=1;
    const float c=cents*(away[v]+.12f*std::sin(2*pi*float(drift[v])));
    phase[v]+=(1-std::exp2(c/1200))/window;phase[v]-=std::floor(phase[v]);
    const float other=phase[v]+(phase[v]>=.5f?-.5f:.5f),one=std::sin(pi*phase[v]),two=std::sin(pi*other);
    const float y=tap(nearest+phase[v]*window)*one*one+tap(nearest+other*window)*two*two;
    a+=y*left[v];b+=y*right[v];
   }
   low[0]+=over*(a-low[0]);low[1]+=over*(b-low[1]);at=(at+1)&mask;
   l[i]=l[i]*dry+low[0]*wet;r[i]=r[i]*dry+low[1]*wet;
  }
 }
};
// Four all-pass stages swept together by a sine, with feedback.
class Phaser{
 float x1[2][4]{},y1[2][4]{},back[2]{},phase=0,rate=48000;
public:
 void prepare(float sr){rate=sr;reset();}
 void reset(){for(int c=0;c<2;c++){back[c]=0;for(int k=0;k<4;k++)x1[c][k]=y1[c][k]=0;}phase=0;}
 void process(float* l,float* r,int n,float hz,float depth,float feedback,float mix){
  const float dry=std::cos(mix*pi*.5f),wet=std::sin(mix*pi*.5f);float* io[2]={l,r};
  for(int i=0;i<n;i++){
   const float place=.5f+.5f*std::sin(2*pi*phase);phase+=hz/rate;if(phase>=1)phase-=1;
   const float t=std::tan(pi*200*std::pow(10.f,depth*place)/rate),a=(t-1)/(t+1);
   for(int c=0;c<2;c++){
    float x=io[c][i]+back[c]*feedback;
    for(int k=0;k<4;k++){const float y=a*x+x1[c][k]-a*y1[c][k];x1[c][k]=x;y1[c][k]=y;x=y;}
    back[c]=x;io[c][i]=io[c][i]*dry+x*wet;
   }
  }
 }
};
// The switch: fades within some 20 ms each way. While off, nothing passes through.
struct Fade{
 float amount=0,speed=.001f;bool active=false;
 void prepare(float sr){speed=1-std::exp(-1/(.02f*sr));amount=0;active=false;}
 bool gone()const{return amount<.0005f;}
 // Mixes n samples of an effect into the sound.
 void mix(float* l,float* r,const float* a,const float* b,int n,bool on){
  for(int i=0;i<n;i++){amount+=speed*((on?1.f:0.f)-amount);l[i]+=amount*(a[i]-l[i]);r[i]+=amount*(b[i]-r[i]);}
 }
};
inline float gliding(float sr){return 1-std::exp(-float(chunk)/(.02f*sr));}
}
class ChorusUnit{
 modfx::Classic classic;modfx::Super super;modfx::Fade fade;modfx::Knobs<5> knob;float glide=1;int type=0;
 void clear(){classic.reset();super.reset();}
public:
 void prepare(double sr){classic.prepare(float(sr));super.prepare(float(sr));fade.prepare(float(sr));glide=modfx::gliding(float(sr));}
 void silence(){if(fade.active)clear();}
 void process(float* l,float* r,int n,const ModSettings& s){
  const bool on=s[ChOn]!=0;const int wanted=s[ChType];
  if(!fade.active){if(!on)return;fade.active=true;fade.amount=0;type=wanted;clear();knob.move(s,ChMix,1);}
  for(int at=0;at<n;){
   // Changing between the two goes through the plain sound.
   if(type!=wanted&&fade.gone()){type=wanted;clear();}
   const int m=std::min(modfx::chunk,n-at);float a[modfx::chunk],b[modfx::chunk];
   std::copy(l+at,l+at+m,a);std::copy(r+at,r+at+m,b);knob.move(s,ChMix,glide);
   const float hz=chorusRate(type!=0,knob.now[1]);
   if(type)super.process(a,b,m,hz,knob.part(2),std::clamp(s[ChVoices],2,8),knob.part(4),knob.part(0));
   else classic.process(a,b,m,hz,knob.part(2),knob.part(0));
   fade.mix(l+at,r+at,a,b,m,on&&type==wanted);at+=m;
   if(!on&&fade.gone()){fade.active=false;return;}
  }
 }
};
class PhaserUnit{
 modfx::Phaser engine;modfx::Fade fade;modfx::Knobs<4> knob;float glide=1;
public:
 void prepare(double sr){engine.prepare(float(sr));fade.prepare(float(sr));glide=modfx::gliding(float(sr));}
 void silence(){if(fade.active)engine.reset();}
 void process(float* l,float* r,int n,const ModSettings& s){
  const bool on=s[PhOn]!=0;
  if(!fade.active){if(!on)return;fade.active=true;fade.amount=0;engine.reset();knob.move(s,PhMix,1);}
  for(int at=0;at<n;){
   const int m=std::min(modfx::chunk,n-at);float a[modfx::chunk],b[modfx::chunk];
   std::copy(l+at,l+at+m,a);std::copy(r+at,r+at+m,b);knob.move(s,PhMix,glide);
   engine.process(a,b,m,phaserRate(knob.now[1]),knob.part(2),knob.part(3),knob.part(0));
   fade.mix(l+at,r+at,a,b,m,on);at+=m;
   if(!on&&fade.gone()){fade.active=false;return;}
  }
 }
};
// The whole sound goes through a wah pedal. What moves is a resonant bell, with a
// low cut under it and a high cut above it that follow. The playing opens it, so
// it works sample by sample before the volume, whose lines must not move it.
class WahUnit{
 struct Side{float hp=0,b1=0,b2=0,l1=0,l2=0;} side[2];
 modfx::Fade fade;modfx::Knobs<6> knob;
 float rate=48000,glide=1,attack=0,release=0,smooth=0,env=0,phase=0,place=0,gBell=0,gLow=0,gHigh=0,kBell=1,boost=0,makeup=1,wet=0,dry=1,base=0,hz=0;
 bool on=false,fresh=true;int clock=0,slow=0;
 void clear(){for(auto& x:side)x={};env=phase=0;fresh=true;slow=0;}
 void update(const ModSettings& s){
  on=s[WaOn]!=0;
  if(!fade.active){if(!on)return;fade.active=true;fade.amount=0;clear();knob.move(s,WaMix,1);}
  else if(!on&&fade.gone()){fade.active=false;return;}
  knob.move(s,WaMix,glide);
  const float q=knob.part(3),bell=6+14*q,a=std::pow(10.f,bell/40);
  kBell=1/((.9f+5.1f*q)*a);boost=kBell*(a*a-1);makeup=std::pow(10.f,-.01f*bell);
  wet=std::sin(knob.part(0)*modfx::pi*.5f);dry=std::cos(knob.part(0)*modfx::pi*.5f);
  base=std::log2(wahFreq(knob.now[2]));hz=wahRate(knob.now[4]);
 }
 // A state variable filter that stays stable however fast it is swept.
 static void filter(float& s1,float& s2,float x,float g,float k,float& band,float& low){
  const float a1=1/(1+g*(g+k)),a2=g*a1,v3=x-s2;band=a1*s1+a2*v3;low=s2+a2*s1+g*a2*v3;s1=2*band-s1;s2=2*low-s2;
 }
public:
 void prepare(double sr){
  rate=float(sr);fade.prepare(rate);glide=modfx::gliding(rate);clock=0;on=false;clear();
  attack=std::exp(-1/(.004f*rate));release=std::exp(-1/(.15f*rate));smooth=1-std::exp(-1/(.003f*rate));
 }
 void silence(){if(fade.active)clear();}
 void tick(double* io,const ModSettings& s){
  if(--clock<0){clock=modfx::chunk-1;update(s);}
  if(!fade.active)return;
  const float level=.5f*float(std::abs(io[0])+std::abs(io[1]));env=level+(level>env?attack:release)*(env-level);
  // In octaves above Frequency: up to three from the playing, three from the LFO.
  const float lfo=.5f+.5f*std::sin(2*modfx::pi*phase);phase+=hz/rate;if(phase>=1)phase-=1;
  const float goal=base+3*knob.part(1)*std::min(1.f,4*env)+3*knob.part(5)*lfo;
  place=fresh?goal:place+smooth*(goal-place);fresh=false;
  if(--slow<=0){
   slow=8;const float f=std::clamp(std::exp2(place),40.f,.42f*rate);auto g=[&](float x){return std::tan(modfx::pi*x/rate);};
   gBell=g(f);gLow=g(std::max(25.f,.15f*f));gHigh=g(std::min(.45f*rate,5*f));
  }
  fade.amount+=fade.speed*((on?1.f:0.f)-fade.amount);
  for(int c=0;c<2;c++){
   auto& z=side[c];const float x=float(io[c]),step=(x-z.hp)*gLow/(1+gLow),under=step+z.hp;z.hp=under+step;
   float y=x-under,band,low;filter(z.b1,z.b2,y,gBell,kBell,band,low);
   filter(z.l1,z.l2,y+boost*band,gHigh,1.41421356f,band,low);
   io[c]+=double(fade.amount)*(double(dry)*io[c]+double(low*makeup*wet)-io[c]);
  }
 }
};
}
