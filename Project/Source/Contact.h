#pragma once
#include "Hand.h"
#include <memory>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>
namespace live {
constexpr int contactFrames=3840,contactTakes=8;
enum ContactParam {CGain,CBlend,CBright,CTime,CHard,CVar,CRobin,CVel,CBody,CWidth,
                   CSource,CMaterial,CDisabled,CLocked,CStart,CRise,CFall,contactParams};
enum ContactMode {Original,Sampled,Mixed,Resonant,NoContact};
inline constexpr int contactDefault[]={58,68,46,49,52,27,80,64,24,55,Original,0,0,0,0,1,26};
inline constexpr int contactMax[]={100,100,100,80,100,100,100,100,100,100,4,3,254,8,75,79,79};
inline constexpr int contactMin(int i){return i==CTime?5:0;}
// Always available, never allocated or decoded on the audio thread.
const unsigned char* contactData() noexcept;
inline int defaultMaterial(int g){
 switch(g){
  case 3:case 5:case 9:case 17:case 21:case 22:case 27:case 29:return 1;
  case 0:case 8:case 10:case 11:case 14:case 15:case 19:case 26:return 2;
  default:return 0;
 }
}
struct PickBank {
 Hand hand;
 std::atomic<int> value[contactParams]{};
 // Each custom slot replaces that take for the whole instrument. Never release a
 // buffer from under a playing voice, even across preset loads.
 struct Slot {
  std::atomic<bool> loaded{false};
  std::atomic<int16_t> pcm[contactFrames]{};
 };
 std::unique_ptr<Slot[]> slots{new Slot[contactTakes]};
 PickBank(){reset();}
 int operator[](int i)const noexcept{return value[i].load(std::memory_order_relaxed);}
 int material(int g)const noexcept{return (*this)[CMaterial]?std::clamp((*this)[CMaterial]-1,0,2):defaultMaterial(g);}
 void reset(){hand.reset();resetContact();}
 // The pick alone. The hand of the bank stays.
 void resetContact(){for(int i=0;i<contactParams;i++)value[i]=contactDefault[i];for(int j=0;j<8;j++)slots[j].loaded=false;}
 // Whether a take was replaced with a WAV.
 bool imported()const{for(int j=0;j<8;j++)if(slots[j].loaded)return true;return false;}
 void copy(const PickBank& other){
  hand.copy(other.hand);
  if(this==&other)return;
  for(int j=0;j<8;j++){
   auto& src=other.slots[j];auto& dst=slots[j];dst.loaded=false;
   if(src.loaded){for(int i=0;i<contactFrames;i++)dst.pcm[i]=src.pcm[i].load();dst.loaded=true;}
  }
  for(int i=0;i<contactParams;i++)value[i]=other[i];
 }
 bool custom(int mode=Original)const{
  if(hand.custom())return true;
  for(int i=0;i<contactParams;i++)if((*this)[i]!=(i==CSource?mode:contactDefault[i]))return true;
  for(int j=0;j<8;j++)if(slots[j].loaded)return true;
  return false;
 }
};
struct PickPatch{
 PickBank bank[2];std::atomic<int> side{0};
 const PickBank& current()const{return bank[side.load()];}
 PickBank& current(){return bank[side.load()];}
 PickPatch(){bank[1].value[CSource]=Mixed;}
 void reset(){side=0;for(auto& a:bank)a.reset();bank[1].value[CSource]=Mixed;}
 bool hasHand()const{return bank[0].hand.custom()||bank[1].hand.custom();}
 bool custom()const{return side||bank[0].custom()||bank[1].custom(Mixed);}
};
struct PickSample{
 const unsigned char* bytes=nullptr;
 const PickBank::Slot* custom=nullptr;
 void select(const PickBank& b,int course,int courses,int take){
  const int string=courses<2?0:(5*course+(courses-1)/2)/(courses-1);
  bytes=contactData()+2*contactFrames*(8*string+take);
  custom=b.slots[take].loaded.load()?&b.slots[take]:nullptr;
 }
 double at(int i)const noexcept{
  if(unsigned(i)>=contactFrames)return 0;
  return (custom?custom->pcm[i].load(std::memory_order_relaxed):int16_t(bytes[2*i]|(int(bytes[2*i+1])<<8)))/32768.;
 }
};
struct PickShape{
 double begin=0,rise=1,fall=26,end=49;
 void read(const PickBank& b){
  end=b[CTime];begin=std::min(double(b[CStart]),end-2.);
  rise=std::clamp(double(b[CRise]),begin+.1,end-1.);
  fall=std::clamp(double(b[CFall]),rise,end-.25);
 }
 double env(double ms)const noexcept{return std::max(0.,std::min({1.,(ms-begin)/(rise-begin),(end-ms)/(end-fall)}));}
};
struct ContactVoice{
 PickSample sample;PickShape shape;
 double ms=0,step=0,level=0,pan=0,feed=0,colour=0,lp=0,slew=0,velocity=1;
 int index=-1;
 // One take per course, even on twelve-string instruments. A fixed take is
 // repeatable and independent of the sequencer's articulation round robin.
 void start(const PickBank& b,int g,int i,int n,bool up,double force,double amp,double pos,
            double amount,double sr,uint32_t seed,int& last,int forced=-1,bool isolate=false){
  level=0;index=-1;const int mode=b[CSource];if((!isolate&&(mode==Original||mode==NoContact))||amount<=0)return;
  const double mix=isolate||mode==Sampled?1.:b[CBlend]*.01;
  if(mix<=0||b[CGain]==0)return;
  int mask=b[CDisabled],lock=b[CLocked];
  auto random=[&](){seed=seed*1664525u+1013904223u;return double(seed>>8)/16777216.;};
  if(forced>=0)index=forced;
  else if(lock)index=lock-1;
  else{
   int prev=last;
   if(prev<0||(mask&(1<<prev))||random()*100<b[CRobin]){
    int list[8],num=0;double total=0,weights[8];
    const double hard=std::clamp(.005*b[CHard]+.5*force,.04,.96);
    for(int t=0;t<8;t++)if(!(mask&(1<<t))&&t!=prev){
     list[num]=t;weights[num++]=(t<4?1-hard:hard);total+=weights[num-1];
    }
    if(num){double target=random()*total;for(int j=0;j<num;j++)if((target-=weights[j])<=0||j==num-1){prev=list[j];break;}}
   }
   index=last=std::clamp(prev,0,7);
  }
  sample.select(b,i,n,index);shape.read(b);
  const int material=b.material(g);double v=forced>=0?0:b[CVar]*.01;
  const double bright=std::clamp(.01*b[CBright]+.003*(b[CHard]-50)+(material==1?-.20:material==2?.16:0)+(up?.065:0),0.,1.);
  ms=shape.begin;step=1000./sr*(material==1?.91:material==2?1.08:1.)*(up?1.036:1.)*(1+.05*v*(random()-.5));lp=0;
  slew=1-std::exp(-6.2831853*(1100+13800*bright*bright)/sr);colour=std::clamp(1.9*bright-.25,.02,1.65);
  velocity=1+b[CVel]*.01*(1.6*force-.9);
  pan=std::clamp(pos*b[CWidth]*.02,-.94,.94);
  feed=isolate?0:b[CBody]*.01*(mode==Resonant?1.:.42);
  level=amp*amount*mix*(b[CGain]*.028)*velocity*(1+.32*v*(random()-.5))*(up?.93:1.);
 }
 double tick()noexcept{
  if(level==0||ms>=shape.end){level=0;return 0;}
  double x=ms*48;int n=int(x);double z=sample.at(n)+(sample.at(n+1)-sample.at(n))*(x-n);
  lp+=slew*(z-lp);double y=(lp+colour*(z-lp))*level*shape.env(ms);
  ms+=step;return y;
 }
};
}

